#include "deficons_json_import.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

#define ACT_END 0
#define ACT_MATCH 1
#define ACT_SEARCH 2
#define ACT_SEARCHSKIPSPACES 3
#define ACT_FILESIZE 4
#define ACT_NAMEPATTERN 5
#define ACT_PROTECTION 6
#define ACT_OR 7
#define ACT_ISASCII 8
#define ACT_MACROCLASS 20

#define TYPE_FIELDS_NAME 1UL
#define TYPE_FIELDS_PARENT 2UL
#define TYPE_FIELDS_RULES 4UL

#define ACTION_FIELDS_OPCODE 1UL
#define ACTION_FIELDS_ACTION 2UL
#define ACTION_FIELDS_RAW 4UL
#define ACTION_FIELDS_OFFSET 8UL
#define ACTION_FIELDS_LENGTH 16UL
#define ACTION_FIELDS_BYTES 32UL
#define ACTION_FIELDS_PATTERN 64UL
#define ACTION_FIELDS_MASK 128UL
#define ACTION_FIELDS_VALUE 256UL

typedef struct JsonParser {
    const unsigned char *data;
    size_t size;
    size_t position;
    unsigned int depth;
    DeficonsJsonImportStatus status;
    DeficonsJsonImportError *error;
} JsonParser;

typedef struct JsonString {
    unsigned char *data;
    size_t size;
} JsonString;

typedef struct JsonInteger {
    unsigned long magnitude;
    int negative;
} JsonInteger;

typedef struct ImportedAction {
    unsigned long fields;
    unsigned int opcode;
    JsonInteger offset;
    JsonInteger length;
    JsonInteger mask;
    JsonInteger value;
    JsonString action;
    JsonString raw;
    JsonString bytes;
    JsonString pattern;
} ImportedAction;

typedef struct ActionBuffer {
    unsigned char *data;
    size_t size;
    size_t capacity;
    size_t count;
    unsigned int previous_opcode;
    int end_seen;
} ActionBuffer;

static void set_error(JsonParser *parser,
                      DeficonsJsonImportStatus status,
                      size_t offset,
                      const char *field)
{
    parser->status = status;
    if (parser->error != NULL)
    {
        size_t length;

        parser->error->status = status;
        parser->error->offset = offset;
        length = field == NULL ? 0 : strlen(field);
        if (length >= sizeof(parser->error->field))
        {
            length = sizeof(parser->error->field) - 1;
        }
        if (length != 0)
        {
            memcpy(parser->error->field, field, length);
        }
        parser->error->field[length] = '\0';
    }
}

static DeficonsJsonImportStatus fail(JsonParser *parser,
                                     DeficonsJsonImportStatus status,
                                     const char *field)
{
    set_error(parser, status, parser->position, field);
    return status;
}

static int is_space(unsigned char character)
{
    return character == ' ' || character == '\t' ||
           character == '\r' || character == '\n';
}

static void skip_space(JsonParser *parser)
{
    while (parser->position < parser->size &&
           is_space(parser->data[parser->position]))
    {
        parser->position++;
    }
}

static int consume(JsonParser *parser, unsigned char character)
{
    skip_space(parser);
    if (parser->position >= parser->size ||
        parser->data[parser->position] != character)
    {
        return 0;
    }
    parser->position++;
    return 1;
}

static int enter_container(JsonParser *parser, const char *field)
{
    if (parser->depth >= DEFICONS_JSON_IMPORT_MAX_NESTING)
    {
        fail(parser, DEFICONS_JSON_IMPORT_LIMIT_EXCEEDED, field);
        return 0;
    }
    parser->depth++;
    return 1;
}

static void leave_container(JsonParser *parser)
{
    if (parser->depth != 0)
    {
        parser->depth--;
    }
}

static int hex_value(unsigned char character)
{
    if (character >= '0' && character <= '9')
    {
        return (int)(character - '0');
    }
    if (character >= 'a' && character <= 'f')
    {
        return (int)(character - 'a') + 10;
    }
    if (character >= 'A' && character <= 'F')
    {
        return (int)(character - 'A') + 10;
    }
    return -1;
}

static int read_codepoint(JsonParser *parser,
                          unsigned long *codepoint_out,
                          const char *field)
{
    unsigned char first;
    unsigned long codepoint;
    size_t remaining;
    size_t index;
    unsigned long minimum;

    if (parser->position >= parser->size)
    {
        fail(parser, DEFICONS_JSON_IMPORT_SYNTAX, field);
        return 0;
    }
    first = parser->data[parser->position++];
    if (first < 0x80)
    {
        *codepoint_out = first;
        return 1;
    }
    if (first >= 0xc2 && first <= 0xdf)
    {
        remaining = 1;
        codepoint = (unsigned long)(first & 0x1f);
        minimum = 0x80;
    }
    else if (first >= 0xe0 && first <= 0xef)
    {
        remaining = 2;
        codepoint = (unsigned long)(first & 0x0f);
        minimum = 0x800;
    }
    else if (first >= 0xf0 && first <= 0xf4)
    {
        remaining = 3;
        codepoint = (unsigned long)(first & 7);
        minimum = 0x10000;
    }
    else
    {
        fail(parser, DEFICONS_JSON_IMPORT_SYNTAX, field);
        return 0;
    }
    if (remaining > parser->size - parser->position)
    {
        fail(parser, DEFICONS_JSON_IMPORT_SYNTAX, field);
        return 0;
    }
    for (index = 0; index < remaining; index++)
    {
        unsigned char continuation = parser->data[parser->position++];
        if ((continuation & 0xc0) != 0x80)
        {
            fail(parser, DEFICONS_JSON_IMPORT_SYNTAX, field);
            return 0;
        }
        codepoint = (codepoint << 6) |
                    (unsigned long)(continuation & 0x3f);
    }
    if (codepoint < minimum || codepoint > 0x10ffffUL ||
        (codepoint >= 0xd800 && codepoint <= 0xdfff))
    {
        fail(parser, DEFICONS_JSON_IMPORT_SYNTAX, field);
        return 0;
    }
    *codepoint_out = codepoint;
    return 1;
}

