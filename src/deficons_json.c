#include "deficons_json.h"

#include <stdio.h>
#include <string.h>

#define HUNK_CODE 0x000003e9UL
#define HUNK_DATA 0x000003eaUL
#define HUNK_END 0x000003f2UL

#define ACT_MATCH 1
#define ACT_SEARCH 2
#define ACT_SEARCHSKIPSPACES 3
#define ACT_FILESIZE 4
#define ACT_NAMEPATTERN 5
#define ACT_PROTECTION 6
#define ACT_OR 7
#define ACT_ISASCII 8
#define ACT_MACROCLASS 20
#define ACT_END 0

typedef struct JsonOutput {
    DeficonsJsonWriter writer;
    DeficonsJsonStatus status;
} JsonOutput;

static void set_error(DeficonsJsonError *error,
                      DeficonsJsonStatus status,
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

static int output_bytes(JsonOutput *output, const char *data, size_t size)
{
    if (output->status != DEFICONS_JSON_OK)
    {
        return 0;
    }
    if (!output->writer.write(output->writer.context, data, size))
    {
        output->status = DEFICONS_JSON_OUTPUT_ERROR;
        return 0;
    }
    return 1;
}

static int output_text(JsonOutput *output, const char *text)
{
    return output_bytes(output, text, strlen(text));
}

static int output_unsigned(JsonOutput *output, unsigned long value)
{
    char buffer[32];
    char reversed[32];
    size_t size = 0;
    size_t index;

    do
    {
        reversed[size++] = (char)('0' + (value % 10));
        value /= 10;
    }
    while (value != 0);

    for (index = 0; index < size; index++)
    {
        buffer[index] = reversed[size - index - 1];
    }
    buffer[size] = '\0';
    return output_text(output, buffer);
}

static int output_size(JsonOutput *output, size_t value)
{
    return output_unsigned(output, (unsigned long)value);
}

static int output_signed(JsonOutput *output, int value)
{
    if (value < 0)
    {
        if (!output_text(output, "-"))
        {
            return 0;
        }
        value = -value;
    }
    return output_unsigned(output, (unsigned long)value);
}

static unsigned int hex_digit(unsigned char value)
{
    return value < 10 ? (unsigned int)('0' + value) :
                        (unsigned int)('A' + value - 10);
}

static int output_hex(JsonOutput *output,
                      const unsigned char *data,
                      size_t size)
{
    char pair[2];
    size_t index;

    for (index = 0; index < size; index++)
    {
        pair[0] = (char)hex_digit((unsigned char)(data[index] >> 4));
        pair[1] = (char)hex_digit((unsigned char)(data[index] & 15));
        if (!output_bytes(output, pair, sizeof(pair)))
        {
            return 0;
        }
    }
    return 1;
}

static int output_json_string_bytes(JsonOutput *output,
                                    const unsigned char *data,
                                    size_t size)
{
    static const char hex[] = "0123456789ABCDEF";
    size_t index;
    char escape[6];

    if (!output_text(output, "\""))
    {
        return 0;
    }
    for (index = 0; index < size; index++)
    {
        unsigned char character = data[index];
        const char *ordinary;
        size_t ordinary_size = 1;

        if (character == '"' || character == '\\')
        {
            escape[0] = '\\';
            escape[1] = (char)character;
            if (!output_bytes(output, escape, 2))
            {
                return 0;
            }
        }
        else if (character < 0x20 || character >= 0x7f)
        {
            escape[0] = '\\';
            escape[1] = 'u';
            escape[2] = '0';
            escape[3] = '0';
            escape[4] = hex[(character >> 4) & 15];
            escape[5] = hex[character & 15];
            if (!output_bytes(output, escape, sizeof(escape)))
            {
                return 0;
            }
        }
        else
        {
            ordinary = (const char *)&data[index];
            if (!output_bytes(output, ordinary, ordinary_size))
            {
                return 0;
            }
        }
    }
    return output_text(output, "\"");
}

static int output_json_string(JsonOutput *output, const char *text)
{
    return output_json_string_bytes(output,
                                    (const unsigned char *)text,
                                    strlen(text));
}

static unsigned long read_u32(const unsigned char *data)
{
    return ((unsigned long)data[0] << 24) |
           ((unsigned long)data[1] << 16) |
           ((unsigned long)data[2] << 8) |
           (unsigned long)data[3];
}

static unsigned int read_u16(const unsigned char *data)
{
    return ((unsigned int)data[0] << 8) | (unsigned int)data[1];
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
                          size_t position,
                          DeficonsJsonError *error_out)
{
    unsigned char opcode = data[position];
    size_t operand_size;

    switch (opcode)
    {
        case ACT_END:
        case ACT_OR:
        case ACT_ISASCII:
        case ACT_MACROCLASS:
            return 1;
        case ACT_MATCH:
            if (size - position < 4)
            {
                set_error(error_out, DEFICONS_JSON_INVALID_DATABASE,
                          position, opcode);
                return 0;
            }
            operand_size = 3 + signed_magnitude(data[position + 3]);
            break;
        case ACT_SEARCH:
        case ACT_SEARCHSKIPSPACES:
            if (size - position < 2)
            {
                set_error(error_out, DEFICONS_JSON_INVALID_DATABASE,
                          position, opcode);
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
                set_error(error_out, DEFICONS_JSON_INVALID_DATABASE,
                          position, opcode);
                return 0;
            }
            operand_size++;
            break;
        case ACT_PROTECTION:
            operand_size = 8;
            break;
        default:
            set_error(error_out, DEFICONS_JSON_INVALID_DATABASE,
                      position, opcode);
            return 0;
    }

    if (operand_size > size - position - 1)
    {
        set_error(error_out, DEFICONS_JSON_INVALID_DATABASE,
                  position, opcode);
        return 0;
    }
    return operand_size + 1;
}

static const char *action_name(unsigned char opcode)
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
            return "UNKNOWN";
    }
}

