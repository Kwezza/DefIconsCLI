#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_TYPES 512
#define MAX_NAME 256
#define MAX_PATH 2048
#define PAYLOAD_OFFSET 32

#define HUNK_HEADER 0x000003f3UL
#define HUNK_DATA 0x000003eaUL
#define HUNK_END 0x000003f2UL

typedef struct Buffer {
    unsigned char *data;
    size_t size;
} Buffer;

typedef struct TypeNode {
    char name[MAX_NAME];
    char path[MAX_PATH];
    int parent;
    unsigned int generation;
    size_t record_offset;
    size_t record_size;
    size_t transition_size;
} TypeNode;

typedef struct ActionInfo {
    unsigned int opcode;
    size_t absolute_offset;
    size_t payload_offset;
    size_t action_index;
    size_t operand_offset;
    size_t operand_size;
    size_t raw_data_offset;
    size_t raw_data_size;
    int encoded_length;
    unsigned int encoded_byte;
    unsigned int match_offset;
    unsigned char has_length;
    unsigned char has_match_offset;
} ActionInfo;

typedef struct FixtureStats {
    size_t type_count;
    size_t variable_action_count;
    size_t maximum_raw_operand;
    size_t maximum_escaped;
    size_t maximum_description;
} FixtureStats;

typedef struct GeneratedVariant {
    const char *id;
    const char *name;
    const char *purpose;
    unsigned int match_offset;
    const unsigned char *data;
    size_t size;
} GeneratedVariant;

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

static void write_u32_for_test(unsigned char *data, unsigned long value)
{
    data[0] = (unsigned char)(value >> 24);
    data[1] = (unsigned char)(value >> 16);
    data[2] = (unsigned char)(value >> 8);
    data[3] = (unsigned char)value;
}

static int signed_byte(unsigned char value)
{
    return value < 128 ? (int)value : (int)value - 256;
}

static const char *action_name(unsigned int opcode)
{
    static const char *const names[] = {
        "END", "MATCH", "SEARCH", "SEARCHSKIPSPACES", "FILESIZE",
        "NAMEPATTERN", "PROTECTION", "OR", "ISASCII", NULL
    };

    if (opcode < 9)
    {
        return names[opcode];
    }
    switch (opcode)
    {
        case 10: return "DOSDEVICE";
        case 11: return "DEVICENAME";
        case 12: return "CONTENTS";
        case 13: return "MINFILESIZE";
        case 14: return "DOSTYPE";
        case 20: return "MACROCLASS";
        default: return "UNKNOWN";
    }
}

static int read_file(const char *path, Buffer *buffer)
{
    FILE *file = fopen(path, "rb");
    long length;

    memset(buffer, 0, sizeof(*buffer));
    if (file == NULL || fseek(file, 0, SEEK_END) != 0 ||
        (length = ftell(file)) <= 0 ||
        fseek(file, 0, SEEK_SET) != 0)
    {
        if (file != NULL)
        {
            fclose(file);
        }
        return 0;
    }
    buffer->data = (unsigned char *)malloc((size_t)length);
    if (buffer->data == NULL)
    {
        fclose(file);
        return 0;
    }
    if (fread(buffer->data, 1, (size_t)length, file) != (size_t)length ||
        fclose(file) != 0)
    {
        free(buffer->data);
        memset(buffer, 0, sizeof(*buffer));
        return 0;
    }
    buffer->size = (size_t)length;
    return 1;
}

static size_t decode_action(const unsigned char *record,
                            size_t record_size,
                            size_t position,
                            ActionInfo *action)
{
    unsigned int opcode = record[position];
    size_t operand_size;
    int encoded_length;

    memset(action, 0, sizeof(*action));
    action->opcode = opcode;
    action->operand_offset = position + 1;
    switch (opcode)
    {
        case 0:
        case 7:
        case 8:
        case 20:
            return 1;
        case 1:
            if (record_size - position < 4)
            {
                return 0;
            }
            action->has_length = 1;
            action->has_match_offset = 1;
            action->encoded_byte = record[position + 3];
            action->encoded_length = encoded_length =
                signed_byte(record[position + 3]);
            action->match_offset = read_u16(record + position + 1);
            action->raw_data_offset = position + 4;
            action->raw_data_size =
                (size_t)(encoded_length < 0 ? -encoded_length :
                                                encoded_length);
            operand_size = 3 + action->raw_data_size;
            break;
        case 2:
        case 3:
        case 14:
            if (record_size - position < 2)
            {
                return 0;
            }
            action->has_length = 1;
            action->encoded_byte = record[position + 1];
            action->encoded_length = encoded_length =
                signed_byte(record[position + 1]);
            action->raw_data_offset = position + 2;
            action->raw_data_size =
                (size_t)(encoded_length < 0 ? -encoded_length :
                                                encoded_length);
            operand_size = 1 + action->raw_data_size;
            break;
        case 4:
        case 13:
            operand_size = 4;
            action->raw_data_offset = position + 1;
            action->raw_data_size = 4;
            break;
        case 5:
        case 10:
        case 11:
        case 12:
            operand_size = 0;
            while (position + 1 + operand_size < record_size &&
                   record[position + 1 + operand_size] != 0)
            {
                operand_size++;
            }
            if (position + 1 + operand_size >= record_size)
            {
                return 0;
            }
            action->raw_data_offset = position + 1;
            action->raw_data_size = operand_size;
            operand_size++;
            break;
        case 6:
            operand_size = 8;
            action->raw_data_offset = position + 1;
            action->raw_data_size = 8;
            break;
        default:
            return 0;
    }
    action->operand_size = operand_size;
    if (operand_size > record_size - position - 1)
    {
        return 0;
    }
    return operand_size + 1;
}

static int is_variable_action(unsigned int opcode)
{
    return opcode == 1 || opcode == 2 || opcode == 3 ||
           opcode == 5 || opcode == 10 || opcode == 11 ||
           opcode == 12 || opcode == 14;
}

static size_t escaped_length(const unsigned char *data, size_t size)
{
    size_t index;
    size_t length = 0;

    for (index = 0; index < size; index++)
    {
        if (data[index] == '"' || data[index] == '\\')
        {
            length += 2;
        }
        else if (data[index] < 0x20 || data[index] >= 0x7f)
        {
            length += 4;
        }
        else
        {
            length++;
        }
    }
    return length;
}

