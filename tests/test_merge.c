#include "deficons_ini.h"
#include "deficons_merge.h"
#include "deficons_parser.h"
#include "deficons_serializer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TEST_BUFFER_SIZE (160UL * 1024UL)

typedef struct TestBuffer {
    unsigned char bytes[TEST_BUFFER_SIZE];
    size_t size;
} TestBuffer;

typedef struct ShapeType {
    const char *name;
    int parent;
} ShapeType;

static int append_bytes(TestBuffer *buffer,
                        const unsigned char *data,
                        size_t size)
{
    if (size > sizeof(buffer->bytes) - buffer->size)
    {
        return 0;
    }
    memcpy(buffer->bytes + buffer->size, data, size);
    buffer->size += size;
    return 1;
}

static int append_byte(TestBuffer *buffer, unsigned char value)
{
    return append_bytes(buffer, &value, 1);
}

static int append_u32(TestBuffer *buffer, unsigned long value)
{
    return append_byte(buffer, (unsigned char)(value >> 24)) &&
           append_byte(buffer, (unsigned char)(value >> 16)) &&
           append_byte(buffer, (unsigned char)(value >> 8)) &&
           append_byte(buffer, (unsigned char)value);
}

static int append_transitions(TestBuffer *buffer,
                              const ShapeType *types,
                              size_t index,
                              size_t count)
{
    int current = types[index].parent;
    int desired = index + 1 < count ? types[index + 1].parent : -1;

    if (desired == (int)index)
    {
        return append_byte(buffer, 1);
    }
    while (current != desired)
    {
        if (current < 0 || !append_byte(buffer, 2))
        {
            return 0;
        }
        current = types[current].parent;
    }
    return 1;
}

static int build_database(const ShapeType *types,
                          size_t count,
                          DeficonsDatabase **database_out)
{
    TestBuffer payload;
    TestBuffer database;
    DeficonsParseError error;
    size_t index;
    size_t padded;
    size_t words;

    payload.size = 0;
    database.size = 0;
    for (index = 0; index < count; index++)
    {
        static const unsigned char end = 0;
        if (!append_bytes(
                &payload, (const unsigned char *)types[index].name,
                strlen(types[index].name)) ||
            !append_byte(&payload, 0) ||
            !append_byte(&payload, end) ||
            !append_transitions(&payload, types, index, count))
        {
            return 0;
        }
    }
    if (!append_byte(&payload, 0))
    {
        return 0;
    }
    padded = (payload.size + 3) & ~(size_t)3;
    words = padded / 4;
    if (!append_u32(&database, 0x3f3) ||
        !append_u32(&database, 0) ||
        !append_u32(&database, 1) ||
        !append_u32(&database, 0) ||
        !append_u32(&database, 0) ||
        !append_u32(&database, (unsigned long)words) ||
        !append_u32(&database, 0x3ea) ||
        !append_u32(&database, (unsigned long)words) ||
        !append_bytes(&database, payload.bytes, payload.size))
    {
        return 0;
    }
    while (database.size < 32 + padded)
    {
        if (!append_byte(&database, 0))
        {
            return 0;
        }
    }
    if (!append_u32(&database, 0x3f2))
    {
        return 0;
    }
    return deficons_parse_database(
               database.bytes, database.size, database_out, &error) ==
           DEFICONS_PARSE_OK;
}

static int read_file(const char *path,
                     unsigned char **data_out,
                     size_t *size_out)
{
    FILE *file = fopen(path, "rb");
    long length;
    unsigned char *data;

    if (file == NULL ||
        fseek(file, 0, SEEK_END) != 0 ||
        (length = ftell(file)) < 0 ||
        fseek(file, 0, SEEK_SET) != 0)
    {
        if (file != NULL)
        {
            fclose(file);
        }
        return 0;
    }
    data = (unsigned char *)malloc(length == 0 ? 1 : (size_t)length);
    if (data == NULL)
    {
        fclose(file);
        return 0;
    }
    if (length != 0 &&
        fread(data, 1, (size_t)length, file) != (size_t)length)
    {
        free(data);
        fclose(file);
        return 0;
    }
    fclose(file);
    *data_out = data;
    *size_out = (size_t)length;
    return 1;
}

static int build_large_database(DeficonsDatabase **database_out)
{
    TestBuffer payload;
    TestBuffer database;
    DeficonsParseError error;
    size_t index;
    size_t pattern_size = 131024;
    size_t padded;

    payload.size = 0;
    database.size = 0;
    if (!append_bytes(&payload,
                      (const unsigned char *)"root\0",
                      5) ||
        !append_byte(&payload, 5) ||
        !append_byte(&payload, 'x'))
    {
        return 0;
    }
    for (index = 1; index < pattern_size; index++)
    {
        if (!append_byte(&payload, 'x'))
        {
            return 0;
        }
    }
    if (!append_byte(&payload, 0) ||
        !append_byte(&payload, 0) ||
        !append_byte(&payload, 0))
    {
        return 0;
    }
    padded = (payload.size + 3) & ~(size_t)3;
    if (!append_u32(&database, 0x3f3) ||
        !append_u32(&database, 0) ||
        !append_u32(&database, 1) ||
        !append_u32(&database, 0) ||
        !append_u32(&database, 0) ||
        !append_u32(&database, (unsigned long)(padded / 4)) ||
        !append_u32(&database, 0x3ea) ||
        !append_u32(&database, (unsigned long)(padded / 4)) ||
        !append_bytes(&database, payload.bytes, payload.size))
    {
        return 0;
    }
    while (database.size < 32 + padded)
    {
        if (!append_byte(&database, 0))
        {
            return 0;
        }
    }
    if (!append_u32(&database, 0x3f2))
    {
        return 0;
    }
    return deficons_parse_database(
               database.bytes, database.size, database_out, &error) ==
           DEFICONS_PARSE_OK;
}

static int make_imported(const char *name,
                         const char *parent,
                         DeficonsImportedType *imported)
{
    size_t name_size = strlen(name);

    memset(imported, 0, sizeof(*imported));
    strcpy(imported->type_name, name);
    if (parent != NULL)
    {
        imported->has_parent = 1;
        strcpy(imported->parent_name, parent);
    }
    imported->record_size = name_size + 2;
    imported->record = (unsigned char *)malloc(imported->record_size);
    if (imported->record == NULL)
    {
        return 0;
    }
    memcpy(imported->record, name, name_size);
    imported->record[name_size] = 0;
    imported->record[name_size + 1] = 0;
    imported->action_count = 1;
    return 1;
}