static int parse_hex_escape(JsonParser *parser,
                            unsigned long *codepoint_out,
                            const char *field)
{
    unsigned long value = 0;
    size_t index;

    if (parser->size - parser->position < 4)
    {
        fail(parser, DEFICONS_JSON_IMPORT_SYNTAX, field);
        return 0;
    }
    for (index = 0; index < 4; index++)
    {
        int digit = hex_value(parser->data[parser->position++]);
        if (digit < 0)
        {
            fail(parser, DEFICONS_JSON_IMPORT_SYNTAX, field);
            return 0;
        }
        value = (value << 4) | (unsigned long)digit;
    }
    *codepoint_out = value;
    return 1;
}

static int append_codepoint(JsonParser *parser,
                            unsigned char *output,
                            size_t capacity,
                            size_t *size,
                            unsigned long codepoint,
                            const char *field)
{
    if (codepoint > 0xffUL)
    {
        fail(parser, DEFICONS_JSON_IMPORT_VALIDATION, field);
        return 0;
    }
    if (*size >= capacity)
    {
        fail(parser, DEFICONS_JSON_IMPORT_LIMIT_EXCEEDED, field);
        return 0;
    }
    output[(*size)++] = (unsigned char)codepoint;
    return 1;
}

static int parse_string_buffer(JsonParser *parser,
                               unsigned char *output,
                               size_t capacity,
                               size_t *size_out,
                               const char *field)
{
    size_t size = 0;

    skip_space(parser);
    if (parser->position >= parser->size ||
        parser->data[parser->position++] != '"')
    {
        fail(parser, DEFICONS_JSON_IMPORT_SCHEMA, field);
        return 0;
    }
    while (parser->position < parser->size)
    {
        unsigned char character = parser->data[parser->position];
        unsigned long codepoint;

        if (character == '"')
        {
            parser->position++;
            output[size] = 0;
            *size_out = size;
            return 1;
        }
        if (character == '\\')
        {
            parser->position++;
            if (parser->position >= parser->size)
            {
                fail(parser, DEFICONS_JSON_IMPORT_SYNTAX, field);
                return 0;
            }
            character = parser->data[parser->position++];
            switch (character)
            {
                case '"':
                case '\\':
                case '/':
                    codepoint = character;
                    break;
                case 'b':
                    codepoint = '\b';
                    break;
                case 'f':
                    codepoint = '\f';
                    break;
                case 'n':
                    codepoint = '\n';
                    break;
                case 'r':
                    codepoint = '\r';
                    break;
                case 't':
                    codepoint = '\t';
                    break;
                case 'u':
                    if (!parse_hex_escape(parser, &codepoint, field))
                    {
                        return 0;
                    }
                    if (codepoint >= 0xd800 && codepoint <= 0xdbff)
                    {
                        unsigned long second;
                        if (parser->size - parser->position < 6 ||
                            parser->data[parser->position] != '\\' ||
                            parser->data[parser->position + 1] != 'u')
                        {
                            fail(parser, DEFICONS_JSON_IMPORT_SYNTAX, field);
                            return 0;
                        }
                        parser->position += 2;
                        if (!parse_hex_escape(parser, &second, field) ||
                            second < 0xdc00 || second > 0xdfff)
                        {
                            fail(parser, DEFICONS_JSON_IMPORT_SYNTAX, field);
                            return 0;
                        }
                        codepoint =
                            0x10000UL +
                            ((codepoint - 0xd800UL) << 10) +
                            (second - 0xdc00UL);
                    }
                    else if (codepoint >= 0xdc00 &&
                             codepoint <= 0xdfff)
                    {
                        fail(parser, DEFICONS_JSON_IMPORT_SYNTAX, field);
                        return 0;
                    }
                    break;
                default:
                    fail(parser, DEFICONS_JSON_IMPORT_SYNTAX, field);
                    return 0;
            }
        }
        else
        {
            if (character < 0x20)
            {
                fail(parser, DEFICONS_JSON_IMPORT_SYNTAX, field);
                return 0;
            }
            if (!read_codepoint(parser, &codepoint, field))
            {
                return 0;
            }
        }
        if (!append_codepoint(parser, output, capacity, &size,
                              codepoint, field))
        {
            return 0;
        }
    }
    fail(parser, DEFICONS_JSON_IMPORT_SYNTAX, field);
    return 0;
}

static void free_string(JsonString *string)
{
    free(string->data);
    string->data = NULL;
    string->size = 0;
}

static int parse_string(JsonParser *parser,
                        size_t capacity,
                        JsonString *string_out,
                        const char *field)
{
    unsigned char *buffer;
    size_t size;

    buffer = (unsigned char *)malloc(capacity + 1);
    if (buffer == NULL)
    {
        fail(parser, DEFICONS_JSON_IMPORT_OUT_OF_MEMORY, field);
        return 0;
    }
    if (!parse_string_buffer(parser, buffer, capacity, &size, field))
    {
        free(buffer);
        return 0;
    }
    string_out->data = buffer;
    string_out->size = size;
    return 1;
}