static void write_json_string(const unsigned char *data, size_t size)
{
    size_t index;

    putchar('"');
    for (index = 0; index < size; index++)
    {
        unsigned char byte = data[index];
        if (byte == '"' || byte == '\\')
        {
            printf("\\%c", (int)byte);
        }
        else if (byte < 0x20 || byte >= 0x7f)
        {
            printf("\\u00%02X", (unsigned int)byte);
        }
        else
        {
            putchar((int)byte);
        }
    }
    putchar('"');
}

static void write_escape_hex(const unsigned char *data, size_t size)
{
    size_t index;

    for (index = 0; index < size; index++)
    {
        printf("%02X", (unsigned int)data[index]);
    }
}

static void write_display_escape(const unsigned char *data, size_t size)
{
    size_t index;

    for (index = 0; index < size; index++)
    {
        unsigned char byte = data[index];
        if (byte == '"')
        {
            printf("\\\\\\\"");
        }
        else if (byte == '\\')
        {
            printf("\\\\\\\\");
        }
        else if (byte < 0x20 || byte >= 0x7f)
        {
            printf("\\\\x%02X", (unsigned int)byte);
        }
        else
        {
            putchar((int)byte);
        }
    }
}

static size_t description_length(const ActionInfo *action,
                                 size_t escaped_operand_length)
{
    unsigned int offset;
    size_t offset_digits = 1;

    switch (action->opcode)
    {
        case 1:
            offset = action->match_offset;
            while (offset >= 10)
            {
                offset /= 10;
                offset_digits++;
            }
            return strlen("Contains \"\" At Offset: ") +
                   escaped_operand_length + offset_digits;
        case 2:
            return strlen("Searches For \"\"") + escaped_operand_length;
        case 3:
            return strlen("Searches For \"\" (Skip Spaces)") +
                   escaped_operand_length;
        case 5:
            return strlen("Name Matches \"\"") + escaped_operand_length;
        case 10:
        case 11:
        case 12:
        case 14:
            return strlen(action_name(action->opcode)) +
                   strlen(": \"\"") + escaped_operand_length;
        default:
            return escaped_operand_length;
    }
}

static void write_action_json(const unsigned char *record,
                              const TypeNode *type,
                              const ActionInfo *action,
                              size_t type_index,
                              size_t *max_raw,
                              size_t *max_escaped,
                              size_t *max_description)
{
    const unsigned char *raw = record + action->raw_data_offset;
    size_t index;
    size_t null_count = 0;
    size_t non_printable_count = 0;
    size_t printable_count = 0;
    size_t escaped_count = 0;
    size_t escaped = escaped_length(raw, action->raw_data_size);
    size_t description = description_length(action, escaped);

    for (index = 0; index < action->raw_data_size; index++)
    {
        if (raw[index] == 0)
        {
            null_count++;
        }
        if (raw[index] < 0x20 || raw[index] >= 0x7f)
        {
            non_printable_count++;
        }
        else
        {
            printable_count++;
        }
        if (raw[index] == '"' || raw[index] == '\\' ||
            raw[index] < 0x20 || raw[index] >= 0x7f)
        {
            escaped_count++;
        }
    }
    if (action->raw_data_size > *max_raw)
    {
        *max_raw = action->raw_data_size;
    }
    if (escaped > *max_escaped)
    {
        *max_escaped = escaped;
    }
    if (description > *max_description)
    {
        *max_description = description;
    }

    printf("    {\"path\":");
    write_json_string((const unsigned char *)type->path,
                      strlen(type->path));
    printf(",\"name\":");
    write_json_string((const unsigned char *)type->name,
                      strlen(type->name));
    printf(",\"typeIndex\":%lu,\"generation\":%u,\"actionIndex\":%lu,"
           "\"opcode\":%u,\"action\":\"%s\",\"absoluteOffset\":%lu,"
           "\"payloadOffset\":%lu,\"recordOffset\":%lu,"
           "\"rawOperandLength\":%lu,\"operandLength\":%lu,",
           (unsigned long)type_index,
           type->generation,
           (unsigned long)action->action_index, action->opcode,
           action_name(action->opcode),
           (unsigned long)action->absolute_offset,
           (unsigned long)action->payload_offset,
           (unsigned long)type->record_offset,
           (unsigned long)action->raw_data_size,
           (unsigned long)action->operand_size);
    if (action->has_length)
    {
        printf("\"encodedLengthByte\":%u,\"encodedLength\":%d,"
               "\"encodedLengthHex\":\"%02X\",",
               action->encoded_byte, action->encoded_length,
               action->encoded_byte);
    }
    else
    {
        printf("\"encodedLengthByte\":null,\"encodedLength\":null,"
               "\"encodedLengthHex\":null,");
    }
    if (action->has_match_offset)
    {
        printf("\"matchOffset\":%u,", action->match_offset);
    }
    else
    {
        printf("\"matchOffset\":null,");
    }
    printf("\"embeddedNulls\":%lu,\"nonPrintableBytes\":%lu,"
           "\"printableAsciiBytes\":%lu,\"charactersRequiringEscape\":%lu,"
           "\"escapedRepresentationLength\":%lu,"
           "\"escapedLengthIncludingNull\":%lu,"
           "\"quotedEscapedLength\":%lu,"
           "\"formattedDescriptionLength\":%lu,",
           (unsigned long)null_count,
           (unsigned long)non_printable_count,
           (unsigned long)printable_count,
           (unsigned long)escaped_count,
           (unsigned long)escaped,
           (unsigned long)(escaped + 1),
           (unsigned long)(escaped + 2),
           (unsigned long)description);
    printf("\"rawDataHex\":\"");
    write_escape_hex(raw, action->raw_data_size);
    printf("\",\"escapedDisplay\":\"");
    write_display_escape(raw, action->raw_data_size);
    printf("\",\"thresholds\":{");
    printf("\"raw16\":%s,\"raw32\":%s,\"raw64\":%s,\"raw80\":%s,"
           "\"raw128\":%s,\"raw256\":%s,"
           "\"escaped16\":%s,\"escaped32\":%s,\"escaped64\":%s,"
           "\"escaped80\":%s,\"escaped128\":%s,\"escaped256\":%s}}",
           action->raw_data_size > 16 ? "true" : "false",
           action->raw_data_size > 32 ? "true" : "false",
           action->raw_data_size > 64 ? "true" : "false",
           action->raw_data_size > 80 ? "true" : "false",
           action->raw_data_size > 128 ? "true" : "false",
           action->raw_data_size > 256 ? "true" : "false",
           escaped > 16 ? "true" : "false",
           escaped > 32 ? "true" : "false",
           escaped > 64 ? "true" : "false",
           escaped > 80 ? "true" : "false",
           escaped > 128 ? "true" : "false",
           escaped > 256 ? "true" : "false");
}