static int make_unsafe_imported(DeficonsImportedType *imported)
{
    static const char name[] = "unsafe";
    unsigned char *record;
    size_t position = 0;

    memset(imported, 0, sizeof(*imported));
    strcpy(imported->type_name, name);
    imported->has_parent = 1;
    strcpy(imported->parent_name, "Sound");
    imported->record_size = sizeof(name) - 1 + 1 + 1 + 3 + 21 + 1;
    record = (unsigned char *)malloc(imported->record_size);
    if (record == NULL)
    {
        return 0;
    }
    imported->record = record;
    memcpy(record + position, name, sizeof(name) - 1);
    position += sizeof(name) - 1;
    record[position++] = 0;
    record[position++] = 1;
    record[position++] = 0;
    record[position++] = 8;
    record[position++] = 21;
    memset(record + position, 0, 20);
    record[position + 20] = 'A';
    position += 21;
    record[position] = 0;
    imported->action_count = 2;
    return 1;
}

static int make_record_imported(const char *name,
                                const char *parent,
                                const unsigned char *action,
                                size_t action_size,
                                DeficonsImportedType *imported)
{
    size_t name_size = strlen(name);

    memset(imported, 0, sizeof(*imported));
    strcpy(imported->type_name, name);
    if (parent != NULL)
    {
        imported->has_parent = 1;
        strcpy(imported->parent_name, parent);
    }
    imported->record_size = name_size + 1 + action_size;
    imported->record = (unsigned char *)malloc(imported->record_size);
    if (imported->record == NULL)
    {
        return 0;
    }
    memcpy(imported->record, name, name_size);
    imported->record[name_size] = 0;
    memcpy(imported->record + name_size + 1, action, action_size);
    imported->action_count = action_size;
    return 1;
}

static size_t find_type(const DeficonsDatabase *database,
                        const char *name)
{
    size_t index;
    for (index = 0; index < database->type_count; index++)
    {
        if (strcmp(database->types[index].type_name, name) == 0)
        {
            return index;
        }
    }
    return (size_t)-1;
}

static int verify_serializable(const DeficonsDatabase *database)
{
    DeficonsSerializeError serialize_error;
    DeficonsParseError parse_error;
    DeficonsDatabase *reparsed = NULL;
    unsigned char *output;
    size_t output_size;
    int result = 0;

    if (deficons_serialize_size(
            database, &output_size, &serialize_error) !=
        DEFICONS_SERIALIZE_OK)
    {
        return 0;
    }
    output = (unsigned char *)malloc(output_size);
    if (output == NULL)
    {
        return 0;
    }
    if (deficons_serialize(
            database, output, output_size, &output_size,
            &serialize_error) == DEFICONS_SERIALIZE_OK &&
        deficons_parse_database(
            output, output_size, &reparsed, &parse_error) ==
            DEFICONS_PARSE_OK)
    {
        result = reparsed->type_count == database->type_count;
    }
    deficons_free_database(reparsed);
    free(output);
    return result;
}

static int verify_position_roundtrip(
    const DeficonsDatabase *original,
    const unsigned char *original_bytes,
    size_t original_size,
    const DeficonsImportedType *imported,
    DeficonsMergePosition position,
    const char *reference)
{
    DeficonsMergeResult inserted;
    DeficonsDeleteResult deleted;
    DeficonsMergeError error;
    DeficonsSerializeError serialize_error;
    unsigned char *serialized = NULL;
    size_t serialized_size = 0;
    int success = 0;

    memset(&inserted, 0, sizeof(inserted));
    memset(&deleted, 0, sizeof(deleted));
    if (deficons_merge_insert_type(
            original, imported, position, reference,
            &inserted, &error) != DEFICONS_MERGE_OK ||
        deficons_merge_delete_leaf(
            inserted.database, imported->type_name,
            &deleted, &error) != DEFICONS_MERGE_OK ||
        deficons_serialize_size(
            deleted.database, &serialized_size, &serialize_error) !=
            DEFICONS_SERIALIZE_OK ||
        (serialized = (unsigned char *)malloc(serialized_size)) == NULL ||
        deficons_serialize(
            deleted.database, serialized, serialized_size,
            &serialized_size, &serialize_error) !=
            DEFICONS_SERIALIZE_OK)
    {
        goto cleanup;
    }
    success = serialized_size == original_size &&
              memcmp(serialized, original_bytes, original_size) == 0;
cleanup:
    free(serialized);
    deficons_delete_result_free(&deleted);
    deficons_merge_result_free(&inserted);
    return success;
}

