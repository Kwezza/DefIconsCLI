#include "deficons_ini.h"
#include "deficons_merge.h"
#include "deficons_parser.h"
#include "deficons_serializer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct FileBuffer {
    unsigned char *data;
    size_t size;
} FileBuffer;

static int read_file(const char *path, FileBuffer *result)
{
    FILE *file = fopen(path, "rb");
    long length;

    result->data = NULL;
    result->size = 0;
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
    result->data = (unsigned char *)malloc(
        length == 0 ? 1 : (size_t)length);
    if (result->data == NULL ||
        (length != 0 &&
         fread(result->data, 1, (size_t)length, file) !=
             (size_t)length) ||
        fclose(file) != 0)
    {
        free(result->data);
        result->data = NULL;
        return 0;
    }
    result->size = (size_t)length;
    return 1;
}

static int serialize_database(const DeficonsDatabase *database,
                              unsigned char **data_out,
                              size_t *size_out)
{
    DeficonsSerializeError error;
    size_t size;
    unsigned char *data;

    if (deficons_serialize_size(database, &size, &error) !=
        DEFICONS_SERIALIZE_OK)
    {
        return 0;
    }
    data = (unsigned char *)malloc(size);
    if (data == NULL ||
        deficons_serialize(database, data, size, &size, &error) !=
            DEFICONS_SERIALIZE_OK)
    {
        free(data);
        return 0;
    }
    *data_out = data;
    *size_out = size;
    return 1;
}

static int expect(int condition, const char *message)
{
    if (!condition)
    {
        fprintf(stderr, "FAIL %s\n", message);
        return 0;
    }
    printf("PASS %s\n", message);
    return 1;
}

int main(int argc, char **argv)
{
    FileBuffer sample;
    FileBuffer ini;
    FileBuffer corrected_ini;
    DeficonsDatabase *database = NULL;
    DeficonsDatabase *restored = NULL;
    DeficonsImportedType imported;
    DeficonsImportedType corrected;
    DeficonsIniError ini_error;
    DeficonsParseError parse_error;
    DeficonsMergeError merge_error;
    DeficonsMergeResult merged;
    DeficonsMergeResult positioned;
    DeficonsReplaceResult replaced;
    DeficonsDeleteResult deleted;
    unsigned char *serialized = NULL;
    unsigned char *restored_bytes = NULL;
    size_t serialized_size = 0;
    size_t restored_size = 0;
    size_t before_index = 0;
    int success = 1;

    memset(&sample, 0, sizeof(sample));
    memset(&ini, 0, sizeof(ini));
    memset(&corrected_ini, 0, sizeof(corrected_ini));
    memset(&imported, 0, sizeof(imported));
    memset(&corrected, 0, sizeof(corrected));
    memset(&merged, 0, sizeof(merged));
    memset(&positioned, 0, sizeof(positioned));
    memset(&replaced, 0, sizeof(replaced));
    memset(&deleted, 0, sizeof(deleted));
    if (argc != 4 ||
        !read_file(argv[1], &sample) ||
        !read_file(argv[2], &ini) ||
        !read_file(argv[3], &corrected_ini))
    {
        fprintf(stderr, "Usage: test_ini_merge SAMPLE FLAC_INI "
                        "CORRECTED_INI\n");
        success = 0;
        goto cleanup;
    }
    if (deficons_parse_database(
            sample.data, sample.size, &database, &parse_error) !=
            DEFICONS_PARSE_OK ||
        deficons_ini_import_type(
            ini.data, ini.size, &imported, &ini_error) !=
            DEFICONS_INI_OK ||
        deficons_ini_import_type(
            corrected_ini.data, corrected_ini.size,
            &corrected, &ini_error) != DEFICONS_INI_OK)
    {
        fprintf(stderr, "FAIL INI merge fixture parsing\n");
        success = 0;
        goto cleanup;
    }
    if (!expect(deficons_merge_insert_type(
                    database, &imported, DEFICONS_MERGE_LAST_CHILD,
                    NULL, &merged, &merge_error) == DEFICONS_MERGE_OK &&
                    merged.database->type_count == 125,
                "INI definition inserts through the merge engine") ||
        !expect(strcmp(merged.database->types[
                           merged.inserted_index].type_name, "flac") == 0 &&
                    merged.database->types[
                        merged.inserted_index].parent_index >= 0 &&
                    strcmp(merged.database->types[
                        merged.database->types[
                            merged.inserted_index].parent_index].type_name,
                        "sound") == 0,
                "inserted INI hierarchy and parent are preserved"))
    {
        success = 0;
        goto cleanup;
    }
    if (!expect(deficons_merge_replace_type(
                    merged.database, &corrected, &replaced,
                    &merge_error) == DEFICONS_MERGE_OK &&
                    !replaced.identical_record &&
                    replaced.database->type_count == 125 &&
                    strcmp(replaced.database->types[
                               replaced.replaced_index].type_name,
                           "flac") == 0,
                "INI replacement preserves identity and hierarchy"))
    {
        success = 0;
        goto cleanup;
    }
    if (!expect(deficons_merge_delete_leaf(
                    merged.database, "flac", &deleted,
                    &merge_error) == DEFICONS_MERGE_OK &&
                    deleted.database->type_count == 124,
                "delete accepts databases built from INI imports") ||
        !serialize_database(deleted.database,
                            &restored_bytes, &restored_size) ||
        !expect(restored_size == sample.size &&
                    memcmp(restored_bytes, sample.data,
                           sample.size) == 0,
                "import-delete returns the original database bytes"))
    {
        success = 0;
    }
    if (!expect(deficons_merge_insert_type(
                    database, &imported, DEFICONS_MERGE_BEFORE_TYPE,
                    "mp2", &positioned, &merge_error) ==
                    DEFICONS_MERGE_OK &&
                    positioned.database->types[
                        positioned.inserted_index].parent_index >= 0,
                "INI import supports sibling positioning"))
    {
        success = 0;
        goto cleanup;
    }
    before_index = positioned.inserted_index + 1;
    if (!expect(before_index < positioned.database->type_count &&
                    strcmp(positioned.database->types[
                               before_index].type_name, "mp2") == 0,
                "BEFORE inserts at the requested sibling boundary"))
    {
        success = 0;
    }
    if (!serialize_database(merged.database,
                            &serialized, &serialized_size) ||
        !expect(serialized_size == 2776,
                "INI merge produces the established 125-type database size"))
    {
        success = 0;
    }

cleanup:
    free(serialized);
    free(restored_bytes);
    deficons_delete_result_free(&deleted);
    deficons_replace_result_free(&replaced);
    deficons_merge_result_free(&positioned);
    deficons_merge_result_free(&merged);
    deficons_ini_import_free(&corrected);
    deficons_ini_import_free(&imported);
    deficons_free_database(restored);
    deficons_free_database(database);
    free(corrected_ini.data);
    free(ini.data);
    free(sample.data);
    return success ? 0 : 1;
}
