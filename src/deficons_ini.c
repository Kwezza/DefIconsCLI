#include "deficons_ini.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

#ifdef DEFICONS_INI_TEST_ALLOC
static size_t ini_test_allocations = (size_t)-1;

static void *ini_test_malloc(size_t size)
{
    if (ini_test_allocations == 0)
    {
        return NULL;
    }
    if (ini_test_allocations != (size_t)-1)
    {
        ini_test_allocations--;
    }
    return malloc(size);
}

static void *ini_test_realloc(void *data, size_t size)
{
    if (ini_test_allocations == 0)
    {
        return NULL;
    }
    if (ini_test_allocations != (size_t)-1)
    {
        ini_test_allocations--;
    }
    return realloc(data, size);
}

void deficons_ini_test_fail_allocations_after(
    size_t successful_allocations)
{
    ini_test_allocations = successful_allocations;
}

#define malloc ini_test_malloc
#define realloc ini_test_realloc
#endif

#define HUNK_HEADER 0x000003f3UL
#define HUNK_CODE 0x000003e9UL
#define HUNK_DATA 0x000003eaUL
#define HUNK_END 0x000003f2UL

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

typedef struct IniParser {
    const unsigned char *data;
    size_t size;
    size_t position;
    size_t line;
    size_t line_offset;
    DeficonsIniStatus status;
    DeficonsIniError *error;
} IniParser;

typedef struct IniCursor {
    const unsigned char *data;
    size_t size;
    size_t position;
} IniCursor;

typedef struct ActionBuffer {
    unsigned char *data;
    size_t size;
    size_t capacity;
    size_t count;
    unsigned int previous_opcode;
    int end_seen;
} ActionBuffer;

typedef struct IniOutput {
    DeficonsIniWriter writer;
    DeficonsIniStatus status;
} IniOutput;

typedef struct IniImportedDatabaseType {
    char name[DEFICONS_MAX_TYPE_NAME];
    char parent_name[DEFICONS_MAX_TYPE_NAME];
    int has_parent;
    int parent_index;
    unsigned char *record;
    size_t record_size;
} IniImportedDatabaseType;