static int test_real_flac(const char *database_path,
                          const char *ini_path)
{
    static const unsigned char expected_record[] = {
        0x66, 0x6c, 0x61, 0x63, 0x00,
        0x01, 0x00, 0x00, 0x04, 0x66, 0x4c, 0x61, 0x43,
        0x07,
        0x05, 0x23, 0x3f, 0x2e, 0x66, 0x6c, 0x61, 0x63, 0x00,
        0x00
    };
    unsigned char *database_bytes = NULL;
    size_t database_size = 0;
    unsigned char *ini_bytes = NULL;
    size_t ini_size = 0;
    DeficonsDatabase *original = NULL;
    DeficonsImportedType imported;
    DeficonsIniError import_error;
    DeficonsParseError parse_error;
    DeficonsMergeError merge_error;
    DeficonsMergeResult result;
    DeficonsMergeResult reimported;
    DeficonsDeleteResult deleted;
    DeficonsMergeError delete_error;
    DeficonsSerializeError serialize_error;
    unsigned char *merged_bytes = NULL;
    unsigned char *deleted_bytes = NULL;
    unsigned char *reimported_bytes = NULL;
    size_t merged_size = 0;
    size_t deleted_size = 0;
    size_t reimported_size = 0;
    size_t flac_index;
    size_t wav_index;
    size_t picture_index;
    size_t index;
    int success = 0;

    memset(&imported, 0, sizeof(imported));
    memset(&result, 0, sizeof(result));
    memset(&reimported, 0, sizeof(reimported));
    memset(&deleted, 0, sizeof(deleted));
    if (!read_file(database_path, &database_bytes, &database_size) ||
        !read_file(ini_path, &ini_bytes, &ini_size) ||
        deficons_parse_database(
            database_bytes, database_size, &original, &parse_error) !=
            DEFICONS_PARSE_OK ||
        deficons_ini_import_type(
            ini_bytes, ini_size, &imported, &import_error) !=
            DEFICONS_INI_OK)
    {
        fprintf(stderr, "FAIL real merge fixture setup\n");
        goto cleanup;
    }
    if (deficons_merge_insert_type(
            original, &imported, DEFICONS_MERGE_LAST_CHILD, NULL,
            &result, &merge_error) != DEFICONS_MERGE_OK)
    {
        fprintf(stderr, "FAIL real FLAC merge: %s\n",
                deficons_merge_status_message(merge_error.status));
        goto cleanup;
    }
    if (!verify_position_roundtrip(
            original, database_bytes, database_size, &imported,
            DEFICONS_MERGE_FIRST_CHILD, NULL) ||
        !verify_position_roundtrip(
            original, database_bytes, database_size, &imported,
            DEFICONS_MERGE_LAST_CHILD, NULL) ||
        !verify_position_roundtrip(
            original, database_bytes, database_size, &imported,
            DEFICONS_MERGE_BEFORE_TYPE, "wav") ||
        !verify_position_roundtrip(
            original, database_bytes, database_size, &imported,
            DEFICONS_MERGE_AFTER_TYPE, "mp2"))
    {
        fprintf(stderr, "FAIL positioned FLAC delete round trip\n");
        goto cleanup;
    }
    flac_index = find_type(result.database, "flac");
    wav_index = find_type(result.database, "wav");
    picture_index = find_type(result.database, "picture");
    if (original->type_count != 124 ||
        result.database->type_count != 125 ||
        flac_index == (size_t)-1 ||
        wav_index == (size_t)-1 ||
        picture_index == (size_t)-1 ||
        flac_index != wav_index + 1 ||
        flac_index + 1 != picture_index ||
        result.database->types[flac_index].parent_index !=
            (int)find_type(result.database, "sound") ||
        result.database->records[flac_index].record_size != 24 ||
        memcmp(result.database->raw_data +
                   result.database->payload_offset +
                   result.database->records[flac_index].payload_offset,
               expected_record, sizeof(expected_record)) != 0 ||
        !verify_serializable(result.database))
    {
        fprintf(stderr, "FAIL real FLAC placement or record\n");
        goto cleanup;
    }
    for (index = 0; index < original->type_count; index++)
    {
        size_t new_index = index < flac_index ? index : index + 1;
        const DeficonsRawRecord *old_record = &original->records[index];
        const DeficonsRawRecord *new_record =
            &result.database->records[new_index];
        if (strcmp(original->types[index].type_name,
                   result.database->types[new_index].type_name) != 0 ||
            old_record->record_size != new_record->record_size ||
            memcmp(original->raw_data + original->payload_offset +
                       old_record->payload_offset,
                   result.database->raw_data +
                       result.database->payload_offset +
                       new_record->payload_offset,
                   old_record->record_size) != 0)
        {
            fprintf(stderr,
                    "FAIL original record changed at type %lu\n",
                    (unsigned long)index);
            goto cleanup;
        }
    }
    if (deficons_serialize_size(
            result.database, &merged_size, &serialize_error) !=
            DEFICONS_SERIALIZE_OK ||
        (merged_bytes = (unsigned char *)malloc(merged_size)) == NULL ||
        deficons_serialize(result.database, merged_bytes, merged_size,
                           &merged_size, &serialize_error) !=
            DEFICONS_SERIALIZE_OK ||
        deficons_merge_delete_leaf(
            result.database, "FLAC", &deleted, &delete_error) !=
            DEFICONS_MERGE_OK ||
        deficons_serialize_size(
            deleted.database, &deleted_size, &serialize_error) !=
            DEFICONS_SERIALIZE_OK ||
        (deleted_bytes = (unsigned char *)malloc(deleted_size)) == NULL ||
        deficons_serialize(deleted.database, deleted_bytes, deleted_size,
                           &deleted_size, &serialize_error) !=
            DEFICONS_SERIALIZE_OK ||
        deleted_size != database_size ||
        memcmp(deleted_bytes, database_bytes, database_size) != 0 ||
        deficons_merge_insert_type(
            deleted.database, &imported, DEFICONS_MERGE_LAST_CHILD, NULL,
            &reimported, &merge_error) != DEFICONS_MERGE_OK ||
        deficons_serialize_size(
            reimported.database, &reimported_size, &serialize_error) !=
            DEFICONS_SERIALIZE_OK ||
        (reimported_bytes =
             (unsigned char *)malloc(reimported_size)) == NULL ||
        deficons_serialize(reimported.database, reimported_bytes,
                           reimported_size, &reimported_size,
                           &serialize_error) != DEFICONS_SERIALIZE_OK ||
        reimported_size != merged_size ||
        memcmp(reimported_bytes, merged_bytes, merged_size) != 0)
    {
        fprintf(stderr,
                "FAIL FLAC import/delete/reimport binary round trip\n");
        goto cleanup;
    }
    printf("PASS FLAC import/delete is byte-identical to source; reimport is byte-identical to merge\n");
    success = 1;

cleanup:
    free(reimported_bytes);
    free(deleted_bytes);
    free(merged_bytes);
    deficons_delete_result_free(&deleted);
    deficons_merge_result_free(&reimported);
    deficons_merge_result_free(&result);
    deficons_ini_import_free(&imported);
    deficons_free_database(original);
    free(ini_bytes);
    free(database_bytes);
    return success;
}

static int delete_shape(const ShapeType *shape,
                        size_t count,
                        const char *name)
{
    DeficonsDatabase *database = NULL;
    DeficonsDeleteResult result;
    DeficonsMergeError error;
    size_t index;
    size_t previous = 0;
    int success = 0;

    memset(&result, 0, sizeof(result));
    if (!build_database(shape, count, &database) ||
        deficons_merge_delete_leaf(database, name, &result, &error) !=
            DEFICONS_MERGE_OK ||
        result.database->type_count + 1 != count ||
        !verify_serializable(result.database))
    {
        goto cleanup;
    }
    for (index = 0; index < result.database->type_count; index++)
    {
        size_t old_index = index < result.deleted_index ? index : index + 1;
        if (strcmp(result.database->types[index].type_name,
                   shape[old_index].name) != 0 ||
            (index != 0 && old_index <= previous))
        {
            goto cleanup;
        }
        previous = old_index;
    }
    success = 1;

cleanup:
    deficons_delete_result_free(&result);
    deficons_free_database(database);
    return success;
}