static DeficonsJsonStatus validate_database(
    const DeficonsDatabase *database,
    DeficonsJsonError *error_out)
{
    size_t expected_offset = 0;
    size_t index;

    if (database == NULL ||
        database->validation_cookie != DEFICONS_DATABASE_COOKIE ||
        database->raw_data == NULL ||
        database->raw_size < 36 ||
        database->payload_offset > database->raw_size ||
        database->payload_size > database->raw_size -
                                  database->payload_offset ||
        database->type_count > DEFICONS_MAX_TYPES ||
        (database->type_count != 0 && database->types == NULL) ||
        (database->type_count != 0 && database->records == NULL) ||
        database->payload_offset < 4 ||
        database->hunk_size_field_offset > database->payload_offset - 4 ||
        database->hunk_data_size_field_offset >
            database->payload_offset - 4 ||
        (database->hunk_kind != HUNK_DATA &&
         database->hunk_kind != HUNK_CODE) ||
        database->payload_offset + database->payload_size + 4 !=
            database->raw_size ||
        database->payload_size % 4 != 0 ||
        read_u32(database->raw_data + database->raw_size - 4) != HUNK_END)
    {
        set_error(error_out, DEFICONS_JSON_INVALID_DATABASE, 0, 0);
        return DEFICONS_JSON_INVALID_DATABASE;
    }
    if (read_u32(database->raw_data +
                 database->hunk_size_field_offset) !=
            database->payload_size / 4 ||
        read_u32(database->raw_data +
                 database->hunk_data_size_field_offset) !=
            database->payload_size / 4)
    {
        set_error(error_out, DEFICONS_JSON_INVALID_DATABASE,
                  database->payload_offset, 0);
        return DEFICONS_JSON_INVALID_DATABASE;
    }

    for (index = 0; index < database->type_count; index++)
    {
        const DeficonsRawRecord *record = &database->records[index];
        const DeficonType *type = &database->types[index];
        const unsigned char *record_data;
        size_t name_length;
        size_t position;
        size_t action_start;
        size_t transition_index;

        if (record->payload_offset != expected_offset ||
            record->record_size == 0 ||
            record->record_size > database->payload_size - expected_offset ||
            record->transition_size >
                database->payload_size - expected_offset -
                record->record_size ||
            (type->parent_index >= 0 &&
             ((size_t)type->parent_index >= index ||
              database->types[type->parent_index].generation + 1 !=
                  type->generation)) ||
            (type->parent_index < 0 && type->generation != 1))
        {
            set_error(error_out, DEFICONS_JSON_INVALID_DATABASE,
                      expected_offset, (unsigned long)index);
            return DEFICONS_JSON_INVALID_DATABASE;
        }

        record_data = database->raw_data + database->payload_offset +
                      record->payload_offset;
        name_length = 0;
        while (name_length < record->record_size &&
               record_data[name_length] != 0)
        {
            name_length++;
        }
        if (name_length >= record->record_size ||
            name_length != strlen(type->type_name) ||
            memcmp(record_data, type->type_name, name_length) != 0)
        {
            set_error(error_out, DEFICONS_JSON_INVALID_DATABASE,
                      record->payload_offset, (unsigned long)index);
            return DEFICONS_JSON_INVALID_DATABASE;
        }

        position = name_length + 1;
        action_start = position;
        while (position < record->record_size)
        {
            size_t size = action_size(record_data, record->record_size,
                                      position, error_out);
            if (size == 0)
            {
                if (error_out != NULL)
                {
                    error_out->offset += database->payload_offset +
                                         record->payload_offset;
                }
                return DEFICONS_JSON_INVALID_DATABASE;
            }
            position += size;
            if (record_data[action_start] == ACT_END)
            {
                break;
            }
            action_start = position;
        }
        if (position != record->record_size ||
            action_start >= record->record_size ||
            record_data[action_start] != ACT_END)
        {
            set_error(error_out, DEFICONS_JSON_INVALID_DATABASE,
                      database->payload_offset + record->payload_offset +
                          action_start,
                      (unsigned long)index);
            return DEFICONS_JSON_INVALID_DATABASE;
        }

        for (transition_index = 0;
             transition_index < record->transition_size;
             transition_index++)
        {
            unsigned char control =
                record_data[record->record_size + transition_index];
            if (control != 1 && control != 2)
            {
                set_error(error_out, DEFICONS_JSON_INVALID_DATABASE,
                          database->payload_offset +
                              record->payload_offset +
                              record->record_size + transition_index,
                          control);
                return DEFICONS_JSON_INVALID_DATABASE;
            }
        }
        expected_offset += record->record_size + record->transition_size;
    }

    if (expected_offset >= database->payload_size)
    {
        set_error(error_out, DEFICONS_JSON_INVALID_DATABASE,
                  expected_offset, 0);
        return DEFICONS_JSON_INVALID_DATABASE;
    }
    if (database->raw_data[database->payload_offset + expected_offset] != 0)
    {
        set_error(error_out, DEFICONS_JSON_INVALID_DATABASE,
                  database->payload_offset + expected_offset, 0);
        return DEFICONS_JSON_INVALID_DATABASE;
    }
    for (index = expected_offset + 1;
         index < database->payload_size;
         index++)
    {
        if (database->raw_data[database->payload_offset + index] != 0)
        {
            set_error(error_out, DEFICONS_JSON_INVALID_DATABASE,
                      database->payload_offset + index, 0);
            return DEFICONS_JSON_INVALID_DATABASE;
        }
    }
    return DEFICONS_JSON_OK;
}