static int parse_integer(JsonParser *parser,
                         JsonInteger *integer_out,
                         const char *field)
{
    int negative = 0;
    unsigned long magnitude = 0;
    unsigned long limit;
    size_t start;

    skip_space(parser);
    start = parser->position;
    if (parser->position < parser->size &&
        parser->data[parser->position] == '-')
    {
        negative = 1;
        parser->position++;
    }
    if (parser->position >= parser->size ||
        parser->data[parser->position] < '0' ||
        parser->data[parser->position] > '9')
    {
        fail(parser, DEFICONS_JSON_IMPORT_SCHEMA, field);
        return 0;
    }
    if (parser->data[parser->position] == '0')
    {
        parser->position++;
        if (parser->position < parser->size &&
            parser->data[parser->position] >= '0' &&
            parser->data[parser->position] <= '9')
        {
            fail(parser, DEFICONS_JSON_IMPORT_SYNTAX, field);
            return 0;
        }
        if (negative)
        {
            fail(parser, DEFICONS_JSON_IMPORT_VALIDATION, field);
            return 0;
        }
    }
    else
    {
        while (parser->position < parser->size &&
               parser->data[parser->position] >= '0' &&
               parser->data[parser->position] <= '9')
        {
            unsigned long digit =
                (unsigned long)(parser->data[parser->position] - '0');
            limit = ULONG_MAX;
            if (magnitude > (limit - digit) / 10UL)
            {
                fail(parser, DEFICONS_JSON_IMPORT_VALIDATION, field);
                return 0;
            }
            magnitude = magnitude * 10UL + digit;
            parser->position++;
        }
    }
    if (parser->position < parser->size &&
        (parser->data[parser->position] == '.' ||
         parser->data[parser->position] == 'e' ||
         parser->data[parser->position] == 'E'))
    {
        fail(parser, DEFICONS_JSON_IMPORT_VALIDATION, field);
        return 0;
    }
    if (parser->position == start)
    {
        fail(parser, DEFICONS_JSON_IMPORT_SCHEMA, field);
        return 0;
    }
    integer_out->magnitude = magnitude;
    integer_out->negative = negative;
    return 1;
}

static int parse_uint32(JsonParser *parser,
                        JsonInteger *value,
                        const char *field)
{
    if (!parse_integer(parser, value, field))
    {
        return 0;
    }
    if (value->negative || value->magnitude > 0xffffffffUL)
    {
        fail(parser, DEFICONS_JSON_IMPORT_VALIDATION, field);
        return 0;
    }
    return 1;
}

static int compare_literal(JsonParser *parser, const char *literal)
{
    size_t length = strlen(literal);
    if (length > parser->size - parser->position ||
        memcmp(parser->data + parser->position, literal, length) != 0)
    {
        return 0;
    }
    parser->position += length;
    return 1;
}

static int string_equals(const JsonString *string, const char *text)
{
    size_t length = strlen(text);
    return string->size == length &&
           memcmp(string->data, text, length) == 0;
}

static int parse_key(JsonParser *parser,
                     unsigned char *key,
                     size_t capacity,
                     size_t *size_out)
{
    return parse_string_buffer(parser, key, capacity, size_out, "$.property");
}

static unsigned long expected_action_fields(unsigned int opcode)
{
    unsigned long common = ACTION_FIELDS_OPCODE |
                           ACTION_FIELDS_ACTION |
                           ACTION_FIELDS_RAW;
    switch (opcode)
    {
        case ACT_MATCH:
            return common | ACTION_FIELDS_OFFSET | ACTION_FIELDS_LENGTH |
                   ACTION_FIELDS_BYTES;
        case ACT_SEARCH:
        case ACT_SEARCHSKIPSPACES:
            return common | ACTION_FIELDS_LENGTH | ACTION_FIELDS_BYTES;
        case ACT_FILESIZE:
            return common | ACTION_FIELDS_VALUE;
        case ACT_NAMEPATTERN:
            return common | ACTION_FIELDS_PATTERN;
        case ACT_PROTECTION:
            return common | ACTION_FIELDS_MASK | ACTION_FIELDS_VALUE;
        case ACT_END:
        case ACT_OR:
        case ACT_ISASCII:
        case ACT_MACROCLASS:
            return common;
        default:
            return 0;
    }
}

static const char *action_name(unsigned int opcode)
{
    switch (opcode)
    {
        case ACT_END:
            return "END";
        case ACT_MATCH:
            return "MATCH";
        case ACT_SEARCH:
            return "SEARCH";
        case ACT_SEARCHSKIPSPACES:
            return "SEARCHSKIPSPACES";
        case ACT_FILESIZE:
            return "FILESIZE";
        case ACT_NAMEPATTERN:
            return "NAMEPATTERN";
        case ACT_PROTECTION:
            return "PROTECTION";
        case ACT_OR:
            return "OR";
        case ACT_ISASCII:
            return "ISASCII";
        case ACT_MACROCLASS:
            return "MACROCLASS";
        default:
            return NULL;
    }
}

static int decode_hex_string(JsonParser *parser,
                             size_t maximum_bytes,
                             JsonString *bytes_out,
                             const char *field)
{
    JsonString text;
    size_t index;
    size_t byte_size;
    unsigned char *bytes;

    memset(&text, 0, sizeof(text));
    if (!parse_string(parser, maximum_bytes * 2, &text, field))
    {
        return 0;
    }
    if ((text.size & 1) != 0)
    {
        free_string(&text);
        fail(parser, DEFICONS_JSON_IMPORT_VALIDATION, field);
        return 0;
    }
    byte_size = text.size / 2;
    if (byte_size > maximum_bytes)
    {
        free_string(&text);
        fail(parser, DEFICONS_JSON_IMPORT_LIMIT_EXCEEDED, field);
        return 0;
    }
    bytes = (unsigned char *)malloc(byte_size == 0 ? 1 : byte_size);
    if (bytes == NULL)
    {
        free_string(&text);
        fail(parser, DEFICONS_JSON_IMPORT_OUT_OF_MEMORY, field);
        return 0;
    }
    for (index = 0; index < byte_size; index++)
    {
        int high = hex_value(text.data[index * 2]);
        int low = hex_value(text.data[index * 2 + 1]);
        if (high < 0 || low < 0)
        {
            free(bytes);
            free_string(&text);
            fail(parser, DEFICONS_JSON_IMPORT_VALIDATION, field);
            return 0;
        }
        bytes[index] = (unsigned char)((high << 4) | low);
    }
    free_string(&text);
    bytes_out->data = bytes;
    bytes_out->size = byte_size;
    return 1;
}