static void write_record_json(const unsigned char *record,
                              const TypeNode *types,
                              size_t type_index)
{
    const TypeNode *type = &types[type_index];
    size_t position = strlen(type->name) + 1;
    size_t action_count = 0;
    unsigned char macroclass = 0;
    int first = 1;

    printf("    {\"path\":");
    write_json_string((const unsigned char *)type->path,
                      strlen(type->path));
    printf(",\"name\":");
    write_json_string((const unsigned char *)type->name,
                      strlen(type->name));
    printf(",\"parentPath\":");
    if (type->parent < 0)
    {
        printf("null");
    }
    else
    {
        write_json_string(
            (const unsigned char *)types[type->parent].path,
            strlen(types[type->parent].path));
    }
    printf(",\"typeIndex\":%lu,\"generation\":%u,\"absoluteOffset\":%lu,"
           "\"payloadOffset\":%lu,\"recordSize\":%lu,"
           "\"transitionSize\":%lu,\"rawRecordHex\":\"",
           (unsigned long)type_index, type->generation,
           (unsigned long)(PAYLOAD_OFFSET + type->record_offset),
           (unsigned long)type->record_offset,
           (unsigned long)type->record_size,
           (unsigned long)type->transition_size);
    write_escape_hex(record, type->record_size);
    printf("\",\"hierarchyTransitionHex\":\"");
    write_escape_hex(record + type->record_size,
                     type->transition_size);
    printf("\",\"opcodes\":[");
    while (position < type->record_size)
    {
        ActionInfo action;
        size_t action_size =
            decode_action(record, type->record_size, position, &action);
        if (!first)
        {
            putchar(',');
        }
        first = 0;
        printf("%u", action.opcode);
        action_count++;
        if (action.opcode == 20)
        {
            macroclass = 1;
        }
        if (action.opcode == 0)
        {
            break;
        }
        position += action_size;
    }
    printf("],\"actionCount\":%lu,\"hasMacroclass\":%s}",
           (unsigned long)action_count,
           macroclass ? "true" : "false");
}

static int parse_fixture(const Buffer *buffer,
                         TypeNode *types,
                         FixtureStats *stats)
{
    const unsigned char *payload;
    size_t payload_size;
    size_t position = 0;
    size_t count = 0;
    int parent_for_next = -1;

    memset(stats, 0, sizeof(*stats));
    if (buffer->size < 36 ||
        read_u32(buffer->data) != HUNK_HEADER ||
        read_u32(buffer->data + 24) != HUNK_DATA ||
        read_u32(buffer->data + 28) != read_u32(buffer->data + 20) ||
        read_u32(buffer->data + buffer->size - 4) != HUNK_END)
    {
        return 0;
    }
    payload_size = (size_t)read_u32(buffer->data + 20) * 4;
    if (PAYLOAD_OFFSET + payload_size + 4 != buffer->size)
    {
        return 0;
    }
    payload = buffer->data + PAYLOAD_OFFSET;

    while (position < payload_size)
    {
        TypeNode *type;
        size_t name_size = 0;
        size_t action_position;
        size_t record_offset = position;

        if (payload[position] == 0)
        {
            position++;
            break;
        }
        if (count >= MAX_TYPES)
        {
            return 0;
        }
        type = &types[count];
        memset(type, 0, sizeof(*type));
        while (position < payload_size && payload[position] != 0)
        {
            unsigned char byte = payload[position++];
            if (byte < 0x20 || byte > 0x7e || name_size >= MAX_NAME - 1)
            {
                return 0;
            }
            type->name[name_size++] = (char)byte;
        }
        if (position >= payload_size || name_size == 0)
        {
            return 0;
        }
        type->name[name_size] = '\0';
        type->parent = parent_for_next;
        type->generation = parent_for_next < 0
            ? 1 : types[parent_for_next].generation + 1;
        type->record_offset = record_offset;
        if (parent_for_next < 0)
        {
            snprintf(type->path, sizeof(type->path), "%s", type->name);
        }
        else
        {
            size_t parent_size = strlen(types[parent_for_next].path);
            if (parent_size + 1 + name_size >= sizeof(type->path))
            {
                return 0;
            }
            memcpy(type->path, types[parent_for_next].path, parent_size);
            type->path[parent_size] = '/';
            memcpy(type->path + parent_size + 1, type->name,
                   name_size + 1);
        }
        position++;
        action_position = position;
        while (action_position < payload_size)
        {
            ActionInfo action;
            size_t action_size =
                decode_action(payload + record_offset,
                              payload_size - record_offset,
                              action_position - record_offset,
                              &action);
            if (action_size == 0)
            {
                return 0;
            }
            if (action.opcode == 0)
            {
                action_position += 1;
                break;
            }
            action_position += action_size;
            stats->variable_action_count +=
                is_variable_action(action.opcode) ? 1 : 0;
        }
        if (action_position > payload_size ||
            payload[action_position - 1] != 0)
        {
            return 0;
        }
        type->record_size = action_position - record_offset;
        position = action_position;
        while (position < payload_size &&
               (payload[position] == 1 || payload[position] == 2))
        {
            if (payload[position] == 1)
            {
                parent_for_next = (int)count;
                position++;
            }
            else
            {
                if (parent_for_next < 0)
                {
                    return 0;
                }
                parent_for_next = types[parent_for_next].parent;
                position++;
            }
        }
        type->transition_size = position - action_position;
        count++;
    }
    while (position < payload_size && payload[position] == 0)
    {
        position++;
    }
    if (position != payload_size)
    {
        return 0;
    }
    stats->type_count = count;
    return 1;
}