static int output_action(JsonOutput *output,
                         const unsigned char *record_data,
                         size_t record_size,
                         size_t position,
                         size_t absolute_position,
                         int include_source_offset,
                         const char *indent)
{
    unsigned char opcode = record_data[position];
    size_t action_bytes = action_size(record_data, record_size,
                                      position, NULL);
    const unsigned char *operands = record_data + position + 1;
    size_t operand_size = action_bytes - 1;
    int length;
    size_t bytes_offset;

    if (!output_text(output, indent) ||
        !output_text(output, "{\n") ||
        !output_text(output, indent) ||
        !output_text(output, "  \"opcode\": ") ||
        !output_unsigned(output, opcode) ||
        !output_text(output, ",\n") ||
        !output_text(output, indent) ||
        !output_text(output, "  \"action\": ") ||
        !output_json_string(output, action_name(opcode)))
    {
        return 0;
    }
    if (include_source_offset &&
        (!output_text(output, ",\n") ||
         !output_text(output, indent) ||
         !output_text(output, "  \"binaryOffset\": ") ||
         !output_size(output, absolute_position)))
    {
        return 0;
    }
    if (!output_text(output, ",\n") ||
        !output_text(output, indent) ||
        !output_text(output, "  \"rawOperandsHex\": \"") ||
        !output_hex(output, operands, operand_size) ||
        !output_text(output, "\""))
    {
        return 0;
    }

    switch (opcode)
    {
        case ACT_MATCH:
            length = signed_byte(operands[2]);
            if (!output_text(output, ",\n") ||
                !output_text(output, indent) ||
                !output_text(output, "  \"offset\": ") ||
                !output_unsigned(output, read_u16(operands)) ||
                !output_text(output, ",\n") ||
                !output_text(output, indent) ||
                !output_text(output, "  \"length\": ") ||
                !output_signed(output, length) ||
                !output_text(output, ",\n") ||
                !output_text(output, indent) ||
                !output_text(output, "  \"bytesHex\": \"") ||
                !output_hex(output, operands + 3,
                            signed_magnitude(operands[2])) ||
                !output_text(output, "\""))
            {
                return 0;
            }
            break;
        case ACT_SEARCH:
        case ACT_SEARCHSKIPSPACES:
            length = signed_byte(operands[0]);
            if (!output_text(output, ",\n") ||
                !output_text(output, indent) ||
                !output_text(output, "  \"length\": ") ||
                !output_signed(output, length) ||
                !output_text(output, ",\n") ||
                !output_text(output, indent) ||
                !output_text(output, "  \"bytesHex\": \"") ||
                !output_hex(output, operands + 1,
                            signed_magnitude(operands[0])) ||
                !output_text(output, "\""))
            {
                return 0;
            }
            break;
        case ACT_FILESIZE:
            if (!output_text(output, ",\n") ||
                !output_text(output, indent) ||
                !output_text(output, "  \"value\": ") ||
                !output_unsigned(output, read_u32(operands)))
            {
                return 0;
            }
            break;
        case ACT_NAMEPATTERN:
            bytes_offset = 0;
            while (operands[bytes_offset] != 0)
            {
                bytes_offset++;
            }
            if (!output_text(output, ",\n") ||
                !output_text(output, indent) ||
                !output_text(output, "  \"pattern\": ") ||
                !output_json_string_bytes(output, operands, bytes_offset))
            {
                return 0;
            }
            break;
        case ACT_PROTECTION:
            if (!output_text(output, ",\n") ||
                !output_text(output, indent) ||
                !output_text(output, "  \"mask\": ") ||
                !output_unsigned(output, read_u32(operands)) ||
                !output_text(output, ",\n") ||
                !output_text(output, indent) ||
                !output_text(output, "  \"value\": ") ||
                !output_unsigned(output, read_u32(operands + 4)))
            {
                return 0;
            }
            break;
        default:
            break;
    }
    if (!output_text(output, "\n") ||
        !output_text(output, indent) ||
        !output_text(output, "}"))
    {
        return 0;
    }
    return 1;
}