static int signed_length(const JsonInteger *integer, int *value_out)
{
    if (integer->negative)
    {
        if (integer->magnitude > 128UL)
        {
            return 0;
        }
        if (integer->magnitude == 0)
        {
            return 0;
        }
        *value_out = -(int)integer->magnitude;
        return 1;
    }
    if (integer->magnitude > 127UL)
    {
        return 0;
    }
    *value_out = (int)integer->magnitude;
    return 1;
}

static int integer_u16(const JsonInteger *integer, unsigned int *value_out)
{
    if (integer->negative || integer->magnitude > 65535UL)
    {
        return 0;
    }
    *value_out = (unsigned int)integer->magnitude;
    return 1;
}

static unsigned int raw_u16(const unsigned char *data)
{
    return ((unsigned int)data[0] << 8) | (unsigned int)data[1];
}

static unsigned long raw_u32(const unsigned char *data)
{
    return ((unsigned long)data[0] << 24) |
           ((unsigned long)data[1] << 16) |
           ((unsigned long)data[2] << 8) |
           (unsigned long)data[3];
}

static int raw_signed_byte(unsigned char value)
{
    return value < 128 ? (int)value : (int)value - 256;
}

static void free_action(ImportedAction *action)
{
    free_string(&action->action);
    free_string(&action->raw);
    free_string(&action->bytes);
    free_string(&action->pattern);
}

static int validate_action(JsonParser *parser, const ImportedAction *action)
{
    const char *expected_name = action_name(action->opcode);
    unsigned long expected_fields;
    size_t payload;
    int length;
    size_t magnitude;
    unsigned int offset;
    unsigned char *raw = action->raw.data;

    expected_fields = expected_action_fields(action->opcode);
    if (expected_name == NULL || expected_fields == 0 ||
        action->fields != expected_fields ||
        !string_equals(&action->action, expected_name))
    {
        fail(parser, DEFICONS_JSON_IMPORT_VALIDATION,
             "type.rules[].opcode/action/fields");
        return 0;
    }

    switch (action->opcode)
    {
        case ACT_END:
        case ACT_OR:
        case ACT_ISASCII:
        case ACT_MACROCLASS:
            if (action->raw.size != 0)
            {
                fail(parser, DEFICONS_JSON_IMPORT_VALIDATION,
                     "type.rules[].rawOperandsHex");
                return 0;
            }
            return 1;
        case ACT_MATCH:
            if (action->raw.size < 3 ||
                !integer_u16(&action->offset, &offset) ||
                !signed_length(&action->length, &length))
            {
                fail(parser, DEFICONS_JSON_IMPORT_VALIDATION,
                     "type.rules[].offset/length");
                return 0;
            }
            magnitude = length < 0 ? (size_t)(-length) : (size_t)length;
            payload = action->raw.size - 3;
            if (raw_u16(raw) != offset ||
                raw_signed_byte(raw[2]) != length ||
                payload != magnitude ||
                action->bytes.size != magnitude ||
                memcmp(raw + 3, action->bytes.data, magnitude) != 0)
            {
                fail(parser, DEFICONS_JSON_IMPORT_VALIDATION,
                     "type.rules[].rawOperandsHex");
                return 0;
            }
            return 1;
        case ACT_SEARCH:
        case ACT_SEARCHSKIPSPACES:
            if (action->raw.size < 1 ||
                !signed_length(&action->length, &length))
            {
                fail(parser, DEFICONS_JSON_IMPORT_VALIDATION,
                     "type.rules[].length");
                return 0;
            }
            magnitude = length < 0 ? (size_t)(-length) : (size_t)length;
            payload = action->raw.size - 1;
            if (raw_signed_byte(raw[0]) != length ||
                payload != magnitude ||
                action->bytes.size != magnitude ||
                memcmp(raw + 1, action->bytes.data, magnitude) != 0)
            {
                fail(parser, DEFICONS_JSON_IMPORT_VALIDATION,
                     "type.rules[].rawOperandsHex");
                return 0;
            }
            return 1;
        case ACT_FILESIZE:
            if (action->raw.size != 4 || action->value.negative ||
                action->value.magnitude > 0xffffffffUL ||
                raw_u32(raw) != action->value.magnitude)
            {
                fail(parser, DEFICONS_JSON_IMPORT_VALIDATION,
                     "type.rules[].value");
                return 0;
            }
            return 1;
        case ACT_NAMEPATTERN:
            if (action->raw.size == 0 ||
                raw[action->raw.size - 1] != 0)
            {
                fail(parser, DEFICONS_JSON_IMPORT_VALIDATION,
                     "type.rules[].rawOperandsHex");
                return 0;
            }
            if (memchr(raw, 0, action->raw.size - 1) != NULL ||
                action->pattern.size != action->raw.size - 1 ||
                memcmp(raw, action->pattern.data,
                       action->pattern.size) != 0)
            {
                fail(parser, DEFICONS_JSON_IMPORT_VALIDATION,
                     "type.rules[].pattern");
                return 0;
            }
            return 1;
        case ACT_PROTECTION:
            if (action->raw.size != 8 ||
                action->mask.negative || action->value.negative ||
                action->mask.magnitude > 0xffffffffUL ||
                action->value.magnitude > 0xffffffffUL ||
                raw_u32(raw) != action->mask.magnitude ||
                raw_u32(raw + 4) != action->value.magnitude)
            {
                fail(parser, DEFICONS_JSON_IMPORT_VALIDATION,
                     "type.rules[].mask/value");
                return 0;
            }
            return 1;
        default:
            return 0;
    }
}

