#include "deficons_merge.h"

#include "deficons_compatibility.h"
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

static void write_u32(unsigned char *data, unsigned long value);
static size_t transition_size_for_next(
    const DeficonType *types, size_t index, size_t count);
static int append_transitions(
    const DeficonType *types, size_t index, size_t count,
    unsigned char *payload, size_t *position);

    static DeficonsMergeStatus rebuild_database(
        const DeficonsDatabase *source,
        const size_t *old_indices,
        const int *new_parents,
        size_t new_count,
        size_t renamed_old_index,
        const char *new_name,
        DeficonsDatabase **database_out,
        DeficonsMergeError *error_out)
    {
        DeficonsDatabase *candidate = NULL;
        DeficonsDatabase *parsed = NULL;
        DeficonsSerializeError serialize_error;
        DeficonsParseError parse_error;
        DeficonsCompatibilityReport compatibility;
        unsigned char *serialized = NULL;
        size_t *old_to_new = NULL;
        size_t serialized_size = 0;
        size_t logical_payload_size = 0;
        size_t padded_payload_size;
        size_t raw_size;
        size_t payload_position = 0;
        size_t index;
        DeficonsMergeStatus status = DEFICONS_MERGE_VALIDATION_ERROR;

        *database_out = NULL;
        if (new_count == 0 || old_indices == NULL || new_parents == NULL)
        {
            set_error(error_out, DEFICONS_MERGE_EMPTY_DATABASE, 0, 0);
            return DEFICONS_MERGE_EMPTY_DATABASE;
        }
        old_to_new = (size_t *)malloc(source->type_count * sizeof(size_t));
        candidate = (DeficonsDatabase *)calloc(1, sizeof(*candidate));
        if (old_to_new == NULL || candidate == NULL)
        {
            set_error(error_out, DEFICONS_MERGE_OUT_OF_MEMORY, 0, 0);
            goto cleanup;
        }
        for (index = 0; index < source->type_count; index++)
        {
            old_to_new[index] = (size_t)-1;
        }
        for (index = 0; index < new_count; index++)
        {
            if (old_indices[index] >= source->type_count ||
                old_to_new[old_indices[index]] != (size_t)-1)
            {
                set_error(error_out, DEFICONS_MERGE_VALIDATION_ERROR,
                          index, (unsigned long)old_indices[index]);
                goto cleanup;
            }
            old_to_new[old_indices[index]] = index;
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
            size_t old_index = old_indices[index];
            int old_parent = new_parents[index];
            size_t name_size;

            candidate->types[index] = source->types[old_index];
            candidate->types[index].has_children = 0;
            if (old_parent >= 0)
            {
                if ((size_t)old_parent >= source->type_count ||
                    old_to_new[old_parent] == (size_t)-1 ||
                    old_to_new[old_parent] >= index)
                {
                    set_error(error_out, DEFICONS_MERGE_CYCLE,
                              index, (unsigned long)old_parent);
                    goto cleanup;
                }
                candidate->types[index].parent_index =
                    (int)old_to_new[old_parent];
                candidate->types[index].generation =
                    candidate->types[old_to_new[old_parent]].generation + 1;
                candidate->types[old_to_new[old_parent]].has_children = 1;
            }
            else
            {
                candidate->types[index].parent_index = -1;
                candidate->types[index].generation = 1;
            }
            if (old_index == renamed_old_index && new_name != NULL)
            {
                name_size = strlen(new_name);
                if (name_size == 0 || name_size >= DEFICONS_MAX_TYPE_NAME)
                {
                    set_error(error_out, DEFICONS_MERGE_INVALID_NAME,
                              index, (unsigned long)name_size);
                    goto cleanup;
                }
                strcpy(candidate->types[index].type_name, new_name);
            }
            if (candidate->types[index].generation >
                    DEFICONS_MAX_GENERATION)
            {
                set_error(error_out, DEFICONS_MERGE_UNSUPPORTED_DEPTH,
                          index, candidate->types[index].generation);
                goto cleanup;
            }
        }

        /* Transitions depend on all later types, so calculate their sizes now. */
        logical_payload_size = 0;
        for (index = 0; index < new_count; index++)
        {
            size_t old_index = old_indices[index];
            size_t record_size = source->records[old_index].record_size;
            size_t transition_size;
            if (old_index == renamed_old_index && new_name != NULL)
            {
                record_size = strlen(new_name) + 1 +
                    (record_size - strlen(source->types[old_index].type_name) - 1);
            }
            transition_size =
                transition_size_for_next(candidate->types, index, new_count);
            if (transition_size == (size_t)-1 ||
                !add_size(&logical_payload_size, record_size) ||
                !add_size(&logical_payload_size, transition_size))
            {
                set_error(error_out, DEFICONS_MERGE_VALIDATION_ERROR,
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
            source->payload_offset >
                DEFICONS_MAX_DATABASE_SIZE - padded_payload_size - 4)
        {
            set_error(error_out, DEFICONS_MERGE_SIZE_LIMIT,
                      padded_payload_size, 0);
            goto cleanup;
        }
        raw_size = source->payload_offset + padded_payload_size + 4;
        candidate->raw_data = (unsigned char *)malloc(raw_size);
        if (candidate->raw_data == NULL)
        {
            set_error(error_out, DEFICONS_MERGE_OUT_OF_MEMORY, raw_size, 0);
            goto cleanup;
        }
        candidate->raw_size = raw_size;
        candidate->payload_offset = source->payload_offset;
        candidate->payload_size = padded_payload_size;
        candidate->hunk_size_field_offset = source->hunk_size_field_offset;
        candidate->hunk_data_size_field_offset =
            source->hunk_data_size_field_offset;
        candidate->hunk_kind = source->hunk_kind;
        candidate->type_count = new_count;
        candidate->validation_cookie = DEFICONS_DATABASE_COOKIE;
        memcpy(candidate->raw_data, source->raw_data, source->payload_offset);

        for (index = 0; index < new_count; index++)
        {
            size_t old_index = old_indices[index];
            const DeficonsRawRecord *old_record = &source->records[old_index];
            const unsigned char *record =
                source->raw_data + source->payload_offset +
                old_record->payload_offset;
            size_t old_name_size =
                strlen(source->types[old_index].type_name);
            size_t record_size = old_record->record_size;
            size_t start = payload_position;

            if (old_index == renamed_old_index && new_name != NULL)
            {
                size_t new_name_size = strlen(new_name);
                memcpy(candidate->raw_data + candidate->payload_offset +
                           payload_position, new_name, new_name_size);
                payload_position += new_name_size;
                candidate->raw_data[candidate->payload_offset +
                                    payload_position++] = 0;
                memcpy(candidate->raw_data + candidate->payload_offset +
                           payload_position, record + old_name_size + 1,
                       old_record->record_size - old_name_size - 1);
                payload_position +=
                    old_record->record_size - old_name_size - 1;
                record_size = new_name_size + 1 +
                    old_record->record_size - old_name_size - 1;
            }
            else
            {
                memcpy(candidate->raw_data + candidate->payload_offset +
                           payload_position, record, record_size);
                payload_position += record_size;
            }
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
                   payload_position, 0,
               padded_payload_size - payload_position);
        write_u32(candidate->raw_data + raw_size - 4, HUNK_END);

        if (deficons_serialize_size(
                candidate, &serialized_size, &serialize_error) !=
                DEFICONS_SERIALIZE_OK)
        {
            set_error(error_out, DEFICONS_MERGE_SERIALIZER_ERROR,
                      serialize_error.offset, 0);
            goto cleanup;
        }
        serialized = (unsigned char *)malloc(serialized_size);
        if (serialized == NULL)
        {
            set_error(error_out, DEFICONS_MERGE_OUT_OF_MEMORY,
                      serialized_size, 0);
            goto cleanup;
        }
        if (deficons_serialize(
                candidate, serialized, serialized_size, &serialized_size,
                &serialize_error) != DEFICONS_SERIALIZE_OK ||
            deficons_parse_database(
                serialized, serialized_size, &parsed, &parse_error) !=
                DEFICONS_PARSE_OK ||
            parsed->type_count != new_count ||
            deficons_compatibility_check_database(
                parsed, &compatibility) != DEFICONS_COMPATIBILITY_OK)
        {
            set_error(error_out, DEFICONS_MERGE_VALIDATION_ERROR,
                      parse_error.offset, 0);
            goto cleanup;
        }
        *database_out = parsed;
        parsed = NULL;
        status = DEFICONS_MERGE_OK;

    cleanup:
        free(serialized);
        free(old_to_new);
        deficons_free_database(parsed);
        deficons_free_database(candidate);
        return status;
    }

static void write_u32(unsigned char *data, unsigned long value)
{
    data[0] = (unsigned char)(value >> 24);
    data[1] = (unsigned char)(value >> 16);
    data[2] = (unsigned char)(value >> 8);
    data[3] = (unsigned char)value;
}

static DeficonsMergeStatus validate_imported_type(
    const DeficonsImportedType *imported,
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
        DeficonsCompatibilityReport compatibility;
        DeficonsCompatibilityStatus compatibility_status =
            deficons_compatibility_check_database(
                parsed, &compatibility);
        if (compatibility_status ==
                DEFICONS_COMPATIBILITY_UNSAFE_EDITOR_RULE)
        {
            result = DEFICONS_MERGE_EDITOR_COMPATIBILITY;
            set_error(error_out, result,
                      compatibility.absolute_offset,
                      (unsigned long)compatibility.escaped_length);
        }
        else if (compatibility_status == DEFICONS_COMPATIBILITY_OK)
        {
            result = DEFICONS_MERGE_OK;
        }
        else
        {
            set_error(error_out, result, parse_error.offset,
                      (unsigned long)compatibility_status);
        }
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
    DeficonsCompatibilityReport compatibility;
    DeficonsCompatibilityStatus compatibility_status;
    DeficonsSerializeError serialize_error;
    size_t ignored;
    DeficonsSerializeStatus status;

    status = deficons_serialize_size(
        destination, &ignored, &serialize_error);

    if (status != DEFICONS_SERIALIZE_OK)
    {
        set_error(error_out, DEFICONS_MERGE_INVALID_DATABASE,
                  serialize_error.offset, (unsigned long)status);
        return DEFICONS_MERGE_INVALID_DATABASE;
    }
    compatibility_status = deficons_compatibility_check_database(
        destination, &compatibility);
    if (compatibility_status ==
            DEFICONS_COMPATIBILITY_UNSAFE_EDITOR_RULE)
    {
        set_error(error_out, DEFICONS_MERGE_EDITOR_COMPATIBILITY,
                  compatibility.absolute_offset,
                  (unsigned long)compatibility.escaped_length);
        return DEFICONS_MERGE_EDITOR_COMPATIBILITY;
    }
    if (compatibility_status != DEFICONS_COMPATIBILITY_OK)
    {
        set_error(error_out, DEFICONS_MERGE_INVALID_DATABASE, 0,
                  (unsigned long)compatibility_status);
        return DEFICONS_MERGE_INVALID_DATABASE;
    }
    return DEFICONS_MERGE_OK;
}

static DeficonsMergeStatus validate_destination_structure(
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

static size_t previous_sibling(const DeficonsDatabase *database,
                               size_t index,
                               int parent_index)
{
    size_t cursor = index;

    while (cursor != 0)
    {
        cursor--;
        if (database->types[cursor].parent_index == parent_index)
        {
            return cursor;
        }
        if (database->types[cursor].generation <=
            database->types[parent_index].generation)
        {
            break;
        }
    }
    return (size_t)-1;
}

static size_t next_sibling(const DeficonsDatabase *database,
                           size_t index,
                           int parent_index)
{
    size_t cursor = index + 1;

    while (cursor < database->type_count)
    {
        if (database->types[cursor].parent_index == parent_index)
        {
            return cursor;
        }
        if (database->types[cursor].generation <=
            database->types[parent_index].generation)
        {
            break;
        }
        cursor++;
    }
    return (size_t)-1;
}

static DeficonsMergeStatus resolve_insertion_index(
    const DeficonsDatabase *database,
    const DeficonsImportedType *imported,
    size_t parent_index,
    DeficonsMergePosition position,
    const char *reference_type,
    size_t *inserted_index_out,
    size_t *reference_index_out,
    DeficonsMergeError *error_out)
{
    size_t reference_index = 0;
    size_t matches = 0;
    size_t index;

    *reference_index_out = (size_t)-1;
    if (position == DEFICONS_MERGE_LAST_CHILD)
    {
        *inserted_index_out = find_subtree_end(database, parent_index);
        return DEFICONS_MERGE_OK;
    }
    if (position == DEFICONS_MERGE_FIRST_CHILD)
    {
        *inserted_index_out = parent_index + 1;
        return DEFICONS_MERGE_OK;
    }
    if ((position != DEFICONS_MERGE_BEFORE_TYPE &&
         position != DEFICONS_MERGE_AFTER_TYPE) ||
        reference_type == NULL || reference_type[0] == '\0')
    {
        set_error(error_out, DEFICONS_MERGE_INVALID_ARGUMENT, 0, 0);
        return DEFICONS_MERGE_INVALID_ARGUMENT;
    }
    if (icon_resolver_name_equal(reference_type, imported->type_name))
    {
        set_error(error_out, DEFICONS_MERGE_REFERENCE_IS_IMPORTED, 0, 0);
        return DEFICONS_MERGE_REFERENCE_IS_IMPORTED;
    }
    for (index = 0; index < database->type_count; index++)
    {
        if (icon_resolver_name_equal(
                database->types[index].type_name, reference_type))
        {
            reference_index = index;
            matches++;
        }
    }
    if (matches == 0)
    {
        set_error(error_out, DEFICONS_MERGE_REFERENCE_NOT_FOUND, 0, 0);
        return DEFICONS_MERGE_REFERENCE_NOT_FOUND;
    }
    if (matches > 1)
    {
        set_error(error_out, DEFICONS_MERGE_AMBIGUOUS_REFERENCE,
                  reference_index, (unsigned long)matches);
        return DEFICONS_MERGE_AMBIGUOUS_REFERENCE;
    }
    if (reference_index == parent_index)
    {
        set_error(error_out, DEFICONS_MERGE_REFERENCE_IS_PARENT,
                  reference_index, 0);
        return DEFICONS_MERGE_REFERENCE_IS_PARENT;
    }
    if (database->types[reference_index].parent_index !=
        (int)parent_index)
    {
        set_error(error_out, DEFICONS_MERGE_REFERENCE_NOT_SIBLING,
                  reference_index,
                  database->types[reference_index].parent_index < 0
                      ? 0UL
                      : (unsigned long)
                          database->types[reference_index].parent_index);
        return DEFICONS_MERGE_REFERENCE_NOT_SIBLING;
    }
    *reference_index_out = reference_index;
    *inserted_index_out = position == DEFICONS_MERGE_BEFORE_TYPE
        ? reference_index
        : find_subtree_end(database, reference_index);
    return DEFICONS_MERGE_OK;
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

static int source_name_at_index_matches(
    const DeficonsDatabase *source,
    size_t source_index,
    const DeficonsDatabase *merged,
    size_t merged_index)
{
    return source_index == (size_t)-1
        ? merged_index == (size_t)-1
        : merged_index != (size_t)-1 &&
          strcmp(source->types[source_index].type_name,
                 merged->types[merged_index].type_name) == 0;
}

static int insertion_position_preserved(
    const DeficonsDatabase *destination,
    const DeficonsDatabase *merged,
    size_t parent_index,
    size_t inserted_index,
    DeficonsMergePosition position,
    size_t reference_index)
{
    int parent = (int)(parent_index < inserted_index
        ? parent_index : parent_index + 1);
    size_t expected_previous = (size_t)-1;
    size_t expected_next = (size_t)-1;
    size_t actual_previous;
    size_t actual_next;

    if (merged->types[inserted_index].parent_index != parent)
    {
        return 0;
    }
    if (position == DEFICONS_MERGE_FIRST_CHILD)
    {
        expected_next =
            parent_index + 1 < destination->type_count &&
            destination->types[parent_index + 1].parent_index ==
                (int)parent_index
            ? parent_index + 1
            : (size_t)-1;
    }
    else if (position == DEFICONS_MERGE_LAST_CHILD)
    {
        expected_previous = previous_sibling(
            destination, find_subtree_end(destination, parent_index),
            (int)parent_index);
    }
    else if (position == DEFICONS_MERGE_BEFORE_TYPE)
    {
        expected_previous = previous_sibling(
            destination, reference_index, (int)parent_index);
        expected_next = reference_index;
    }
    else
    {
        expected_previous = reference_index;
        expected_next = next_sibling(
            destination, reference_index, (int)parent_index);
    }
    actual_previous = previous_sibling(
        merged, inserted_index, parent);
    actual_next = next_sibling(
        merged, inserted_index, parent);
    return source_name_at_index_matches(
               destination, expected_previous,
               merged, actual_previous) &&
           source_name_at_index_matches(
               destination, expected_next,
               merged, actual_next);
}

static int remaining_records_preserved(
    const DeficonsDatabase *source,
    const DeficonsDatabase *deleted,
    size_t deleted_index)
{
    size_t old_index;
    size_t new_index = 0;

    if (source->type_count != deleted->type_count + 1)
    {
        return 0;
    }
    for (old_index = 0; old_index < source->type_count; old_index++)
    {
        const DeficonsRawRecord *old_record;
        const DeficonsRawRecord *new_record;
        int old_parent;
        int new_parent;
        const char *old_parent_name;
        const char *new_parent_name;

        if (old_index == deleted_index)
        {
            continue;
        }
        old_record = &source->records[old_index];
        new_record = &deleted->records[new_index];
        old_parent = source->types[old_index].parent_index;
        new_parent = deleted->types[new_index].parent_index;
        old_parent_name = old_parent < 0
            ? NULL : source->types[old_parent].type_name;
        new_parent_name = new_parent < 0
            ? NULL : deleted->types[new_parent].type_name;

        if (strcmp(source->types[old_index].type_name,
                   deleted->types[new_index].type_name) != 0 ||
            old_record->record_size != new_record->record_size ||
            memcmp(source->raw_data + source->payload_offset +
                       old_record->payload_offset,
                   deleted->raw_data + deleted->payload_offset +
                       new_record->payload_offset,
                   old_record->record_size) != 0 ||
            (old_parent_name == NULL) != (new_parent_name == NULL) ||
            (old_parent_name != NULL &&
             strcmp(old_parent_name, new_parent_name) != 0))
        {
            return 0;
        }
        new_index++;
    }
    return new_index == deleted->type_count;
}

static int replacement_database_preserved(
    const DeficonsDatabase *source,
    const DeficonsDatabase *replaced,
    size_t target_index)
{
    size_t index;

    if (source->type_count != replaced->type_count)
    {
        return 0;
    }
    for (index = 0; index < source->type_count; index++)
    {
        const DeficonsRawRecord *old_record = &source->records[index];
        const DeficonsRawRecord *new_record = &replaced->records[index];
        const unsigned char *old_transition =
            source->raw_data + source->payload_offset +
            old_record->payload_offset + old_record->record_size;
        const unsigned char *new_transition =
            replaced->raw_data + replaced->payload_offset +
            new_record->payload_offset + new_record->record_size;

        if (strcmp(source->types[index].type_name,
                   replaced->types[index].type_name) != 0 ||
            source->types[index].parent_index !=
                replaced->types[index].parent_index ||
            source->types[index].generation !=
                replaced->types[index].generation ||
            old_record->transition_size != new_record->transition_size ||
            memcmp(old_transition, new_transition,
                   old_record->transition_size) != 0)
        {
            return 0;
        }
        if (index != target_index &&
            (old_record->record_size != new_record->record_size ||
             memcmp(source->raw_data + source->payload_offset +
                        old_record->payload_offset,
                    replaced->raw_data + replaced->payload_offset +
                        new_record->payload_offset,
                    old_record->record_size) != 0))
        {
            return 0;
        }
    }
    return 1;
}

DeficonsMergeStatus deficons_merge_insert_type(
    const DeficonsDatabase *destination,
    const DeficonsImportedType *imported,
    DeficonsMergePosition position,
    const char *reference_type,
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
    size_t reference_index = (size_t)-1;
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

    status = resolve_insertion_index(
        destination, imported, parent_index, position, reference_type,
        &inserted_index, &reference_index, error_out);
    if (status != DEFICONS_MERGE_OK)
    {
        return status;
    }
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
            destination, parsed, inserted_index) ||
        !insertion_position_preserved(
            destination, parsed, parent_index, inserted_index,
            position, reference_index))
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

DeficonsMergeStatus deficons_merge_delete_leaf(
    const DeficonsDatabase *source,
    const char *type_name,
    DeficonsDeleteResult *result_out,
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
    size_t target_index = 0;
    size_t new_count;
    size_t index;
    int matches = 0;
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
    if (source == NULL || type_name == NULL || type_name[0] == '\0' ||
        result_out == NULL)
    {
        set_error(error_out, DEFICONS_MERGE_INVALID_ARGUMENT, 0, 0);
        return DEFICONS_MERGE_INVALID_ARGUMENT;
    }
    status = validate_destination_structure(source, error_out);
    if (status != DEFICONS_MERGE_OK)
    {
        return status;
    }
    status = DEFICONS_MERGE_VALIDATION_ERROR;
    for (index = 0; index < source->type_count; index++)
    {
        if (icon_resolver_name_equal(source->types[index].type_name,
                                     type_name))
        {
            target_index = index;
            matches++;
        }
    }
    if (matches == 0)
    {
        set_error(error_out, DEFICONS_MERGE_TYPE_NOT_FOUND, 0, 0);
        return DEFICONS_MERGE_TYPE_NOT_FOUND;
    }
    if (matches > 1)
    {
        set_error(error_out, DEFICONS_MERGE_AMBIGUOUS_TYPE,
                  target_index, (unsigned long)matches);
        return DEFICONS_MERGE_AMBIGUOUS_TYPE;
    }
    if (source->types[target_index].has_children)
    {
        set_error(error_out, DEFICONS_MERGE_TYPE_HAS_CHILDREN,
                  target_index, 0);
        return DEFICONS_MERGE_TYPE_HAS_CHILDREN;
    }
    if (source->type_count <= 1)
    {
        set_error(error_out, DEFICONS_MERGE_EMPTY_DATABASE, target_index, 0);
        return DEFICONS_MERGE_EMPTY_DATABASE;
    }

    new_count = source->type_count - 1;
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
        size_t old_index = index < target_index ? index : index + 1;
        int parent;

        candidate->types[index] = source->types[old_index];
        parent = candidate->types[index].parent_index;
        if (parent > (int)target_index)
        {
            candidate->types[index].parent_index = parent - 1;
        }
        candidate->types[index].has_children = 0;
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
        size_t transition_size = transition_size_for_next(
            candidate->types, index, new_count);

        if (transition_size == (size_t)-1 ||
            !add_size(&logical_payload_size,
                      source->records[index < target_index
                          ? index : index + 1].record_size) ||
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
        source->payload_offset >
            DEFICONS_MAX_DATABASE_SIZE - padded_payload_size - 4)
    {
        set_error(error_out, DEFICONS_MERGE_SIZE_LIMIT,
                  padded_payload_size, 0);
        goto cleanup;
    }
    raw_size = source->payload_offset + padded_payload_size + 4;
    candidate->raw_data = (unsigned char *)malloc(raw_size);
    if (candidate->raw_data == NULL)
    {
        set_error(error_out, DEFICONS_MERGE_OUT_OF_MEMORY, raw_size, 0);
        goto cleanup;
    }
    candidate->raw_size = raw_size;
    candidate->payload_offset = source->payload_offset;
    candidate->payload_size = padded_payload_size;
    candidate->hunk_size_field_offset = source->hunk_size_field_offset;
    candidate->hunk_data_size_field_offset =
        source->hunk_data_size_field_offset;
    candidate->hunk_kind = source->hunk_kind;
    candidate->type_count = new_count;
    memcpy(candidate->raw_data, source->raw_data, source->payload_offset);

    for (index = 0; index < new_count; index++)
    {
        size_t old_index = index < target_index ? index : index + 1;
        const DeficonsRawRecord *old_record = &source->records[old_index];
        const unsigned char *record =
            source->raw_data + source->payload_offset +
            old_record->payload_offset;
        size_t start = payload_position;

        memcpy(candidate->raw_data + candidate->payload_offset +
                   payload_position,
               record, old_record->record_size);
        payload_position += old_record->record_size;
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
        candidate->records[index].record_size = old_record->record_size;
        candidate->records[index].transition_size =
            payload_position - start - old_record->record_size;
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
        !remaining_records_preserved(source, parsed, target_index))
    {
        set_error(error_out, DEFICONS_MERGE_VALIDATION_ERROR,
                  parse_error.offset, (unsigned long)parse_status);
        goto cleanup;
    }
    {
        DeficonsCompatibilityReport compatibility;
        if (deficons_compatibility_check_database(
                parsed, &compatibility) != DEFICONS_COMPATIBILITY_OK)
        {
            set_error(error_out, DEFICONS_MERGE_EDITOR_COMPATIBILITY,
                      compatibility.absolute_offset,
                      (unsigned long)compatibility.escaped_length);
            goto cleanup;
        }
    }
    for (index = 0; index < parsed->type_count; index++)
    {
        if (icon_resolver_name_equal(parsed->types[index].type_name,
                                     type_name))
        {
            set_error(error_out, DEFICONS_MERGE_VALIDATION_ERROR,
                      index, 0);
            goto cleanup;
        }
    }

    result_out->database = parsed;
    result_out->deleted_index = target_index;
    result_out->original_type_count = source->type_count;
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

DeficonsMergeStatus deficons_merge_replace_type(
    const DeficonsDatabase *source,
    const DeficonsImportedType *imported,
    DeficonsReplaceResult *result_out,
    DeficonsMergeError *error_out)
{
    DeficonsMergeStatus status;
    DeficonsSerializeError serialize_error;
    DeficonsSerializeStatus serialize_status;
    DeficonsParseError parse_error;
    DeficonsParseStatus parse_status;
    DeficonsCompatibilityReport compatibility;
    DeficonsDatabase *candidate = NULL;
    DeficonsDatabase *parsed = NULL;
    unsigned char *serialized = NULL;
    unsigned char *replacement_record = NULL;
    size_t target_index = 0;
    size_t matches = 0;
    size_t imported_name_size;
    size_t stored_name_size;
    size_t replacement_size;
    size_t action_size;
    size_t logical_payload_size = 0;
    size_t padded_payload_size;
    size_t raw_size;
    size_t serialized_size = 0;
    size_t payload_position = 0;
    size_t index;
    int parent_matches;

    set_error(error_out, DEFICONS_MERGE_OK, 0, 0);
    if (result_out != NULL)
    {
        memset(result_out, 0, sizeof(*result_out));
    }
    if (source == NULL || imported == NULL || result_out == NULL)
    {
        set_error(error_out, DEFICONS_MERGE_INVALID_ARGUMENT, 0, 0);
        return DEFICONS_MERGE_INVALID_ARGUMENT;
    }
    status = validate_destination_structure(source, error_out);
    if (status != DEFICONS_MERGE_OK)
    {
        return status;
    }
    status = validate_imported_type(imported, error_out);
    if (status != DEFICONS_MERGE_OK)
    {
        return status;
    }
    for (index = 0; index < source->type_count; index++)
    {
        if (icon_resolver_name_equal(
                source->types[index].type_name, imported->type_name))
        {
            target_index = index;
            matches++;
        }
    }
    if (matches == 0)
    {
        set_error(error_out, DEFICONS_MERGE_TYPE_NOT_FOUND, 0, 0);
        return DEFICONS_MERGE_TYPE_NOT_FOUND;
    }
    if (matches > 1)
    {
        set_error(error_out, DEFICONS_MERGE_AMBIGUOUS_TYPE,
                  target_index, (unsigned long)matches);
        return DEFICONS_MERGE_AMBIGUOUS_TYPE;
    }
    result_out->replaced_index = target_index;
    if (source->types[target_index].parent_index < 0)
    {
        parent_matches = !imported->has_parent;
    }
    else
    {
        parent_matches = imported->has_parent &&
            imported->parent_name[0] != '\0' &&
            icon_resolver_name_equal(
                source->types[
                    source->types[target_index].parent_index].type_name,
                imported->parent_name);
    }
    if (!parent_matches)
    {
        set_error(error_out, DEFICONS_MERGE_PARENT_MISMATCH,
                  target_index, 0);
        return DEFICONS_MERGE_PARENT_MISMATCH;
    }

    imported_name_size = strlen(imported->type_name);
    stored_name_size =
        strlen(source->types[target_index].type_name);
    action_size = imported->record_size - imported_name_size - 1;
    if (action_size > (size_t)-1 - stored_name_size - 1)
    {
        set_error(error_out, DEFICONS_MERGE_SIZE_LIMIT,
                  imported->record_size, 0);
        return DEFICONS_MERGE_SIZE_LIMIT;
    }
    replacement_size = stored_name_size + 1 + action_size;
    replacement_record = (unsigned char *)malloc(replacement_size);
    if (replacement_record == NULL)
    {
        set_error(error_out, DEFICONS_MERGE_OUT_OF_MEMORY,
                  replacement_size, 0);
        return DEFICONS_MERGE_OUT_OF_MEMORY;
    }
    memcpy(replacement_record,
           source->types[target_index].type_name, stored_name_size);
    replacement_record[stored_name_size] = 0;
    memcpy(replacement_record + stored_name_size + 1,
           imported->record + imported_name_size + 1, action_size);

    status = DEFICONS_MERGE_VALIDATION_ERROR;
    candidate = (DeficonsDatabase *)calloc(1, sizeof(*candidate));
    if (candidate == NULL)
    {
        set_error(error_out, DEFICONS_MERGE_OUT_OF_MEMORY, 0, 0);
        goto cleanup;
    }
    candidate->types =
        (DeficonType *)malloc(source->type_count * sizeof(DeficonType));
    candidate->records =
        (DeficonsRawRecord *)malloc(
            source->type_count * sizeof(DeficonsRawRecord));
    if (candidate->types == NULL || candidate->records == NULL)
    {
        set_error(error_out, DEFICONS_MERGE_OUT_OF_MEMORY, 0, 0);
        goto cleanup;
    }
    memcpy(candidate->types, source->types,
           source->type_count * sizeof(DeficonType));

    for (index = 0; index < source->type_count; index++)
    {
        size_t record_size = index == target_index
            ? replacement_size : source->records[index].record_size;
        if (!add_size(&logical_payload_size, record_size) ||
            !add_size(&logical_payload_size,
                      source->records[index].transition_size))
        {
            set_error(error_out, DEFICONS_MERGE_SIZE_LIMIT, index, 0);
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
        source->payload_offset >
            DEFICONS_MAX_DATABASE_SIZE - padded_payload_size - 4)
    {
        set_error(error_out, DEFICONS_MERGE_SIZE_LIMIT,
                  padded_payload_size, 0);
        goto cleanup;
    }
    raw_size = source->payload_offset + padded_payload_size + 4;
    candidate->raw_data = (unsigned char *)malloc(raw_size);
    if (candidate->raw_data == NULL)
    {
        set_error(error_out, DEFICONS_MERGE_OUT_OF_MEMORY, raw_size, 0);
        goto cleanup;
    }
    candidate->raw_size = raw_size;
    candidate->payload_offset = source->payload_offset;
    candidate->payload_size = padded_payload_size;
    candidate->hunk_size_field_offset = source->hunk_size_field_offset;
    candidate->hunk_data_size_field_offset =
        source->hunk_data_size_field_offset;
    candidate->hunk_kind = source->hunk_kind;
    candidate->type_count = source->type_count;
    memcpy(candidate->raw_data, source->raw_data,
           source->payload_offset);
    for (index = 0; index < source->type_count; index++)
    {
        const DeficonsRawRecord *old_record = &source->records[index];
        const unsigned char *record = index == target_index
            ? replacement_record
            : source->raw_data + source->payload_offset +
                  old_record->payload_offset;
        size_t record_size = index == target_index
            ? replacement_size : old_record->record_size;
        size_t start = payload_position;

        memcpy(candidate->raw_data + candidate->payload_offset +
                   payload_position, record, record_size);
        payload_position += record_size;
        memcpy(candidate->raw_data + candidate->payload_offset +
                   payload_position,
               source->raw_data + source->payload_offset +
                   old_record->payload_offset + old_record->record_size,
               old_record->transition_size);
        payload_position += old_record->transition_size;
        candidate->records[index].payload_offset = start;
        candidate->records[index].record_size = record_size;
        candidate->records[index].transition_size =
            old_record->transition_size;
    }
    candidate->raw_data[candidate->payload_offset +
                        payload_position++] = 0;
    memset(candidate->raw_data + candidate->payload_offset +
               payload_position, 0,
           padded_payload_size - payload_position);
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
        parsed->type_count != source->type_count ||
        parsed->records[target_index].record_size != replacement_size ||
        memcmp(parsed->raw_data + parsed->payload_offset +
                   parsed->records[target_index].payload_offset,
               replacement_record, replacement_size) != 0 ||
        !replacement_database_preserved(source, parsed, target_index))
    {
        set_error(error_out, DEFICONS_MERGE_VALIDATION_ERROR,
                  parse_error.offset, (unsigned long)parse_status);
        goto cleanup;
    }
    if (deficons_compatibility_check_database(
            parsed, &compatibility) != DEFICONS_COMPATIBILITY_OK)
    {
        set_error(error_out, DEFICONS_MERGE_EDITOR_COMPATIBILITY,
                  compatibility.absolute_offset,
                  (unsigned long)compatibility.escaped_length);
        goto cleanup;
    }

    result_out->database = parsed;
    result_out->replaced_index = target_index;
    result_out->original_type_count = source->type_count;
    result_out->original_record_size =
        source->records[target_index].record_size;
    result_out->replacement_record_size = replacement_size;
    result_out->name_spelling_preserved =
        strcmp(imported->type_name,
               source->types[target_index].type_name) != 0;
    result_out->identical_record =
        replacement_size == source->records[target_index].record_size &&
        memcmp(replacement_record,
               source->raw_data + source->payload_offset +
                   source->records[target_index].payload_offset,
               replacement_size) == 0;
    for (index = 0; index < source->type_count; index++)
    {
        if (source->types[index].parent_index == (int)target_index)
        {
            result_out->immediate_child_count++;
        }
    }
    result_out->descendant_count =
        find_subtree_end(source, target_index) - target_index - 1;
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
    free(replacement_record);
    deficons_free_database(candidate);
    return status;
}

DeficonsMergeStatus deficons_merge_delete_subtree(
    const DeficonsDatabase *source,
    const char *type_name,
    DeficonsDeleteResult *result_out,
    DeficonsMergeError *error_out)
{
    size_t *old_indices = NULL;
    int *new_parents = NULL;
    size_t target = (size_t)-1;
    size_t end;
    size_t count = 0;
    size_t matches = 0;
    size_t index;
    size_t output_index = 0;
    DeficonsMergeStatus status;

    if (result_out != NULL)
    {
        memset(result_out, 0, sizeof(*result_out));
    }
    set_error(error_out, DEFICONS_MERGE_OK, 0, 0);
    if (source == NULL || type_name == NULL || type_name[0] == '\0' ||
        result_out == NULL)
    {
        set_error(error_out, DEFICONS_MERGE_INVALID_ARGUMENT, 0, 0);
        return DEFICONS_MERGE_INVALID_ARGUMENT;
    }
    status = validate_destination_structure(source, error_out);
    if (status != DEFICONS_MERGE_OK)
    {
        return status;
    }
    for (index = 0; index < source->type_count; index++)
    {
        if (icon_resolver_name_equal(
                source->types[index].type_name, type_name))
        {
            target = index;
            matches++;
        }
    }
    if (matches == 0)
    {
        set_error(error_out, DEFICONS_MERGE_TYPE_NOT_FOUND, 0, 0);
        return DEFICONS_MERGE_TYPE_NOT_FOUND;
    }
    if (matches > 1)
    {
        set_error(error_out, DEFICONS_MERGE_AMBIGUOUS_TYPE,
                  target, (unsigned long)matches);
        return DEFICONS_MERGE_AMBIGUOUS_TYPE;
    }
    end = find_subtree_end(source, target);
    if (end - target >= source->type_count)
    {
        set_error(error_out, DEFICONS_MERGE_EMPTY_DATABASE, target, 0);
        return DEFICONS_MERGE_EMPTY_DATABASE;
    }
    count = source->type_count - (end - target);
    old_indices = (size_t *)malloc(count * sizeof(size_t));
    new_parents = (int *)malloc(count * sizeof(int));
    if (old_indices == NULL || new_parents == NULL)
    {
        set_error(error_out, DEFICONS_MERGE_OUT_OF_MEMORY, 0, 0);
        status = DEFICONS_MERGE_OUT_OF_MEMORY;
        goto cleanup;
    }
    for (index = 0; index < source->type_count; index++)
    {
        if (index < target || index >= end)
        {
            old_indices[output_index] = index;
            new_parents[output_index] =
                source->types[index].parent_index;
            output_index++;
        }
    }
    status = rebuild_database(
        source, old_indices, new_parents, count, (size_t)-1, NULL,
        &result_out->database, error_out);
    if (status == DEFICONS_MERGE_OK)
    {
        result_out->deleted_index = target;
        result_out->deleted_end_index = end;
        result_out->deleted_count = end - target;
        result_out->original_type_count = source->type_count;
    }

cleanup:
    free(old_indices);
    free(new_parents);
    return status;
}

DeficonsMergeStatus deficons_merge_move_subtree(
    const DeficonsDatabase *source,
    const char *type_name,
    const char *parent_name,
    DeficonsMergePosition position,
    const char *reference_type,
    DeficonsHierarchyResult *result_out,
    DeficonsMergeError *error_out)
{
    size_t *remaining = NULL;
    size_t *old_indices = NULL;
    int *new_parents = NULL;
    size_t target = (size_t)-1;
    size_t subtree_end;
    size_t subtree_count;
    size_t remaining_count;
    size_t destination_parent = (size_t)-1;
    size_t reference = (size_t)-1;
    size_t insertion = (size_t)-1;
    size_t index;
    size_t cursor = 0;
    size_t matches = 0;
    int destination_parent_old = -1;
    DeficonsMergeStatus status;

    if (result_out != NULL)
    {
        memset(result_out, 0, sizeof(*result_out));
    }
    set_error(error_out, DEFICONS_MERGE_OK, 0, 0);
    if (source == NULL || type_name == NULL || type_name[0] == '\0' ||
        result_out == NULL)
    {
        set_error(error_out, DEFICONS_MERGE_INVALID_ARGUMENT, 0, 0);
        return DEFICONS_MERGE_INVALID_ARGUMENT;
    }
    status = validate_destination_structure(source, error_out);
    if (status != DEFICONS_MERGE_OK)
    {
        return status;
    }
    for (index = 0; index < source->type_count; index++)
    {
        if (icon_resolver_name_equal(
                source->types[index].type_name, type_name))
        {
            target = index;
            matches++;
        }
    }
    if (matches == 0)
    {
        set_error(error_out, DEFICONS_MERGE_TYPE_NOT_FOUND, 0, 0);
        return DEFICONS_MERGE_TYPE_NOT_FOUND;
    }
    if (matches > 1)
    {
        set_error(error_out, DEFICONS_MERGE_AMBIGUOUS_TYPE,
                  target, (unsigned long)matches);
        return DEFICONS_MERGE_AMBIGUOUS_TYPE;
    }
    subtree_end = find_subtree_end(source, target);
    subtree_count = subtree_end - target;
    remaining_count = source->type_count - subtree_count;
    destination_parent_old = source->types[target].parent_index;
    if (parent_name != NULL && parent_name[0] != '\0')
    {
        matches = 0;
        for (index = 0; index < source->type_count; index++)
        {
            if (icon_resolver_name_equal(
                    source->types[index].type_name, parent_name))
            {
                destination_parent = index;
                matches++;
            }
        }
        if (matches == 0)
        {
            set_error(error_out, DEFICONS_MERGE_PARENT_NOT_FOUND, 0, 0);
            return DEFICONS_MERGE_PARENT_NOT_FOUND;
        }
        if (matches > 1)
        {
            set_error(error_out, DEFICONS_MERGE_AMBIGUOUS_PARENT,
                      destination_parent, (unsigned long)matches);
            return DEFICONS_MERGE_AMBIGUOUS_PARENT;
        }
        if (destination_parent == target)
        {
            set_error(error_out, DEFICONS_MERGE_SELF_PARENT,
                      destination_parent, 0);
            return DEFICONS_MERGE_SELF_PARENT;
        }
        if (destination_parent > target &&
            destination_parent < subtree_end)
        {
            set_error(error_out, DEFICONS_MERGE_CYCLE,
                      destination_parent, 0);
            return DEFICONS_MERGE_CYCLE;
        }
        destination_parent_old = (int)destination_parent;
    }
    else if (destination_parent_old >= 0)
    {
        destination_parent = (size_t)destination_parent_old;
    }

    if (reference_type != NULL)
    {
        matches = 0;
        for (index = 0; index < source->type_count; index++)
        {
            if (icon_resolver_name_equal(
                    source->types[index].type_name, reference_type))
            {
                reference = index;
                matches++;
            }
        }
        if (matches == 0)
        {
            set_error(error_out, DEFICONS_MERGE_REFERENCE_NOT_FOUND, 0, 0);
            return DEFICONS_MERGE_REFERENCE_NOT_FOUND;
        }
        if (matches > 1)
        {
            set_error(error_out, DEFICONS_MERGE_AMBIGUOUS_REFERENCE,
                      reference, (unsigned long)matches);
            return DEFICONS_MERGE_AMBIGUOUS_REFERENCE;
        }
        if (reference >= target && reference < subtree_end)
        {
            set_error(error_out, DEFICONS_MERGE_REFERENCE_IS_SELECTED,
                      reference, 0);
            return DEFICONS_MERGE_REFERENCE_IS_SELECTED;
        }
        if (source->types[reference].parent_index !=
            destination_parent_old)
        {
            set_error(error_out, DEFICONS_MERGE_REFERENCE_NOT_SIBLING,
                      reference, 0);
            return DEFICONS_MERGE_REFERENCE_NOT_SIBLING;
        }
    }

    remaining = (size_t *)malloc(
        remaining_count == 0 ? sizeof(size_t) :
        remaining_count * sizeof(size_t));
    if (remaining == NULL)
    {
        set_error(error_out, DEFICONS_MERGE_OUT_OF_MEMORY, 0, 0);
        return DEFICONS_MERGE_OUT_OF_MEMORY;
    }
    for (index = 0; index < source->type_count; index++)
    {
        if (index < target || index >= subtree_end)
        {
            remaining[cursor++] = index;
        }
    }
    if (reference != (size_t)-1)
    {
        for (index = 0; index < remaining_count; index++)
        {
            if (remaining[index] == reference)
            {
                insertion = position == DEFICONS_MERGE_BEFORE_TYPE
                    ? index
                    : index + (find_subtree_end(source, reference) -
                               reference);
                break;
            }
        }
    }
    else if (destination_parent == (size_t)-1)
    {
        if (position == DEFICONS_MERGE_FIRST_CHILD)
        {
            insertion = 0;
        }
        else
        {
            insertion = remaining_count;
        }
    }
    else
    {
        for (index = 0; index < remaining_count; index++)
        {
            if (remaining[index] == destination_parent)
            {
                if (position == DEFICONS_MERGE_FIRST_CHILD)
                {
                    insertion = index + 1;
                }
                else
                {
                    size_t parent_end =
                        find_subtree_end(source, destination_parent);
                    insertion = 0;
                    while (insertion < remaining_count &&
                           remaining[insertion] < parent_end)
                    {
                        insertion++;
                    }
                }
                break;
            }
        }
    }
    if (insertion > remaining_count)
    {
        set_error(error_out, DEFICONS_MERGE_NO_MOVE, 0, 0);
        status = DEFICONS_MERGE_NO_MOVE;
        goto cleanup;
    }

    old_indices = (size_t *)malloc(source->type_count * sizeof(size_t));
    new_parents = (int *)malloc(source->type_count * sizeof(int));
    if (old_indices == NULL || new_parents == NULL)
    {
        set_error(error_out, DEFICONS_MERGE_OUT_OF_MEMORY, 0, 0);
        status = DEFICONS_MERGE_OUT_OF_MEMORY;
        goto cleanup;
    }
    for (index = 0; index < insertion; index++)
    {
        old_indices[index] = remaining[index];
    }
    for (index = 0; index < subtree_count; index++)
    {
        old_indices[insertion + index] = target + index;
    }
    for (index = insertion; index < remaining_count; index++)
    {
        old_indices[index + subtree_count] = remaining[index];
    }
    for (index = 0; index < source->type_count; index++)
    {
        size_t old_index = old_indices[index];
        new_parents[index] = old_index == target
            ? destination_parent_old
            : source->types[old_index].parent_index;
    }
    result_out->changed = 0;
    for (index = 0; index < source->type_count; index++)
    {
        if (old_indices[index] != index ||
            new_parents[index] !=
                source->types[old_indices[index]].parent_index)
        {
            result_out->changed = 1;
            break;
        }
    }
    if (!result_out->changed)
    {
        status = DEFICONS_MERGE_OK;
        result_out->database = NULL;
        result_out->selected_index = target;
        result_out->destination_parent_index = destination_parent;
        result_out->original_type_count = source->type_count;
        result_out->descendant_count = subtree_count - 1;
        result_out->original_parent_index =
            source->types[target].parent_index < 0
                ? (size_t)-1
                : (size_t)source->types[target].parent_index;
        goto cleanup;
    }
    status = rebuild_database(
        source, old_indices, new_parents, source->type_count,
        (size_t)-1, NULL, &result_out->database, error_out);
    if (status == DEFICONS_MERGE_OK)
    {
        result_out->selected_index = target;
        result_out->destination_parent_index = destination_parent;
        result_out->original_type_count = source->type_count;
        result_out->descendant_count = subtree_count - 1;
        result_out->original_parent_index =
            source->types[target].parent_index < 0
                ? (size_t)-1
                : (size_t)source->types[target].parent_index;
    }

cleanup:
    free(remaining);
    free(old_indices);
    free(new_parents);
    return status;
}

DeficonsMergeStatus deficons_merge_rename_type(
    const DeficonsDatabase *source,
    const char *type_name,
    const char *new_name,
    DeficonsHierarchyResult *result_out,
    DeficonsMergeError *error_out)
{
    size_t *old_indices = NULL;
    int *parents = NULL;
    size_t target = (size_t)-1;
    size_t matches = 0;
    size_t new_name_size;
    size_t index;
    DeficonsMergeStatus status;

    if (result_out != NULL)
    {
        memset(result_out, 0, sizeof(*result_out));
    }
    set_error(error_out, DEFICONS_MERGE_OK, 0, 0);
    if (source == NULL || type_name == NULL || type_name[0] == '\0' ||
        new_name == NULL || result_out == NULL)
    {
        set_error(error_out, DEFICONS_MERGE_INVALID_ARGUMENT, 0, 0);
        return DEFICONS_MERGE_INVALID_ARGUMENT;
    }
    new_name_size = strlen(new_name);
    if (new_name_size == 0 || new_name_size >= DEFICONS_MAX_TYPE_NAME)
    {
        set_error(error_out, DEFICONS_MERGE_INVALID_NAME,
                  0, (unsigned long)new_name_size);
        return DEFICONS_MERGE_INVALID_NAME;
    }
    for (index = 0; index < new_name_size; index++)
    {
        if ((unsigned char)new_name[index] < 0x20 ||
            (unsigned char)new_name[index] > 0x7e ||
            new_name[index] == '/' || new_name[index] == ':')
        {
            set_error(error_out, DEFICONS_MERGE_INVALID_NAME,
                      index, (unsigned long)(unsigned char)new_name[index]);
            return DEFICONS_MERGE_INVALID_NAME;
        }
    }
    status = validate_destination_structure(source, error_out);
    if (status != DEFICONS_MERGE_OK)
    {
        return status;
    }
    for (index = 0; index < source->type_count; index++)
    {
        if (icon_resolver_name_equal(
                source->types[index].type_name, type_name))
        {
            target = index;
            matches++;
        }
        if (index != target &&
            icon_resolver_name_equal(
                source->types[index].type_name, new_name))
        {
            set_error(error_out, DEFICONS_MERGE_DUPLICATE_TYPE,
                      index, 0);
            return DEFICONS_MERGE_DUPLICATE_TYPE;
        }
    }
    if (matches == 0)
    {
        set_error(error_out, DEFICONS_MERGE_TYPE_NOT_FOUND, 0, 0);
        return DEFICONS_MERGE_TYPE_NOT_FOUND;
    }
    if (matches > 1)
    {
        set_error(error_out, DEFICONS_MERGE_AMBIGUOUS_TYPE,
                  target, (unsigned long)matches);
        return DEFICONS_MERGE_AMBIGUOUS_TYPE;
    }
    result_out->selected_index = target;
    result_out->original_parent_index =
        source->types[target].parent_index < 0
            ? (size_t)-1
            : (size_t)source->types[target].parent_index;
    result_out->destination_parent_index = result_out->original_parent_index;
    result_out->original_type_count = source->type_count;
    result_out->descendant_count =
        find_subtree_end(source, target) - target - 1;
    if (strcmp(source->types[target].type_name, new_name) == 0)
    {
        result_out->changed = 0;
        return DEFICONS_MERGE_OK;
    }
    old_indices = (size_t *)malloc(source->type_count * sizeof(size_t));
    parents = (int *)malloc(source->type_count * sizeof(int));
    if (old_indices == NULL || parents == NULL)
    {
        set_error(error_out, DEFICONS_MERGE_OUT_OF_MEMORY, 0, 0);
        status = DEFICONS_MERGE_OUT_OF_MEMORY;
        goto cleanup;
    }
    for (index = 0; index < source->type_count; index++)
    {
        old_indices[index] = index;
        parents[index] = source->types[index].parent_index;
    }
    status = rebuild_database(
        source, old_indices, parents, source->type_count,
        target, new_name, &result_out->database, error_out);
    if (status == DEFICONS_MERGE_OK)
    {
        result_out->changed = 1;
    }

cleanup:
    free(old_indices);
    free(parents);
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

void deficons_delete_result_free(DeficonsDeleteResult *result)
{
    if (result != NULL)
    {
        deficons_free_database(result->database);
        memset(result, 0, sizeof(*result));
    }
}

void deficons_hierarchy_result_free(DeficonsHierarchyResult *result)
{
    if (result != NULL)
    {
        deficons_free_database(result->database);
        memset(result, 0, sizeof(*result));
    }
}

void deficons_replace_result_free(DeficonsReplaceResult *result)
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
        case DEFICONS_MERGE_EDITOR_COMPATIBILITY:
            return "database contains a rule unsafe for AmigaOS 3.2 Advanced Settings";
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
        case DEFICONS_MERGE_TYPE_NOT_FOUND:
            return "type was not found";
        case DEFICONS_MERGE_AMBIGUOUS_TYPE:
            return "type name is ambiguous";
        case DEFICONS_MERGE_TYPE_HAS_CHILDREN:
            return "type has child definitions";
        case DEFICONS_MERGE_EMPTY_DATABASE:
            return "deletion would leave an empty database";
        case DEFICONS_MERGE_REFERENCE_NOT_FOUND:
            return "position reference type was not found";
        case DEFICONS_MERGE_AMBIGUOUS_REFERENCE:
            return "position reference type is ambiguous";
        case DEFICONS_MERGE_REFERENCE_NOT_SIBLING:
            return "position reference is not an immediate sibling";
        case DEFICONS_MERGE_REFERENCE_IS_IMPORTED:
            return "position reference cannot be the imported type";
        case DEFICONS_MERGE_REFERENCE_IS_PARENT:
            return "position reference cannot be the imported parent's type";
        case DEFICONS_MERGE_PARENT_MISMATCH:
            return "replacement type parent does not match the database";
        case DEFICONS_MERGE_CYCLE:
            return "move would create a circular hierarchy";
        case DEFICONS_MERGE_REFERENCE_IS_SELECTED:
            return "position reference cannot be inside the selected subtree";
        case DEFICONS_MERGE_NO_MOVE:
            return "no move was specified";
        case DEFICONS_MERGE_INVALID_NAME:
            return "new type name is invalid";
        case DEFICONS_MERGE_NO_CHANGE:
            return "operation would not change the database";
        default:
            return "unknown merge error";
    }
}