static int output_type(JsonOutput *output,
                       const DeficonsDatabase *database,
                       size_t index)
{
    const DeficonType *type = &database->types[index];
    const DeficonsRawRecord *record = &database->records[index];
    const unsigned char *record_data =
        database->raw_data + database->payload_offset +
        record->payload_offset;
    size_t position = strlen(type->type_name) + 1;
    int first = 1;

    if (!output_text(output, "    {\n      \"name\": ") ||
        !output_json_string(output, type->type_name) ||
        !output_text(output, ",\n      \"parent\": "))
    {
        return 0;
    }
    if (type->parent_index < 0)
    {
        if (!output_text(output, "null") ||
            !output_text(output, ",\n      \"parentIndex\": null"))
        {
            return 0;
        }
    }
    else
    {
        if (!output_json_string(
                output, database->types[type->parent_index].type_name) ||
            !output_text(output, ",\n      \"parentIndex\": ") ||
            !output_size(output, (size_t)type->parent_index))
        {
            return 0;
        }
    }
    if (!output_text(output, ",\n      \"index\": ") ||
        !output_size(output, index) ||
        !output_text(output, ",\n      \"generation\": ") ||
        !output_unsigned(output, type->generation) ||
        !output_text(output, ",\n      \"hasChildren\": ") ||
        !output_text(output, type->has_children ? "true" : "false") ||
        !output_text(output, ",\n      \"binaryOffset\": ") ||
        !output_size(output, database->payload_offset +
                                  record->payload_offset) ||
        !output_text(output, ",\n      \"recordSize\": ") ||
        !output_size(output, record->record_size) ||
        !output_text(output, ",\n      \"transitionSize\": ") ||
        !output_size(output, record->transition_size) ||
        !output_text(output, ",\n      \"rawRecordHex\": \"") ||
        !output_hex(output, record_data, record->record_size) ||
        !output_text(output, "\",\n      \"hierarchyTransitionHex\": \"") ||
        !output_hex(output, record_data + record->record_size,
                    record->transition_size) ||
        !output_text(output, "\",\n      \"rules\": ["))
    {
        return 0;
    }

    while (position < record->record_size)
    {
        if (!first && !output_text(output, ","))
        {
            return 0;
        }
        if (!output_text(output, "\n") ||
            !output_action(output, record_data, record->record_size,
                           position,
                           database->payload_offset +
                               record->payload_offset + position,
                           1, "      "))
        {
            return 0;
        }
        if (record_data[position] == ACT_END)
        {
            break;
        }
        position += action_size(record_data, record->record_size,
                                position, NULL);
        first = 0;
    }
    return output_text(output, "\n      ]\n    }");
}