static void emit_fixture(const char *label, const char *path)
{
    Buffer buffer;
    TypeNode *types = (TypeNode *)malloc(MAX_TYPES * sizeof(TypeNode));
    FixtureStats stats;
    const unsigned char *payload;
    size_t type_index;
    int first = 1;

    if (types == NULL || !read_file(path, &buffer) ||
        !parse_fixture(&buffer, types, &stats))
    {
        fprintf(stderr, "FAIL parse %s\n", path);
        exit(1);
    }
    payload = buffer.data + PAYLOAD_OFFSET;
    printf("  {\"fixture\":\"%s\",\"path\":\"%s\",\"typeCount\":%lu,"
           "\"variableActionCount\":%lu,\"rules\":[\n",
           label, path, (unsigned long)stats.type_count,
           (unsigned long)stats.variable_action_count);
    for (type_index = 0; type_index < stats.type_count; type_index++)
    {
        const TypeNode *type = &types[type_index];
        size_t position = strlen(type->name) + 1;
        size_t action_index = 0;

        while (position < type->record_size)
        {
            ActionInfo action;
            size_t action_size =
                decode_action(payload + type->record_offset,
                              type->record_size, position, &action);
            if (action_size == 0)
            {
                fprintf(stderr, "FAIL action %s\n", type->path);
                exit(1);
            }
            if (action.opcode == 0)
            {
                break;
            }
            if (is_variable_action(action.opcode))
            {
                if (!first)
                {
                    printf(",\n");
                }
                first = 0;
                action.payload_offset =
                    type->record_offset + position;
                action.absolute_offset =
                    PAYLOAD_OFFSET + action.payload_offset;
                action.action_index = action_index;
                write_action_json(payload + type->record_offset,
                                  type, &action, type_index,
                                  &stats.maximum_raw_operand,
                                  &stats.maximum_escaped,
                                  &stats.maximum_description);
            }
            position += action_size;
            action_index++;
        }
    }
    printf("\n  ],\"maximumRawOperand\":%lu,"
           "\"maximumEscapedRepresentation\":%lu,"
           "\"maximumFormattedDescription\":%lu,\"records\":[\n",
           (unsigned long)stats.maximum_raw_operand,
           (unsigned long)stats.maximum_escaped,
           (unsigned long)stats.maximum_description);
    for (type_index = 0; type_index < stats.type_count; type_index++)
    {
        if (type_index != 0)
        {
            printf(",\n");
        }
        write_record_json(payload + types[type_index].record_offset,
                          types, type_index);
    }
    printf("\n  ]}");
    free(buffer.data);
    free(types);
}

static int test_lengths(void)
{
    static const unsigned char printable[] = {
        1, 0, 0, 5, 'A', 'B', 'C', 'D', 'E'
    };
    unsigned char binary[132];
    static const unsigned char truncated[] = { 1, 0, 8, 5, 'A' };
    ActionInfo action;

    if (decode_action(printable, sizeof(printable), 0, &action) !=
            sizeof(printable) ||
        action.encoded_length != 5 ||
        action.raw_data_size != 5 ||
        action.match_offset != 0)
    {
        return 0;
    }
    memset(binary, 0xa5, sizeof(binary));
    binary[0] = 1;
    binary[1] = 0;
    binary[2] = 8;
    binary[3] = 0x80;
    if (decode_action(binary, sizeof(binary), 0, &action) !=
            sizeof(binary) ||
        action.encoded_length != -128 ||
        action.raw_data_size != 128)
    {
        return 0;
    }
    if (decode_action(truncated, sizeof(truncated), 0, &action) != 0)
    {
        return 0;
    }
    return 1;
}

static int test_os41_evidence(const Buffer *buffer,
                              const TypeNode *types,
                              const FixtureStats *stats)
{
    static const unsigned char catalog[] = {
        'C', 'T', 'L', 'G', 'F', 'V', 'E', 'R', 0, 0, 0
    };
    static const unsigned char country[] = {
        'P','R','E','F','P','R','H','D',
        0,0,0,6,0,0,0,0,0,0,'C','T','R','Y',
        0,0,1,0xf8,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
    };
    const unsigned char *payload = buffer->data + PAYLOAD_OFFSET;
    ActionInfo catalog_action;
    ActionInfo country_action;
    const unsigned char *catalog_record = payload + types[3].record_offset;
    const unsigned char *country_record = payload + types[4].record_offset;
    size_t catalog_position = strlen(types[3].name) + 1;
    size_t country_position = strlen(types[4].name) + 1;

    return stats->type_count == 383 &&
           strcmp(types[2].path, "project/system") == 0 &&
           types[2].record_offset == 47 &&
           types[2].record_size == 9 &&
           types[2].transition_size == 1 &&
           strcmp(types[3].path, "project/system/catalog") == 0 &&
           types[3].record_offset == 57 &&
           types[3].record_size == 24 &&
           decode_action(catalog_record, types[3].record_size,
                         catalog_position, &catalog_action) != 0 &&
           catalog_action.match_offset == 8 &&
           catalog_action.encoded_length == 11 &&
           catalog_action.raw_data_size == sizeof(catalog) &&
           memcmp(catalog_record + catalog_action.raw_data_offset,
                  catalog, sizeof(catalog)) == 0 &&
           strcmp(types[4].path, "project/system/country") == 0 &&
           types[4].record_offset == 81 &&
           types[4].record_size == 55 &&
           decode_action(country_record, types[4].record_size,
                         country_position, &country_action) != 0 &&
           country_action.match_offset == 8 &&
           country_action.encoded_length == 42 &&
           country_action.raw_data_size == sizeof(country) &&
           memcmp(country_record + country_action.raw_data_offset,
                  country, sizeof(country)) == 0 &&
           escaped_length(country, sizeof(country)) == 132;
}

static int test_generated_fixtures(void)
{
    static const char *const files[] = {
        "A-short-printable", "B-short-null-rich",
        "C-long-printable", "D-long-null-rich",
        "E-exact-catalog", "F-exact-country",
        "G-country-length-printable",
        "H-similar-escaped-country",
        "I-escaped-032", "I-escaped-064",
        "I-escaped-080", "I-escaped-128"
    };
    size_t index;

    for (index = 0; index < sizeof(files) / sizeof(files[0]); index++)
    {
        char path[1024];
        Buffer buffer;
        TypeNode *types = (TypeNode *)malloc(MAX_TYPES * sizeof(TypeNode));
        FixtureStats stats;
        if (snprintf(path, sizeof(path),
                     "tests/generated/DefaultIconsCrashInvestigation/"
                     "%s.prefs", files[index]) < 0 ||
            types == NULL ||
            !read_file(path, &buffer) ||
            !parse_fixture(&buffer, types, &stats) ||
            stats.type_count != 125)
        {
            free(types);
            return 0;
        }
        free(buffer.data);
        free(types);
    }
    return 1;
}

