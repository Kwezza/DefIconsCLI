#include "deficons_merge.h"

#include "deficons_serializer.h"
#include "icon_resolver.h"

#include <stdlib.h>
#include <string.h>

#define HUNK_END 0x000003f2UL

static void set_error(DeficonsMergeError *error,
                      DeficonsMergeStatus status,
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

static void write_u32(unsigned char *data, unsigned long value)
{
    data[0] = (unsigned char)(value >> 24);
    data[1] = (unsigned char)(value >> 16);
    data[2] = (unsigned char)(value >> 8);
    data[3] = (unsigned char)value;
}

static DeficonsMergeStatus validate_imported_type(
    const DeficonsJsonImportType *imported,
    DeficonsMergeError *error_out)
{
    static const unsigned char hunk_prefix[] = {
        0, 0, 3, 0xf3,
        0, 0, 0, 0,
        0, 0, 0, 1,
        0, 0, 0, 0,
        0, 0, 0, 0,
        0, 0, 0, 0,
        0, 0, 3, 0xea,
        0, 0, 0, 0
    };
    unsigned char *synthetic = NULL;
    size_t name_size;
    size_t logical_size;
    size_t payload_size;
    size_t total_size;
    DeficonsDatabase *parsed = NULL;
    DeficonsParseError parse_error;
    DeficonsParseStatus parse_status;
    DeficonsMergeStatus result =
        DEFICONS_MERGE_INVALID_IMPORTED_TYPE;

    if (imported == NULL || imported->record == NULL ||
        imported->record_size == 0 ||
        imported->type_name[0] == '\0')
    {
        set_error(error_out, result, 0, 0);
        return result;
    }

    name_size = strlen(imported->type_name);
    if (name_size == 0 || name_size >= DEFICONS_MAX_TYPE_NAME ||
        imported->record_size <= name_size + 1 ||
        memcmp(imported->record, imported->type_name, name_size) != 0 ||
        imported->record[name_size] != 0)
    {
        set_error(error_out, result, 0, (unsigned long)name_size);
        return result;
    }
    logical_size = imported->record_size + 1;
    payload_size = (logical_size + 3) & ~(size_t)3;
    if (logical_size < imported->record_size ||
        payload_size < logical_size ||
        payload_size > DEFICONS_MAX_DATABASE_SIZE -
                       sizeof(hunk_prefix) - 4)
    {
        set_error(error_out, DEFICONS_MERGE_SIZE_LIMIT,
                  imported->record_size, 0);
        return DEFICONS_MERGE_SIZE_LIMIT;
    }
    total_size = sizeof(hunk_prefix) + payload_size + 4;
    synthetic = (unsigned char *)malloc(total_size);
    if (synthetic == NULL)
    {
        set_error(error_out, DEFICONS_MERGE_OUT_OF_MEMORY, 0, 0);
        return DEFICONS_MERGE_OUT_OF_MEMORY;
    }
    memcpy(synthetic, hunk_prefix, sizeof(hunk_prefix));
    write_u32(synthetic + 20, (unsigned long)(payload_size / 4));
    write_u32(synthetic + 28, (unsigned long)(payload_size / 4));
    memcpy(synthetic + sizeof(hunk_prefix), imported->record,
           imported->record_size);
    synthetic[sizeof(hunk_prefix) + imported->record_size] = 0;
    memset(synthetic + sizeof(hunk_prefix) + logical_size, 0,
           payload_size - logical_size);
    write_u32(synthetic + sizeof(hunk_prefix) + payload_size, HUNK_END);

    parse_status = deficons_parse_database(
        synthetic, total_size, &parsed, &parse_error);
    if (parse_status == DEFICONS_PARSE_OK &&
        parsed->type_count == 1 &&
        parsed->records[0].record_size == imported->record_size &&
        parsed->records[0].transition_size == 0 &&
        strcmp(parsed->types[0].type_name, imported->type_name) == 0 &&
        parsed->types[0].parent_index == -1)
    {
        result = DEFICONS_MERGE_OK;
    }
    else
    {
        set_error(error_out, result, parse_error.offset,
                  (unsigned long)parse_status);
    }

    deficons_free_database(parsed);
    free(synthetic);
    return result;
}

static DeficonsMergeStatus validate_destination(
    const DeficonsDatabase *destination,
    DeficonsMergeError *error_out)
{
    DeficonsSerializeError serialize_error;
    size_t ignored;
    DeficonsSerializeStatus status =
        deficons_serialize_size(destination, &ignored, &serialize_error);

    if (status != DEFICONS_SERIALIZE_OK)
    {
        set_error(error_out, DEFICONS_MERGE_INVALID_DATABASE,
                  serialize_error.offset, (unsigned long)status);
        return DEFICONS_MERGE_INVALID_DATABASE;
    }
    return DEFICONS_MERGE_OK;
}

static int find_parent(const DeficonsDatabase *database,
                       const char *parent_name,
                       size_t *parent_index_out)
{
    size_t index;
    int matches = 0;

    for (index = 0; index < database->type_count; index++)
    {
        if (icon_resolver_name_equal(
                database->types[index].type_name, parent_name))
        {
            *parent_index_out = index;
            matches++;
            if (matches > 1)
            {
                return matches;
            }
        }
    }
    return matches;
}

static size_t find_subtree_end(const DeficonsDatabase *database,
                               size_t parent_index)
{
    size_t index = parent_index + 1;
    unsigned int parent_generation =
        database->types[parent_index].generation;

    while (index < database->type_count &&
           database->types[index].generation > parent_generation)
    {
        index++;
    }
    return index;
}

static size_t transition_size_for_next(
    const DeficonType *types,
    size_t index,
    size_t count)
{
    int current_parent = types[index].parent_index;
    int desired_parent = index + 1 < count
        ? types[index + 1].parent_index
        : -1;
    size_t result = 0;

    if (desired_parent == (int)index)
    {
        return 1;
    }
    while (current_parent != desired_parent)
    {
        if (current_parent < 0)
        {
            return (size_t)-1;
        }
        current_parent = types[current_parent].parent_index;
        result++;
    }
    return result;
}

static int append_transitions(
    const DeficonType *types,
    size_t index,
    size_t count,
    unsigned char *payload,
    size_t *position)
{
    int current_parent = types[index].parent_index;
    int desired_parent = index + 1 < count
        ? types[index + 1].parent_index
        : -1;

    if (desired_parent == (int)index)
    {
        payload[(*position)++] = 1;
        return 1;
    }
    while (current_parent != desired_parent)
    {
        if (current_parent < 0)
        {
            return 0;
        }
        payload[(*position)++] = 2;
        current_parent = types[current_parent].parent_index;
    }
    return 1;
}

static int original_records_preserved(
    const DeficonsDatabase *destination,
    const DeficonsDatabase *merged,
    size_t inserted_index)
{
    size_t old_index;

    if (merged->type_count != destination->type_count + 1)
    {
        return 0;
    }
    for (old_index = 0; old_index < destination->type_count; old_index++)
    {
        size_t new_index = old_index < inserted_index
            ? old_index
            : old_index + 1;
        const DeficonsRawRecord *old_record =
            &destination->records[old_index];
        const DeficonsRawRecord *new_record =
            &merged->records[new_index];
        int old_parent = destination->types[old_index].parent_index;
        int new_parent = merged->types[new_index].parent_index;
        const char *old_parent_name = old_parent < 0
            ? NULL
            : destination->types[old_parent].type_name;
        const char *new_parent_name = new_parent < 0
            ? NULL
            : merged->types[new_parent].type_name;

        if (strcmp(destination->types[old_index].type_name,
                   merged->types[new_index].type_name) != 0 ||
            old_record->record_size != new_record->record_size ||
            memcmp(destination->raw_data +
                       destination->payload_offset +
                       old_record->payload_offset,
                   merged->raw_data +
                       merged->payload_offset +
                       new_record->payload_offset,
                   old_record->record_size) != 0 ||
            (old_parent_name == NULL) != (new_parent_name == NULL) ||
            (old_parent_name != NULL &&
             strcmp(old_parent_name, new_parent_name) != 0))
        {
            return 0;
        }
    }
    return 1;
}

DeficonsMergeStatus deficons_merge_insert_type(
    const DeficonsDatabase *destination,
    const DeficonsJsonImportType *imported,
    DeficonsMergePosition position,
    DeficonsMergeResult *result_out,
    DeficonsMergeError *error_out)
{
    DeficonsMergeStatus status;
    DeficonsSerializeError serialize_error;
    DeficonsParseError parse_error;
    DeficonsSerializeStatus serialize_status;
    DeficonsParseStatus parse_status;
    DeficonsDatabase *candidate = NULL;
    DeficonsDatabase *parsed = NULL;
    unsigned char *serialized = NULL;
    size_t parent_index = 0;
    size_t inserted_index;
    size_t new_count;
    size_t index;
    int matches;
    size_t logical_payload_size = 0;
    size_t padded_payload_size;
    size_t raw_size;
    size_t serialized_size = 0;
    size_t payload_position = 0;

    set_error(error_out, DEFICONS_MERGE_OK, 0, 0);
    if (result_out != NULL)
    {
        memset(result_out, 0, sizeof(*result_out));
    }
    if (destination == NULL || imported == NULL || result_out == NULL)
    {
        set_error(error_out, DEFICONS_MERGE_INVALID_ARGUMENT, 0, 0);
        return DEFICONS_MERGE_INVALID_ARGUMENT;
    }
    if (position != DEFICONS_MERGE_LAST_CHILD)
    {
        set_error(error_out, DEFICONS_MERGE_INVALID_ARGUMENT, 0,
                  (unsigned long)position);
        return DEFICONS_MERGE_INVALID_ARGUMENT;
    }
    status = validate_destination(destination, error_out);
    if (status != DEFICONS_MERGE_OK)
    {
        return status;
    }
    status = validate_imported_type(imported, error_out);
    if (status != DEFICONS_MERGE_OK)
    {
        return status;
    }
    if (destination->type_count >= DEFICONS_MAX_TYPES)
    {
        set_error(error_out, DEFICONS_MERGE_TYPE_LIMIT,
                  destination->type_count, DEFICONS_MAX_TYPES);
        return DEFICONS_MERGE_TYPE_LIMIT;
    }
    if (!imported->has_parent || imported->parent_name[0] == '\0')
    {
        set_error(error_out, DEFICONS_MERGE_PARENT_NOT_FOUND, 0, 0);
        return DEFICONS_MERGE_PARENT_NOT_FOUND;
    }
    if (icon_resolver_name_equal(
            imported->type_name, imported->parent_name))
    {
        set_error(error_out, DEFICONS_MERGE_SELF_PARENT, 0, 0);
        return DEFICONS_MERGE_SELF_PARENT;
    }
    for (index = 0; index < destination->type_count; index++)
    {
        if (icon_resolver_name_equal(
                destination->types[index].type_name,
                imported->type_name))
        {
            set_error(error_out, DEFICONS_MERGE_DUPLICATE_TYPE,
                      index, 0);
            return DEFICONS_MERGE_DUPLICATE_TYPE;
        }
    }
    matches = find_parent(destination, imported->parent_name,
                          &parent_index);
    if (matches == 0)
    {
        set_error(error_out, DEFICONS_MERGE_PARENT_NOT_FOUND, 0, 0);
        return DEFICONS_MERGE_PARENT_NOT_FOUND;
    }
    if (matches > 1)
    {
        set_error(error_out, DEFICONS_MERGE_AMBIGUOUS_PARENT,
                  parent_index, (unsigned long)matches);
        return DEFICONS_MERGE_AMBIGUOUS_PARENT;
    }
    if (destination->types[parent_index].generation >=
        DEFICONS_MAX_GENERATION)
    {
        set_error(error_out, DEFICONS_MERGE_UNSUPPORTED_DEPTH,
                  parent_index,
                  destination->types[parent_index].generation);
        return DEFICONS_MERGE_UNSUPPORTED_DEPTH;
    }

    inserted_index = find_subtree_end(destination, parent_index);
    new_count = destination->type_count + 1;
    status = DEFICONS_MERGE_VALIDATION_ERROR;
    candidate = (DeficonsDatabase *)calloc(1, sizeof(*candidate));
    if (candidate == NULL)
    {
        set_error(error_out, DEFICONS_MERGE_OUT_OF_MEMORY, 0, 0);
        return DEFICONS_MERGE_OUT_OF_MEMORY;
    }
    candidate->types =
        (DeficonType *)calloc(new_count, sizeof(DeficonType));
    candidate->records =
        (DeficonsRawRecord *)calloc(new_count,
                                    sizeof(DeficonsRawRecord));
    if (candidate->types == NULL || candidate->records == NULL)
    {
        set_error(error_out, DEFICONS_MERGE_OUT_OF_MEMORY, 0, 0);
        goto cleanup;
    }

    for (index = 0; index < new_count; index++)
    {
        int parent;
        if (index == inserted_index)
        {
            strcpy(candidate->types[index].type_name,
                   imported->type_name);
            candidate->types[index].parent_index =
                (int)parent_index;
            candidate->types[index].generation =
                destination->types[parent_index].generation + 1;
            if (parent_index == inserted_index)
            {
                set_error(error_out, DEFICONS_MERGE_INVALID_DATABASE,
                          parent_index, 0);
                goto cleanup;
            }
        }
        else
        {
            size_t old_index = index < inserted_index ? index : index - 1;
            candidate->types[index] = destination->types[old_index];
            parent = destination->types[old_index].parent_index;
            if (parent >= (int)inserted_index && parent >= 0)
            {
                candidate->types[index].parent_index = parent + 1;
            }
        }
    }
    for (index = 0; index < new_count; index++)
    {
        int parent = candidate->types[index].parent_index;
        if (parent >= 0)
        {
            if ((size_t)parent >= index)
            {
                set_error(error_out, DEFICONS_MERGE_VALIDATION_ERROR,
                          index, (unsigned long)parent);
                goto cleanup;
            }
            candidate->types[parent].has_children = 1;
        }
    }

    for (index = 0; index < new_count; index++)
    {
        size_t record_size;
        size_t transition_size;

        if (index == inserted_index)
        {
            record_size = imported->record_size;
        }
        else
        {
            size_t old_index = index < inserted_index ? index : index - 1;
            record_size =
                destination->records[old_index].record_size;
        }
        transition_size = transition_size_for_next(
            candidate->types, index, new_count);
        if (transition_size == (size_t)-1 ||
            !add_size(&logical_payload_size, record_size) ||
            !add_size(&logical_payload_size, transition_size))
        {
            set_error(error_out,
                      transition_size == (size_t)-1
                          ? DEFICONS_MERGE_VALIDATION_ERROR
                          : DEFICONS_MERGE_SIZE_LIMIT,
                      index, (unsigned long)transition_size);
            goto cleanup;
        }
    }
    if (!add_size(&logical_payload_size, 1) ||
        logical_payload_size > (size_t)-1 - 3)
    {
        set_error(error_out, DEFICONS_MERGE_SIZE_LIMIT,
                  logical_payload_size, 0);
        goto cleanup;
    }
    padded_payload_size = (logical_payload_size + 3) & ~(size_t)3;
    if (padded_payload_size > DEFICONS_MAX_DATABASE_SIZE - 4 ||
        destination->payload_offset >
            DEFICONS_MAX_DATABASE_SIZE - padded_payload_size - 4)
    {
        set_error(error_out, DEFICONS_MERGE_SIZE_LIMIT,
                  padded_payload_size, 0);
        goto cleanup;
    }
    raw_size = destination->payload_offset + padded_payload_size + 4;
    candidate->raw_data = (unsigned char *)malloc(raw_size);
    if (candidate->raw_data == NULL)
    {
        set_error(error_out, DEFICONS_MERGE_OUT_OF_MEMORY, raw_size, 0);
        goto cleanup;
    }
    candidate->raw_size = raw_size;
    candidate->payload_offset = destination->payload_offset;
    candidate->payload_size = padded_payload_size;
    candidate->hunk_size_field_offset =
        destination->hunk_size_field_offset;
    candidate->hunk_data_size_field_offset =
        destination->hunk_data_size_field_offset;
    candidate->hunk_kind = destination->hunk_kind;
    candidate->type_count = new_count;
    memcpy(candidate->raw_data, destination->raw_data,
           destination->payload_offset);

    for (index = 0; index < new_count; index++)
    {
        const unsigned char *record;
        size_t record_size;
        size_t start = payload_position;

        if (index == inserted_index)
        {
            record = imported->record;
            record_size = imported->record_size;
        }
        else
        {
            size_t old_index = index < inserted_index ? index : index - 1;
            const DeficonsRawRecord *old =
                &destination->records[old_index];
            record = destination->raw_data +
                     destination->payload_offset + old->payload_offset;
            record_size = old->record_size;
        }
        memcpy(candidate->raw_data + candidate->payload_offset +
                   payload_position,
               record, record_size);
        payload_position += record_size;
        if (!append_transitions(candidate->types, index, new_count,
                                candidate->raw_data +
                                    candidate->payload_offset,
                                &payload_position))
        {
            set_error(error_out, DEFICONS_MERGE_VALIDATION_ERROR,
                      index, 0);
            goto cleanup;
        }
        candidate->records[index].payload_offset = start;
        candidate->records[index].record_size = record_size;
        candidate->records[index].transition_size =
            payload_position - start - record_size;
    }
    candidate->raw_data[candidate->payload_offset +
                        payload_position++] = 0;
    memset(candidate->raw_data + candidate->payload_offset +
               payload_position,
           0, padded_payload_size - payload_position);
    write_u32(candidate->raw_data + raw_size - 4, HUNK_END);
    candidate->validation_cookie = DEFICONS_DATABASE_COOKIE;

    serialize_status = deficons_serialize_size(
        candidate, &serialized_size, &serialize_error);
    if (serialize_status != DEFICONS_SERIALIZE_OK)
    {
        set_error(error_out, DEFICONS_MERGE_SERIALIZER_ERROR,
                  serialize_error.offset,
                  (unsigned long)serialize_status);
        goto cleanup;
    }
    serialized = (unsigned char *)malloc(serialized_size);
    if (serialized == NULL)
    {
        set_error(error_out, DEFICONS_MERGE_OUT_OF_MEMORY,
                  serialized_size, 0);
        goto cleanup;
    }
    serialize_status = deficons_serialize(
        candidate, serialized, serialized_size, &serialized_size,
        &serialize_error);
    if (serialize_status != DEFICONS_SERIALIZE_OK)
    {
        set_error(error_out, DEFICONS_MERGE_SERIALIZER_ERROR,
                  serialize_error.offset,
                  (unsigned long)serialize_status);
        goto cleanup;
    }
    parse_status = deficons_parse_database(
        serialized, serialized_size, &parsed, &parse_error);
    if (parse_status != DEFICONS_PARSE_OK ||
        parsed->type_count != new_count ||
        parsed->records[inserted_index].record_size !=
            imported->record_size ||
        memcmp(parsed->raw_data + parsed->payload_offset +
                   parsed->records[inserted_index].payload_offset,
               imported->record, imported->record_size) != 0)
    {
        set_error(error_out, DEFICONS_MERGE_VALIDATION_ERROR,
                  parse_error.offset, (unsigned long)parse_status);
        goto cleanup;
    }
    if (!original_records_preserved(
            destination, parsed, inserted_index))
    {
        set_error(error_out, DEFICONS_MERGE_VALIDATION_ERROR,
                  inserted_index, 0);
        goto cleanup;
    }

    result_out->database = parsed;
    result_out->parent_index = parent_index < inserted_index
        ? parent_index
        : parent_index + 1;
    result_out->inserted_index = inserted_index;
    result_out->original_type_count = destination->type_count;
    parsed = NULL;
    status = DEFICONS_MERGE_OK;

cleanup:
    if (status != DEFICONS_MERGE_OK)
    {
        deficons_free_database(parsed);
    }
    if (result_out->database == NULL && error_out != NULL &&
        error_out->status != DEFICONS_MERGE_OK)
    {
        status = error_out->status;
    }
    free(serialized);
    deficons_free_database(candidate);
    return status;
}

void deficons_merge_result_free(DeficonsMergeResult *result)
{
    if (result != NULL)
    {
        deficons_free_database(result->database);
        memset(result, 0, sizeof(*result));
    }
}

const char *deficons_merge_status_message(DeficonsMergeStatus status)
{
    switch (status)
    {
        case DEFICONS_MERGE_OK:
            return "success";
        case DEFICONS_MERGE_INVALID_ARGUMENT:
            return "invalid merge argument";
        case DEFICONS_MERGE_INVALID_DATABASE:
            return "invalid destination database";
        case DEFICONS_MERGE_INVALID_IMPORTED_TYPE:
            return "invalid imported type record";
        case DEFICONS_MERGE_PARENT_NOT_FOUND:
            return "parent type was not found";
        case DEFICONS_MERGE_AMBIGUOUS_PARENT:
            return "parent type name is ambiguous";
        case DEFICONS_MERGE_DUPLICATE_TYPE:
            return "type name already exists";
        case DEFICONS_MERGE_SELF_PARENT:
            return "a type cannot be its own parent";
        case DEFICONS_MERGE_UNSUPPORTED_DEPTH:
            return "insertion would exceed hierarchy depth";
        case DEFICONS_MERGE_TYPE_LIMIT:
            return "insertion would exceed the type limit";
        case DEFICONS_MERGE_SIZE_LIMIT:
            return "merged database would exceed the size limit";
        case DEFICONS_MERGE_SERIALIZER_ERROR:
            return "merged database serialization failed";
        case DEFICONS_MERGE_VALIDATION_ERROR:
            return "merged database failed validation";
        case DEFICONS_MERGE_OUT_OF_MEMORY:
            return "insufficient memory while merging";
        default:
            return "unknown merge error";
    }
}