static int output_portable_type(JsonOutput *output,
                                const DeficonsDatabase *database,
                                size_t index)
{
    const DeficonType *type = &database->types[index];
    const DeficonsRawRecord *record = &database->records[index];
    const unsigned char *record_data =
        database->raw_data + database->payload_offset +
        record->payload_offset;
    size_t position = strlen(type->type_name) + 1;
    int first = 1;

    if (!output_text(output, "  \"type\": {\n    \"name\": ") ||
        !output_json_string(output, type->type_name) ||
        !output_text(output, ",\n    \"parent\": "))
    {
        return 0;
    }
    if (type->parent_index < 0)
    {
        if (!output_text(output, "null"))
        {
            return 0;
        }
    }
    else if (!output_json_string(
                 output, database->types[type->parent_index].type_name))
    {
        return 0;
    }
    if (!output_text(output, ",\n    \"rules\": ["))
    {
        return 0;
    }

    while (position < record->record_size)
    {
        if (!first && !output_text(output, ","))
        {
            return 0;
        }
        if (!output_text(output, "\n") ||
            !output_action(output, record_data, record->record_size,
                           position, 0, 0, "      "))
        {
            return 0;
        }
        if (record_data[position] == ACT_END)
        {
            break;
        }
        position += action_size(record_data, record->record_size,
                                position, NULL);
        first = 0;
    }
    return output_text(output, "\n    ]\n  }");
}