static int generate_escalation_fixture(const char *path)
{
    static const char *const names[] = {
        "escape040", "escape050", "escape060", "escape070",
        "escape080", "escape090", "escape100", "escape110",
        "escape120", "escape130", "escape140"
    };
    Buffer source;
    TypeNode *types;
    FixtureStats stats;
    size_t logical_size;
    size_t insertion;
    size_t new_payload_size;
    size_t total_size;
    size_t record_total = 0;
    size_t index;
    unsigned char *records;
    unsigned char *output;
    size_t position = 0;
    FILE *file;

    types = (TypeNode *)malloc(MAX_TYPES * sizeof(TypeNode));
    if (types == NULL ||
        !read_file("tests/fixtures/DefIconsVersions/OS3.2/deficons.prefs",
                   &source) ||
        !parse_fixture(&source, types, &stats) ||
        stats.type_count == 0)
    {
        free(types);
        return 0;
    }
    insertion = types[0].record_size + types[0].transition_size;
    logical_size =
        types[stats.type_count - 1].record_offset +
        types[stats.type_count - 1].record_size +
        types[stats.type_count - 1].transition_size + 1;
    for (index = 0; index < sizeof(names) / sizeof(names[0]); index++)
    {
        record_total += strlen(names[index]) + 1 + 4 + 40 + 1;
    }
    records = (unsigned char *)malloc(record_total);
    if (records == NULL)
    {
        free(source.data);
        free(types);
        return 0;
    }
    for (index = 0; index < sizeof(names) / sizeof(names[0]); index++)
    {
        size_t name_size = strlen(names[index]);
        size_t escape_groups = index;
        size_t byte_index;

        memcpy(records + position, names[index], name_size);
        position += name_size;
        records[position++] = 0;
        records[position++] = 1;
        records[position++] = 0;
        records[position++] = 8;
        records[position++] = 40;
        for (byte_index = 0; byte_index < escape_groups * 3;
             byte_index++)
        {
            records[position++] = 0;
        }
        for (byte_index = 0; byte_index < escape_groups; byte_index++)
        {
            records[position++] = '"';
        }
        for (byte_index = escape_groups * 4; byte_index < 40;
             byte_index++)
        {
            records[position++] = 'A';
        }
        records[position++] = 0;
    }
    if (position != record_total)
    {
        free(records);
        free(source.data);
        free(types);
        return 0;
    }

    new_payload_size = (logical_size + record_total + 3) & ~(size_t)3;
    total_size = PAYLOAD_OFFSET + new_payload_size + 4;
    output = (unsigned char *)malloc(total_size);
    if (output == NULL)
    {
        free(records);
        free(source.data);
        free(types);
        return 0;
    }
    memset(output, 0, total_size);
    memcpy(output, source.data, PAYLOAD_OFFSET);
    write_u32_for_test(output + 20,
                       (unsigned long)(new_payload_size / 4));
    write_u32_for_test(output + 28,
                       (unsigned long)(new_payload_size / 4));
    memcpy(output + PAYLOAD_OFFSET,
           source.data + PAYLOAD_OFFSET, insertion);
    memcpy(output + PAYLOAD_OFFSET + insertion, records, record_total);
    memcpy(output + PAYLOAD_OFFSET + insertion + record_total,
           source.data + PAYLOAD_OFFSET + insertion,
           logical_size - insertion);
    write_u32_for_test(output + PAYLOAD_OFFSET + new_payload_size,
                       HUNK_END);

    file = fopen(path, "wb");
    if (file == NULL)
    {
        free(output);
        free(records);
        free(source.data);
        free(types);
        return 0;
    }
    if (fwrite(output, 1, total_size, file) != total_size)
    {
        fclose(file);
        free(output);
        free(records);
        free(source.data);
        free(types);
        return 0;
    }
    if (fclose(file) != 0)
    {
        free(output);
        free(records);
        free(source.data);
        free(types);
        return 0;
    }
    free(output);
    free(records);
    free(source.data);
    free(types);
    return 1;
}

static int generate_boundary_fixture(const char *path)
{
    static const char *const names[] = {
        "escape110", "escape111", "escape112", "escape113",
        "escape114", "escape115", "escape116", "escape117",
        "escape118", "escape119", "escape120", "escape121"
    };
    Buffer source;
    TypeNode *types;
    FixtureStats stats;
    size_t logical_size;
    size_t insertion;
    size_t new_payload_size;
    size_t total_size;
    size_t record_total = 0;
    size_t index;
    size_t position = 0;
    unsigned char *records;
    unsigned char *output;
    FILE *file;

    types = (TypeNode *)malloc(MAX_TYPES * sizeof(TypeNode));
    if (types == NULL ||
        !read_file("tests/fixtures/DefIconsVersions/OS3.2/deficons.prefs",
                   &source) ||
        !parse_fixture(&source, types, &stats) ||
        stats.type_count == 0)
    {
        free(types);
        return 0;
    }
    insertion = types[0].record_size + types[0].transition_size;
    logical_size =
        types[stats.type_count - 1].record_offset +
        types[stats.type_count - 1].record_size +
        types[stats.type_count - 1].transition_size + 1;
    for (index = 0; index < sizeof(names) / sizeof(names[0]); index++)
    {
        record_total += strlen(names[index]) + 1 + 4 + 40 + 1;
    }
    records = (unsigned char *)malloc(record_total);
    if (records == NULL)
    {
        free(source.data);
        free(types);
        return 0;
    }
    for (index = 0; index < sizeof(names) / sizeof(names[0]); index++)
    {
        size_t name_size = strlen(names[index]);
        size_t additional_quotes = index;
        size_t byte_index;

        memcpy(records + position, names[index], name_size);
        position += name_size;
        records[position++] = 0;
        records[position++] = 1;
        records[position++] = 0;
        records[position++] = 8;
        records[position++] = 40;
        for (byte_index = 0; byte_index < 21; byte_index++)
        {
            records[position++] = 0;
        }
        for (byte_index = 0; byte_index < 7 + additional_quotes;
             byte_index++)
        {
            records[position++] = '"';
        }
        for (byte_index = 28 + additional_quotes; byte_index < 40;
             byte_index++)
        {
            records[position++] = 'A';
        }
        records[position++] = 0;
    }
    if (position != record_total)
    {
        free(records);
        free(source.data);
        free(types);
        return 0;
    }

    new_payload_size = (logical_size + record_total + 3) & ~(size_t)3;
    total_size = PAYLOAD_OFFSET + new_payload_size + 4;
    output = (unsigned char *)malloc(total_size);
    if (output == NULL)
    {
        free(records);
        free(source.data);
        free(types);
        return 0;
    }
    memset(output, 0, total_size);
    memcpy(output, source.data, PAYLOAD_OFFSET);
    write_u32_for_test(output + 20,
                       (unsigned long)(new_payload_size / 4));
    write_u32_for_test(output + 28,
                       (unsigned long)(new_payload_size / 4));
    memcpy(output + PAYLOAD_OFFSET,
           source.data + PAYLOAD_OFFSET, insertion);
    memcpy(output + PAYLOAD_OFFSET + insertion, records, record_total);
    memcpy(output + PAYLOAD_OFFSET + insertion + record_total,
           source.data + PAYLOAD_OFFSET + insertion,
           logical_size - insertion);
    write_u32_for_test(output + PAYLOAD_OFFSET + new_payload_size,
                       HUNK_END);

    file = fopen(path, "wb");
    if (file == NULL)
    {
        free(output);
        free(records);
        free(source.data);
        free(types);
        return 0;
    }
    if (fwrite(output, 1, total_size, file) != total_size)
    {
        fclose(file);
        free(output);
        free(records);
        free(source.data);
        free(types);
        return 0;
    }
    if (fclose(file) != 0)
    {
        free(output);
        free(records);
        free(source.data);
        free(types);
        return 0;
    }
    free(output);
    free(records);
    free(source.data);
    free(types);
    return 1;
}

