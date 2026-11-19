#include "deficons_json_import.h"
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
                         DeficonsJsonImportType *imported)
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

static int test_real_flac(const char *database_path,
                          const char *json_path)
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
    unsigned char *json_bytes = NULL;
    size_t json_size = 0;
    DeficonsDatabase *original = NULL;
    DeficonsJsonImportType imported;
    DeficonsJsonImportError import_error;
    DeficonsParseError parse_error;
    DeficonsMergeError merge_error;
    DeficonsMergeResult result;
    size_t flac_index;
    size_t wav_index;
    size_t picture_index;
    size_t index;
    int success = 0;

    memset(&imported, 0, sizeof(imported));
    memset(&result, 0, sizeof(result));
    if (!read_file(database_path, &database_bytes, &database_size) ||
        !read_file(json_path, &json_bytes, &json_size) ||
        deficons_parse_database(
            database_bytes, database_size, &original, &parse_error) !=
            DEFICONS_PARSE_OK ||
        deficons_json_import_type(
            json_bytes, json_size, &imported, &import_error) !=
            DEFICONS_JSON_IMPORT_OK)
    {
        fprintf(stderr, "FAIL real merge fixture setup\n");
        goto cleanup;
    }
    if (deficons_merge_insert_type(
            original, &imported, DEFICONS_MERGE_LAST_CHILD,
            &result, &merge_error) != DEFICONS_MERGE_OK)
    {
        fprintf(stderr, "FAIL real FLAC merge: %s\n",
                deficons_merge_status_message(merge_error.status));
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
    printf("PASS FLAC LAST-child merge preserves all 124 original records\n");
    success = 1;

cleanup:
    deficons_merge_result_free(&result);
    deficons_json_import_free(&imported);
    deficons_free_database(original);
    free(json_bytes);
    free(database_bytes);
    return success;
}

static int test_shape_and_parent(const ShapeType *shape,
                                 size_t count,
                                 const char *parent,
                                 const char *next)
{
    DeficonsDatabase *database = NULL;
    DeficonsJsonImportType imported;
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
            database, &imported, DEFICONS_MERGE_LAST_CHILD,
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
    deficons_json_import_free(&imported);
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

static int expect_merge_status(const DeficonsDatabase *database,
                               const DeficonsJsonImportType *imported,
                               DeficonsMergeStatus expected)
{
    DeficonsMergeError error;
    DeficonsMergeResult result;
    DeficonsMergeStatus actual;

    memset(&result, 0, sizeof(result));
    actual = deficons_merge_insert_type(
        database, imported, DEFICONS_MERGE_LAST_CHILD, &result, &error);
    deficons_merge_result_free(&result);
    return actual == expected;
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
    DeficonsJsonImportType imported;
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
    deficons_json_import_free(&imported);
    if (!make_imported("new", "sOuNd", &imported))
    {
        result = 0;
    }
    result = result &&
             expect_merge_status(database, &imported,
                                 DEFICONS_MERGE_AMBIGUOUS_PARENT);
    deficons_json_import_free(&imported);
    if (!make_imported("ChIlD", "Sound", &imported))
    {
        result = 0;
    }
    result = result &&
             expect_merge_status(database, &imported,
                                 DEFICONS_MERGE_DUPLICATE_TYPE);
    deficons_json_import_free(&imported);
    if (!make_imported("Sound", "sOuNd", &imported))
    {
        result = 0;
    }
    result = result &&
             expect_merge_status(database, &imported,
                                 DEFICONS_MERGE_SELF_PARENT);
    deficons_json_import_free(&imported);
    if (!make_imported("new", "Sound", &imported))
    {
        result = 0;
    }
    imported.record[strlen(imported.type_name) + 1] = 99;
    result = result &&
             expect_merge_status(database, &imported,
                                 DEFICONS_MERGE_INVALID_IMPORTED_TYPE);
    deficons_json_import_free(&imported);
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
    deficons_json_import_free(&imported);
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
    deficons_json_import_free(&imported);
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
                                 DEFICONS_MERGE_SIZE_LIMIT);

cleanup:
    deficons_json_import_free(&imported);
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
        printf("PASS missing, ambiguous, duplicate, invalid, depth, count and size rejection\n");
    }
    return result;
}

int main(int argc, char **argv)
{
    int success;

    if (argc != 3)
    {
        fprintf(stderr, "Usage: %s SAMPLE FLAC_JSON\n", argv[0]);
        return 2;
    }
    success = test_real_flac(argv[1], argv[2]) &&
              test_hierarchy_shapes() &&
              test_failures();
    return success ? 0 : 1;
}