static void set_error(IniParser *parser,
                      DeficonsIniStatus status,
                      size_t offset,
                      size_t line,
                      unsigned long detail,
                      const char *field)
{
    parser->status = status;
    if (parser->error != NULL)
    {
        size_t length;

        parser->error->status = status;
        parser->error->offset = offset;
        parser->error->line = line;
        parser->error->detail = detail;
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

static int fail(IniParser *parser,
                DeficonsIniStatus status,
                const char *field)
{
    set_error(parser, status, parser->line_offset, parser->line, 0, field);
    return 0;
}

static int is_space(unsigned char character)
{
    return character == ' ' || character == '\t';
}

static void trim(const unsigned char **start_out, size_t *size_out)
{
    const unsigned char *start = *start_out;
    size_t size = *size_out;

    while (size != 0 && is_space(start[0]))
    {
        start++;
        size--;
    }
    while (size != 0 && is_space(start[size - 1]))
    {
        size--;
    }
    *start_out = start;
    *size_out = size;
}

static int next_line(IniParser *parser,
                     const unsigned char **line_out,
                     size_t *size_out)
{
    size_t start;
    size_t end;

    if (parser->position >= parser->size)
    {
        return 0;
    }
    parser->line++;
    start = parser->position;
    end = start;
    while (end < parser->size &&
           parser->data[end] != '\n' &&
           parser->data[end] != '\r')
    {
        if (parser->data[end] == 0)
        {
            parser->line_offset = end;
            fail(parser, DEFICONS_INI_SYNTAX, "line");
            return -1;
        }
        end++;
    }
    parser->position = end;
    parser->line_offset = start;
    if (parser->position < parser->size &&
        parser->data[parser->position] == '\r')
    {
        parser->position++;
        if (parser->position >= parser->size ||
            parser->data[parser->position] != '\n')
        {
            fail(parser, DEFICONS_INI_SYNTAX, "line-ending");
            return -1;
        }
    }
    if (parser->position < parser->size &&
        parser->data[parser->position] == '\n')
    {
        parser->position++;
    }
    if (end - start > DEFICONS_INI_MAX_LINE_LENGTH)
    {
        fail(parser, DEFICONS_INI_LIMIT_EXCEEDED, "line");
        return -1;
    }
    *line_out = parser->data + start;
    *size_out = end - start;
    return 1;
}

static int bytes_equal(const unsigned char *data,
                       size_t size,
                       const char *text)
{
    size_t text_size = strlen(text);
    return size == text_size && memcmp(data, text, size) == 0;
}

static int add_size(size_t *total, size_t value)
{
    if (value > (size_t)-1 - *total)
    {
        return 0;
    }
    *total += value;
    return 1;
}

static int split_property(IniParser *parser,
                          const unsigned char *line,
                          size_t line_size,
                          const unsigned char **key_out,
                          size_t *key_size_out,
                          const unsigned char **value_out,
                          size_t *value_size_out)
{
    size_t index;
    const unsigned char *key = line;
    size_t key_size;
    const unsigned char *value;
    size_t value_size;

    for (index = 0; index < line_size && line[index] != '='; index++)
    {
    }
    if (index == line_size || index == 0)
    {
        return fail(parser, DEFICONS_INI_SYNTAX, "property");
    }
    key_size = index;
    trim(&key, &key_size);
    value = line + index + 1;
    value_size = line_size - index - 1;
    trim(&value, &value_size);
    if (key_size == 0)
    {
        return fail(parser, DEFICONS_INI_SYNTAX, "property");
    }
    *key_out = key;
    *key_size_out = key_size;
    *value_out = value;
    *value_size_out = value_size;
    return 1;
}

static int hex_digit(unsigned char character)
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

static int parse_decimal(IniParser *parser,
                         const unsigned char *text,
                         size_t text_size,
                         int allow_negative,
                         unsigned long maximum,
                         unsigned long *value_out,
                         int *negative_out,
                         const char *field)
{
    unsigned long value = 0;
    int negative = 0;
    size_t index = 0;

    trim(&text, &text_size);
    if (text_size != 0 && text[0] == '-')
    {
        if (!allow_negative)
        {
            return fail(parser, DEFICONS_INI_VALIDATION, field);
        }
        negative = 1;
        index = 1;
    }
    if (index == text_size)
    {
        return fail(parser, DEFICONS_INI_VALIDATION, field);
    }
    for (; index < text_size; index++)
    {
        unsigned long digit;

        if (text[index] < '0' || text[index] > '9')
        {
            return fail(parser, DEFICONS_INI_VALIDATION, field);
        }
        digit = (unsigned long)(text[index] - '0');
        if (value > (maximum - digit) / 10UL)
        {
            return fail(parser, DEFICONS_INI_VALIDATION, field);
        }
        value = value * 10UL + digit;
    }
    if (negative && value == 0)
    {
        return fail(parser, DEFICONS_INI_VALIDATION, field);
    }
    *value_out = value;
    if (negative_out != NULL)
    {
        *negative_out = negative;
    }
    return 1;
}

static int decode_text(IniParser *parser,
                       const unsigned char *text,
                       size_t text_size,
                       unsigned char *output,
                       size_t capacity,
                       size_t *size_out,
                       const char *field)
{
    size_t input = 0;
    size_t output_size = 0;
    int quoted;

    trim(&text, &text_size);
    quoted = text_size != 0 && text[0] == '"';
    if (quoted)
    {
        input = 1;
        if (text_size < 2 || text[text_size - 1] != '"')
        {
            return fail(parser, DEFICONS_INI_SYNTAX, field);
        }
        text_size--;
    }
    while (input < text_size)
    {
        unsigned char character = text[input++];

        if (quoted && character == '\\')
        {
            int high;
            int low;

            if (input >= text_size)
            {
                return fail(parser, DEFICONS_INI_SYNTAX, field);
            }
            character = text[input++];
            if (character == '\\' || character == '"')
            {
            }
            else if (character == 'x' &&
                     text_size - input >= 2)
            {
                high = hex_digit(text[input++]);
                low = hex_digit(text[input++]);
                if (high < 0 || low < 0)
                {
                    return fail(parser, DEFICONS_INI_SYNTAX, field);
                }
                character = (unsigned char)((high << 4) | low);
            }
            else
            {
                return fail(parser, DEFICONS_INI_SYNTAX, field);
            }
        }
        else if (quoted && character == '"')
        {
            return fail(parser, DEFICONS_INI_SYNTAX, field);
        }
        else if (!quoted && (character == '"' || character == '\\'))
        {
            return fail(parser, DEFICONS_INI_SYNTAX, field);
        }
        if (output_size >= capacity)
        {
            return fail(parser, DEFICONS_INI_LIMIT_EXCEEDED, field);
        }
        output[output_size++] = character;
    }
    *size_out = output_size;
    return 1;
}

static int validate_name(IniParser *parser,
                         const unsigned char *name,
                         size_t name_size,
                         const char *field)
{
    size_t index;

    if (name_size == 0 || name_size >= DEFICONS_MAX_TYPE_NAME)
    {
        return fail(parser, DEFICONS_INI_VALIDATION, field);
    }
    for (index = 0; index < name_size; index++)
    {
        if (name[index] < 0x20 || name[index] > 0x7e)
        {
            return fail(parser, DEFICONS_INI_VALIDATION, field);
        }
    }
    return 1;
}

static int cursor_field(IniParser *parser,
                        IniCursor *cursor,
                        const unsigned char **field_out,
                        size_t *size_out,
                        int *last_out,
                        const char *error_field)
{
    const unsigned char *field;
    size_t size;
    size_t start;
    int quoted = 0;

    while (cursor->position < cursor->size &&
           is_space(cursor->data[cursor->position]))
    {
        cursor->position++;
    }
    start = cursor->position;
    while (cursor->position < cursor->size)
    {
        unsigned char character = cursor->data[cursor->position];

        if (quoted)
        {
            if (character == '\\')
            {
                cursor->position++;
                if (cursor->position >= cursor->size)
                {
                    return fail(parser, DEFICONS_INI_SYNTAX,
                                error_field);
                }
            }
            else if (character == '"')
            {
                quoted = 0;
            }
            cursor->position++;
        }
        else if (cursor->position == start && character == '"')
        {
            quoted = 1;
            cursor->position++;
        }
        else if (character == ',')
        {
            break;
        }
        else
        {
            cursor->position++;
        }
    }
    if (quoted)
    {
        return fail(parser, DEFICONS_INI_SYNTAX, error_field);
    }
    field = cursor->data + start;
    size = cursor->position - start;
    trim(&field, &size);
    if (cursor->position < cursor->size)
    {
        cursor->position++;
        *last_out = 0;
    }
    else
    {
        *last_out = 1;
    }
    *field_out = field;
    *size_out = size;
    return 1;
}

static int decode_hex(IniParser *parser,
                      const unsigned char *text,
                      size_t text_size,
                      size_t maximum,
                      unsigned char **data_out,
                      size_t *size_out,
                      const char *field)
{
    unsigned char *data;
    size_t size;
    size_t index;

    trim(&text, &text_size);
    if ((text_size & 1) != 0)
    {
        return fail(parser, DEFICONS_INI_VALIDATION, field);
    }
    size = text_size / 2;
    if (size > maximum)
    {
        return fail(parser, DEFICONS_INI_LIMIT_EXCEEDED, field);
    }
    data = (unsigned char *)malloc(size == 0 ? 1 : size);
    if (data == NULL)
    {
        return fail(parser, DEFICONS_INI_OUT_OF_MEMORY, field);
    }
    for (index = 0; index < size; index++)
    {
        int high = hex_digit(text[index * 2]);
        int low = hex_digit(text[index * 2 + 1]);

        if (high < 0 || low < 0)
        {
            free(data);
            return fail(parser, DEFICONS_INI_VALIDATION, field);
        }
        data[index] = (unsigned char)((high << 4) | low);
    }
    *data_out = data;
    *size_out = size;
    return 1;
}

static int append_action(IniParser *parser,
                         ActionBuffer *actions,
                         unsigned int opcode,
                         const unsigned char *raw,
                         size_t raw_size)
{
    size_t required;

    if (actions->end_seen)
    {
        return fail(parser, DEFICONS_INI_VALIDATION, "Rules");
    }
    if (actions->count >= DEFICONS_INI_MAX_ACTIONS)
    {
        return fail(parser, DEFICONS_INI_LIMIT_EXCEEDED, "Rules");
    }
    if (opcode == ACT_OR &&
        (actions->count == 0 || actions->previous_opcode == ACT_OR))
    {
        return fail(parser, DEFICONS_INI_VALIDATION, "Rule.OR");
    }
    if (opcode == ACT_END && actions->previous_opcode == ACT_OR)
    {
        return fail(parser, DEFICONS_INI_VALIDATION, "Rule.END");
    }
    if (actions->size >= DEFICONS_INI_MAX_RECORD_SIZE ||
        raw_size > DEFICONS_INI_MAX_RECORD_SIZE - actions->size - 1)
    {
        return fail(parser, DEFICONS_INI_LIMIT_EXCEEDED, "Rules");
    }
    required = actions->size + 1 + raw_size;
    if (required > actions->capacity)
    {
        size_t capacity = actions->capacity == 0
            ? 64 : actions->capacity * 2;
        unsigned char *new_data;

        if (capacity < required)
        {
            capacity = required;
        }
        if (capacity > DEFICONS_INI_MAX_RECORD_SIZE)
        {
            capacity = DEFICONS_INI_MAX_RECORD_SIZE;
        }
        new_data = (unsigned char *)realloc(actions->data, capacity);
        if (new_data == NULL)
        {
            return fail(parser, DEFICONS_INI_OUT_OF_MEMORY, "Rules");
        }
        actions->data = new_data;
        actions->capacity = capacity;
    }
    actions->data[actions->size++] = (unsigned char)opcode;
    if (raw_size != 0)
    {
        memcpy(actions->data + actions->size, raw, raw_size);
        actions->size += raw_size;
    }
    actions->count++;
    actions->previous_opcode = opcode;
    if (opcode == ACT_END)
    {
        actions->end_seen = 1;
    }
    return 1;
}

static int require_last(IniParser *parser,
                        int last,
                        const char *field)
{
    return last || fail(parser, DEFICONS_INI_SYNTAX, field);
}

static int parse_rule(IniParser *parser,
                      const unsigned char *value,
                      size_t value_size,
                      ActionBuffer *actions)
{
    IniCursor cursor;
    const unsigned char *field;
    size_t field_size;
    int last;
    unsigned char opcode;
    int opcode_found = 1;
    unsigned char *raw = NULL;
    size_t raw_size = 0;
    unsigned char fixed[9];
    int result = 0;

    cursor.data = value;
    cursor.size = value_size;
    cursor.position = 0;
    if (!cursor_field(parser, &cursor, &field, &field_size,
                      &last, "Rule"))
    {
        goto cleanup;
    }
    if (bytes_equal(field, field_size, "END"))
    {
        opcode = ACT_END;
    }
    else if (bytes_equal(field, field_size, "MATCH"))
    {
        opcode = ACT_MATCH;
    }
    else if (bytes_equal(field, field_size, "SEARCH"))
    {
        opcode = ACT_SEARCH;
    }
    else if (bytes_equal(field, field_size, "SEARCHSKIPSPACES"))
    {
        opcode = ACT_SEARCHSKIPSPACES;
    }
    else if (bytes_equal(field, field_size, "FILESIZE"))
    {
        opcode = ACT_FILESIZE;
    }
    else if (bytes_equal(field, field_size, "NAMEPATTERN"))
    {
        opcode = ACT_NAMEPATTERN;
    }
    else if (bytes_equal(field, field_size, "PROTECTION"))
    {
        opcode = ACT_PROTECTION;
    }
    else if (bytes_equal(field, field_size, "OR"))
    {
        opcode = ACT_OR;
    }
    else if (bytes_equal(field, field_size, "ISASCII"))
    {
        opcode = ACT_ISASCII;
    }
    else if (bytes_equal(field, field_size, "MACROCLASS"))
    {
        opcode = ACT_MACROCLASS;
    }
    else
    {
        opcode_found = 0;
        opcode = 0;
    }
    if (!opcode_found)
    {
        fail(parser, DEFICONS_INI_VALIDATION, "Rule.opcode");
        goto cleanup;
    }

    if (opcode == ACT_END || opcode == ACT_OR ||
        opcode == ACT_ISASCII || opcode == ACT_MACROCLASS)
    {
        if (!require_last(parser, last, "Rule"))
        {
            goto cleanup;
        }
    }
    else if (opcode == ACT_MATCH)
    {
        const unsigned char *offset_text;
        size_t offset_size;
        const unsigned char *length_text;
        size_t length_size;
        const unsigned char *hex_text;
        size_t hex_size;
        unsigned char *bytes = NULL;
        size_t bytes_size = 0;
        unsigned long offset;
        unsigned long length_magnitude;
        int negative;
        int parsed_last;

        if (last ||
            !cursor_field(parser, &cursor, &offset_text, &offset_size,
                          &parsed_last, "Rule.MATCH.offset") ||
            parsed_last ||
            !parse_decimal(parser, offset_text, offset_size, 0, 65535UL,
                           &offset, NULL, "Rule.MATCH.offset") ||
            !cursor_field(parser, &cursor, &length_text, &length_size,
                          &parsed_last, "Rule.MATCH.length") ||
            parsed_last ||
            !parse_decimal(parser, length_text, length_size, 1, 128UL,
                           &length_magnitude, &negative,
                           "Rule.MATCH.length") ||
            (negative && length_magnitude > 128UL) ||
            (!negative && length_magnitude > 127UL) ||
            !cursor_field(parser, &cursor, &hex_text, &hex_size,
                          &parsed_last, "Rule.MATCH.bytesHex") ||
            !require_last(parser, parsed_last, "Rule.MATCH") ||
            !decode_hex(parser, hex_text, hex_size,
                        DEFICONS_INI_MAX_OPERANDS, &bytes, &bytes_size,
                        "Rule.MATCH.bytesHex"))
        {
            free(bytes);
            if (parser->status == DEFICONS_INI_OK)
            {
                fail(parser, DEFICONS_INI_VALIDATION,
                     "Rule.MATCH.length");
            }
            goto cleanup;
        }
        if (bytes_size != length_magnitude)
        {
            free(bytes);
            fail(parser, DEFICONS_INI_VALIDATION,
                 "Rule.MATCH.bytesHex");
            goto cleanup;
        }
        raw = (unsigned char *)malloc(3 + bytes_size);
        if (raw == NULL)
        {
            free(bytes);
            fail(parser, DEFICONS_INI_OUT_OF_MEMORY,
                 "Rule.MATCH");
            goto cleanup;
        }
        raw[0] = (unsigned char)(offset >> 8);
        raw[1] = (unsigned char)offset;
        raw[2] = (unsigned char)(negative
                    ? (int)length_magnitude * -1
                    : (int)length_magnitude);
        memcpy(raw + 3, bytes, bytes_size);
        raw_size = 3 + bytes_size;
        free(bytes);
    }
    else if (opcode == ACT_SEARCH ||
             opcode == ACT_SEARCHSKIPSPACES)
    {
        const unsigned char *length_text;
        size_t length_size;
        const unsigned char *hex_text;
        size_t hex_size;
        unsigned char *bytes = NULL;
        size_t bytes_size = 0;
        unsigned long length_magnitude;
        int negative;
        int parsed_last;

        if (last ||
            !cursor_field(parser, &cursor, &length_text, &length_size,
                          &parsed_last, "Rule.length") ||
            parsed_last ||
            !parse_decimal(parser, length_text, length_size, 1, 128UL,
                           &length_magnitude, &negative,
                           "Rule.length") ||
            (negative && length_magnitude > 128UL) ||
            (!negative && length_magnitude > 127UL) ||
            !cursor_field(parser, &cursor, &hex_text, &hex_size,
                          &parsed_last, "Rule.bytesHex") ||
            !require_last(parser, parsed_last, "Rule") ||
            !decode_hex(parser, hex_text, hex_size,
                        DEFICONS_INI_MAX_OPERANDS, &bytes, &bytes_size,
                        "Rule.bytesHex"))
        {
            free(bytes);
            if (parser->status == DEFICONS_INI_OK)
            {
                fail(parser, DEFICONS_INI_VALIDATION,
                     "Rule.length");
            }
            goto cleanup;
        }
        if (bytes_size != length_magnitude)
        {
            free(bytes);
            fail(parser, DEFICONS_INI_VALIDATION, "Rule.bytesHex");
            goto cleanup;
        }
        raw = (unsigned char *)malloc(1 + bytes_size);
        if (raw == NULL)
        {
            free(bytes);
            fail(parser, DEFICONS_INI_OUT_OF_MEMORY, "Rule");
            goto cleanup;
        }
        raw[0] = (unsigned char)(negative
                    ? (int)length_magnitude * -1
                    : (int)length_magnitude);
        memcpy(raw + 1, bytes, bytes_size);
        raw_size = 1 + bytes_size;
        free(bytes);
    }
    else if (opcode == ACT_FILESIZE)
    {
        unsigned long value;
        const unsigned char *value_text;
        size_t value_size;
        int parsed_last;

        if (last ||
            !cursor_field(parser, &cursor, &value_text, &value_size,
                          &parsed_last, "Rule.FILESIZE.value") ||
            !require_last(parser, parsed_last, "Rule.FILESIZE") ||
            !parse_decimal(parser, value_text, value_size, 0,
                           0xffffffffUL, &value, NULL,
                           "Rule.FILESIZE.value"))
        {
            goto cleanup;
        }
        fixed[0] = (unsigned char)(value >> 24);
        fixed[1] = (unsigned char)(value >> 16);
        fixed[2] = (unsigned char)(value >> 8);
        fixed[3] = (unsigned char)value;
        raw = fixed;
        raw_size = 4;
    }
    else if (opcode == ACT_NAMEPATTERN)
    {
        const unsigned char *pattern_text;
        size_t pattern_text_size;
        unsigned char *pattern;
        size_t pattern_size;
        int parsed_last;

        if (last ||
            !cursor_field(parser, &cursor, &pattern_text, &pattern_text_size,
                          &parsed_last, "Rule.NAMEPATTERN") ||
            !require_last(parser, parsed_last, "Rule.NAMEPATTERN"))
        {
            goto cleanup;
        }
        pattern = (unsigned char *)malloc(DEFICONS_INI_MAX_OPERANDS + 1);
        if (pattern == NULL)
        {
            fail(parser, DEFICONS_INI_OUT_OF_MEMORY,
                 "Rule.NAMEPATTERN");
            goto cleanup;
        }
        if (!decode_text(parser, pattern_text, pattern_text_size,
                         pattern, DEFICONS_INI_MAX_OPERANDS,
                         &pattern_size, "Rule.NAMEPATTERN.pattern") ||
            memchr(pattern, 0, pattern_size) != NULL)
        {
            if (parser->status == DEFICONS_INI_OK)
            {
                fail(parser, DEFICONS_INI_VALIDATION,
                     "Rule.NAMEPATTERN.pattern");
            }
            free(pattern);
            goto cleanup;
        }
        pattern[pattern_size] = 0;
        raw = (unsigned char *)malloc(pattern_size + 1);
        if (raw == NULL)
        {
            free(pattern);
            fail(parser, DEFICONS_INI_OUT_OF_MEMORY,
                 "Rule.NAMEPATTERN");
            goto cleanup;
        }
        memcpy(raw, pattern, pattern_size + 1);
        raw_size = pattern_size + 1;
        free(pattern);
    }
    else if (opcode == ACT_PROTECTION)
    {
        unsigned long mask;
        unsigned long value;
        const unsigned char *number;
        size_t number_size;
        int parsed_last;

        if (last ||
            !cursor_field(parser, &cursor, &number, &number_size,
                          &parsed_last, "Rule.PROTECTION.mask") ||
            parsed_last ||
            !parse_decimal(parser, number, number_size, 0,
                           0xffffffffUL, &mask, NULL,
                           "Rule.PROTECTION.mask") ||
            !cursor_field(parser, &cursor, &number, &number_size,
                          &parsed_last, "Rule.PROTECTION.value") ||
            !require_last(parser, parsed_last, "Rule.PROTECTION") ||
            !parse_decimal(parser, number, number_size, 0,
                           0xffffffffUL, &value, NULL,
                           "Rule.PROTECTION.value"))
        {
            goto cleanup;
        }
        fixed[0] = (unsigned char)(mask >> 24);
        fixed[1] = (unsigned char)(mask >> 16);
        fixed[2] = (unsigned char)(mask >> 8);
        fixed[3] = (unsigned char)mask;
        fixed[4] = (unsigned char)(value >> 24);
        fixed[5] = (unsigned char)(value >> 16);
        fixed[6] = (unsigned char)(value >> 8);
        fixed[7] = (unsigned char)value;
        raw = fixed;
        raw_size = 8;
    }
    result = append_action(parser, actions, opcode, raw, raw_size);

cleanup:
    if (raw != fixed)
    {
        free(raw);
    }
    return result;
}

static int parse_rule_key(IniParser *parser,
                          const unsigned char *key,
                          size_t key_size,
                          size_t expected)
{
    size_t index;
    unsigned long value = 0;

    if (key_size < 5 || memcmp(key, "Rule", 4) != 0)
    {
        return fail(parser, DEFICONS_INI_SCHEMA, "Rules.property");
    }
    for (index = 4; index < key_size; index++)
    {
        if (key[index] < '0' || key[index] > '9' ||
            value > (ULONG_MAX - (unsigned long)(key[index] - '0')) /
                    10UL)
        {
            return fail(parser, DEFICONS_INI_SYNTAX, "Rule.number");
        }
        value = value * 10UL + (unsigned long)(key[index] - '0');
    }
    if (value != expected)
    {
        return fail(parser, value < expected
                        ? DEFICONS_INI_DUPLICATE_PROPERTY
                        : DEFICONS_INI_VALIDATION,
                    "Rule.order");
    }
    return 1;
}

static void write_u32(unsigned char *data, unsigned long value)
{
    data[0] = (unsigned char)(value >> 24);
    data[1] = (unsigned char)(value >> 16);
    data[2] = (unsigned char)(value >> 8);
    data[3] = (unsigned char)value;
}

DeficonsIniStatus deficons_ini_detect_scope(
    const unsigned char *data,
    size_t data_size,
    DeficonsIniScope *scope_out,
    DeficonsIniError *error_out)
{
    IniParser parser;
    const unsigned char *line;
    size_t line_size;
    int line_status;
    int in_header = 0;
    int scope_seen = 0;

    if (error_out != NULL)
    {
        memset(error_out, 0, sizeof(*error_out));
    }
    memset(&parser, 0, sizeof(parser));
    parser.data = data;
    parser.size = data_size;
    parser.error = error_out;
    if (scope_out != NULL)
    {
        *scope_out = DEFICONS_INI_SCOPE_TYPE;
    }
    if (data == NULL || scope_out == NULL)
    {
        fail(&parser, DEFICONS_INI_INVALID_ARGUMENT, "$");
        return parser.status;
    }
    if (data_size > DEFICONS_INI_MAX_FILE_SIZE)
    {
        fail(&parser, DEFICONS_INI_LIMIT_EXCEEDED, "$");
        return parser.status;
    }
    while ((line_status = next_line(&parser, &line, &line_size)) > 0)
    {
        const unsigned char *trimmed = line;
        size_t trimmed_size = line_size;
        const unsigned char *key;
        size_t key_size;
        const unsigned char *value;
        size_t value_size;

        trim(&trimmed, &trimmed_size);
        if (trimmed_size == 0 || trimmed[0] == ';' || trimmed[0] == '#')
        {
            continue;
        }
        if (trimmed_size >= 2 && trimmed[0] == '[' &&
            trimmed[trimmed_size - 1] == ']')
        {
            const unsigned char *section_name = trimmed + 1;
            size_t section_size = trimmed_size - 2;
            if (!in_header)
            {
                if (!bytes_equal(section_name, section_size, "DefIcons"))
                {
                    fail(&parser, DEFICONS_INI_SCHEMA, "section");
                    return parser.status;
                }
                in_header = 1;
                continue;
            }
            if (!scope_seen)
            {
                fail(&parser, DEFICONS_INI_SCHEMA, "DefIcons.Scope");
                return parser.status;
            }
            return DEFICONS_INI_OK;
        }
        if (!in_header ||
            !split_property(&parser, trimmed, trimmed_size,
                            &key, &key_size, &value, &value_size))
        {
            if (parser.status == DEFICONS_INI_OK)
            {
                fail(&parser, DEFICONS_INI_SCHEMA, "DefIcons");
            }
            return parser.status;
        }
        if (bytes_equal(key, key_size, "Scope"))
        {
            if (bytes_equal(value, value_size, "Type"))
            {
                *scope_out = DEFICONS_INI_SCOPE_TYPE;
            }
            else if (bytes_equal(value, value_size, "Database"))
            {
                *scope_out = DEFICONS_INI_SCOPE_DATABASE;
            }
            else
            {
                fail(&parser, DEFICONS_INI_VALIDATION, "DefIcons.Scope");
                return parser.status;
            }
            scope_seen = 1;
        }
    }
    if (line_status < 0)
    {
        return parser.status;
    }
    if (!scope_seen)
    {
        fail(&parser, DEFICONS_INI_SCHEMA, "DefIcons.Scope");
        return parser.status;
    }
    return DEFICONS_INI_OK;
}

static void free_imported_database_types(IniImportedDatabaseType *types,
                                         size_t count)
{
    size_t index;
    if (types == NULL)
    {
        return;
    }
    for (index = 0; index < count; index++)
    {
        free(types[index].record);
    }
    free(types);
}

static int append_database_type(IniParser *parser,
                                IniImportedDatabaseType **types_out,
                                size_t *type_count_out,
                                size_t *capacity_out,
                                const unsigned char *name,
                                size_t name_size,
                                const unsigned char *parent,
                                size_t parent_size,
                                const ActionBuffer *actions)
{
    IniImportedDatabaseType *types = *types_out;
    size_t count = *type_count_out;
    size_t capacity = *capacity_out;
    size_t index;
    size_t record_size;
    unsigned char *record;

    for (index = 0; index < count; index++)
    {
        if (strlen(types[index].name) == name_size &&
            memcmp(types[index].name, name, name_size) == 0)
        {
            return fail(parser, DEFICONS_INI_VALIDATION, "Type.Name");
        }
    }
    if (count >= DEFICONS_MAX_TYPES)
    {
        return fail(parser, DEFICONS_INI_LIMIT_EXCEEDED, "TypeCount");
    }
    if (count == capacity)
    {
        size_t new_capacity = capacity == 0 ? 16 : capacity * 2;
        IniImportedDatabaseType *new_types;
        if (new_capacity > DEFICONS_MAX_TYPES)
        {
            new_capacity = DEFICONS_MAX_TYPES;
        }
        new_types = (IniImportedDatabaseType *)realloc(
            types, new_capacity * sizeof(*new_types));
        if (new_types == NULL)
        {
            return fail(parser, DEFICONS_INI_OUT_OF_MEMORY, "Type");
        }
        types = new_types;
        capacity = new_capacity;
    }
    if (actions->size > DEFICONS_INI_MAX_RECORD_SIZE - name_size - 1)
    {
        return fail(parser, DEFICONS_INI_LIMIT_EXCEEDED, "Type.record");
    }
    record_size = name_size + 1 + actions->size;
    record = (unsigned char *)malloc(record_size == 0 ? 1 : record_size);
    if (record == NULL)
    {
        return fail(parser, DEFICONS_INI_OUT_OF_MEMORY, "Type.record");
    }
    memcpy(types[count].name, name, name_size);
    types[count].name[name_size] = '\0';
    types[count].has_parent = parent_size != 0;
    if (parent_size != 0)
    {
        memcpy(types[count].parent_name, parent, parent_size);
    }
    types[count].parent_name[parent_size] = '\0';
    types[count].parent_index = -1;
    memcpy(record, name, name_size);
    record[name_size] = '\0';
    if (actions->size != 0)
    {
        memcpy(record + name_size + 1, actions->data, actions->size);
    }
    types[count].record = record;
    types[count].record_size = record_size;
    *types_out = types;
    *type_count_out = count + 1;
    *capacity_out = capacity;
    return 1;
}

static int resolve_database_parents(IniParser *parser,
                                    IniImportedDatabaseType *types,
                                    size_t type_count)
{
    size_t index;
    size_t guard;

    for (index = 0; index < type_count; index++)
    {
        size_t parent_index;
        int found = 0;

        if (!types[index].has_parent)
        {
            continue;
        }
        for (parent_index = 0; parent_index < type_count; parent_index++)
        {
            if (strcmp(types[parent_index].name,
                       types[index].parent_name) == 0)
            {
                found = 1;
                types[index].parent_index = (int)parent_index;
                break;
            }
        }
        if (!found)
        {
            return fail(parser, DEFICONS_INI_VALIDATION, "Type.Parent");
        }
        if (types[index].parent_index >= (int)index)
        {
            return fail(parser, DEFICONS_INI_VALIDATION, "Type.Index");
        }
    }
    for (index = 0; index < type_count; index++)
    {
        int parent = types[index].parent_index;
        guard = 0;
        while (parent >= 0)
        {
            if ((size_t)parent == index)
            {
                return fail(parser, DEFICONS_INI_VALIDATION, "Type.Parent");
            }
            parent = types[parent].parent_index;
            guard++;
            if (guard > type_count)
            {
                return fail(parser, DEFICONS_INI_VALIDATION, "Type.Parent");
            }
        }
    }
    return 1;
}

static int append_transition_to_next(IniParser *parser,
                                     const IniImportedDatabaseType *types,
                                     size_t type_count,
                                     size_t index,
                                     unsigned char *payload,
                                     size_t payload_offset,
                                     size_t *transition_size_out)
{
    int current_parent;
    int next_parent;
    size_t transition_size = 0;

    if (index + 1 >= type_count)
    {
        *transition_size_out = 0;
        return 1;
    }
    next_parent = types[index + 1].parent_index;
    current_parent = types[index].parent_index;

    if (next_parent == (int)index)
    {
        if (payload != NULL)
        {
            payload[payload_offset + transition_size] = 1;
        }
        transition_size++;
    }
    else
    {
        while (current_parent >= 0 && current_parent != next_parent)
        {
            if (payload != NULL)
            {
                payload[payload_offset + transition_size] = 2;
            }
            transition_size++;
            current_parent = types[current_parent].parent_index;
        }
        if (current_parent != next_parent)
        {
            return fail(parser, DEFICONS_INI_VALIDATION, "Type.Index");
        }
    }
    *transition_size_out = transition_size;
    return 1;
}

static DeficonsIniStatus build_imported_database(
    IniParser *parser,
    const IniImportedDatabaseType *types,
    size_t type_count,
    DeficonsDatabase **database_out)
{
    size_t logical_payload_size = 0;
    size_t padded_payload_size;
    size_t raw_size;
    unsigned char *raw = NULL;
    size_t payload_offset = 32;
    size_t payload_write = 0;
    size_t index;
    DeficonsParseError parse_error;
    DeficonsParseStatus parse_status;

    for (index = 0; index < type_count; index++)
    {
        size_t transition_size = 0;
        if (!append_transition_to_next(parser, types, type_count, index,
                                       NULL, 0, &transition_size))
        {
            return parser->status;
        }
        if (!add_size(&logical_payload_size, types[index].record_size) ||
            !add_size(&logical_payload_size, transition_size))
        {
            fail(parser, DEFICONS_INI_LIMIT_EXCEEDED, "$");
            return parser->status;
        }
    }
    if (!add_size(&logical_payload_size, 1))
    {
        fail(parser, DEFICONS_INI_LIMIT_EXCEEDED, "$");
        return parser->status;
    }
    if (logical_payload_size > (size_t)-1 - 3)
    {
        fail(parser, DEFICONS_INI_LIMIT_EXCEEDED, "$");
        return parser->status;
    }
    padded_payload_size = (logical_payload_size + 3) & ~(size_t)3;
    raw_size = payload_offset + padded_payload_size + 4;
    if (raw_size > DEFICONS_MAX_DATABASE_SIZE)
    {
        fail(parser, DEFICONS_INI_LIMIT_EXCEEDED, "$");
        return parser->status;
    }
    raw = (unsigned char *)calloc(1, raw_size);
    if (raw == NULL)
    {
        fail(parser, DEFICONS_INI_OUT_OF_MEMORY, "$");
        return parser->status;
    }
    write_u32(raw, HUNK_HEADER);
    write_u32(raw + 4, 0);
    write_u32(raw + 8, 1);
    write_u32(raw + 12, 0);
    write_u32(raw + 16, 0);
    write_u32(raw + 20, (unsigned long)(padded_payload_size / 4));
    write_u32(raw + 24, HUNK_DATA);
    write_u32(raw + 28, (unsigned long)(padded_payload_size / 4));
    for (index = 0; index < type_count; index++)
    {
        size_t transition_size = 0;
        memcpy(raw + payload_offset + payload_write,
               types[index].record, types[index].record_size);
        payload_write += types[index].record_size;
        if (!append_transition_to_next(
                parser, types, type_count, index,
                raw + payload_offset, payload_write, &transition_size))
        {
            free(raw);
            return parser->status;
        }
        payload_write += transition_size;
    }
    raw[payload_offset + payload_write] = 0;
    write_u32(raw + raw_size - 4, HUNK_END);
    parse_status = deficons_parse_database(
        raw, raw_size, database_out, &parse_error);
    free(raw);
    if (parse_status != DEFICONS_PARSE_OK)
    {
        fail(parser, parse_status == DEFICONS_PARSE_OUT_OF_MEMORY
                ? DEFICONS_INI_OUT_OF_MEMORY
                : DEFICONS_INI_VALIDATION,
             "Database");
        return parser->status;
    }
    return DEFICONS_INI_OK;
}

DeficonsIniStatus deficons_ini_import_database(
    const unsigned char *data,
    size_t data_size,
    DeficonsDatabase **database_out,
    DeficonsIniError *error_out)
{
    IniParser parser;
    IniImportedDatabaseType *types = NULL;
    size_t type_count = 0;
    size_t type_capacity = 0;
    ActionBuffer actions;
    unsigned char name[DEFICONS_MAX_TYPE_NAME];
    unsigned char parent[DEFICONS_MAX_TYPE_NAME];
    size_t name_size = 0;
    size_t parent_size = 0;
    unsigned int header_fields = 0;
    unsigned int type_fields = 0;
    unsigned long expected_type_count = 0;
    enum {
        DB_INI_INITIAL,
        DB_INI_HEADER,
        DB_INI_TYPE,
        DB_INI_RULES
    } section = DB_INI_INITIAL;
    const unsigned char *line;
    size_t line_size;
    int line_status;
    DeficonsIniStatus status;

    if (database_out != NULL)
    {
        *database_out = NULL;
    }
    if (error_out != NULL)
    {
        memset(error_out, 0, sizeof(*error_out));
    }
    memset(&parser, 0, sizeof(parser));
    memset(&actions, 0, sizeof(actions));
    parser.data = data;
    parser.size = data_size;
    parser.error = error_out;
    if (data == NULL || database_out == NULL)
    {
        fail(&parser, DEFICONS_INI_INVALID_ARGUMENT, "$");
        status = parser.status;
        goto failed;
    }
    if (data_size > DEFICONS_INI_MAX_FILE_SIZE)
    {
        fail(&parser, DEFICONS_INI_LIMIT_EXCEEDED, "$");
        status = parser.status;
        goto failed;
    }
    if (data_size == 0)
    {
        fail(&parser, DEFICONS_INI_SCHEMA, "$");
        status = parser.status;
        goto failed;
    }

    while ((line_status = next_line(&parser, &line, &line_size)) > 0)
    {
        const unsigned char *trimmed = line;
        size_t trimmed_size = line_size;
        const unsigned char *key;
        size_t key_size;
        const unsigned char *value;
        size_t value_size;

        trim(&trimmed, &trimmed_size);
        if (trimmed_size == 0 || trimmed[0] == ';' || trimmed[0] == '#')
        {
            continue;
        }
        if (trimmed_size >= 2 && trimmed[0] == '[' &&
            trimmed[trimmed_size - 1] == ']')
        {
            const unsigned char *section_name = trimmed + 1;
            size_t section_size = trimmed_size - 2;

            if (section == DB_INI_INITIAL &&
                bytes_equal(section_name, section_size, "DefIcons"))
            {
                section = DB_INI_HEADER;
                continue;
            }
            if (section == DB_INI_HEADER &&
                header_fields == 7U &&
                bytes_equal(section_name, section_size, "Type"))
            {
                section = DB_INI_TYPE;
                type_fields = 0;
                name_size = 0;
                parent_size = 0;
                continue;
            }
            if (section == DB_INI_TYPE &&
                type_fields == 7U &&
                bytes_equal(section_name, section_size, "Rules"))
            {
                section = DB_INI_RULES;
                free(actions.data);
                memset(&actions, 0, sizeof(actions));
                continue;
            }
            if (section == DB_INI_RULES && actions.end_seen &&
                bytes_equal(section_name, section_size, "Type"))
            {
                if (!append_database_type(
                        &parser, &types, &type_count, &type_capacity,
                        name, name_size, parent, parent_size, &actions))
                {
                    goto failed_status;
                }
                section = DB_INI_TYPE;
                type_fields = 0;
                name_size = 0;
                parent_size = 0;
                free(actions.data);
                memset(&actions, 0, sizeof(actions));
                continue;
            }
            fail(&parser, section == DB_INI_INITIAL
                ? DEFICONS_INI_SCHEMA : DEFICONS_INI_SYNTAX,
                "section");
            goto failed_status;
        }
        if (!split_property(&parser, trimmed, trimmed_size,
                            &key, &key_size, &value, &value_size))
        {
            goto failed_status;
        }
        if (section == DB_INI_HEADER)
        {
            if (bytes_equal(key, key_size, "Version"))
            {
                unsigned long version;
                if ((header_fields & 1U) != 0 ||
                    !parse_decimal(&parser, value, value_size, 0,
                                   0xffffffffUL, &version, NULL,
                                   "DefIcons.Version") ||
                    version != DEFICONS_INI_FORMAT_VERSION)
                {
                    fail(&parser, (header_fields & 1U) != 0
                            ? DEFICONS_INI_DUPLICATE_PROPERTY
                            : DEFICONS_INI_VALIDATION,
                         "DefIcons.Version");
                    goto failed_status;
                }
                header_fields |= 1U;
            }
            else if (bytes_equal(key, key_size, "Scope"))
            {
                if ((header_fields & 2U) != 0)
                {
                    fail(&parser, DEFICONS_INI_DUPLICATE_PROPERTY,
                         "DefIcons.Scope");
                    goto failed_status;
                }
                if (!bytes_equal(value, value_size, "Database"))
                {
                    fail(&parser, DEFICONS_INI_VALIDATION,
                         "DefIcons.Scope");
                    goto failed_status;
                }
                header_fields |= 2U;
            }
            else if (bytes_equal(key, key_size, "TypeCount"))
            {
                if ((header_fields & 4U) != 0 ||
                    !parse_decimal(&parser, value, value_size, 0,
                                   DEFICONS_MAX_TYPES,
                                   &expected_type_count, NULL,
                                   "DefIcons.TypeCount"))
                {
                    fail(&parser, (header_fields & 4U) != 0
                            ? DEFICONS_INI_DUPLICATE_PROPERTY
                            : DEFICONS_INI_VALIDATION,
                         "DefIcons.TypeCount");
                    goto failed_status;
                }
                header_fields |= 4U;
            }
            else
            {
                fail(&parser, DEFICONS_INI_SCHEMA, "DefIcons.property");
                goto failed_status;
            }
        }
        else if (section == DB_INI_TYPE)
        {
            if (bytes_equal(key, key_size, "Index"))
            {
                unsigned long index_value;
                if ((type_fields & 1U) != 0 ||
                    !parse_decimal(&parser, value, value_size, 0,
                                   DEFICONS_MAX_TYPES, &index_value, NULL,
                                   "Type.Index") ||
                    index_value != type_count + 1)
                {
                    fail(&parser, (type_fields & 1U) != 0
                            ? DEFICONS_INI_DUPLICATE_PROPERTY
                            : DEFICONS_INI_VALIDATION,
                         "Type.Index");
                    goto failed_status;
                }
                type_fields |= 1U;
            }
            else if (bytes_equal(key, key_size, "Name"))
            {
                if ((type_fields & 2U) != 0 ||
                    !decode_text(&parser, value, value_size, name,
                                 sizeof(name) - 1, &name_size,
                                 "Type.Name") ||
                    !validate_name(&parser, name, name_size, "Type.Name"))
                {
                    if ((type_fields & 2U) != 0)
                    {
                        fail(&parser, DEFICONS_INI_DUPLICATE_PROPERTY,
                             "Type.Name");
                    }
                    goto failed_status;
                }
                type_fields |= 2U;
            }
            else if (bytes_equal(key, key_size, "Parent"))
            {
                if ((type_fields & 4U) != 0 ||
                    !decode_text(&parser, value, value_size, parent,
                                 sizeof(parent) - 1, &parent_size,
                                 "Type.Parent"))
                {
                    if ((type_fields & 4U) != 0)
                    {
                        fail(&parser, DEFICONS_INI_DUPLICATE_PROPERTY,
                             "Type.Parent");
                    }
                    goto failed_status;
                }
                if (parent_size != 0 &&
                    !validate_name(&parser, parent, parent_size,
                                   "Type.Parent"))
                {
                    goto failed_status;
                }
                type_fields |= 4U;
            }
            else
            {
                fail(&parser, DEFICONS_INI_SCHEMA, "Type.property");
                goto failed_status;
            }
        }
        else if (section == DB_INI_RULES)
        {
            if (!parse_rule_key(&parser, key, key_size,
                                actions.count + 1) ||
                !parse_rule(&parser, value, value_size, &actions))
            {
                goto failed_status;
            }
        }
        else
        {
            fail(&parser, DEFICONS_INI_SCHEMA, "property");
            goto failed_status;
        }
    }
    if (line_status < 0)
    {
        goto failed_status;
    }
    if (section == DB_INI_RULES)
    {
        if (!actions.end_seen ||
            !append_database_type(
                &parser, &types, &type_count, &type_capacity,
                name, name_size, parent, parent_size, &actions))
        {
            goto failed_status;
        }
    }
    else if (expected_type_count != 0)
    {
        fail(&parser, DEFICONS_INI_SCHEMA, "$.requiredProperty");
        goto failed_status;
    }
    if (header_fields != 7U)
    {
        fail(&parser, DEFICONS_INI_SCHEMA, "$.requiredProperty");
        goto failed_status;
    }
    if (type_count != expected_type_count)
    {
        fail(&parser, DEFICONS_INI_VALIDATION, "DefIcons.TypeCount");
        goto failed_status;
    }
    if (!resolve_database_parents(&parser, types, type_count))
    {
        goto failed_status;
    }
    status = build_imported_database(&parser, types, type_count, database_out);
    if (status != DEFICONS_INI_OK)
    {
        goto failed;
    }
    free(actions.data);
    free_imported_database_types(types, type_count);
    return DEFICONS_INI_OK;

failed_status:
    status = parser.status == DEFICONS_INI_OK
        ? DEFICONS_INI_SYNTAX : parser.status;
failed:
    free(actions.data);
    free_imported_database_types(types, type_count);
    return status;
}

DeficonsIniStatus deficons_ini_import_type(
    const unsigned char *data,
    size_t data_size,
    DeficonsImportedType *type_out,
    DeficonsIniError *error_out)
{
    IniParser parser;
    ActionBuffer actions;
    unsigned char name[DEFICONS_MAX_TYPE_NAME];
    unsigned char parent[DEFICONS_MAX_TYPE_NAME];
    size_t name_size = 0;
    size_t parent_size = 0;
    unsigned int header_fields = 0;
    unsigned int type_fields = 0;
    enum {
        INI_INITIAL,
        INI_HEADER,
        INI_TYPE,
        INI_RULES
    } section = INI_INITIAL;
    const unsigned char *line;
    size_t line_size;
    int line_status;
    DeficonsIniStatus status;

    if (type_out != NULL)
    {
        memset(type_out, 0, sizeof(*type_out));
    }
    if (error_out != NULL)
    {
        memset(error_out, 0, sizeof(*error_out));
    }
    memset(&parser, 0, sizeof(parser));
    memset(&actions, 0, sizeof(actions));
    parser.data = data;
    parser.size = data_size;
    parser.error = error_out;
    if (data == NULL || type_out == NULL)
    {
        fail(&parser, DEFICONS_INI_INVALID_ARGUMENT, "$");
        status = parser.status;
        goto failed;
    }
    if (data_size > DEFICONS_INI_MAX_FILE_SIZE)
    {
        fail(&parser, DEFICONS_INI_LIMIT_EXCEEDED, "$");
        status = parser.status;
        goto failed;
    }
    if (data_size == 0)
    {
        fail(&parser, DEFICONS_INI_SCHEMA, "$");
        status = parser.status;
        goto failed;
    }

    while ((line_status = next_line(&parser, &line, &line_size)) > 0)
    {
        const unsigned char *trimmed = line;
        size_t trimmed_size = line_size;
        const unsigned char *key;
        size_t key_size;
        const unsigned char *value;
        size_t value_size;

        trim(&trimmed, &trimmed_size);
        if (trimmed_size == 0 ||
            trimmed[0] == ';' || trimmed[0] == '#')
        {
            continue;
        }
        if (trimmed_size >= 2 && trimmed[0] == '[' &&
            trimmed[trimmed_size - 1] == ']')
        {
            const unsigned char *section_name = trimmed + 1;
            size_t section_size = trimmed_size - 2;

            if (section == INI_INITIAL &&
                bytes_equal(section_name, section_size, "DefIcons"))
            {
                section = INI_HEADER;
            }
            else if (section == INI_HEADER &&
                     header_fields == 3U &&
                     bytes_equal(section_name, section_size, "Type"))
            {
                section = INI_TYPE;
            }
            else if (section == INI_TYPE &&
                     type_fields == 3U &&
                     bytes_equal(section_name, section_size, "Rules"))
            {
                section = INI_RULES;
            }
            else
            {
                fail(&parser, section == INI_INITIAL
                    ? DEFICONS_INI_SCHEMA : DEFICONS_INI_SYNTAX,
                    "section");
                goto failed_status;
            }
            continue;
        }
        if (!split_property(&parser, trimmed, trimmed_size,
                            &key, &key_size, &value, &value_size))
        {
            goto failed_status;
        }
        if (section == INI_HEADER)
        {
            if (bytes_equal(key, key_size, "Version"))
            {
                unsigned long version;
                if ((header_fields & 1U) != 0 ||
                    !parse_decimal(&parser, value, value_size, 0,
                                   0xffffffffUL, &version, NULL,
                                   "DefIcons.Version") ||
                    version != DEFICONS_INI_FORMAT_VERSION)
                {
                    fail(&parser,
                         (header_fields & 1U) != 0
                             ? DEFICONS_INI_DUPLICATE_PROPERTY
                             : DEFICONS_INI_VALIDATION,
                         "DefIcons.Version");
                    goto failed_status;
                }
                header_fields |= 1U;
            }
            else if (bytes_equal(key, key_size, "Scope"))
            {
                if ((header_fields & 2U) != 0)
                {
                    fail(&parser, DEFICONS_INI_DUPLICATE_PROPERTY,
                         "DefIcons.Scope");
                    goto failed_status;
                }
                if (!bytes_equal(value, value_size, "Type"))
                {
                    fail(&parser, DEFICONS_INI_VALIDATION,
                         "DefIcons.Scope");
                    goto failed_status;
                }
                header_fields |= 2U;
            }
            else
            {
                fail(&parser, DEFICONS_INI_SCHEMA,
                     "DefIcons.property");
                goto failed_status;
            }
        }
        else if (section == INI_TYPE)
        {
            if (bytes_equal(key, key_size, "Name"))
            {
                if ((type_fields & 1U) != 0 ||
                    !decode_text(&parser, value, value_size, name,
                                 sizeof(name) - 1, &name_size,
                                 "Type.Name") ||
                    !validate_name(&parser, name, name_size, "Type.Name"))
                {
                    if ((type_fields & 1U) != 0)
                    {
                        fail(&parser, DEFICONS_INI_DUPLICATE_PROPERTY,
                             "Type.Name");
                    }
                    goto failed_status;
                }
                type_fields |= 1U;
            }
            else if (bytes_equal(key, key_size, "Parent"))
            {
                if ((type_fields & 2U) != 0 ||
                    !decode_text(&parser, value, value_size, parent,
                                 sizeof(parent) - 1, &parent_size,
                                 "Type.Parent"))
                {
                    if ((type_fields & 2U) != 0)
                    {
                        fail(&parser, DEFICONS_INI_DUPLICATE_PROPERTY,
                             "Type.Parent");
                    }
                    goto failed_status;
                }
                if (parent_size != 0 &&
                    !validate_name(&parser, parent, parent_size,
                                   "Type.Parent"))
                {
                    goto failed_status;
                }
                type_fields |= 2U;
            }
            else
            {
                fail(&parser, DEFICONS_INI_SCHEMA, "Type.property");
                goto failed_status;
            }
        }
        else if (section == INI_RULES)
        {
            if (!parse_rule_key(&parser, key, key_size,
                                actions.count + 1) ||
                !parse_rule(&parser, value, value_size, &actions))
            {
                goto failed_status;
            }
        }
        else
        {
            fail(&parser, DEFICONS_INI_SCHEMA, "property");
            goto failed_status;
        }
    }
    if (line_status < 0)
    {
        goto failed_status;
    }
    if (header_fields != 3U || type_fields != 3U ||
        section != INI_RULES || !actions.end_seen)
    {
        fail(&parser, DEFICONS_INI_SCHEMA,
             !actions.end_seen ? "Rules.END" : "$.requiredProperty");
        goto failed_status;
    }
    if (actions.size > DEFICONS_INI_MAX_RECORD_SIZE - name_size - 1)
    {
        fail(&parser, DEFICONS_INI_LIMIT_EXCEEDED, "Type.record");
        goto failed_status;
    }
    type_out->record_size = name_size + 1 + actions.size;
    type_out->record = (unsigned char *)malloc(type_out->record_size);
    if (type_out->record == NULL)
    {
        fail(&parser, DEFICONS_INI_OUT_OF_MEMORY, "Type.record");
        goto failed_status;
    }
    memcpy(type_out->type_name, name, name_size);
    type_out->type_name[name_size] = '\0';
    type_out->has_parent = parent_size != 0;
    if (type_out->has_parent)
    {
        memcpy(type_out->parent_name, parent, parent_size);
        type_out->parent_name[parent_size] = '\0';
    }
    memcpy(type_out->record, name, name_size);
    type_out->record[name_size] = 0;
    memcpy(type_out->record + name_size + 1,
           actions.data, actions.size);
    type_out->action_count = actions.count;
    free(actions.data);
    return DEFICONS_INI_OK;

failed_status:
    status = parser.status == DEFICONS_INI_OK
        ? DEFICONS_INI_SYNTAX : parser.status;
failed:
    deficons_ini_import_free(type_out);
    free(actions.data);
    return status;
}

void deficons_ini_import_free(DeficonsImportedType *type)
{
    if (type != NULL)
    {
        free(type->record);
        memset(type, 0, sizeof(*type));
    }
}

static void output_set_error(DeficonsIniError *error,
                             DeficonsIniStatus status,
                             size_t offset,
                             unsigned long detail)
{
    if (error != NULL)
    {
        error->status = status;
        error->offset = offset;
        error->detail = detail;
    }
}

static int output_bytes(IniOutput *output,
                        const char *data,
                        size_t size)
{
    if (output->status != DEFICONS_INI_OK)
    {
        return 0;
    }
    if (!output->writer.write(output->writer.context, data, size))
    {
        output->status = DEFICONS_INI_OUTPUT_ERROR;
        return 0;
    }
    return 1;
}

static int output_text(IniOutput *output, const char *text)
{
    return output_bytes(output, text, strlen(text));
}

static int output_unsigned(IniOutput *output, unsigned long value)
{
    char buffer[32];
    char reversed[32];
    size_t size = 0;
    size_t index;

    do
    {
        reversed[size++] = (char)('0' + value % 10UL);
        value /= 10UL;
    }
    while (value != 0);
    for (index = 0; index < size; index++)
    {
        buffer[index] = reversed[size - index - 1];
    }
    return output_bytes(output, buffer, size);
}

static int output_signed(IniOutput *output, int value)
{
    if (value < 0 && !output_text(output, "-"))
    {
        return 0;
    }
    return output_unsigned(
        output, (unsigned long)(value < 0 ? -value : value));
}

static int hex_character(unsigned char value)
{
    return value < 10 ? (int)'0' + value : (int)'A' + value - 10;
}

static int output_hex(IniOutput *output,
                      const unsigned char *data,
                      size_t size)
{
    char pair[2];
    size_t index;

    for (index = 0; index < size; index++)
    {
        pair[0] = (char)hex_character((unsigned char)(data[index] >> 4));
        pair[1] = (char)hex_character((unsigned char)(data[index] & 15));
        if (!output_bytes(output, pair, 2))
        {
            return 0;
        }
    }
    return 1;
}

static int output_quoted(IniOutput *output,
                         const unsigned char *data,
                         size_t size)
{
    static const char hex[] = "0123456789ABCDEF";
    char escape[4];
    size_t index;

    if (!output_text(output, "\""))
    {
        return 0;
    }
    for (index = 0; index < size; index++)
    {
        unsigned char character = data[index];

        if (character == '"' || character == '\\')
        {
            escape[0] = '\\';
            escape[1] = (char)character;
            if (!output_bytes(output, escape, 2))
            {
                return 0;
            }
        }
        else if (character < 0x20 || character > 0x7e)
        {
            escape[0] = '\\';
            escape[1] = 'x';
            escape[2] = hex[(character >> 4) & 15];
            escape[3] = hex[character & 15];
            if (!output_bytes(output, escape, 4))
            {
                return 0;
            }
        }
        else if (!output_bytes(output,
                               (const char *)&data[index], 1))
        {
            return 0;
        }
    }
    return output_text(output, "\"");
}

static int output_name_value(IniOutput *output,
                             const unsigned char *data,
                             size_t size)
{
    size_t index;
    int quote = 0;

    if (size != 0 && (data[0] == ' ' || data[size - 1] == ' '))
    {
        quote = 1;
    }
    for (index = 0; index < size && !quote; index++)
    {
        quote = data[index] < 0x20 || data[index] > 0x7e ||
                data[index] == '"' || data[index] == '\\';
    }
    return quote
        ? output_quoted(output, data, size)
        : output_bytes(output, (const char *)data, size);
}

static unsigned int read_u16(const unsigned char *data)
{
    return ((unsigned int)data[0] << 8) | (unsigned int)data[1];
}

static unsigned long read_u32(const unsigned char *data)
{
    return ((unsigned long)data[0] << 24) |
           ((unsigned long)data[1] << 16) |
           ((unsigned long)data[2] << 8) |
           (unsigned long)data[3];
}

static int signed_byte(unsigned char value)
{
    return value < 128 ? (int)value : (int)value - 256;
}

static size_t signed_magnitude(unsigned char value)
{
    int signed_value = signed_byte(value);
    return (size_t)(signed_value < 0 ? -signed_value : signed_value);
}

static size_t action_size(const unsigned char *data,
                          size_t size,
                          size_t position)
{
    size_t operand_size;

    switch (data[position])
    {
        case ACT_END:
        case ACT_OR:
        case ACT_ISASCII:
        case ACT_MACROCLASS:
            return 1;
        case ACT_MATCH:
            if (size - position < 4)
            {
                return 0;
            }
            operand_size = 3 + signed_magnitude(data[position + 3]);
            break;
        case ACT_SEARCH:
        case ACT_SEARCHSKIPSPACES:
            if (size - position < 2)
            {
                return 0;
            }
            operand_size = 1 + signed_magnitude(data[position + 1]);
            break;
        case ACT_FILESIZE:
            operand_size = 4;
            break;
        case ACT_NAMEPATTERN:
            operand_size = 0;
            while (position + 1 + operand_size < size &&
                   data[position + 1 + operand_size] != 0)
            {
                operand_size++;
            }
            if (position + 1 + operand_size >= size)
            {
                return 0;
            }
            operand_size++;
            break;
        case ACT_PROTECTION:
            operand_size = 8;
            break;
        default:
            return 0;
    }
    return operand_size <= size - position - 1 ? operand_size + 1 : 0;
}

static DeficonsIniStatus validate_database(
    const DeficonsDatabase *database,
    DeficonsIniError *error_out)
{
    size_t expected_offset = 0;
    size_t index;

    if (database == NULL ||
        database->validation_cookie != DEFICONS_DATABASE_COOKIE ||
        database->raw_data == NULL || database->raw_size < 36 ||
        database->payload_offset > database->raw_size ||
        database->payload_size > database->raw_size -
                                  database->payload_offset ||
        database->type_count > DEFICONS_MAX_TYPES ||
        (database->type_count != 0 && database->types == NULL) ||
        (database->type_count != 0 && database->records == NULL) ||
        database->payload_offset < 4 ||
        database->hunk_size_field_offset >
            database->payload_offset - 4 ||
        database->hunk_data_size_field_offset >
            database->payload_offset - 4 ||
        (database->hunk_kind != HUNK_DATA &&
         database->hunk_kind != HUNK_CODE) ||
        database->payload_offset + database->payload_size + 4 !=
            database->raw_size ||
        database->payload_size % 4 != 0 ||
        read_u32(database->raw_data + database->raw_size - 4) != HUNK_END)
    {
        output_set_error(error_out, DEFICONS_INI_INVALID_DATABASE, 0, 0);
        return DEFICONS_INI_INVALID_DATABASE;
    }
    if (read_u32(database->raw_data +
                 database->hunk_size_field_offset) !=
            database->payload_size / 4 ||
        read_u32(database->raw_data +
                 database->hunk_data_size_field_offset) !=
            database->payload_size / 4)
    {
        output_set_error(error_out, DEFICONS_INI_INVALID_DATABASE,
                         database->payload_offset, 0);
        return DEFICONS_INI_INVALID_DATABASE;
    }
    for (index = 0; index < database->type_count; index++)
    {
        const DeficonsRawRecord *record = &database->records[index];
        const DeficonType *type = &database->types[index];
        const unsigned char *record_data;
        size_t name_length = strlen(type->type_name);
        size_t position;
        size_t transition;
        int ended = 0;

        if (record->payload_offset != expected_offset ||
            record->record_size <= name_length + 1 ||
            record->record_size > database->payload_size -
                                   expected_offset ||
            record->transition_size > database->payload_size -
                                      expected_offset -
                                      record->record_size)
        {
            output_set_error(error_out, DEFICONS_INI_INVALID_DATABASE,
                             expected_offset, (unsigned long)index);
            return DEFICONS_INI_INVALID_DATABASE;
        }
        record_data = database->raw_data + database->payload_offset +
                      record->payload_offset;
        if (memcmp(record_data, type->type_name, name_length) != 0 ||
            record_data[name_length] != 0)
        {
            output_set_error(error_out, DEFICONS_INI_INVALID_DATABASE,
                             record->payload_offset,
                             (unsigned long)index);
            return DEFICONS_INI_INVALID_DATABASE;
        }
        position = name_length + 1;
        while (position < record->record_size)
        {
            size_t size = action_size(record_data,
                                      record->record_size, position);
            if (size == 0)
            {
                output_set_error(error_out,
                                 DEFICONS_INI_INVALID_DATABASE,
                                 database->payload_offset +
                                     record->payload_offset + position,
                                 record_data[position]);
                return DEFICONS_INI_INVALID_DATABASE;
            }
            position += size;
            if (record_data[position - size] == ACT_END)
            {
                ended = 1;
                break;
            }
        }
        if (!ended || position != record->record_size)
        {
            output_set_error(error_out, DEFICONS_INI_INVALID_DATABASE,
                             database->payload_offset +
                                 record->payload_offset + position,
                             (unsigned long)index);
            return DEFICONS_INI_INVALID_DATABASE;
        }
        for (transition = 0;
             transition < record->transition_size;
             transition++)
        {
            unsigned char control =
                record_data[record->record_size + transition];
            if (control != 1 && control != 2)
            {
                output_set_error(error_out,
                                 DEFICONS_INI_INVALID_DATABASE,
                                 database->payload_offset +
                                     record->payload_offset +
                                     record->record_size + transition,
                                 control);
                return DEFICONS_INI_INVALID_DATABASE;
            }
        }
        expected_offset += record->record_size + record->transition_size;
    }
    if (expected_offset >= database->payload_size ||
        database->raw_data[
            database->payload_offset + expected_offset] != 0)
    {
        output_set_error(error_out, DEFICONS_INI_INVALID_DATABASE,
                         expected_offset, 0);
        return DEFICONS_INI_INVALID_DATABASE;
    }
    for (index = expected_offset + 1;
         index < database->payload_size; index++)
    {
        if (database->raw_data[database->payload_offset + index] != 0)
        {
            output_set_error(error_out, DEFICONS_INI_INVALID_DATABASE,
                             database->payload_offset + index, 0);
            return DEFICONS_INI_INVALID_DATABASE;
        }
    }
    return DEFICONS_INI_OK;
}

static const char *action_name(unsigned char opcode)
{
    switch (opcode)
    {
        case ACT_END: return "END";
        case ACT_MATCH: return "MATCH";
        case ACT_SEARCH: return "SEARCH";
        case ACT_SEARCHSKIPSPACES: return "SEARCHSKIPSPACES";
        case ACT_FILESIZE: return "FILESIZE";
        case ACT_NAMEPATTERN: return "NAMEPATTERN";
        case ACT_PROTECTION: return "PROTECTION";
        case ACT_OR: return "OR";
        case ACT_ISASCII: return "ISASCII";
        case ACT_MACROCLASS: return "MACROCLASS";
        default: return NULL;
    }
}

static int output_rule(IniOutput *output,
                       unsigned long rule_number,
                       const unsigned char *record,
                       size_t position)
{
    unsigned char opcode = record[position];
    const unsigned char *operands = record + position + 1;
    const char *name = action_name(opcode);

    if (name == NULL ||
        !output_text(output, "Rule") ||
        !output_unsigned(output, rule_number) ||
        !output_text(output, "=") ||
        !output_text(output, name))
    {
        return 0;
    }
    switch (opcode)
    {
        case ACT_MATCH:
            if (!output_text(output, ",") ||
                !output_unsigned(output, read_u16(operands)) ||
                !output_text(output, ",") ||
                !output_signed(output, signed_byte(operands[2])) ||
                !output_text(output, ",") ||
                !output_hex(output, operands + 3,
                            signed_magnitude(operands[2])))
            {
                return 0;
            }
            break;
        case ACT_SEARCH:
        case ACT_SEARCHSKIPSPACES:
            if (!output_text(output, ",") ||
                !output_signed(output, signed_byte(operands[0])) ||
                !output_text(output, ",") ||
                !output_hex(output, operands + 1,
                            signed_magnitude(operands[0])))
            {
                return 0;
            }
            break;
        case ACT_FILESIZE:
            if (!output_text(output, ",") ||
                !output_unsigned(output, read_u32(operands)))
            {
                return 0;
            }
            break;
        case ACT_NAMEPATTERN:
        {
            size_t pattern_size = strlen((const char *)operands);
            if (!output_text(output, ",") ||
                !output_quoted(output, operands, pattern_size))
            {
                return 0;
            }
            break;
        }
        case ACT_PROTECTION:
            if (!output_text(output, ",") ||
                !output_unsigned(output, read_u32(operands)) ||
                !output_text(output, ",") ||
                !output_unsigned(output, read_u32(operands + 4)))
            {
                return 0;
            }
            break;
        default:
            break;
    }
    return output_text(output, "\n");
}

static int output_type(IniOutput *output,
                       const DeficonsDatabase *database,
                       size_t index,
                       int database_scope)
{
    const DeficonType *type = &database->types[index];
    const DeficonsRawRecord *record = &database->records[index];
    const unsigned char *record_data =
        database->raw_data + database->payload_offset +
        record->payload_offset;
    size_t position = strlen(type->type_name) + 1;
    unsigned long rule_number = 1;

    if (!output_text(output, "[Type]\n"))
    {
        return 0;
    }
    if (database_scope &&
        (!output_text(output, "Index=") ||
         !output_unsigned(output, (unsigned long)index + 1UL) ||
         !output_text(output, "\n")))
    {
        return 0;
    }
    if (!output_text(output, "Name=") ||
        !output_name_value(output,
                           (const unsigned char *)type->type_name,
                           strlen(type->type_name)) ||
        !output_text(output, "\nParent="))
    {
        return 0;
    }
    if (type->parent_index >= 0 &&
        !output_name_value(
            output,
            (const unsigned char *)database->types[
                type->parent_index].type_name,
            strlen(database->types[type->parent_index].type_name)))
    {
        return 0;
    }
    if (!output_text(output, "\n\n[Rules]\n"))
    {
        return 0;
    }
    while (position < record->record_size)
    {
        size_t size = action_size(record_data,
                                  record->record_size, position);
        if (size == 0 ||
            !output_rule(output, rule_number,
                         record_data, position))
        {
            return 0;
        }
        if (record_data[position] == ACT_END)
        {
            break;
        }
        position += size;
        rule_number++;
    }
    return 1;
}

DeficonsIniStatus deficons_ini_export(
    const DeficonsDatabase *database,
    const DeficonsIniWriter *writer,
    DeficonsIniError *error_out)
{
    IniOutput output;
    DeficonsIniStatus status;
    size_t index;

    output_set_error(error_out, DEFICONS_INI_OK, 0, 0);
    if (writer == NULL || writer->write == NULL)
    {
        output_set_error(error_out, DEFICONS_INI_INVALID_ARGUMENT, 0, 0);
        return DEFICONS_INI_INVALID_ARGUMENT;
    }
    status = validate_database(database, error_out);
    if (status != DEFICONS_INI_OK)
    {
        return status;
    }
    memset(&output, 0, sizeof(output));
    output.writer = *writer;
    if (!output_text(&output, "[DefIcons]\nVersion=1\nScope=Database\n"
                             "TypeCount=") ||
        !output_unsigned(&output, (unsigned long)database->type_count) ||
        !output_text(&output, "\n"))
    {
        output_set_error(error_out, output.status, 0, 0);
        return output.status;
    }
    for (index = 0; index < database->type_count; index++)
    {
        if (!output_text(&output, "\n") ||
            !output_type(&output, database, index, 1))
        {
            output_set_error(error_out, output.status, index, 0);
            return output.status;
        }
    }
    return DEFICONS_INI_OK;
}

DeficonsIniStatus deficons_ini_export_type(
    const DeficonsDatabase *database,
    size_t type_index,
    const DeficonsIniWriter *writer,
    DeficonsIniError *error_out)
{
    IniOutput output;
    DeficonsIniStatus status;

    output_set_error(error_out, DEFICONS_INI_OK, 0, 0);
    if (database == NULL || writer == NULL || writer->write == NULL ||
        type_index >= database->type_count)
    {
        output_set_error(error_out, DEFICONS_INI_INVALID_ARGUMENT, 0, 0);
        return DEFICONS_INI_INVALID_ARGUMENT;
    }
    status = validate_database(database, error_out);
    if (status != DEFICONS_INI_OK)
    {
        return status;
    }
    memset(&output, 0, sizeof(output));
    output.writer = *writer;
    if (!output_text(&output, "[DefIcons]\nVersion=1\nScope=Type\n\n") ||
        !output_type(&output, database, type_index, 0))
    {
        output_set_error(error_out, output.status, type_index, 0);
        return output.status;
    }
    return DEFICONS_INI_OK;
}

const char *deficons_ini_status_message(DeficonsIniStatus status)
{
    switch (status)
    {
        case DEFICONS_INI_OK:
            return "success";
        case DEFICONS_INI_INVALID_ARGUMENT:
            return "invalid INI argument";
        case DEFICONS_INI_SYNTAX:
            return "malformed INI syntax";
        case DEFICONS_INI_LIMIT_EXCEEDED:
            return "INI input exceeds a supported limit";
        case DEFICONS_INI_SCHEMA:
            return "INI does not match the DefIcons definition schema";
        case DEFICONS_INI_DUPLICATE_PROPERTY:
            return "duplicate INI property";
        case DEFICONS_INI_VALIDATION:
            return "invalid DefIcons recognition definition";
        case DEFICONS_INI_OUT_OF_MEMORY:
            return "insufficient memory while processing INI";
        case DEFICONS_INI_INVALID_DATABASE:
            return "invalid parsed DefIcons database";
        case DEFICONS_INI_OUTPUT_ERROR:
            return "INI output write failure";
        default:
            return "unknown INI error";
    }
}
