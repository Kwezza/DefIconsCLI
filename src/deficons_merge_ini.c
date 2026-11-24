#include "deficons_ini.h"
#include "deficons_merge.h"
#include "deficons_parser.h"
#include "deficons_serializer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct FileRead {
    unsigned char *data;
    size_t size;
} FileRead;

static int read_file(const char *path,
                     size_t maximum_size,
                     FileRead *result)
{
    FILE *file = fopen(path, "rb");
    long length;
    unsigned char *data = NULL;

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
        fprintf(stderr, "Cannot read input '%s'.\n", path);
        return 0;
    }
    if ((unsigned long)length > maximum_size)
    {
        fprintf(stderr, "Input '%s' exceeds its size limit.\n", path);
        fclose(file);
        return 0;
    }
    data = (unsigned char *)malloc(length == 0 ? 1 : (size_t)length);
    if (data == NULL ||
        (length != 0 &&
         fread(data, 1, (size_t)length, file) != (size_t)length) ||
        fclose(file) != 0)
    {
        free(data);
        fprintf(stderr, "Cannot read complete input '%s'.\n", path);
        return 0;
    }
    result->data = data;
    result->size = (size_t)length;
    return 1;
}

static int path_exists(const char *path)
{
    FILE *file = fopen(path, "rb");
    if (file == NULL)
    {
        return 0;
    }
    fclose(file);
    return 1;
}

static int serialize_database(const DeficonsDatabase *database,
                              unsigned char **data_out,
                              size_t *size_out)
{
    DeficonsSerializeError error;
    size_t size;
    unsigned char *data = NULL;

    if (deficons_serialize_size(database, &size, &error) !=
            DEFICONS_SERIALIZE_OK ||
        (data = (unsigned char *)malloc(size)) == NULL ||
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

static void usage(const char *program)
{
    fprintf(stderr,
            "Usage: %s INPUT_DATABASE TYPE_INI OUTPUT_DATABASE "
            "[--overwrite] [REPLACE|FIRST|LAST|BEFORE=<type>|AFTER=<type>]\n",
            program);
}

int main(int argc, char **argv)
{
    FileRead database_input;
    FileRead definition_input;
    DeficonsDatabase *database = NULL;
    DeficonsParseError parse_error;
    DeficonsImportedType imported;
    DeficonsIniError ini_error;
    DeficonsMergePosition position = DEFICONS_MERGE_LAST_CHILD;
    DeficonsMergeError merge_error;
    DeficonsMergeResult merged;
    DeficonsReplaceResult replaced;
    DeficonsDatabase *generated = NULL;
    const char *reference = NULL;
    unsigned char *serialized = NULL;
    size_t serialized_size = 0;
    FILE *output = NULL;
    int overwrite = 0;
    int replace = 0;
    int selected_position = 0;
    int result = 1;
    int index;

    database_input.data = definition_input.data = NULL;
    database_input.size = definition_input.size = 0;
    memset(&imported, 0, sizeof(imported));
    memset(&merged, 0, sizeof(merged));
    memset(&replaced, 0, sizeof(replaced));
    if (argc < 4)
    {
        usage(argv[0]);
        return 2;
    }
    for (index = 4; index < argc; index++)
    {
        if (strcmp(argv[index], "--overwrite") == 0 && !overwrite)
        {
            overwrite = 1;
        }
        else if (strcmp(argv[index], "REPLACE") == 0 && !replace)
        {
            replace = 1;
        }
        else if (strcmp(argv[index], "FIRST") == 0 &&
                 selected_position == 0)
        {
            position = DEFICONS_MERGE_FIRST_CHILD;
            selected_position = 1;
        }
        else if (strcmp(argv[index], "LAST") == 0 &&
                 selected_position == 0)
        {
            position = DEFICONS_MERGE_LAST_CHILD;
            selected_position = 1;
        }
        else if (strncmp(argv[index], "BEFORE=", 7) == 0 &&
                 argv[index][7] != '\0' &&
                 selected_position == 0)
        {
            position = DEFICONS_MERGE_BEFORE_TYPE;
            reference = argv[index] + 7;
            selected_position = 1;
        }
        else if (strncmp(argv[index], "AFTER=", 6) == 0 &&
                 argv[index][6] != '\0' &&
                 selected_position == 0)
        {
            position = DEFICONS_MERGE_AFTER_TYPE;
            reference = argv[index] + 6;
            selected_position = 1;
        }
        else
        {
            usage(argv[0]);
            return 2;
        }
    }
    if (replace && selected_position != 0)
    {
        fprintf(stderr, "REPLACE cannot be combined with positioning.\n");
        goto cleanup;
    }
    if (!overwrite && path_exists(argv[3]))
    {
        fprintf(stderr, "Output '%s' already exists.\n", argv[3]);
        goto cleanup;
    }
    if (strcmp(argv[1], argv[3]) == 0 ||
        strcmp(argv[2], argv[3]) == 0)
    {
        fprintf(stderr, "Output aliases an input.\n");
        goto cleanup;
    }
    if (!read_file(argv[1], DEFICONS_MAX_DATABASE_SIZE,
                   &database_input) ||
        !read_file(argv[2], DEFICONS_INI_MAX_FILE_SIZE,
                   &definition_input) ||
        deficons_parse_database(
            database_input.data, database_input.size,
            &database, &parse_error) != DEFICONS_PARSE_OK ||
        deficons_ini_import_type(
            definition_input.data, definition_input.size,
            &imported, &ini_error) != DEFICONS_INI_OK)
    {
        goto cleanup;
    }
    if (replace)
    {
        if (deficons_merge_replace_type(
                database, &imported, &replaced, &merge_error) !=
            DEFICONS_MERGE_OK)
        {
            goto cleanup;
        }
        generated = replaced.database;
    }
    else
    {
        if (deficons_merge_insert_type(
                database, &imported, position, reference,
                &merged, &merge_error) != DEFICONS_MERGE_OK)
        {
            goto cleanup;
        }
        generated = merged.database;
    }
    if (!serialize_database(generated, &serialized, &serialized_size))
    {
        fprintf(stderr, "Cannot serialize generated database.\n");
        goto cleanup;
    }
    output = fopen(argv[3], "wb");
    if (output == NULL ||
        (serialized_size != 0 &&
         fwrite(serialized, 1, serialized_size, output) !=
             serialized_size) ||
        fflush(output) != 0 || fclose(output) != 0)
    {
        output = NULL;
        remove(argv[3]);
        fprintf(stderr, "Cannot finish output '%s'.\n", argv[3]);
        goto cleanup;
    }
    output = NULL;
    printf("%s: %s\n", replace ? "Replaced" : "Inserted",
           imported.type_name);
    result = 0;

cleanup:
    if (output != NULL)
    {
        fclose(output);
    }
    free(serialized);
    deficons_replace_result_free(&replaced);
    deficons_merge_result_free(&merged);
    deficons_ini_import_free(&imported);
    deficons_free_database(database);
    free(definition_input.data);
    free(database_input.data);
    return result;
}