static int append_action(JsonParser *parser,
                         ActionBuffer *actions,
                         const ImportedAction *action)
{
    size_t required;

    if (actions->end_seen)
    {
        fail(parser, DEFICONS_JSON_IMPORT_VALIDATION,
             "type.rules[].END");
        return 0;
    }
    if (actions->count >= DEFICONS_JSON_IMPORT_MAX_ACTIONS)
    {
        fail(parser, DEFICONS_JSON_IMPORT_LIMIT_EXCEEDED, "type.rules");
        return 0;
    }
    if (action->opcode == ACT_OR)
    {
        if (actions->count == 0 || actions->previous_opcode == ACT_OR)
        {
            fail(parser, DEFICONS_JSON_IMPORT_VALIDATION,
                 "type.rules[].OR");
            return 0;
        }
    }
    if (action->opcode == ACT_END && actions->previous_opcode == ACT_OR)
    {
        fail(parser, DEFICONS_JSON_IMPORT_VALIDATION,
             "type.rules[].OR/END");
        return 0;
    }
    if (actions->size >= DEFICONS_JSON_IMPORT_MAX_RECORD_SIZE ||
        action->raw.size > DEFICONS_JSON_IMPORT_MAX_RECORD_SIZE -
                          actions->size - 1)
    {
        fail(parser, DEFICONS_JSON_IMPORT_LIMIT_EXCEEDED, "type.rules");
        return 0;
    }
    required = actions->size + 1 + action->raw.size;
    if (required > actions->capacity)
    {
        size_t capacity = actions->capacity == 0
            ? 64 : actions->capacity * 2;
        unsigned char *new_data;
        if (capacity < required)
        {
            capacity = required;
        }
        if (capacity > DEFICONS_JSON_IMPORT_MAX_RECORD_SIZE)
        {
            capacity = DEFICONS_JSON_IMPORT_MAX_RECORD_SIZE;
        }
        new_data = (unsigned char *)realloc(actions->data, capacity);
        if (new_data == NULL)
        {
            fail(parser, DEFICONS_JSON_IMPORT_OUT_OF_MEMORY, "type.rules");
            return 0;
        }
        actions->data = new_data;
        actions->capacity = capacity;
    }
    actions->data[actions->size++] = (unsigned char)action->opcode;
    if (action->raw.size != 0)
    {
        memcpy(actions->data + actions->size,
               action->raw.data, action->raw.size);
        actions->size += action->raw.size;
    }
    actions->count++;
    actions->previous_opcode = action->opcode;
    if (action->opcode == ACT_END)
    {
        actions->end_seen = 1;
    }
    return 1;
}

static int parse_action(JsonParser *parser, ImportedAction *action)
{
    unsigned long seen = 0;
    JsonInteger opcode;

    memset(action, 0, sizeof(*action));
    if (!consume(parser, '{'))
    {
        fail(parser, DEFICONS_JSON_IMPORT_SCHEMA, "type.rules[]");
        return 0;
    }
    if (!enter_container(parser, "type.rules[]"))
    {
        return 0;
    }
    for (;;)
    {
        unsigned char key[32];
        size_t key_size;
        unsigned long field_bit = 0;

        skip_space(parser);
        if (parser->position < parser->size &&
            parser->data[parser->position] == '}')
        {
            parser->position++;
            leave_container(parser);
            break;
        }
        if (!parse_key(parser, key, sizeof(key) - 1, &key_size) ||
            !consume(parser, ':'))
        {
            fail(parser, DEFICONS_JSON_IMPORT_SYNTAX, "type.rules[]");
            leave_container(parser);
            return 0;
        }

        if (key_size == 6 && memcmp(key, "opcode", 6) == 0)
        {
            field_bit = ACTION_FIELDS_OPCODE;
            if ((seen & field_bit) != 0 ||
                !parse_integer(parser, &opcode, "type.rules[].opcode") ||
                opcode.negative || opcode.magnitude > 255UL)
            {
                if ((seen & field_bit) != 0)
                {
                    fail(parser, DEFICONS_JSON_IMPORT_DUPLICATE_PROPERTY,
                         "type.rules[].opcode");
                }
                else
                {
                    fail(parser, DEFICONS_JSON_IMPORT_VALIDATION,
                         "type.rules[].opcode");
                }
                leave_container(parser);
                return 0;
            }
            action->opcode = (unsigned int)opcode.magnitude;
        }
        else if (key_size == 6 && memcmp(key, "action", 6) == 0)
        {
            field_bit = ACTION_FIELDS_ACTION;
            if ((seen & field_bit) != 0 ||
                !parse_string(parser, 32, &action->action,
                              "type.rules[].action"))
            {
                if ((seen & field_bit) != 0)
                {
                    fail(parser, DEFICONS_JSON_IMPORT_DUPLICATE_PROPERTY,
                         "type.rules[].action");
                }
                leave_container(parser);
                return 0;
            }
        }
        else if (key_size == 14 &&
                 memcmp(key, "rawOperandsHex", 14) == 0)
        {
            field_bit = ACTION_FIELDS_RAW;
            if ((seen & field_bit) != 0 ||
                !decode_hex_string(parser,
                                   DEFICONS_JSON_IMPORT_MAX_OPERANDS,
                                   &action->raw,
                                   "type.rules[].rawOperandsHex"))
            {
                if ((seen & field_bit) != 0)
                {
                    fail(parser, DEFICONS_JSON_IMPORT_DUPLICATE_PROPERTY,
                         "type.rules[].rawOperandsHex");
                }
                leave_container(parser);
                return 0;
            }
        }
        else if (key_size == 6 && memcmp(key, "offset", 6) == 0)
        {
            field_bit = ACTION_FIELDS_OFFSET;
            if ((seen & field_bit) != 0 ||
                !parse_uint32(parser, &action->offset,
                              "type.rules[].offset"))
            {
                if ((seen & field_bit) != 0)
                {
                    fail(parser, DEFICONS_JSON_IMPORT_DUPLICATE_PROPERTY,
                         "type.rules[].offset");
                }
                leave_container(parser);
                return 0;
            }
        }
        else if (key_size == 6 && memcmp(key, "length", 6) == 0)
        {
            field_bit = ACTION_FIELDS_LENGTH;
            if ((seen & field_bit) != 0 ||
                !parse_integer(parser, &action->length,
                               "type.rules[].length"))
            {
                if ((seen & field_bit) != 0)
                {
                    fail(parser, DEFICONS_JSON_IMPORT_DUPLICATE_PROPERTY,
                         "type.rules[].length");
                }
                leave_container(parser);
                return 0;
            }
        }
        else if (key_size == 8 && memcmp(key, "bytesHex", 8) == 0)
        {
            field_bit = ACTION_FIELDS_BYTES;
            if ((seen & field_bit) != 0 ||
                !decode_hex_string(parser,
                                   DEFICONS_JSON_IMPORT_MAX_OPERANDS,
                                   &action->bytes,
                                   "type.rules[].bytesHex"))
            {
                if ((seen & field_bit) != 0)
                {
                    fail(parser, DEFICONS_JSON_IMPORT_DUPLICATE_PROPERTY,
                         "type.rules[].bytesHex");
                }
                leave_container(parser);
                return 0;
            }
        }
        else if (key_size == 7 && memcmp(key, "pattern", 7) == 0)
        {
            field_bit = ACTION_FIELDS_PATTERN;
            if ((seen & field_bit) != 0 ||
                !parse_string(parser, DEFICONS_JSON_IMPORT_MAX_OPERANDS,
                              &action->pattern,
                              "type.rules[].pattern"))
            {
                if ((seen & field_bit) != 0)
                {
                    fail(parser, DEFICONS_JSON_IMPORT_DUPLICATE_PROPERTY,
                         "type.rules[].pattern");
                }
                leave_container(parser);
                return 0;
            }
        }
        else if (key_size == 4 && memcmp(key, "mask", 4) == 0)
        {
            field_bit = ACTION_FIELDS_MASK;
            if ((seen & field_bit) != 0 ||
                !parse_uint32(parser, &action->mask,
                              "type.rules[].mask"))
            {
                if ((seen & field_bit) != 0)
                {
                    fail(parser, DEFICONS_JSON_IMPORT_DUPLICATE_PROPERTY,
                         "type.rules[].mask");
                }
                leave_container(parser);
                return 0;
            }
        }
        else if (key_size == 5 && memcmp(key, "value", 5) == 0)
        {
            field_bit = ACTION_FIELDS_VALUE;
            if ((seen & field_bit) != 0 ||
                !parse_uint32(parser, &action->value,
                              "type.rules[].value"))
            {
                if ((seen & field_bit) != 0)
                {
                    fail(parser, DEFICONS_JSON_IMPORT_DUPLICATE_PROPERTY,
                         "type.rules[].value");
                }
                leave_container(parser);
                return 0;
            }
        }
        else
        {
            fail(parser, DEFICONS_JSON_IMPORT_SCHEMA,
                 "type.rules[].unsupportedProperty");
            leave_container(parser);
            return 0;
        }
        seen |= field_bit;
        skip_space(parser);
        if (parser->position < parser->size &&
            parser->data[parser->position] == ',')
        {
            parser->position++;
            continue;
        }
        if (parser->position < parser->size &&
            parser->data[parser->position] == '}')
        {
            parser->position++;
            leave_container(parser);
            break;
        }
        fail(parser, DEFICONS_JSON_IMPORT_SYNTAX, "type.rules[]");
        leave_container(parser);
        return 0;
    }
    action->fields = seen;
    if (!validate_action(parser, action))
    {
        return 0;
    }
    return 1;
}

