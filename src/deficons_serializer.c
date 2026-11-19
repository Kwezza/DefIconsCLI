#include "deficons_serializer.h"

#include <string.h>

static void set_error(DeficonsSerializeError *error,
                      DeficonsSerializeStatus status,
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

static int add_size(size_t *total, size_t value)
{
    if (value > (size_t)-1 - *total)
    {
        return 0;
    }
    *total += value;
    return 1;
}

static unsigned long read_u32(const unsigned char *data)
{
    return ((unsigned long)data[0] << 24) |
           ((unsigned long)data[1] << 16) |
           ((unsigned long)data[2] << 8) |
           (unsigned long)data[3];
}

static void write_u32(unsigned char *data, unsigned long value)
{
    data[0] = (unsigned char)(value >> 24);
    data[1] = (unsigned char)(value >> 16);
    data[2] = (unsigned char)(value >> 8);
    data[3] = (unsigned char)value;
}

static DeficonsSerializeStatus validate_database(
    const DeficonsDatabase *database,
    size_t *logical_payload_size_out,
    size_t *padded_payload_size_out,
    size_t *output_size_out,
    DeficonsSerializeError *error_out)
{
    size_t expected_offset = 0;
    size_t logical_payload_size = 0;
    size_t padded_payload_size;
    size_t index;

    if (database == NULL || database->validation_cookie !=
        DEFICONS_DATABASE_COOKIE ||
        database->raw_data == NULL ||
        database->raw_size < 36 ||
        database->payload_offset > database->raw_size ||
        database->payload_size > database->raw_size -
                                  database->payload_offset ||
        database->type_count > DEFICONS_MAX_TYPES ||
        (database->type_count != 0 && database->types == NULL) ||
        (database->type_count != 0 && database->records == NULL))
    {
        set_error(error_out, DEFICONS_SERIALIZE_INVALID_DATABASE, 0, 0);
        return DEFICONS_SERIALIZE_INVALID_DATABASE;
    }

    if (database->payload_offset < 4 ||
        database->hunk_size_field_offset > database->payload_offset - 4 ||
        database->hunk_data_size_field_offset >
            database->payload_offset - 4 ||
        database->payload_offset + database->payload_size + 4 !=
            database->raw_size ||
        database->payload_size % 4 != 0 ||
        read_u32(database->raw_data + database->raw_size - 4) !=
            0x000003f2UL)
    {
        set_error(error_out, DEFICONS_SERIALIZE_INVALID_DATABASE,
                  database->payload_offset, 0);
        return DEFICONS_SERIALIZE_INVALID_DATABASE;
    }

    for (index = 0; index < database->type_count; index++)
    {
        const DeficonsRawRecord *record = &database->records[index];
        size_t record_bytes;
        int parent = database->types[index].parent_index;

        if (record->payload_offset != expected_offset ||
            record->record_size == 0 ||
            record->record_size > database->payload_size - expected_offset ||
            record->transition_size >
                database->payload_size - expected_offset -
                record->record_size)
        {
            set_error(error_out, DEFICONS_SERIALIZE_INVALID_DATABASE,
                      record->payload_offset, (unsigned long)index);
            return DEFICONS_SERIALIZE_INVALID_DATABASE;
        }
        if (parent >= 0 &&
            ((size_t)parent >= index ||
             database->types[index].generation !=
                 database->types[parent].generation + 1))
        {
            set_error(error_out, DEFICONS_SERIALIZE_INVALID_DATABASE,
                      index, (unsigned long)parent);
            return DEFICONS_SERIALIZE_INVALID_DATABASE;
        }
        if (parent < 0 && database->types[index].generation != 1)
        {
            set_error(error_out, DEFICONS_SERIALIZE_INVALID_DATABASE,
                      index, 0);
            return DEFICONS_SERIALIZE_INVALID_DATABASE;
        }

        record_bytes = record->record_size;
        if (!add_size(&record_bytes, record->transition_size))
        {
            set_error(error_out, DEFICONS_SERIALIZE_OVERFLOW, index, 0);
            return DEFICONS_SERIALIZE_OVERFLOW;
        }
        if (!add_size(&logical_payload_size, record_bytes))
        {
            set_error(error_out, DEFICONS_SERIALIZE_OVERFLOW, index, 0);
            return DEFICONS_SERIALIZE_OVERFLOW;
        }
        expected_offset = logical_payload_size;
    }

    if (!add_size(&logical_payload_size, 1))
    {
        set_error(error_out, DEFICONS_SERIALIZE_OVERFLOW,
                  logical_payload_size, 0);
        return DEFICONS_SERIALIZE_OVERFLOW;
    }
    if (logical_payload_size > (size_t)-1 - 3)
    {
        set_error(error_out, DEFICONS_SERIALIZE_OVERFLOW,
                  logical_payload_size, 0);
        return DEFICONS_SERIALIZE_OVERFLOW;
    }
    padded_payload_size = (logical_payload_size + 3) & ~(size_t)3;
    if (padded_payload_size > DEFICONS_MAX_DATABASE_SIZE - 4 ||
        database->payload_offset >
            DEFICONS_MAX_DATABASE_SIZE - padded_payload_size - 4)
    {
        set_error(error_out, DEFICONS_SERIALIZE_OVERFLOW,
                  padded_payload_size, 0);
        return DEFICONS_SERIALIZE_OVERFLOW;
    }

    *logical_payload_size_out = logical_payload_size;
    *padded_payload_size_out = padded_payload_size;
    *output_size_out =
        database->payload_offset + padded_payload_size + 4;
    return DEFICONS_SERIALIZE_OK;
}

DeficonsSerializeStatus deficons_serialize_size(
    const DeficonsDatabase *database,
    size_t *output_size_out,
    DeficonsSerializeError *error_out)
{
    size_t logical_payload_size;
    size_t padded_payload_size;
    size_t output_size;
    DeficonsSerializeStatus status;

    set_error(error_out, DEFICONS_SERIALIZE_OK, 0, 0);
    if (output_size_out == NULL)
    {
        set_error(error_out, DEFICONS_SERIALIZE_INVALID_ARGUMENT, 0, 0);
        return DEFICONS_SERIALIZE_INVALID_ARGUMENT;
    }
    *output_size_out = 0;

    status = validate_database(database, &logical_payload_size,
                               &padded_payload_size, &output_size,
                               error_out);
    if (status != DEFICONS_SERIALIZE_OK)
    {
        return status;
    }
    *output_size_out = output_size;
    return DEFICONS_SERIALIZE_OK;
}

DeficonsSerializeStatus deficons_serialize(
    const DeficonsDatabase *database,
    unsigned char *output,
    size_t output_capacity,
    size_t *output_size_out,
    DeficonsSerializeError *error_out)
{
    size_t logical_payload_size;
    size_t padded_payload_size;
    size_t required_size;
    size_t output_position;
    size_t index;
    unsigned long hunk_size_words;
    DeficonsSerializeStatus status;

    set_error(error_out, DEFICONS_SERIALIZE_OK, 0, 0);
    if (output_size_out == NULL)
    {
        set_error(error_out, DEFICONS_SERIALIZE_INVALID_ARGUMENT, 0, 0);
        return DEFICONS_SERIALIZE_INVALID_ARGUMENT;
    }
    *output_size_out = 0;
    status = validate_database(database, &logical_payload_size,
                               &padded_payload_size, &required_size,
                               error_out);
    if (status != DEFICONS_SERIALIZE_OK)
    {
        return status;
    }
    *output_size_out = required_size;
    if (output == NULL)
    {
        set_error(error_out, DEFICONS_SERIALIZE_INVALID_ARGUMENT, 0, 0);
        return DEFICONS_SERIALIZE_INVALID_ARGUMENT;
    }
    if (output_capacity < required_size)
    {
        set_error(error_out, DEFICONS_SERIALIZE_BUFFER_TOO_SMALL,
                  output_capacity, (unsigned long)required_size);
        return DEFICONS_SERIALIZE_BUFFER_TOO_SMALL;
    }

    memcpy(output, database->raw_data, database->payload_offset);
    output_position = database->payload_offset;
    for (index = 0; index < database->type_count; index++)
    {
        const DeficonsRawRecord *record = &database->records[index];
        size_t size = record->record_size + record->transition_size;
        memcpy(output + output_position,
               database->raw_data + database->payload_offset +
                   record->payload_offset,
               size);
        output_position += size;
    }
    output[output_position++] = 0;
    while (output_position - database->payload_offset <
           padded_payload_size)
    {
        output[output_position++] = 0;
    }

    hunk_size_words = (unsigned long)(padded_payload_size / 4);
    write_u32(output + database->hunk_size_field_offset, hunk_size_words);
    write_u32(output + database->hunk_data_size_field_offset,
              hunk_size_words);
    write_u32(output + output_position, 0x000003f2UL);
    return DEFICONS_SERIALIZE_OK;
}

const char *deficons_serialize_status_message(
    DeficonsSerializeStatus status)
{
    switch (status)
    {
        case DEFICONS_SERIALIZE_OK:
            return "success";
        case DEFICONS_SERIALIZE_INVALID_ARGUMENT:
            return "invalid serializer argument";
        case DEFICONS_SERIALIZE_INVALID_DATABASE:
            return "invalid parsed DefIcons database";
        case DEFICONS_SERIALIZE_OVERFLOW:
            return "DefIcons serialization size overflow";
        case DEFICONS_SERIALIZE_BUFFER_TOO_SMALL:
            return "serializer output buffer is too small";
        default:
            return "unknown serializer error";
    }
}