static int generate_nul_mix_fixture(const char *path)
{
    static const char *const names[] = {
        "mixN20Q20", "mixN21Q17", "mixN22Q14", "mixN23Q11",
        "mixN24Q08", "mixN25Q05", "mixN26Q02"
    };
    static const size_t nul_counts[] = { 20, 21, 22, 23, 24, 25, 26 };
    static const size_t quote_counts[] = { 20, 17, 14, 11, 8, 5, 2 };
    Buffer source;
    TypeNode *types;
    FixtureStats stats;
    size_t logical_size;
    size_t insertion;
    size_t new_payload_size;
    size_t total_size;
    size_t record_total = 0;
    size_t index;
    size_t position = 0;
    unsigned char *records;
    unsigned char *output;
    FILE *file;

    types = (TypeNode *)malloc(MAX_TYPES * sizeof(TypeNode));
    if (types == NULL ||
        !read_file("tests/fixtures/DefIconsVersions/OS3.2/deficons.prefs",
                   &source) ||
        !parse_fixture(&source, types, &stats) ||
        stats.type_count == 0)
    {
        free(types);
        return 0;
    }
    insertion = types[0].record_size + types[0].transition_size;
    logical_size =
        types[stats.type_count - 1].record_offset +
        types[stats.type_count - 1].record_size +
        types[stats.type_count - 1].transition_size + 1;
    for (index = 0; index < sizeof(names) / sizeof(names[0]); index++)
    {
        record_total += strlen(names[index]) + 1 + 4 + 40 + 1;
    }
    records = (unsigned char *)malloc(record_total);
    if (records == NULL)
    {
        free(source.data);
        free(types);
        return 0;
    }
    for (index = 0; index < sizeof(names) / sizeof(names[0]); index++)
    {
        size_t name_size = strlen(names[index]);
        size_t byte_index;

        memcpy(records + position, names[index], name_size);
        position += name_size;
        records[position++] = 0;
        records[position++] = 1;
        records[position++] = 0;
        records[position++] = 8;
        records[position++] = 40;
        for (byte_index = 0; byte_index < nul_counts[index]; byte_index++)
        {
            records[position++] = 0;
        }
        for (byte_index = 0; byte_index < quote_counts[index]; byte_index++)
        {
            records[position++] = '"';
        }
        while (byte_index + nul_counts[index] < 40)
        {
            records[position++] = 'A';
            byte_index++;
        }
        records[position++] = 0;
    }
    if (position != record_total)
    {
        free(records);
        free(source.data);
        free(types);
        return 0;
    }

    new_payload_size = (logical_size + record_total + 3) & ~(size_t)3;
    total_size = PAYLOAD_OFFSET + new_payload_size + 4;
    output = (unsigned char *)malloc(total_size);
    if (output == NULL)
    {
        free(records);
        free(source.data);
        free(types);
        return 0;
    }
    memset(output, 0, total_size);
    memcpy(output, source.data, PAYLOAD_OFFSET);
    write_u32_for_test(output + 20,
                       (unsigned long)(new_payload_size / 4));
    write_u32_for_test(output + 28,
                       (unsigned long)(new_payload_size / 4));
    memcpy(output + PAYLOAD_OFFSET,
           source.data + PAYLOAD_OFFSET, insertion);
    memcpy(output + PAYLOAD_OFFSET + insertion, records, record_total);
    memcpy(output + PAYLOAD_OFFSET + insertion + record_total,
           source.data + PAYLOAD_OFFSET + insertion,
           logical_size - insertion);
    write_u32_for_test(output + PAYLOAD_OFFSET + new_payload_size,
                       HUNK_END);

    file = fopen(path, "wb");
    if (file == NULL)
    {
        free(output);
        free(records);
        free(source.data);
        free(types);
        return 0;
    }
    if (fwrite(output, 1, total_size, file) != total_size ||
        fclose(file) != 0)
    {
        free(output);
        free(records);
        free(source.data);
        free(types);
        return 0;
    }
    free(output);
    free(records);
    free(source.data);
    free(types);
    return 1;
}