static int expect_delete_status(const DeficonsDatabase *database,
                                const char *name,
                                DeficonsMergeStatus expected)
{
    DeficonsDeleteResult result;
    DeficonsMergeError error;
    DeficonsMergeStatus actual;

    memset(&result, 0, sizeof(result));
    actual = deficons_merge_delete_leaf(database, name, &result, &error);
    if (actual != expected)
    {
        fprintf(stderr,
                "FAIL delete status: expected %s, got %s\n",
                deficons_merge_status_message(expected),
                deficons_merge_status_message(actual));
    }
    deficons_delete_result_free(&result);
    return actual == expected;
}

static int test_deletion_shapes(void)
{
    static const ShapeType nested[] = {
        {"root", -1},
        {"sound", 0},
        {"first", 1},
        {"branch", 1},
        {"deep", 3},
        {"leaf", 4},
        {"last", 1},
        {"other-root", -1},
        {"root-leaf", -1}
    };
    static const ShapeType single_child[] = {
        {"parent", -1},
        {"only-child", 0},
        {"other-root", -1}
    };
    static const ShapeType siblings[] = {
        {"parent", -1},
        {"first", 0},
        {"middle", 0},
        {"last", 0},
        {"other-root", -1}
    };
    static const ShapeType only_type[] = {
        {"only", -1}
    };
    static const ShapeType ambiguous[] = {
        {"Leaf", -1},
        {"leaf", -1},
        {"other", -1}
    };
    DeficonsDatabase *database = NULL;
    int success;

    success = delete_shape(nested, 9, "first") &&
              delete_shape(nested, 9, "last") &&
              delete_shape(nested, 9, "LEAF") &&
              delete_shape(nested, 9, "root-leaf") &&
              delete_shape(siblings, 5, "middle") &&
              delete_shape(single_child, 3, "only-child");
    if (!success ||
        !build_database(nested, 9, &database) ||
        !expect_delete_status(database, "sound",
                              DEFICONS_MERGE_TYPE_HAS_CHILDREN) ||
        !expect_delete_status(database, "missing",
                              DEFICONS_MERGE_TYPE_NOT_FOUND))
    {
        success = 0;
    }
    deficons_free_database(database);
    database = NULL;
    if (success &&
        (!build_database(ambiguous, 3, &database) ||
         !expect_delete_status(database, "LEAF",
                               DEFICONS_MERGE_AMBIGUOUS_TYPE)))
    {
        success = 0;
    }
    deficons_free_database(database);
    database = NULL;
    if (success &&
        (!build_database(only_type, 1, &database) ||
         !expect_delete_status(database, "only",
                               DEFICONS_MERGE_EMPTY_DATABASE)))
    {
        success = 0;
    }
    deficons_free_database(database);
    if (!success)
    {
        fprintf(stderr, "FAIL leaf deletion hierarchy coverage\n");
    }
    else
    {
        printf("PASS DELETE first/middle/last, deep, root and only-child leaf cases\n");
        printf("PASS DELETE rejects parent, missing, ambiguous and empty-result cases\n");
    }
    return success;
}

static int test_shape_and_parent(const ShapeType *shape,
                                 size_t count,
                                 const char *parent,
                                 const char *next)
{
    DeficonsDatabase *database = NULL;
    DeficonsImportedType imported;
    DeficonsMergeError error;
    DeficonsMergeResult result;
    size_t inserted;
    int success = 0;

    memset(&result, 0, sizeof(result));
    memset(&imported, 0, sizeof(imported));
    if (!build_database(shape, count, &database) ||
        !make_imported("new-type", parent, &imported))
    {
        goto cleanup;
    }
    if (deficons_merge_insert_type(
            database, &imported, DEFICONS_MERGE_LAST_CHILD, NULL,
            &result, &error) != DEFICONS_MERGE_OK)
    {
        goto cleanup;
    }
    inserted = find_type(result.database, "new-type");
    success = inserted != (size_t)-1 &&
              result.database->types[inserted].parent_index ==
                  (int)find_type(result.database, parent) &&
              (next == NULL ||
               inserted + 1 == find_type(result.database, next)) &&
              verify_serializable(result.database);

cleanup:
    deficons_merge_result_free(&result);
    deficons_ini_import_free(&imported);
    deficons_free_database(database);
    return success;
}

static int test_hierarchy_shapes(void)
{
    static const ShapeType shape[] = {
        {"root", -1},
        {"empty", 0},
        {"one", 0},
        {"one-child", 2},
        {"many", 0},
        {"many-a", 4},
        {"nested", 5},
        {"deep", 6},
        {"deep-child", 7},
        {"many-b", 4},
        {"after-root", -1},
        {"last-root", -1}
    };
    int result =
        test_shape_and_parent(shape, 12, "empty", "one") &&
        test_shape_and_parent(shape, 12, "one", "many") &&
        test_shape_and_parent(shape, 12, "many", "after-root") &&
        test_shape_and_parent(shape, 12, "nested", "many-b") &&
        test_shape_and_parent(shape, 12, "root", "after-root") &&
        test_shape_and_parent(shape, 12, "last-root", NULL);

    if (!result)
    {
        fprintf(stderr, "FAIL hierarchy shape coverage\n");
    }
    else
    {
        printf("PASS empty, one-child, multi-child, nested, deep and multi-root insertion\n");
    }
    return result;
}

static int expect_position_shape(
    const ShapeType *shape,
    size_t count,
    const char *parent,
    DeficonsMergePosition position,
    const char *reference,
    const char *previous,
    const char *next)
{
    DeficonsDatabase *database = NULL;
    DeficonsImportedType imported;
    DeficonsMergeError error;
    DeficonsMergeResult result;
    size_t inserted;
    int success = 0;

    memset(&result, 0, sizeof(result));
    memset(&imported, 0, sizeof(imported));
    if (!build_database(shape, count, &database) ||
        !make_imported("new-type", parent, &imported) ||
        deficons_merge_insert_type(
            database, &imported, position, reference,
            &result, &error) != DEFICONS_MERGE_OK)
    {
        goto cleanup;
    }
    inserted = find_type(result.database, "new-type");
    success = inserted != (size_t)-1 &&
              result.database->types[inserted].parent_index ==
                  (int)find_type(result.database, parent) &&
              verify_serializable(result.database);
    if (success && previous != NULL)
    {
        size_t cursor = inserted;
        success = 0;
        while (cursor != 0)
        {
            cursor--;
            if (result.database->types[cursor].parent_index ==
                result.database->types[inserted].parent_index)
            {
                success = strcmp(
                    result.database->types[cursor].type_name,
                    previous) == 0;
                break;
            }
        }
    }
    if (success && next != NULL)
    {
        size_t cursor = inserted + 1;
        success = 0;
        while (cursor < result.database->type_count)
        {
            if (result.database->types[cursor].parent_index ==
                result.database->types[inserted].parent_index)
            {
                success = strcmp(
                    result.database->types[cursor].type_name,
                    next) == 0;
                break;
            }
            cursor++;
        }
    }
cleanup:
    deficons_merge_result_free(&result);
    deficons_ini_import_free(&imported);
    deficons_free_database(database);
    return success;
}

