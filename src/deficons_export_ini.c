#include "deficons_ini.h"
#include "icon_resolver.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
        fprintf(stderr, "DefIconsCLI: Error: Cannot read input '%s'.\n", path);
        return 0;
    }
    if ((unsigned long)length > DEFICONS_MAX_DATABASE_SIZE)
    {
        fprintf(stderr,
                "DefIconsCLI: Error: Input '%s' exceeds the supported size limit.\n",
                path);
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
        fprintf(stderr,
                "DefIconsCLI: Error: Cannot read complete input '%s'.\n",
                path);
        return 0;
    }
    *data_out = data;
    *size_out = (size_t)length;
    return 1;
}

static int file_write(void *context, const char *data, size_t size)
{
    FILE *file = (FILE *)context;
    return size == 0 || fwrite(data, 1, size, file) == size;
}

static int exists(const char *path)
{
    FILE *file = fopen(path, "rb");
    if (file == NULL)
    {
        return 0;
    }
    fclose(file);
    return 1;
}

static void usage(const char *program)
{
    fprintf(stderr,
            "Usage: %s INPUT OUTPUT [TYPE=<name>] [--overwrite]\n",
            program);
}

int main(int argc, char **argv)
{
    unsigned char *input = NULL;
    size_t input_size = 0;
    DeficonsDatabase *database = NULL;
    DeficonsParseError parse_error;
    DeficonsIniWriter writer;
    DeficonsIniError ini_error;
    DeficonsIniStatus ini_status;
    FILE *output = NULL;
    const char *type_name = NULL;
    size_t type_index = 0;
    int overwrite = 0;
    int result = 1;
    int index;

    if (argc < 3 || argc > 5)
    {
        usage(argv[0]);
        return 2;
    }
    for (index = 3; index < argc; index++)
    {
        if (strcmp(argv[index], "--overwrite") == 0 && !overwrite)
        {
            overwrite = 1;
        }
        else if (strncmp(argv[index], "TYPE=", 5) == 0 &&
                 argv[index][5] != '\0' && type_name == NULL)
        {
            type_name = argv[index] + 5;
        }
        else
        {
            usage(argv[0]);
            return 2;
        }
    }
    if (strcmp(argv[1], argv[2]) == 0)
    {
        fprintf(stderr,
                "DefIconsCLI: Error: Refusing to overwrite the input file.\n");
        goto cleanup;
    }
    if (!overwrite && exists(argv[2]))
    {
        fprintf(stderr,
                "DefIconsCLI: Error: Output '%s' already exists.\n",
                argv[2]);
        goto cleanup;
    }
    if (!read_file(argv[1], &input, &input_size) ||
        deficons_parse_database(input, input_size, &database,
                                &parse_error) != DEFICONS_PARSE_OK)
    {
        goto cleanup;
    }
    if (type_name != NULL)
    {
        int found = icon_resolver_find_type(
            database->types, database->type_count,
            type_name, &type_index);
        if (found != 1)
        {
            fprintf(stderr, "DefIconsCLI: Error: %s DefIcons type '%s'.\n",
                    found == 0 ? "Unknown" : "Ambiguous", type_name);
            goto cleanup;
        }
    }
    output = fopen(argv[2], "wb");
    if (output == NULL)
    {
        fprintf(stderr, "DefIconsCLI: Error: Cannot open output '%s'.\n",
                argv[2]);
        goto cleanup;
    }
    writer.write = file_write;
    writer.context = output;
    ini_status = type_name == NULL
        ? deficons_ini_export(database, &writer, &ini_error)
        : deficons_ini_export_type(
            database, type_index, &writer, &ini_error);
    if (ini_status != DEFICONS_INI_OK ||
        fflush(output) != 0 || fclose(output) != 0)
    {
        output = NULL;
        fprintf(stderr,
                "DefIconsCLI: Error: Cannot complete INI export '%s': %s at offset %lu.\n",
                argv[2], deficons_ini_status_message(ini_status),
                (unsigned long)ini_error.offset);
        remove(argv[2]);
        goto cleanup;
    }
    output = NULL;
    result = 0;

cleanup:
    if (output != NULL)
    {
        fclose(output);
    }
    deficons_free_database(database);
    free(input);
    return result;
}