static int write_generated_fixture(const char *directory,
                                   const Buffer *source,
                                   const TypeNode *first_type,
                                   size_t old_logical_size,
                                   const GeneratedVariant *variant)
{
    char path[1024];
    size_t name_size = strlen(variant->name);
    size_t record_size = name_size + 1 + 4 + variant->size + 1;
    size_t insertion = first_type->record_size +
                       first_type->transition_size;
    size_t new_logical_size;
    size_t new_payload_size;
    size_t total_size;
    size_t position;
    unsigned char *record;
    unsigned char *output;
    FILE *file;

    new_logical_size = old_logical_size + record_size;
    new_payload_size = (new_logical_size + 3) & ~(size_t)3;
    total_size = PAYLOAD_OFFSET + new_payload_size + 4;
    record = (unsigned char *)malloc(record_size);
    output = (unsigned char *)malloc(total_size);
    if (record == NULL || output == NULL)
    {
        free(record);
        free(output);
        return 0;
    }
    position = 0;
    memcpy(record + position, variant->name, name_size);
    position += name_size;
    record[position++] = 0;
    record[position++] = 1;
    record[position++] =
        (unsigned char)(variant->match_offset >> 8);
    record[position++] = (unsigned char)variant->match_offset;
    record[position++] = (unsigned char)variant->size;
    memcpy(record + position, variant->data, variant->size);
    position += variant->size;
    record[position++] = 0;

    memset(output, 0, total_size);
    memcpy(output, source->data, PAYLOAD_OFFSET);
    write_u32_for_test(output + 20,
                       (unsigned long)(new_payload_size / 4));
    write_u32_for_test(output + 28,
                       (unsigned long)(new_payload_size / 4));
    memcpy(output + PAYLOAD_OFFSET,
           source->data + PAYLOAD_OFFSET, insertion);
    memcpy(output + PAYLOAD_OFFSET + insertion, record, record_size);
    memcpy(output + PAYLOAD_OFFSET + insertion + record_size,
           source->data + PAYLOAD_OFFSET + insertion,
           old_logical_size - insertion);
    write_u32_for_test(output + PAYLOAD_OFFSET + new_payload_size,
                       HUNK_END);

    if (snprintf(path, sizeof(path), "%s\\%s.prefs",
                 directory, variant->id) < 0)
    {
        free(record);
        free(output);
        return 0;
    }
    file = fopen(path, "wb");
    if (file == NULL)
    {
        free(record);
        free(output);
        return 0;
    }
    if (fwrite(output, 1, total_size, file) != total_size)
    {
        fclose(file);
        free(record);
        free(output);
        return 0;
    }
    if (fclose(file) != 0)
    {
        free(record);
        free(output);
        return 0;
    }
    free(record);
    free(output);
    return 1;
}

static void write_manifest_string(FILE *file, const char *text)
{
    const unsigned char *bytes = (const unsigned char *)text;
    size_t index;

    fputc('"', file);
    for (index = 0; text[index] != '\0'; index++)
    {
        if (bytes[index] == '"' || bytes[index] == '\\')
        {
            fputc('\\', file);
        }
        fputc((int)bytes[index], file);
    }
    fputc('"', file);
}

static int generate_fixtures(const char *directory)
{
    static const unsigned char short_printable[] = { 'A' };
    static const unsigned char short_nulls[] = { 'A', 0, 0, 0 };
    static const unsigned char catalog[] = {
        'C', 'T', 'L', 'G', 'F', 'V', 'E', 'R', 0, 0, 0
    };
    static const unsigned char country[] = {
        'P','R','E','F','P','R','H','D',
        0,0,0,6,0,0,0,0,0,0,'C','T','R','Y',
        0,0,1,0xf8,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0
    };
    static const unsigned char long_printable_seed[] = {
        "PREFPRHDCTRY-PRINTABLE-0123456789-ABCDEF"
    };
    unsigned char long_printable[42];
    unsigned char many_nulls[42];
    unsigned char shorter_nulls[33];
    unsigned char threshold_8[8];
    unsigned char threshold_16[16];
    unsigned char threshold_20[20];
    unsigned char threshold_32[32];
    const GeneratedVariant variants[] = {
        { "A-short-printable", "crashAshort",
          "isolate ordinary short binary text", 0,
          short_printable, sizeof(short_printable) },
        { "B-short-null-rich", "crashBnull",
          "isolate a short operand with embedded NUL bytes", 0,
          short_nulls, sizeof(short_nulls) },
        { "C-long-printable", "crashCprint",
          "isolate raw length with mostly printable data", 0,
          long_printable, sizeof(long_printable) },
        { "D-long-null-rich", "crashDnull",
          "isolate country raw length with many NUL bytes", 8,
          many_nulls, sizeof(many_nulls) },
        { "E-exact-catalog", "crashEcatalog",
          "reproduce the exact OS4.1 catalog match", 8,
          catalog, sizeof(catalog) },
        { "F-exact-country", "crashFcountry",
          "reproduce the exact OS4.1 country match", 8,
          country, sizeof(country) },
        { "G-country-length-printable", "crashGprint",
          "match country raw length with printable-only data", 8,
          long_printable, sizeof(long_printable) },
        { "H-similar-escaped-country", "crashHescape",
          "use fewer raw bytes to match country's 132 escaped bytes",
          8, shorter_nulls, sizeof(shorter_nulls) },
        { "I-escaped-032", "crashI032",
          "probe escaped length 32", 0,
          threshold_8, sizeof(threshold_8) },
        { "I-escaped-064", "crashI064",
          "probe escaped length 64", 0,
          threshold_16, sizeof(threshold_16) },
        { "I-escaped-080", "crashI080",
          "probe escaped length 80", 0,
          threshold_20, sizeof(threshold_20) },
        { "I-escaped-128", "crashI128",
          "probe escaped length 128", 0,
          threshold_32, sizeof(threshold_32) }
    };
    Buffer source;
    TypeNode *types;
    FixtureStats stats;
    char manifest_path[1024];
    FILE *manifest;
    size_t index;
    size_t old_logical_size;

    memset(long_printable, 'A', sizeof(long_printable));
    memcpy(long_printable, long_printable_seed,
           sizeof(long_printable_seed) - 1);
    memset(many_nulls, 0, sizeof(many_nulls));
    memcpy(many_nulls, "PREFPRHD", 8);
    memcpy(many_nulls + 20, "CTRY", 4);
    memset(shorter_nulls, 0, sizeof(shorter_nulls));
    memset(threshold_8, 0, sizeof(threshold_8));
    memset(threshold_16, 0, sizeof(threshold_16));
    memset(threshold_20, 0, sizeof(threshold_20));
    memset(threshold_32, 0, sizeof(threshold_32));

    types = (TypeNode *)malloc(MAX_TYPES * sizeof(TypeNode));
    if (types == NULL ||
        !read_file("tests/fixtures/DefIconsVersions/OS3.2/deficons.prefs",
                   &source) ||
        !parse_fixture(&source, types, &stats) ||
        stats.type_count == 0)
    {
        free(types);
        return 0;
    }
    old_logical_size =
        types[stats.type_count - 1].record_offset +
        types[stats.type_count - 1].record_size +
        types[stats.type_count - 1].transition_size + 1;
    for (index = 0;
         index < sizeof(variants) / sizeof(variants[0]);
         index++)
    {
        if (!write_generated_fixture(
                directory, &source, &types[0], old_logical_size,
                &variants[index]))
        {
            free(source.data);
            free(types);
            return 0;
        }
    }
    if (snprintf(manifest_path, sizeof(manifest_path),
                 "%s\\manifest.json", directory) < 0 ||
        (manifest = fopen(manifest_path, "w")) == NULL)
    {
        free(source.data);
        free(types);
        return 0;
    }
    fprintf(manifest,
            "{\n  \"schemaVersion\": 1,\n"
            "  \"baseFixture\": "
            "\"tests/fixtures/DefIconsVersions/OS3.2/deficons.prefs\",\n"
            "  \"placement\": \"first child of project; all other records "
            "unchanged\",\n  \"variants\": [\n");
    for (index = 0;
         index < sizeof(variants) / sizeof(variants[0]);
         index++)
    {
        if (index != 0)
        {
            fprintf(manifest, ",\n");
        }
        fprintf(manifest, "    {\"id\":");
        write_manifest_string(manifest, variants[index].id);
        fprintf(manifest, ",\"file\":\"%s.prefs\",\"name\":",
                variants[index].id);
        write_manifest_string(manifest, variants[index].name);
        fprintf(manifest, ",\"purpose\":");
        write_manifest_string(manifest, variants[index].purpose);
        fprintf(manifest,
                ",\"rawOperandLength\":%lu,\"matchOffset\":%u,"
                "\"escapedDisplayLength\":%lu,\"rawDataHex\":\"",
                (unsigned long)variants[index].size,
                variants[index].match_offset,
                (unsigned long)escaped_length(
                    variants[index].data, variants[index].size));
        {
            size_t byte_index;
            for (byte_index = 0; byte_index < variants[index].size;
                 byte_index++)
            {
                fprintf(manifest, "%02X",
                        (unsigned int)variants[index].data[byte_index]);
            }
        }
        fprintf(manifest, "\"}");
    }
    fprintf(manifest, "\n  ]\n}\n");
    fclose(manifest);
    free(source.data);
    free(types);
    return 1;
}