static int parse_rules(JsonParser *parser, ActionBuffer *actions)
{
    if (!consume(parser, '['))
    {
        fail(parser, DEFICONS_JSON_IMPORT_SCHEMA, "type.rules");
        return 0;
    }
    if (!enter_container(parser, "type.rules"))
    {
        return 0;
    }
    skip_space(parser);
    if (parser->position < parser->size &&
        parser->data[parser->position] == ']')
    {
        parser->position++;
        leave_container(parser);
        fail(parser, DEFICONS_JSON_IMPORT_VALIDATION, "type.rules");
        return 0;
    }
    for (;;)
    {
        ImportedAction action;
        int valid;

        valid = parse_action(parser, &action);
        if (valid)
        {
            valid = append_action(parser, actions, &action);
        }
        free_action(&action);
        if (!valid)
        {
            leave_container(parser);
            return 0;
        }
        skip_space(parser);
        if (parser->position < parser->size &&
            parser->data[parser->position] == ',')
        {
            parser->position++;
            continue;
        }
        if (parser->position < parser->size &&
            parser->data[parser->position] == ']')
        {
            parser->position++;
            leave_container(parser);
            break;
        }
        leave_container(parser);
        fail(parser, DEFICONS_JSON_IMPORT_SYNTAX, "type.rules");
        return 0;
    }
    if (!actions->end_seen)
    {
        fail(parser, DEFICONS_JSON_IMPORT_VALIDATION, "type.rules.END");
        return 0;
    }
    return 1;
}

static int validate_type_name(JsonParser *parser,
                              const JsonString *name,
                              const char *field)
{
    size_t index;
    if (name->size == 0 || name->size >= DEFICONS_MAX_TYPE_NAME)
    {
        fail(parser, DEFICONS_JSON_IMPORT_VALIDATION, field);
        return 0;
    }
    for (index = 0; index < name->size; index++)
    {
        if (name->data[index] < 0x20 || name->data[index] > 0x7e)
        {
            fail(parser, DEFICONS_JSON_IMPORT_VALIDATION, field);
            return 0;
        }
    }
    return 1;
}