static int test_position_shapes(void)
{
    static const ShapeType shape[] = {
        {"root", -1},
        {"empty", 0},
        {"sound", 0},
        {"first", 2},
        {"branch", 2},
        {"deep", 4},
        {"leaf", 5},
        {"middle", 2},
        {"last", 2},
        {"picture", 0},
        {"jpeg", 9}
    };
    int result =
        expect_position_shape(
            shape, 11, "sound", DEFICONS_MERGE_FIRST_CHILD, NULL,
            NULL, "first") &&
        expect_position_shape(
            shape, 11, "sound", DEFICONS_MERGE_LAST_CHILD, NULL,
            "last", NULL) &&
        expect_position_shape(
            shape, 11, "sound", DEFICONS_MERGE_BEFORE_TYPE, "first",
            NULL, "first") &&
        expect_position_shape(
            shape, 11, "sound", DEFICONS_MERGE_BEFORE_TYPE, "middle",
            "branch", "middle") &&
        expect_position_shape(
            shape, 11, "sound", DEFICONS_MERGE_BEFORE_TYPE, "last",
            "middle", "last") &&
        expect_position_shape(
            shape, 11, "sound", DEFICONS_MERGE_BEFORE_TYPE, "BrAnCh",
            "first", "branch") &&
        expect_position_shape(
            shape, 11, "sound", DEFICONS_MERGE_AFTER_TYPE, "first",
            "first", "branch") &&
        expect_position_shape(
            shape, 11, "sound", DEFICONS_MERGE_AFTER_TYPE, "branch",
            "branch", "middle") &&
        expect_position_shape(
            shape, 11, "sound", DEFICONS_MERGE_AFTER_TYPE, "last",
            "last", NULL) &&
        expect_position_shape(
            shape, 11, "empty", DEFICONS_MERGE_FIRST_CHILD, NULL,
            NULL, NULL) &&
        expect_position_shape(
            shape, 11, "empty", DEFICONS_MERGE_LAST_CHILD, NULL,
            NULL, NULL);

    if (!result)
    {
        fprintf(stderr, "FAIL insertion positioning hierarchy coverage\n");
    }
    else
    {
        printf("PASS FIRST, LAST, BEFORE and AFTER including complete subtrees\n");
    }
    return result;
}

static int expect_merge_status(const DeficonsDatabase *database,
                               const DeficonsImportedType *imported,
                               DeficonsMergeStatus expected)
{
    DeficonsMergeError error;
    DeficonsMergeResult result;
    DeficonsMergeStatus actual;

    memset(&result, 0, sizeof(result));
    actual = deficons_merge_insert_type(
        database, imported, DEFICONS_MERGE_LAST_CHILD, NULL,
        &result, &error);
    if (actual != expected)
    {
        fprintf(stderr,
                "FAIL merge status: expected %s, got %s "
                "(offset %lu detail %lu)\n",
                deficons_merge_status_message(expected),
                deficons_merge_status_message(actual),
                (unsigned long)error.offset,
                (unsigned long)error.detail);
    }
    deficons_merge_result_free(&result);
    return actual == expected;
}

static int expect_position_status(
    const DeficonsDatabase *database,
    const DeficonsImportedType *imported,
    DeficonsMergePosition position,
    const char *reference,
    DeficonsMergeStatus expected)
{
    DeficonsMergeError error;
    DeficonsMergeResult result;
    DeficonsMergeStatus actual;

    memset(&result, 0, sizeof(result));
    actual = deficons_merge_insert_type(
        database, imported, position, reference, &result, &error);
    if (actual != expected)
    {
        fprintf(stderr,
                "FAIL position status: expected %s, got %s\n",
                deficons_merge_status_message(expected),
                deficons_merge_status_message(actual));
    }
    deficons_merge_result_free(&result);
    return actual == expected;
}

static int test_position_failures(void)
{
    static const ShapeType shape[] = {
        {"root", -1},
        {"sound", 0},
        {"first", 1},
        {"branch", 1},
        {"deep", 3},
        {"Ref", 1},
        {"rEf", 1},
        {"picture", 0},
        {"jpeg", 7}
    };
    DeficonsDatabase *database = NULL;
    DeficonsImportedType imported;
    int result;

    memset(&imported, 0, sizeof(imported));
    if (!build_database(shape, 9, &database) ||
        !make_imported("new-type", "sound", &imported))
    {
        deficons_free_database(database);
        return 0;
    }
    result =
        expect_position_status(
            database, &imported, DEFICONS_MERGE_BEFORE_TYPE,
            NULL, DEFICONS_MERGE_INVALID_ARGUMENT) &&
        expect_position_status(
            database, &imported, DEFICONS_MERGE_AFTER_TYPE,
            "missing", DEFICONS_MERGE_REFERENCE_NOT_FOUND) &&
        expect_position_status(
            database, &imported, DEFICONS_MERGE_BEFORE_TYPE,
            "jpeg", DEFICONS_MERGE_REFERENCE_NOT_SIBLING) &&
        expect_position_status(
            database, &imported, DEFICONS_MERGE_BEFORE_TYPE,
            "deep", DEFICONS_MERGE_REFERENCE_NOT_SIBLING) &&
        expect_position_status(
            database, &imported, DEFICONS_MERGE_BEFORE_TYPE,
            "sound", DEFICONS_MERGE_REFERENCE_IS_PARENT) &&
        expect_position_status(
            database, &imported, DEFICONS_MERGE_BEFORE_TYPE,
            "new-type", DEFICONS_MERGE_REFERENCE_IS_IMPORTED) &&
        expect_position_status(
            database, &imported, DEFICONS_MERGE_BEFORE_TYPE,
            "REF", DEFICONS_MERGE_AMBIGUOUS_REFERENCE);
    deficons_ini_import_free(&imported);
    deficons_free_database(database);
    if (!result)
    {
        fprintf(stderr, "FAIL insertion positioning rejection coverage\n");
    }
    else
    {
        printf("PASS missing, foreign, descendant, parent, self and ambiguous references\n");
    }
    return result;
}

