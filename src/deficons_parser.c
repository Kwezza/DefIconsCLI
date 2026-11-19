#include "deficons_parser.h"

#include <stdlib.h>
#include <string.h>

#define HUNK_HEADER 0x000003f3UL
#define HUNK_END    0x000003f2UL
#define HUNK_CODE   0x000003e9UL
#define HUNK_DATA   0x000003eaUL

#define ACT_MATCH            1
#define ACT_SEARCH           2
#define ACT_SEARCHSKIPSPACES 3
#define ACT_FILESIZE         4
#define ACT_NAMEPATTERN      5
#define ACT_PROTECTION       6
#define ACT_OR               7
#define ACT_ISASCII          8
#define ACT_MACROCLASS       20

#define TYPE_DOWN_LEVEL 1
#define TYPE_UP_LEVEL   2

typedef struct ParseCursor {
    const unsigned char *data;
    size_t size;
    size_t position;
} ParseCursor;

static void set_error(DeficonsParseError *error,
                      DeficonsParseStatus status,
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

static int read_u32(ParseCursor *cursor, unsigned long *value)
{
    if (cursor->size - cursor->position < 4)
    {
        return 0;
    }

    *value = ((unsigned long)cursor->data[cursor->position] << 24) |
             ((unsigned long)cursor->data[cursor->position + 1] << 16) |
             ((unsigned long)cursor->data[cursor->position + 2] << 8) |
             (unsigned long)cursor->data[cursor->position + 3];
    cursor->position += 4;
    return 1;
}

static int skip_bytes(ParseCursor *cursor, size_t count)
{
    if (count > cursor->size - cursor->position)
    {
        return 0;
    }

    cursor->position += count;
    return 1;
}

static int signed_byte_magnitude(unsigned char value)
{
    int signed_value = value < 128 ? (int)value : (int)value - 256;
    return signed_value < 0 ? -signed_value : signed_value;
}

static DeficonsParseStatus skip_actions(ParseCursor *cursor,
                                        DeficonsParseError *error)
{
    while (cursor->position < cursor->size)
    {
        unsigned char action = cursor->data[cursor->position++];
        size_t payload_size;
        size_t action_offset = cursor->position - 1;

        if (action == 0)
        {
            return DEFICONS_PARSE_OK;
        }

        switch (action)
        {
            case ACT_MATCH:
                if (cursor->size - cursor->position < 3)
                {
                    set_error(error, DEFICONS_PARSE_TRUNCATED,
                              action_offset, action);
                    return DEFICONS_PARSE_TRUNCATED;
                }
                payload_size = (size_t)signed_byte_magnitude(
                    cursor->data[cursor->position + 2]);
                cursor->position += 3;
                if (!skip_bytes(cursor, payload_size))
                {
                    set_error(error, DEFICONS_PARSE_TRUNCATED,
                              action_offset, action);
                    return DEFICONS_PARSE_TRUNCATED;
                }
                break;

            case ACT_SEARCH:
            case ACT_SEARCHSKIPSPACES:
                if (cursor->position >= cursor->size)
                {
                    set_error(error, DEFICONS_PARSE_TRUNCATED,
                              action_offset, action);
                    return DEFICONS_PARSE_TRUNCATED;
                }
                payload_size = (size_t)signed_byte_magnitude(
                    cursor->data[cursor->position]);
                cursor->position++;
                if (!skip_bytes(cursor, payload_size))
                {
                    set_error(error, DEFICONS_PARSE_TRUNCATED,
                              action_offset, action);
                    return DEFICONS_PARSE_TRUNCATED;
                }
                break;

            case ACT_FILESIZE:
                payload_size = 4;
                if (!skip_bytes(cursor, payload_size))
                {
                    set_error(error, DEFICONS_PARSE_TRUNCATED,
                              action_offset, action);
                    return DEFICONS_PARSE_TRUNCATED;
                }
                break;

            case ACT_NAMEPATTERN:
                while (cursor->position < cursor->size &&
                       cursor->data[cursor->position] != 0)
                {
                    cursor->position++;
                }
                if (cursor->position >= cursor->size)
                {
                    set_error(error, DEFICONS_PARSE_TRUNCATED,
                              action_offset, action);
                    return DEFICONS_PARSE_TRUNCATED;
                }
                cursor->position++;
                break;

            case ACT_PROTECTION:
                if (!skip_bytes(cursor, 8))
                {
                    set_error(error, DEFICONS_PARSE_TRUNCATED,
                              action_offset, action);
                    return DEFICONS_PARSE_TRUNCATED;
                }
                break;

            case ACT_OR:
            case ACT_ISASCII:
            case ACT_MACROCLASS:
                break;

            default:
                set_error(error, DEFICONS_PARSE_UNSUPPORTED_FORMAT,
                          action_offset, action);
                return DEFICONS_PARSE_UNSUPPORTED_FORMAT;
        }
    }

    set_error(error, DEFICONS_PARSE_TRUNCATED, cursor->position, 0);
    return DEFICONS_PARSE_TRUNCATED;
}

static DeficonsParseStatus read_type_name(ParseCursor *cursor,
                                          char *name,
                                          DeficonsParseError *error)
{
    size_t name_length = 0;
    size_t name_offset = cursor->position;

    while (cursor->position < cursor->size &&
           cursor->data[cursor->position] != 0)
    {
        unsigned char character = cursor->data[cursor->position++];

        if (character < 0x20 || character > 0x7e)
        {
            set_error(error, DEFICONS_PARSE_UNSUPPORTED_FORMAT,
                      cursor->position - 1, character);
            return DEFICONS_PARSE_UNSUPPORTED_FORMAT;
        }

        if (name_length >= DEFICONS_MAX_TYPE_NAME - 1)
        {
            set_error(error, DEFICONS_PARSE_LIMIT_EXCEEDED,
                      name_offset, DEFICONS_MAX_TYPE_NAME - 1);
            return DEFICONS_PARSE_LIMIT_EXCEEDED;
        }

        name[name_length++] = (char)character;
    }

    if (cursor->position >= cursor->size)
    {
        set_error(error, DEFICONS_PARSE_TRUNCATED, name_offset, 0);
        return DEFICONS_PARSE_TRUNCATED;
    }

    cursor->position++;
    if (name_length == 0)
    {
        set_error(error, DEFICONS_PARSE_MALFORMED, name_offset, 0);
        return DEFICONS_PARSE_MALFORMED;
    }

    name[name_length] = '\0';
    return DEFICONS_PARSE_OK;
}

static int type_name_exists(const DeficonType *types,
                            size_t count,
                            const char *name)
{
    size_t index;

    for (index = 0; index < count; index++)
    {
        if (strcmp(types[index].type_name, name) == 0)
        {
            return 1;
        }
    }
    return 0;
}

static DeficonsParseStatus parse_payload(const unsigned char *data,
                                         size_t data_size,
                                         DeficonType **types_out,
                                         DeficonsRawRecord **records_out,
                                         size_t *count_out,
                                         DeficonsParseError *error)
{
    ParseCursor cursor;
    DeficonType *types = NULL;
    DeficonsRawRecord *records = NULL;
    size_t count = 0;
    size_t capacity = 0;
    int parent_for_next = -1;
    int ended = 0;

    cursor.data = data;
    cursor.size = data_size;
    cursor.position = 0;

    while (cursor.position < cursor.size)
    {
        char name[DEFICONS_MAX_TYPE_NAME];
        DeficonType *new_types;
        DeficonsRawRecord *new_records;
        DeficonsParseStatus status;
        size_t name_offset = cursor.position;

        if (cursor.data[cursor.position] == 0)
        {
            cursor.position++;
            ended = 1;
            break;
        }

        status = read_type_name(&cursor, name, error);
        if (status != DEFICONS_PARSE_OK)
        {
            free(types);
            free(records);
            return status;
        }

        if (count >= DEFICONS_MAX_TYPES)
        {
            set_error(error, DEFICONS_PARSE_LIMIT_EXCEEDED,
                      name_offset, DEFICONS_MAX_TYPES);
            free(types);
            free(records);
            return DEFICONS_PARSE_LIMIT_EXCEEDED;
        }

        if (type_name_exists(types, count, name))
        {
            set_error(error, DEFICONS_PARSE_MALFORMED,
                      name_offset, 0);
            free(types);
            free(records);
            return DEFICONS_PARSE_MALFORMED;
        }

        if (count == capacity)
        {
            size_t new_capacity = capacity == 0 ? 16 : capacity * 2;
            if (new_capacity > DEFICONS_MAX_TYPES)
            {
                new_capacity = DEFICONS_MAX_TYPES;
            }
            new_types = (DeficonType *)realloc(
                types, new_capacity * sizeof(DeficonType));
            if (new_types == NULL)
            {
                set_error(error, DEFICONS_PARSE_OUT_OF_MEMORY,
                          cursor.position, 0);
                free(types);
                free(records);
                return DEFICONS_PARSE_OUT_OF_MEMORY;
            }
            types = new_types;
            new_records = (DeficonsRawRecord *)realloc(
                records, new_capacity * sizeof(DeficonsRawRecord));
            if (new_records == NULL)
            {
                set_error(error, DEFICONS_PARSE_OUT_OF_MEMORY,
                          cursor.position, 0);
                free(types);
                free(records);
                return DEFICONS_PARSE_OUT_OF_MEMORY;
            }
            records = new_records;
            capacity = new_capacity;
        }

        records[count].payload_offset = name_offset;
        strcpy(types[count].type_name, name);
        types[count].parent_index = parent_for_next;
        types[count].generation = parent_for_next < 0
            ? 1
            : types[parent_for_next].generation + 1;
        types[count].has_children = 0;

        status = skip_actions(&cursor, error);
        if (status != DEFICONS_PARSE_OK)
        {
            free(types);
            free(records);
            return status;
        }

        records[count].record_size = cursor.position - name_offset;

        if (cursor.position >= cursor.size)
        {
            set_error(error, DEFICONS_PARSE_TRUNCATED,
                      cursor.position, 0);
            free(types);
            free(records);
            return DEFICONS_PARSE_TRUNCATED;
        }

        if (types[count].generation > DEFICONS_MAX_GENERATION)
        {
            set_error(error, DEFICONS_PARSE_LIMIT_EXCEEDED,
                      name_offset, DEFICONS_MAX_GENERATION);
            free(types);
            free(records);
            return DEFICONS_PARSE_LIMIT_EXCEEDED;
        }

        {
            size_t transition_offset = cursor.position;

            while (cursor.position < cursor.size &&
                   cursor.data[cursor.position] != 0)
            {
                if (cursor.data[cursor.position] == TYPE_DOWN_LEVEL)
                {
                    if (cursor.position != transition_offset)
                    {
                        set_error(error, DEFICONS_PARSE_MALFORMED,
                                  cursor.position, TYPE_DOWN_LEVEL);
                        free(types);
                        free(records);
                        return DEFICONS_PARSE_MALFORMED;
                    }
                    cursor.position++;
                    parent_for_next = (int)count;
                }
                else if (cursor.data[cursor.position] == TYPE_UP_LEVEL)
                {
                    cursor.position++;
                    if (parent_for_next < 0)
                    {
                        set_error(error, DEFICONS_PARSE_MALFORMED,
                                  cursor.position - 1, TYPE_UP_LEVEL);
                        free(types);
                        free(records);
                        return DEFICONS_PARSE_MALFORMED;
                    }
                    parent_for_next = types[parent_for_next].parent_index;
                }
                else
                {
                    break;
                }
            }
            records[count].transition_size =
                cursor.position - transition_offset;
        }

        if (cursor.position >= cursor.size)
        {
            set_error(error, DEFICONS_PARSE_TRUNCATED,
                      cursor.position, 0);
            free(types);
            free(records);
            return DEFICONS_PARSE_TRUNCATED;
        }
        if (cursor.data[cursor.position] == 0)
        {
            cursor.position++;
            count++;
            ended = 1;
            break;
        }

        count++;
    }

    if (!ended)
    {
        set_error(error, DEFICONS_PARSE_TRUNCATED, cursor.position, 0);
        free(types);
        free(records);
        return DEFICONS_PARSE_TRUNCATED;
    }

    while (cursor.position < cursor.size)
    {
        if (cursor.data[cursor.position] != 0)
        {
            set_error(error, DEFICONS_PARSE_MALFORMED,
                      cursor.position, cursor.data[cursor.position]);
            free(types);
            free(records);
            return DEFICONS_PARSE_MALFORMED;
        }
        cursor.position++;
    }

    {
        size_t index;
        for (index = 0; index < count; index++)
        {
            int parent = types[index].parent_index;
            if (parent >= 0)
            {
                if ((size_t)parent >= index)
                {
                    set_error(error, DEFICONS_PARSE_MALFORMED,
                              index, (unsigned long)parent);
                    free(types);
                    free(records);
                    return DEFICONS_PARSE_MALFORMED;
                }
                types[parent].has_children = 1;
            }
        }
    }

    *types_out = types;
    *records_out = records;
    *count_out = count;
    return DEFICONS_PARSE_OK;
}

DeficonsParseStatus deficons_parse(const unsigned char *data,
                                   size_t data_size,
                                   DeficonType **types_out,
                                   size_t *count_out,
                                   DeficonsParseError *error_out)
{
    DeficonsDatabase *database = NULL;
    DeficonsParseStatus status;

    if (types_out != NULL)
    {
        *types_out = NULL;
    }
    if (count_out != NULL)
    {
        *count_out = 0;
    }
    if (types_out == NULL || count_out == NULL)
    {
        set_error(error_out, DEFICONS_PARSE_INVALID_ARGUMENT, 0, 0);
        return DEFICONS_PARSE_INVALID_ARGUMENT;
    }

    status = deficons_parse_database(data, data_size, &database, error_out);
    if (status != DEFICONS_PARSE_OK)
    {
        return status;
    }

    *types_out = database->types;
    *count_out = database->type_count;
    database->types = NULL;
    deficons_free_database(database);
    return DEFICONS_PARSE_OK;
}

DeficonsParseStatus deficons_parse_database(
    const unsigned char *data,
    size_t data_size,
    DeficonsDatabase **database_out,
    DeficonsParseError *error_out)
{
    ParseCursor cursor;
    unsigned long value;
    unsigned long hunk_size_words;
    size_t payload_offset;
    size_t payload_size;
    size_t hunk_size_field_offset = 0;
    size_t hunk_data_size_field_offset = 0;
    unsigned long hunk_kind = 0;
    DeficonsDatabase *database = NULL;
    DeficonsParseStatus status;

    if (database_out != NULL)
    {
        *database_out = NULL;
    }
    set_error(error_out, DEFICONS_PARSE_OK, 0, 0);

    if (data == NULL || database_out == NULL)
    {
        set_error(error_out, DEFICONS_PARSE_INVALID_ARGUMENT, 0, 0);
        return DEFICONS_PARSE_INVALID_ARGUMENT;
    }
    if (data_size > DEFICONS_MAX_DATABASE_SIZE)
    {
        set_error(error_out, DEFICONS_PARSE_LIMIT_EXCEEDED, 0,
                  DEFICONS_MAX_DATABASE_SIZE);
        return DEFICONS_PARSE_LIMIT_EXCEEDED;
    }

    cursor.data = data;
    cursor.size = data_size;
    cursor.position = 0;

    if (!read_u32(&cursor, &value))
    {
        set_error(error_out, DEFICONS_PARSE_TRUNCATED, cursor.position, 0);
        return DEFICONS_PARSE_TRUNCATED;
    }
    if (value != HUNK_HEADER)
    {
        set_error(error_out, DEFICONS_PARSE_INVALID_HEADER, 0, value);
        return DEFICONS_PARSE_INVALID_HEADER;
    }

    for (;;)
    {
        if (!read_u32(&cursor, &value))
        {
            set_error(error_out, DEFICONS_PARSE_TRUNCATED,
                      cursor.position, 0);
            return DEFICONS_PARSE_TRUNCATED;
        }
        if (value == 0)
        {
            break;
        }
        if (value > (unsigned long)(data_size / 4))
        {
            set_error(error_out, DEFICONS_PARSE_INVALID_HEADER,
                      cursor.position - 4, value);
            return DEFICONS_PARSE_INVALID_HEADER;
        }
        if (!skip_bytes(&cursor, (size_t)value * 4))
        {
            set_error(error_out, DEFICONS_PARSE_TRUNCATED,
                      cursor.position, value);
            return DEFICONS_PARSE_TRUNCATED;
        }
    }

    if (!read_u32(&cursor, &value))
    {
        set_error(error_out, DEFICONS_PARSE_TRUNCATED, cursor.position, 0);
        return DEFICONS_PARSE_TRUNCATED;
    }
    if (value != 1)
    {
        set_error(error_out, DEFICONS_PARSE_UNSUPPORTED_FORMAT,
                  cursor.position - 4, value);
        return DEFICONS_PARSE_UNSUPPORTED_FORMAT;
    }

    if (!read_u32(&cursor, &value))
    {
        set_error(error_out, DEFICONS_PARSE_TRUNCATED, cursor.position, 0);
        return DEFICONS_PARSE_TRUNCATED;
    }
    if (value != 0)
    {
        set_error(error_out, DEFICONS_PARSE_UNSUPPORTED_FORMAT,
                  cursor.position - 4, value);
        return DEFICONS_PARSE_UNSUPPORTED_FORMAT;
    }
    if (!read_u32(&cursor, &value))
    {
        set_error(error_out, DEFICONS_PARSE_TRUNCATED, cursor.position, 0);
        return DEFICONS_PARSE_TRUNCATED;
    }
    if (value != 0)
    {
        set_error(error_out, DEFICONS_PARSE_UNSUPPORTED_FORMAT,
                  cursor.position - 4, value);
        return DEFICONS_PARSE_UNSUPPORTED_FORMAT;
    }

    if (!read_u32(&cursor, &hunk_size_words))
    {
        set_error(error_out, DEFICONS_PARSE_TRUNCATED, cursor.position, 0);
        return DEFICONS_PARSE_TRUNCATED;
    }
    hunk_size_field_offset = cursor.position - 4;
    if ((hunk_size_words & 0xc0000000UL) != 0)
    {
        set_error(error_out, DEFICONS_PARSE_UNSUPPORTED_FORMAT,
                  cursor.position - 4, hunk_size_words);
        return DEFICONS_PARSE_UNSUPPORTED_FORMAT;
    }
    if (hunk_size_words > DEFICONS_MAX_DATABASE_SIZE / 4)
    {
        set_error(error_out, DEFICONS_PARSE_LIMIT_EXCEEDED,
                  cursor.position - 4, hunk_size_words);
        return DEFICONS_PARSE_LIMIT_EXCEEDED;
    }

    if (!read_u32(&cursor, &value))
    {
        set_error(error_out, DEFICONS_PARSE_TRUNCATED, cursor.position, 0);
        return DEFICONS_PARSE_TRUNCATED;
    }
    if (value != HUNK_DATA && value != HUNK_CODE)
    {
        set_error(error_out, DEFICONS_PARSE_UNSUPPORTED_FORMAT,
                  cursor.position - 4, value);
        return DEFICONS_PARSE_UNSUPPORTED_FORMAT;
    }
    hunk_kind = value;

    if (!read_u32(&cursor, &value))
    {
        set_error(error_out, DEFICONS_PARSE_TRUNCATED, cursor.position, 0);
        return DEFICONS_PARSE_TRUNCATED;
    }
    hunk_data_size_field_offset = cursor.position - 4;
    if (value != hunk_size_words)
    {
        set_error(error_out, DEFICONS_PARSE_INVALID_HEADER,
                  cursor.position - 4, value);
        return DEFICONS_PARSE_INVALID_HEADER;
    }

    payload_offset = cursor.position;
    payload_size = (size_t)hunk_size_words * 4;
    if (!skip_bytes(&cursor, payload_size))
    {
        set_error(error_out, DEFICONS_PARSE_TRUNCATED,
                  cursor.position, hunk_size_words);
        return DEFICONS_PARSE_TRUNCATED;
    }
    if (!read_u32(&cursor, &value))
    {
        set_error(error_out, DEFICONS_PARSE_TRUNCATED, cursor.position, 0);
        return DEFICONS_PARSE_TRUNCATED;
    }
    if (value != HUNK_END)
    {
        set_error(error_out, DEFICONS_PARSE_INVALID_HEADER,
                  cursor.position - 4, value);
        return DEFICONS_PARSE_INVALID_HEADER;
    }
    if (cursor.position != cursor.size)
    {
        set_error(error_out, DEFICONS_PARSE_INVALID_HEADER,
                  cursor.position, 0);
        return DEFICONS_PARSE_INVALID_HEADER;
    }

    database = (DeficonsDatabase *)calloc(1, sizeof(DeficonsDatabase));
    if (database == NULL)
    {
        set_error(error_out, DEFICONS_PARSE_OUT_OF_MEMORY,
                  cursor.position, 0);
        return DEFICONS_PARSE_OUT_OF_MEMORY;
    }

    status = parse_payload(data + payload_offset, payload_size,
                           &database->types, &database->records,
                           &database->type_count, error_out);
    if (status != DEFICONS_PARSE_OK && error_out != NULL)
    {
        error_out->offset += payload_offset;
        deficons_free_database(database);
        return status;
    }

    database->raw_data = (unsigned char *)malloc(data_size);
    if (database->raw_data == NULL)
    {
        set_error(error_out, DEFICONS_PARSE_OUT_OF_MEMORY, 0, 0);
        deficons_free_database(database);
        return DEFICONS_PARSE_OUT_OF_MEMORY;
    }

    memcpy(database->raw_data, data, data_size);
    database->raw_size = data_size;
    database->payload_offset = payload_offset;
    database->payload_size = payload_size;
    database->hunk_size_field_offset = hunk_size_field_offset;
    database->hunk_data_size_field_offset = hunk_data_size_field_offset;
    database->hunk_kind = hunk_kind;
    database->validation_cookie = DEFICONS_DATABASE_COOKIE;
    *database_out = database;
    return DEFICONS_PARSE_OK;
}

void deficons_free_types(DeficonType *types)
{
    free(types);
}

void deficons_free_database(DeficonsDatabase *database)
{
    if (database != NULL)
    {
        free(database->types);
        free(database->records);
        free(database->raw_data);
        database->validation_cookie = 0;
        free(database);
    }
}

const char *deficons_parse_status_message(DeficonsParseStatus status)
{
    switch (status)
    {
        case DEFICONS_PARSE_OK:
            return "success";
        case DEFICONS_PARSE_INVALID_ARGUMENT:
            return "invalid parser argument";
        case DEFICONS_PARSE_INVALID_HEADER:
            return "invalid Amiga hunk header or framing";
        case DEFICONS_PARSE_UNSUPPORTED_FORMAT:
            return "unsupported DefIcons database format or rule action";
        case DEFICONS_PARSE_TRUNCATED:
            return "truncated DefIcons database";
        case DEFICONS_PARSE_MALFORMED:
            return "malformed DefIcons hierarchy or data";
        case DEFICONS_PARSE_LIMIT_EXCEEDED:
            return "DefIcons database exceeds a supported size limit";
        case DEFICONS_PARSE_OUT_OF_MEMORY:
            return "insufficient memory while parsing";
        default:
            return "unknown parser error";
    }
}