static int parse_type(JsonParser *parser, DeficonsJsonImportType *result)
{
    unsigned long seen = 0;
    JsonString name;
    JsonString parent;
    ActionBuffer actions;

    memset(&name, 0, sizeof(name));
    memset(&parent, 0, sizeof(parent));
    memset(&actions, 0, sizeof(actions));
    if (!consume(parser, '{'))
    {
        fail(parser, DEFICONS_JSON_IMPORT_SCHEMA, "type");
        return 0;
    }
    if (!enter_container(parser, "type"))
    {
        return 0;
    }
    for (;;)
    {
        unsigned char key[32];
        size_t key_size;
        unsigned long field_bit = 0;

        skip_space(parser);
        if (parser->position < parser->size &&
            parser->data[parser->position] == '}')
        {
            parser->position++;
            leave_container(parser);
            break;
        }
        if (!parse_key(parser, key, sizeof(key) - 1, &key_size) ||
            !consume(parser, ':'))
        {
            fail(parser, DEFICONS_JSON_IMPORT_SYNTAX, "type");
            leave_container(parser);
            goto failed;
        }
        if (key_size == 4 && memcmp(key, "name", 4) == 0)
        {
            field_bit = TYPE_FIELDS_NAME;
            if ((seen & field_bit) != 0 ||
                !parse_string(parser, DEFICONS_MAX_TYPE_NAME - 1,
                              &name, "type.name"))
            {
                if ((seen & field_bit) != 0)
                {
                    fail(parser, DEFICONS_JSON_IMPORT_DUPLICATE_PROPERTY,
                         "type.name");
                }
                leave_container(parser);
                goto failed;
            }
        }
        else if (key_size == 6 && memcmp(key, "parent", 6) == 0)
        {
            field_bit = TYPE_FIELDS_PARENT;
            if ((seen & field_bit) != 0)
            {
                fail(parser, DEFICONS_JSON_IMPORT_DUPLICATE_PROPERTY,
                     "type.parent");
                leave_container(parser);
                goto failed;
            }
            skip_space(parser);
            if (parser->position < parser->size &&
                parser->data[parser->position] == 'n')
            {
                if (!compare_literal(parser, "null"))
                {
                    fail(parser, DEFICONS_JSON_IMPORT_SCHEMA,
                         "type.parent");
                    leave_container(parser);
                    goto failed;
                }
            }
            else if (!parse_string(parser, DEFICONS_MAX_TYPE_NAME - 1,
                                   &parent, "type.parent"))
            {
                leave_container(parser);
                goto failed;
            }
        }
        else if (key_size == 5 && memcmp(key, "rules", 5) == 0)
        {
            field_bit = TYPE_FIELDS_RULES;
            if ((seen & field_bit) != 0 || !parse_rules(parser, &actions))
            {
                if ((seen & field_bit) != 0)
                {
                    fail(parser, DEFICONS_JSON_IMPORT_DUPLICATE_PROPERTY,
                         "type.rules");
                }
                leave_container(parser);
                goto failed;
            }
        }
        else
        {
            fail(parser, DEFICONS_JSON_IMPORT_SCHEMA,
                 "type.unsupportedProperty");
            leave_container(parser);
            goto failed;
        }
        seen |= field_bit;
        skip_space(parser);
        if (parser->position < parser->size &&
            parser->data[parser->position] == ',')
        {
            parser->position++;
            continue;
        }
        if (parser->position < parser->size &&
            parser->data[parser->position] == '}')
        {
            parser->position++;
            leave_container(parser);
            break;
        }
        fail(parser, DEFICONS_JSON_IMPORT_SYNTAX, "type");
        leave_container(parser);
        goto failed;
    }
    if (seen != (TYPE_FIELDS_NAME | TYPE_FIELDS_PARENT |
                 TYPE_FIELDS_RULES) ||
        !validate_type_name(parser, &name, "type.name") ||
        (parent.data != NULL &&
         !validate_type_name(parser, &parent, "type.parent")))
    {
        if (seen != (TYPE_FIELDS_NAME | TYPE_FIELDS_PARENT |
                     TYPE_FIELDS_RULES))
        {
            fail(parser, DEFICONS_JSON_IMPORT_SCHEMA,
                 "type.requiredProperty");
        }
        goto failed;
    }
    if (actions.size > DEFICONS_JSON_IMPORT_MAX_RECORD_SIZE -
                       name.size - 1)
    {
        fail(parser, DEFICONS_JSON_IMPORT_LIMIT_EXCEEDED, "type");
        goto failed;
    }
    result->record_size = name.size + 1 + actions.size;
    result->record = (unsigned char *)malloc(result->record_size);
    if (result->record == NULL)
    {
        fail(parser, DEFICONS_JSON_IMPORT_OUT_OF_MEMORY, "type.record");
        goto failed;
    }
    memcpy(result->type_name, name.data, name.size);
    result->type_name[name.size] = '\0';
    result->has_parent = parent.data != NULL;
    if (parent.data != NULL)
    {
        memcpy(result->parent_name, parent.data, parent.size);
        result->parent_name[parent.size] = '\0';
    }
    else
    {
        result->parent_name[0] = '\0';
    }
    memcpy(result->record, name.data, name.size);
    result->record[name.size] = 0;
    memcpy(result->record + name.size + 1, actions.data, actions.size);
    result->action_count = actions.count;
    free_string(&name);
    free_string(&parent);
    free(actions.data);
    return 1;

failed:
    free_string(&name);
    free_string(&parent);
    free(actions.data);
    return 0;
}