DeficonsJsonStatus deficons_json_export(
    const DeficonsDatabase *database,
    const DeficonsJsonWriter *writer,
    DeficonsJsonError *error_out)
{
    JsonOutput output;
    DeficonsJsonStatus status;
    size_t index;

    set_error(error_out, DEFICONS_JSON_OK, 0, 0);
    if (database == NULL || writer == NULL || writer->write == NULL)
    {
        set_error(error_out, DEFICONS_JSON_INVALID_ARGUMENT, 0, 0);
        return DEFICONS_JSON_INVALID_ARGUMENT;
    }
    status = validate_database(database, error_out);
    if (status != DEFICONS_JSON_OK)
    {
        return status;
    }

    memset(&output, 0, sizeof(output));
    output.writer = *writer;
    if (!output_text(&output, "{\n  \"schemaVersion\": 1,\n") ||
        !output_text(&output, "  \"format\": \"DefIcons\",\n") ||
        !output_text(&output, "  \"database\": {\n    \"typeCount\": ") ||
        !output_size(&output, database->type_count) ||
        !output_text(&output, ",\n    \"hunkType\": ") ||
        !output_json_string(
            &output,
            database->hunk_kind == HUNK_DATA ? "HUNK_DATA" : "HUNK_CODE") ||
        !output_text(&output, ",\n    \"sourceSize\": ") ||
        !output_size(&output, database->raw_size) ||
        !output_text(&output, ",\n    \"payloadOffset\": ") ||
        !output_size(&output, database->payload_offset) ||
        !output_text(&output, ",\n    \"payloadSize\": ") ||
        !output_size(&output, database->payload_size) ||
        !output_text(&output, "\n  },\n  \"types\": ["))
    {
        set_error(error_out, DEFICONS_JSON_OUTPUT_ERROR, 0, 0);
        return DEFICONS_JSON_OUTPUT_ERROR;
    }

    for (index = 0; index < database->type_count; index++)
    {
        if (index != 0 && !output_text(&output, ","))
        {
            set_error(error_out, DEFICONS_JSON_OUTPUT_ERROR, index, 0);
            return DEFICONS_JSON_OUTPUT_ERROR;
        }
        if (!output_text(&output, "\n") ||
            !output_type(&output, database, index))
        {
            set_error(error_out, DEFICONS_JSON_OUTPUT_ERROR, index, 0);
            return DEFICONS_JSON_OUTPUT_ERROR;
        }
    }
    if (!output_text(&output, "\n  ]\n}\n"))
    {
        set_error(error_out, DEFICONS_JSON_OUTPUT_ERROR, index, 0);
        return DEFICONS_JSON_OUTPUT_ERROR;
    }
    return DEFICONS_JSON_OK;
}

DeficonsJsonStatus deficons_json_export_type(
    const DeficonsDatabase *database,
    size_t type_index,
    const DeficonsJsonWriter *writer,
    DeficonsJsonError *error_out)
{
    JsonOutput output;
    DeficonsJsonStatus status;

    set_error(error_out, DEFICONS_JSON_OK, 0, 0);
    if (database == NULL || writer == NULL || writer->write == NULL ||
        type_index >= database->type_count)
    {
        set_error(error_out, DEFICONS_JSON_INVALID_ARGUMENT, 0, 0);
        return DEFICONS_JSON_INVALID_ARGUMENT;
    }
    status = validate_database(database, error_out);
    if (status != DEFICONS_JSON_OK)
    {
        return status;
    }

    memset(&output, 0, sizeof(output));
    output.writer = *writer;
    if (!output_text(&output, "{\n  \"schemaVersion\": 1,\n") ||
        !output_text(&output, "  \"format\": \"DefIconsType\",\n") ||
        !output_portable_type(&output, database, type_index) ||
        !output_text(&output, "\n}\n"))
    {
        set_error(error_out, DEFICONS_JSON_OUTPUT_ERROR, type_index, 0);
        return DEFICONS_JSON_OUTPUT_ERROR;
    }
    return DEFICONS_JSON_OK;
}

const char *deficons_json_status_message(DeficonsJsonStatus status)
{
    switch (status)
    {
        case DEFICONS_JSON_OK:
            return "success";
        case DEFICONS_JSON_INVALID_ARGUMENT:
            return "invalid JSON exporter argument";
        case DEFICONS_JSON_INVALID_DATABASE:
            return "invalid parsed DefIcons database";
        case DEFICONS_JSON_OUTPUT_ERROR:
            return "JSON output write failure";
        default:
            return "unknown JSON exporter error";
    }
}