int main(int argc, char **argv)
{
    static const struct {
        const char *label;
        const char *path;
    } fixtures[] = {
        { "4.0", "tests/fixtures/DefIconsVersions/4.0/DefIcons.prefs" },
        { "4.1", "tests/fixtures/DefIconsVersions/4.1/DefIcons.prefs" },
        { "Aros", "tests/fixtures/DefIconsVersions/Aros/deficons.prefs" },
        { "DefIcons44",
          "tests/fixtures/DefIconsVersions/DefIcons44/deficons.prefs" },
        { "NewIconsV4",
          "tests/fixtures/DefIconsVersions/NewIconsV4/deficons.prefs" },
        { "OS3.2", "tests/fixtures/DefIconsVersions/OS3.2/deficons.prefs" },
        { "OS3.9", "tests/fixtures/DefIconsVersions/OS3.9/deficons.prefs" },
        { "scalos",
          "tests/fixtures/DefIconsVersions/scalos/deficons.prefs" }
    };
    size_t index;

    if (!test_lengths())
    {
        fprintf(stderr, "FAIL generated signed-length cases\n");
        return 1;
    }
    if (argc == 2 && strcmp(argv[1], "--inventory") == 0)
    {
        printf("{\n\"schemaVersion\":1,\n"
               "\"escapedConvention\":\"\\\\xHH for non-printable and "
               "non-ASCII bytes; backslash and quote are doubled\",\n"
               "\"fixtures\":[\n");
        for (index = 0; index < sizeof(fixtures) / sizeof(fixtures[0]);
             index++)
        {
            if (index != 0)
            {
                printf(",\n");
            }
            emit_fixture(fixtures[index].label, fixtures[index].path);
        }
        printf("\n]\n}\n");
        return 0;
    }
    if (argc == 3 && strcmp(argv[1], "--generate-fixtures") == 0)
    {
        if (!generate_fixtures(argv[2]))
        {
            fprintf(stderr, "FAIL generated fixture creation\n");
            return 1;
        }
        printf("Generated controlled fixtures in %s\n", argv[2]);
        return 0;
    }
    if (argc == 3 && strcmp(argv[1], "--generate-escalation") == 0)
    {
        if (!generate_escalation_fixture(argv[2]))
        {
            fprintf(stderr, "FAIL generated escalation fixture\n");
            return 1;
        }
        printf("Generated escalation fixture %s\n", argv[2]);
        return 0;
    }
    if (argc == 3 && strcmp(argv[1], "--generate-boundary") == 0)
    {
        if (!generate_boundary_fixture(argv[2]))
        {
            fprintf(stderr, "FAIL generated boundary fixture\n");
            return 1;
        }
        printf("Generated boundary fixture %s\n", argv[2]);
        return 0;
    }
    if (argc == 3 && strcmp(argv[1], "--generate-nul-mix") == 0)
    {
        if (!generate_nul_mix_fixture(argv[2]))
        {
            fprintf(stderr, "FAIL generated NUL-mix fixture\n");
            return 1;
        }
        printf("Generated NUL-mix fixture %s\n", argv[2]);
        return 0;
    }
    if (argc != 1)
    {
        fprintf(stderr, "Usage: test_rule_lengths [--inventory | "
                        "--generate-fixtures DIRECTORY | "
                        "--generate-escalation FILE | "
                        "--generate-boundary FILE | "
                        "--generate-nul-mix FILE]\n");
        return 1;
    }
    for (index = 0; index < sizeof(fixtures) / sizeof(fixtures[0]); index++)
    {
        Buffer buffer;
        TypeNode *types = (TypeNode *)malloc(MAX_TYPES * sizeof(TypeNode));
        FixtureStats stats;
        if (types == NULL ||
            !read_file(fixtures[index].path, &buffer) ||
            !parse_fixture(&buffer, types, &stats))
        {
            fprintf(stderr, "FAIL rule walk %s\n", fixtures[index].label);
            return 1;
        }
        if (strcmp(fixtures[index].label, "4.1") == 0 &&
            !test_os41_evidence(&buffer, types, &stats))
        {
            fprintf(stderr, "FAIL exact OS4.1 evidence\n");
            free(buffer.data);
            free(types);
            return 1;
        }
        printf("PASS rule walk %s: %lu types, %lu variable actions\n",
               fixtures[index].label,
               (unsigned long)stats.type_count,
               (unsigned long)stats.variable_action_count);
        free(buffer.data);
        free(types);
    }
    if (!test_generated_fixtures())
    {
        fprintf(stderr, "FAIL generated diagnostic fixture walk\n");
        return 1;
    }
    printf("PASS all generated diagnostic fixtures\n");
    return 0;
}