static int parse_root(JsonParser *parser, DeficonsJsonImportType *result)
{
    unsigned long seen = 0;
    JsonInteger version;

    if (!consume(parser, '{'))
    {
        fail(parser, DEFICONS_JSON_IMPORT_SYNTAX, "$");
        return 0;
    }
    if (!enter_container(parser, "$"))
    {
        return 0;
    }
    for (;;)
    {
        unsigned char key[64];
        size_t key_size;
        unsigned long field_bit = 0;

        skip_space(parser);
        if (parser->position < parser->size &&
            parser->data[parser->position] == '}')
        {
            parser->position++;
            leave_container(parser);
            break;
        }
        if (!parse_key(parser, key, sizeof(key) - 1, &key_size) ||
            !consume(parser, ':'))
        {
            fail(parser, DEFICONS_JSON_IMPORT_SYNTAX, "$");
            leave_container(parser);
            return 0;
        }
        if (key_size == 13 &&
            memcmp(key, "schemaVersion", 13) == 0)
        {
            field_bit = 1UL;
            if ((seen & field_bit) != 0 ||
                !parse_integer(parser, &version, "schemaVersion") ||
                version.negative || version.magnitude != 1UL)
            {
                if ((seen & field_bit) != 0)
                {
                    fail(parser, DEFICONS_JSON_IMPORT_DUPLICATE_PROPERTY,
                         "schemaVersion");
                }
                else
                {
                    fail(parser, DEFICONS_JSON_IMPORT_VALIDATION,
                         "schemaVersion");
                }
                leave_container(parser);
                return 0;
            }
        }
        else if (key_size == 6 && memcmp(key, "format", 6) == 0)
        {
            JsonString format;
            int valid;
            memset(&format, 0, sizeof(format));
            field_bit = 2UL;
            valid = (seen & field_bit) == 0 &&
                parse_string(parser, 32, &format, "format") &&
                string_equals(&format, "DefIconsType");
            if (!valid)
            {
                free_string(&format);
                if ((seen & field_bit) != 0)
                {
                    fail(parser, DEFICONS_JSON_IMPORT_DUPLICATE_PROPERTY,
                         "format");
                }
                else
                {
                    fail(parser, DEFICONS_JSON_IMPORT_VALIDATION, "format");
                }
                leave_container(parser);
                return 0;
            }
            free_string(&format);
        }
        else if (key_size == 4 && memcmp(key, "type", 4) == 0)
        {
            field_bit = 4UL;
            if ((seen & field_bit) != 0 || !parse_type(parser, result))
            {
                if ((seen & field_bit) != 0)
                {
                    fail(parser, DEFICONS_JSON_IMPORT_DUPLICATE_PROPERTY,
                         "type");
                }
                leave_container(parser);
                return 0;
            }
        }
        else
        {
            fail(parser, DEFICONS_JSON_IMPORT_SCHEMA,
                 "$.unsupportedProperty");
            leave_container(parser);
            return 0;
        }
        seen |= field_bit;
        skip_space(parser);
        if (parser->position < parser->size &&
            parser->data[parser->position] == ',')
        {
            parser->position++;
            continue;
        }
        if (parser->position < parser->size &&
            parser->data[parser->position] == '}')
        {
            parser->position++;
            leave_container(parser);
            break;
        }
        fail(parser, DEFICONS_JSON_IMPORT_SYNTAX, "$");
        leave_container(parser);
        return 0;
    }
    if (seen != 7UL)
    {
        fail(parser, DEFICONS_JSON_IMPORT_SCHEMA, "$.requiredProperty");
        return 0;
    }
    return 1;
}

DeficonsJsonImportStatus deficons_json_import_type(
    const unsigned char *data,
    size_t data_size,
    DeficonsJsonImportType *type_out,
    DeficonsJsonImportError *error_out)
{
    JsonParser parser;
    DeficonsJsonImportStatus status;

    if (type_out != NULL)
    {
        memset(type_out, 0, sizeof(*type_out));
    }
    if (error_out != NULL)
    {
        memset(error_out, 0, sizeof(*error_out));
        error_out->status = DEFICONS_JSON_IMPORT_OK;
    }
    if (data == NULL || type_out == NULL)
    {
        memset(&parser, 0, sizeof(parser));
        parser.error = error_out;
        fail(&parser, DEFICONS_JSON_IMPORT_INVALID_ARGUMENT, "$");
        return DEFICONS_JSON_IMPORT_INVALID_ARGUMENT;
    }
    if (data_size > DEFICONS_JSON_IMPORT_MAX_FILE_SIZE)
    {
        memset(&parser, 0, sizeof(parser));
        parser.error = error_out;
        fail(&parser, DEFICONS_JSON_IMPORT_LIMIT_EXCEEDED, "$");
        return DEFICONS_JSON_IMPORT_LIMIT_EXCEEDED;
    }
    memset(&parser, 0, sizeof(parser));
    parser.data = data;
    parser.size = data_size;
    parser.error = error_out;
    if (!parse_root(&parser, type_out))
    {
        status = parser.status == DEFICONS_JSON_IMPORT_OK
            ? DEFICONS_JSON_IMPORT_SYNTAX : parser.status;
        deficons_json_import_free(type_out);
        return status;
    }
    skip_space(&parser);
    if (parser.position != parser.size)
    {
        fail(&parser, DEFICONS_JSON_IMPORT_SYNTAX, "$.trailingContent");
        deficons_json_import_free(type_out);
        return DEFICONS_JSON_IMPORT_SYNTAX;
    }
    return DEFICONS_JSON_IMPORT_OK;
}

void deficons_json_import_free(DeficonsJsonImportType *type)
{
    if (type != NULL)
    {
        free(type->record);
        memset(type, 0, sizeof(*type));
    }
}

const char *deficons_json_import_status_message(
    DeficonsJsonImportStatus status)
{
    switch (status)
    {
        case DEFICONS_JSON_IMPORT_OK:
            return "success";
        case DEFICONS_JSON_IMPORT_INVALID_ARGUMENT:
            return "invalid JSON import argument";
        case DEFICONS_JSON_IMPORT_SYNTAX:
            return "malformed JSON syntax";
        case DEFICONS_JSON_IMPORT_LIMIT_EXCEEDED:
            return "JSON import exceeds a supported limit";
        case DEFICONS_JSON_IMPORT_SCHEMA:
            return "JSON does not match the DefIconsType schema";
        case DEFICONS_JSON_IMPORT_DUPLICATE_PROPERTY:
            return "duplicate JSON property";
        case DEFICONS_JSON_IMPORT_VALIDATION:
            return "invalid DefIcons recognition definition";
        case DEFICONS_JSON_IMPORT_OUT_OF_MEMORY:
            return "insufficient memory while importing JSON";
        default:
            return "unknown JSON import error";
    }
}