static int verify_replacement_preserves_shape(
    const DeficonsDatabase *source,
    const DeficonsDatabase *replaced,
    size_t target_index,
    const DeficonsImportedType *imported)
{
    size_t index;
    size_t imported_name_size = strlen(imported->type_name);
    size_t stored_name_size = strlen(source->types[target_index].type_name);

    if (source->type_count != replaced->type_count ||
        replaced->records[target_index].record_size !=
            stored_name_size + imported->record_size - imported_name_size)
    {
        return 0;
    }
    for (index = 0; index < source->type_count; index++)
    {
        const DeficonsRawRecord *old_record = &source->records[index];
        const DeficonsRawRecord *new_record = &replaced->records[index];

        if (strcmp(source->types[index].type_name,
                   replaced->types[index].type_name) != 0 ||
            source->types[index].parent_index !=
                replaced->types[index].parent_index ||
            source->types[index].generation !=
                replaced->types[index].generation ||
            old_record->transition_size != new_record->transition_size ||
            memcmp(source->raw_data + source->payload_offset +
                       old_record->payload_offset + old_record->record_size,
                   replaced->raw_data + replaced->payload_offset +
                       new_record->payload_offset + new_record->record_size,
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
    return memcmp(
        replaced->raw_data + replaced->payload_offset +
            replaced->records[target_index].payload_offset +
            stored_name_size + 1,
        imported->record + imported_name_size + 1,
        imported->record_size - imported_name_size - 1) == 0;
}

static int test_replacement_shapes(void)
{
    static const ShapeType shape[] = {
        {"Root", -1},
        {"sound", 0},
        {"first", 1},
        {"Parent", 1},
        {"deep", 3},
        {"leaf", 4},
        {"last", 1},
        {"OtherRoot", -1}
    };
    static const ShapeType ambiguous[] = {
        {"Target", -1},
        {"target", -1}
    };
    static const unsigned char short_action[] = { 0 };
    static const unsigned char match_action[] = {
        1, 0, 10, 3, 'x', 'y', 'z', 0
    };
    DeficonsDatabase *database = NULL;
    DeficonsDatabase *serialized_database = NULL;
    DeficonsImportedType imported;
    DeficonsReplaceResult replaced;
    DeficonsReplaceResult restored;
    DeficonsMergeError error;
    DeficonsParseError parse_error;
    DeficonsSerializeError serialize_error;
    unsigned char *bytes = NULL;
    size_t bytes_size = 0;
    size_t target;
    int success = 0;
    int stage = 0;

    memset(&imported, 0, sizeof(imported));
    memset(&replaced, 0, sizeof(replaced));
    memset(&restored, 0, sizeof(restored));
    if (!build_database(shape, 8, &database) ||
        !make_record_imported(
            "pArEnT", "SOUND", match_action, sizeof(match_action),
            &imported))
    {
        goto cleanup;
    }
    target = find_type(database, "Parent");
    if (deficons_merge_replace_type(
            database, &imported, &replaced, &error) !=
                DEFICONS_MERGE_OK ||
        replaced.replaced_index != target ||
        !replaced.name_spelling_preserved ||
        replaced.immediate_child_count != 1 ||
        replaced.descendant_count != 2 ||
        !verify_replacement_preserves_shape(
            database, replaced.database, target, &imported))
    {
        stage = 3;
        goto cleanup;
    }
    deficons_ini_import_free(&imported);
    if (!make_record_imported(
            "Parent", "sound", short_action, sizeof(short_action),
            &imported) ||
        deficons_merge_replace_type(
            replaced.database, &imported, &restored, &error) !=
                DEFICONS_MERGE_OK ||
        restored.original_record_size <= restored.replacement_record_size ||
        deficons_serialize_size(
            restored.database, &bytes_size, &serialize_error) !=
                DEFICONS_SERIALIZE_OK ||
        (bytes = (unsigned char *)malloc(bytes_size)) == NULL ||
        deficons_serialize(
            restored.database, bytes, bytes_size, &bytes_size,
            &serialize_error) != DEFICONS_SERIALIZE_OK ||
        deficons_parse_database(
            bytes, bytes_size, &serialized_database, &parse_error) !=
                DEFICONS_PARSE_OK)
    {
        stage = 4;
        goto cleanup;
    }
    if (!verify_replacement_preserves_shape(
            replaced.database, restored.database, target, &imported))
    {
        stage = 5;
        goto cleanup;
    }
    deficons_free_database(serialized_database);
    serialized_database = NULL;
    deficons_ini_import_free(&imported);
    deficons_replace_result_free(&restored);
    if (!make_record_imported(
            "rOoT", NULL, match_action, sizeof(match_action), &imported) ||
        deficons_merge_replace_type(
            database, &imported, &restored, &error) !=
                DEFICONS_MERGE_OK)
    {
        stage = 6;
        goto cleanup;
    }
    if (strcmp(restored.database->types[0].type_name, "Root") != 0)
    {
        stage = 7;
        goto cleanup;
    }
    deficons_replace_result_free(&restored);
    deficons_ini_import_free(&imported);
    if (!make_record_imported(
            "Parent", "wrong", short_action, sizeof(short_action),
            &imported) ||
        deficons_merge_replace_type(
            database, &imported, &restored, &error) !=
                DEFICONS_MERGE_PARENT_MISMATCH)
    {
        stage = 8;
        goto cleanup;
    }
    deficons_replace_result_free(&restored);
    deficons_ini_import_free(&imported);
    if (!make_record_imported(
            "missing", "sound", short_action, sizeof(short_action),
            &imported) ||
        deficons_merge_replace_type(
            database, &imported, &restored, &error) !=
                DEFICONS_MERGE_TYPE_NOT_FOUND)
    {
        stage = 9;
        goto cleanup;
    }
    deficons_free_database(database);
    database = NULL;
    if (!build_database(ambiguous, 2, &database))
    {
        stage = 10;
        goto cleanup;
    }
    deficons_ini_import_free(&imported);
    if (!make_record_imported(
            "TARGET", NULL, short_action, sizeof(short_action),
            &imported) ||
        deficons_merge_replace_type(
            database, &imported, &restored, &error) !=
                DEFICONS_MERGE_AMBIGUOUS_TYPE)
    {
        stage = 11;
        goto cleanup;
    }
    success = 1;

cleanup:
    free(bytes);
    deficons_free_database(serialized_database);
    deficons_replace_result_free(&restored);
    deficons_replace_result_free(&replaced);
    deficons_ini_import_free(&imported);
    deficons_free_database(database);
    if (!success)
    {
        fprintf(stderr,
                "FAIL replacement hierarchy and validation coverage "
                "(stage %d, status %s)\n",
                stage, deficons_merge_status_message(error.status));
    }
    else
    {
        printf("PASS replacement length, parent, descendant, root, spelling and rejection cases\n");
    }
    return success;
}

static int expect_identical_replacement(
    const ShapeType *shape,
    size_t count,
    const char *name,
    const char *parent)
{
    static const unsigned char end_action[] = { 0 };
    DeficonsDatabase *database = NULL;
    DeficonsImportedType imported;
    DeficonsReplaceResult result;
    DeficonsMergeError error;
    DeficonsSerializeError serialize_error;
    unsigned char *before = NULL;
    unsigned char *after = NULL;
    size_t before_size = 0;
    size_t after_size = 0;
    int success = 0;

    memset(&imported, 0, sizeof(imported));
    memset(&result, 0, sizeof(result));
    if (!build_database(shape, count, &database) ||
        !make_record_imported(
            name, parent, end_action, sizeof(end_action), &imported) ||
        deficons_serialize_size(
            database, &before_size, &serialize_error) !=
                DEFICONS_SERIALIZE_OK ||
        (before = (unsigned char *)malloc(before_size)) == NULL ||
        deficons_serialize(
            database, before, before_size, &before_size,
            &serialize_error) != DEFICONS_SERIALIZE_OK ||
        deficons_merge_replace_type(
            database, &imported, &result, &error) != DEFICONS_MERGE_OK ||
        !result.identical_record ||
        deficons_serialize_size(
            result.database, &after_size, &serialize_error) !=
                DEFICONS_SERIALIZE_OK ||
        (after = (unsigned char *)malloc(after_size)) == NULL ||
        deficons_serialize(
            result.database, after, after_size, &after_size,
            &serialize_error) != DEFICONS_SERIALIZE_OK)
    {
        goto cleanup;
    }
    success = before_size == after_size &&
              memcmp(before, after, before_size) == 0;

cleanup:
    free(after);
    free(before);
    deficons_replace_result_free(&result);
    deficons_ini_import_free(&imported);
    deficons_free_database(database);
    return success;
}

static int test_identical_replacement_positions(void)
{
    static const ShapeType shape[] = {
        {"parent", -1},
        {"first", 0},
        {"middle", 0},
        {"last", 0},
        {"only-parent", -1},
        {"only-child", 4}
    };
    int success =
        expect_identical_replacement(
            shape, 6, "first", "parent") &&
        expect_identical_replacement(
            shape, 6, "middle", "parent") &&
        expect_identical_replacement(
            shape, 6, "last", "parent") &&
        expect_identical_replacement(
            shape, 6, "only-child", "only-parent");

    if (!success)
    {
        fprintf(stderr, "FAIL identical replacement positions\n");
    }
    else
    {
        printf("PASS identical first, middle, last and only-child replacement\n");
    }
    return success;
}

static int test_failures(void)
{
    static const ShapeType basic[] = {
        {"Sound", -1},
        {"child", 0},
        {"sound", -1}
    };
    static ShapeType limit[DEFICONS_MAX_TYPES];
    DeficonsDatabase *database = NULL;
    DeficonsImportedType imported;
    ShapeType *depth_types = NULL;
    char (*depth_names)[16] = NULL;
    char (*limit_names)[16] = NULL;
    size_t index;
    int result = 1;

    memset(&imported, 0, sizeof(imported));
    if (!build_database(basic, 3, &database))
    {
        return 0;
    }
    if (!make_imported("new", "missing", &imported))
    {
        result = 0;
    }
    result = result &&
             expect_merge_status(database, &imported,
                                 DEFICONS_MERGE_PARENT_NOT_FOUND);
    deficons_ini_import_free(&imported);
    if (!make_imported("new", "sOuNd", &imported))
    {
        result = 0;
    }
    result = result &&
             expect_merge_status(database, &imported,
                                 DEFICONS_MERGE_AMBIGUOUS_PARENT);
    deficons_ini_import_free(&imported);
    if (!make_imported("ChIlD", "Sound", &imported))
    {
        result = 0;
    }
    result = result &&
             expect_merge_status(database, &imported,
                                 DEFICONS_MERGE_DUPLICATE_TYPE);
    deficons_ini_import_free(&imported);
    if (!make_imported("Sound", "sOuNd", &imported))
    {
        result = 0;
    }
    result = result &&
             expect_merge_status(database, &imported,
                                 DEFICONS_MERGE_SELF_PARENT);
    deficons_ini_import_free(&imported);
    if (!make_imported("new", "Sound", &imported))
    {
        result = 0;
    }
    imported.record[strlen(imported.type_name) + 1] = 99;
    result = result &&
             expect_merge_status(database, &imported,
                                 DEFICONS_MERGE_INVALID_IMPORTED_TYPE);
    deficons_ini_import_free(&imported);
    if (!make_unsafe_imported(&imported))
    {
        result = 0;
    }
    result = result &&
             expect_merge_status(
                 database, &imported,
                 DEFICONS_MERGE_EDITOR_COMPATIBILITY);
    deficons_ini_import_free(&imported);
    deficons_free_database(database);
    database = NULL;

    depth_types = (ShapeType *)malloc(
        DEFICONS_MAX_GENERATION * sizeof(ShapeType));
    depth_names = (char (*)[16])malloc(
        DEFICONS_MAX_GENERATION * sizeof(*depth_names));
    if (depth_types == NULL || depth_names == NULL)
    {
        result = 0;
        goto cleanup;
    }
    for (index = 0; index < DEFICONS_MAX_GENERATION; index++)
    {
        sprintf(depth_names[index], "d%03lu", (unsigned long)index);
        depth_types[index].name = depth_names[index];
        depth_types[index].parent = index == 0 ? -1 : (int)index - 1;
    }
    if (!build_database(
            depth_types, DEFICONS_MAX_GENERATION, &database) ||
        !make_imported("new", depth_names[DEFICONS_MAX_GENERATION - 1],
                       &imported))
    {
        result = 0;
        goto cleanup;
    }
    result = result &&
             expect_merge_status(database, &imported,
                                 DEFICONS_MERGE_UNSUPPORTED_DEPTH);
    deficons_ini_import_free(&imported);
    deficons_free_database(database);
    database = NULL;
    free(depth_types);
    free(depth_names);
    depth_types = NULL;
    depth_names = NULL;

    limit_names = (char (*)[16])malloc(
        DEFICONS_MAX_TYPES * sizeof(*limit_names));
    if (limit_names == NULL)
    {
        result = 0;
        goto cleanup;
    }
    for (index = 0; index < DEFICONS_MAX_TYPES; index++)
    {
        sprintf(limit_names[index], "r%03lu", (unsigned long)index);
        limit[index].name = limit_names[index];
        limit[index].parent = -1;
    }
    if (!build_database(limit, DEFICONS_MAX_TYPES, &database) ||
        !make_imported("new", limit_names[0], &imported))
    {
        result = 0;
        goto cleanup;
    }
    result = result &&
             expect_merge_status(database, &imported,
                                 DEFICONS_MERGE_TYPE_LIMIT);
    deficons_ini_import_free(&imported);
    deficons_free_database(database);
    database = NULL;

    if (!build_large_database(&database) ||
        !make_imported("new", "root", &imported))
    {
        result = 0;
        goto cleanup;
    }
    result = result &&
             expect_merge_status(database, &imported,
                                 DEFICONS_MERGE_EDITOR_COMPATIBILITY);

cleanup:
    deficons_ini_import_free(&imported);
    deficons_free_database(database);
    free(depth_types);
    free(depth_names);
    free(limit_names);
    if (!result)
    {
        fprintf(stderr, "FAIL merge rejection coverage\n");
    }
    else
    {
        printf("PASS missing, ambiguous, duplicate, invalid, compatibility, depth and count rejection\n");
    }
    return result;
}

static int test_hierarchy_mutations(void)
{
    static const ShapeType shape[] = {
        {"ascii", -1},
        {"basic", 0},
        {"bbasic", 1},
        {"deep", 2},
        {"c", 0},
        {"cpp", 0},
        {"picture", -1},
        {"bitmap", 6}
    };
    DeficonsDatabase *database = NULL;
    DeficonsDeleteResult deleted;
    DeficonsHierarchyResult moved;
    DeficonsHierarchyResult renamed;
    DeficonsMergeError error;
    int success = 1;

    memset(&deleted, 0, sizeof(deleted));
    memset(&moved, 0, sizeof(moved));
    memset(&renamed, 0, sizeof(renamed));
    if (!build_database(shape, 8, &database))
    {
        return 0;
    }
    success &= deficons_merge_delete_leaf(
                   database, "basic", &deleted, &error) ==
                   DEFICONS_MERGE_TYPE_HAS_CHILDREN;
    deficons_delete_result_free(&deleted);
    success &= deficons_merge_delete_subtree(
                   database, "basic", &deleted, &error) ==
                   DEFICONS_MERGE_OK &&
               deleted.deleted_count == 3 &&
               deleted.database->type_count == 5 &&
               strcmp(deleted.database->types[1].type_name, "c") == 0 &&
               strcmp(deleted.database->types[2].type_name, "cpp") == 0 &&
               verify_serializable(deleted.database);
    deficons_delete_result_free(&deleted);
    success &= deficons_merge_delete_subtree(
                   database, "ascii", &deleted, &error) ==
                   DEFICONS_MERGE_OK &&
               deleted.database->type_count == 2;
    deficons_delete_result_free(&deleted);

    success &= deficons_merge_move_subtree(
                   database, "bbasic", "ascii",
                   DEFICONS_MERGE_LAST_CHILD, NULL,
                   &moved, &error) == DEFICONS_MERGE_OK &&
               moved.descendant_count == 1 &&
               strcmp(moved.database->types[4].type_name, "bbasic") == 0 &&
               moved.database->types[4].parent_index == 0 &&
               moved.database->types[5].parent_index == 4 &&
               verify_serializable(moved.database);
    deficons_hierarchy_result_free(&moved);
    success &= deficons_merge_move_subtree(
                   database, "cpp", NULL, DEFICONS_MERGE_FIRST_CHILD,
                   NULL, &moved, &error) == DEFICONS_MERGE_OK &&
               strcmp(moved.database->types[1].type_name, "cpp") == 0 &&
               moved.database->types[1].parent_index == 0;
    deficons_hierarchy_result_free(&moved);
    success &= deficons_merge_move_subtree(
                   database, "basic", "bbasic",
                   DEFICONS_MERGE_LAST_CHILD, NULL,
                   &moved, &error) == DEFICONS_MERGE_CYCLE;
    deficons_hierarchy_result_free(&moved);
    success &= deficons_merge_move_subtree(
                   database, "c", NULL, DEFICONS_MERGE_BEFORE_TYPE,
                   "cpp", &moved, &error) == DEFICONS_MERGE_OK &&
               !moved.changed;
    deficons_hierarchy_result_free(&moved);

    success &= deficons_merge_rename_type(
                   database, "basic", "basiclang",
                   &renamed, &error) == DEFICONS_MERGE_OK &&
               strcmp(renamed.database->types[1].type_name,
                      "basiclang") == 0 &&
               renamed.database->types[2].parent_index == 1 &&
               verify_serializable(renamed.database);
    deficons_hierarchy_result_free(&renamed);
    success &= deficons_merge_rename_type(
                   database, "basic", "BASIC",
                   &renamed, &error) == DEFICONS_MERGE_OK &&
               renamed.changed &&
               strcmp(renamed.database->types[1].type_name, "BASIC") == 0;
    deficons_hierarchy_result_free(&renamed);
    success &= deficons_merge_rename_type(
                   database, "basic", "bad/name",
                   &renamed, &error) == DEFICONS_MERGE_INVALID_NAME;
    deficons_hierarchy_result_free(&renamed);
    success &= deficons_merge_rename_type(
                   database, "basic", "basic",
                   &renamed, &error) == DEFICONS_MERGE_OK &&
               !renamed.changed;
    deficons_hierarchy_result_free(&renamed);
    success &= deficons_merge_delete_subtree(
                   database, "missing", &deleted, &error) ==
                   DEFICONS_MERGE_TYPE_NOT_FOUND;

    deficons_delete_result_free(&deleted);
    deficons_free_database(database);
    if (!success)
    {
        fprintf(stderr, "FAIL hierarchical delete, move and rename coverage\n");
    }
    else
    {
        printf("PASS hierarchical subtree delete, move and rename coverage\n");
    }
    return success;
}

int main(int argc, char **argv)
{
    int success;

    if (argc != 3)
    {
        fprintf(stderr, "Usage: %s SAMPLE FLAC_INI\n", argv[0]);
        return 2;
    }
    success = test_real_flac(argv[1], argv[2]) &&
              test_deletion_shapes() &&
              test_hierarchy_shapes() &&
              test_position_shapes() &&
              test_position_failures() &&
              test_replacement_shapes() &&
              test_identical_replacement_positions() &&
              test_hierarchy_mutations() &&
              test_failures();
    return success ? 0 : 1;
}
