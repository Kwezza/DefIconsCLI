#include "deficons_json.h"
#include "deficons_parser.h"
#include "icon_resolver.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#endif

typedef struct FileRead {
    unsigned char *data;
    size_t size;
} FileRead;

static int write_file(void *context, const char *data, size_t size)
{
    FILE *file = (FILE *)context;
    return size == 0 || fwrite(data, 1, size, file) == size;
}

static void usage(const char *program)
{
    fprintf(stderr,
            "Usage: %s INPUT OUTPUT [TYPE=<name>] [--overwrite]\n",
            program);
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

static int same_path(const char *first, const char *second)
{
#ifdef _WIN32
    char first_absolute[32768];
    char second_absolute[32768];
    HANDLE first_handle;
    HANDLE second_handle;
    BY_HANDLE_FILE_INFORMATION first_info;
    BY_HANDLE_FILE_INFORMATION second_info;
    int same_file = 0;

    if (_fullpath(first_absolute, first, sizeof(first_absolute)) == NULL ||
        _fullpath(second_absolute, second, sizeof(second_absolute)) == NULL)
    {
        return 0;
    }
    first_handle = CreateFileA(first, 0,
                               FILE_SHARE_READ | FILE_SHARE_WRITE |
                                   FILE_SHARE_DELETE,
                               NULL, OPEN_EXISTING,
                               FILE_ATTRIBUTE_NORMAL, NULL);
    second_handle = CreateFileA(second, 0,
                                FILE_SHARE_READ | FILE_SHARE_WRITE |
                                    FILE_SHARE_DELETE,
                                NULL, OPEN_EXISTING,
                                FILE_ATTRIBUTE_NORMAL, NULL);
    if (first_handle != INVALID_HANDLE_VALUE &&
        second_handle != INVALID_HANDLE_VALUE &&
        GetFileInformationByHandle(first_handle, &first_info) &&
        GetFileInformationByHandle(second_handle, &second_info))
    {
        same_file =
            first_info.dwVolumeSerialNumber ==
                second_info.dwVolumeSerialNumber &&
            first_info.nFileIndexHigh == second_info.nFileIndexHigh &&
            first_info.nFileIndexLow == second_info.nFileIndexLow;
    }
    if (first_handle != INVALID_HANDLE_VALUE)
    {
        CloseHandle(first_handle);
    }
    if (second_handle != INVALID_HANDLE_VALUE)
    {
        CloseHandle(second_handle);
    }
    return same_file ||
           _stricmp(first_absolute, second_absolute) == 0;
#else
    char *first_absolute = realpath(first, NULL);
    char *second_absolute = realpath(second, NULL);
    int result = first_absolute != NULL && second_absolute != NULL &&
                 strcmp(first_absolute, second_absolute) == 0;
    free(first_absolute);
    free(second_absolute);
    return result;
#endif
}

static int read_file(const char *path, FileRead *result)
{
    FILE *file;
    long length;
    unsigned char *data;

    result->data = NULL;
    result->size = 0;
    file = fopen(path, "rb");
    if (file == NULL)
    {
        fprintf(stderr, "DefIconsCLI: Error: Cannot open input '%s'.\n", path);
        return 0;
    }
    if (fseek(file, 0, SEEK_END) != 0 ||
        (length = ftell(file)) < 0 ||
        fseek(file, 0, SEEK_SET) != 0)
    {
        fprintf(stderr,
                "DefIconsCLI: Error: Cannot determine input size for '%s'.\n",
                path);
        fclose(file);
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
    if (length == 0)
    {
        data = (unsigned char *)malloc(1);
    }
    else
    {
        data = (unsigned char *)malloc((size_t)length);
    }
    if (data == NULL)
    {
        fprintf(stderr,
                "DefIconsCLI: Error: Insufficient memory while reading '%s'.\n",
                path);
        fclose(file);
        return 0;
    }
    if (length != 0 &&
        fread(data, 1, (size_t)length, file) != (size_t)length)
    {
        fprintf(stderr,
                "DefIconsCLI: Error: Cannot read complete input '%s'.\n",
                path);
        free(data);
        fclose(file);
        return 0;
    }
    if (fclose(file) != 0)
    {
        fprintf(stderr, "DefIconsCLI: Error: Cannot close input '%s'.\n", path);
        free(data);
        return 0;
    }
    result->data = data;
    result->size = (size_t)length;
    return 1;
}

int main(int argc, char **argv)
{
    FileRead input;
    DeficonsDatabase *database = NULL;
    DeficonsParseError parse_error;
    DeficonsJsonError json_error;
    DeficonsParseStatus parse_status;
    DeficonsJsonStatus json_status;
    DeficonsJsonWriter writer;
    FILE *output = NULL;
    const char *type_name = NULL;
    size_t type_index = 0;
    int type_lookup;
    int overwrite = 0;
    int result = 1;
    int argument_index;

    input.data = NULL;
    input.size = 0;
    if (argc < 3 || argc > 5)
    {
        usage(argv[0]);
        return 2;
    }
    for (argument_index = 3; argument_index < argc; argument_index++)
    {
        if (strcmp(argv[argument_index], "--overwrite") == 0)
        {
            if (overwrite)
            {
                usage(argv[0]);
                return 2;
            }
            overwrite = 1;
        }
        else if (strncmp(argv[argument_index], "TYPE=", 5) == 0 &&
                 argv[argument_index][5] != '\0' &&
                 type_name == NULL)
        {
            type_name = argv[argument_index] + 5;
        }
        else
        {
            usage(argv[0]);
            return 2;
        }
    }

    if (same_path(argv[1], argv[2]))
    {
        fprintf(stderr,
                "DefIconsCLI: Error: Refusing to overwrite the input file.\n");
        goto cleanup;
    }
    if (!overwrite && path_exists(argv[2]))
    {
        fprintf(stderr,
                "DefIconsCLI: Error: Output '%s' already exists; use --overwrite to replace it.\n",
                argv[2]);
        goto cleanup;
    }
    if (!read_file(argv[1], &input))
    {
        goto cleanup;
    }

    parse_status = deficons_parse_database(input.data, input.size,
                                           &database, &parse_error);
    if (parse_status != DEFICONS_PARSE_OK)
    {
        fprintf(stderr,
                "DefIconsCLI: Error: Cannot parse '%s': %s at offset %lu.\n",
                argv[1], deficons_parse_status_message(parse_status),
                (unsigned long)parse_error.offset);
        goto cleanup;
    }
    if (type_name != NULL)
    {
        type_lookup = icon_resolver_find_type(
            database->types, database->type_count, type_name, &type_index);
        if (type_lookup == 0)
        {
            fprintf(stderr,
                    "DefIconsCLI: Error: Unknown DefIcons type '%s'.\n",
                    type_name);
            goto cleanup;
        }
        if (type_lookup < 0)
        {
            fprintf(stderr,
                    "DefIconsCLI: Error: Ambiguous DefIcons type '%s'.\n",
                    type_name);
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
    writer.write = write_file;
    writer.context = output;
    json_status = type_name == NULL
        ? deficons_json_export(database, &writer, &json_error)
        : deficons_json_export_type(
            database, type_index, &writer, &json_error);
    if (json_status != DEFICONS_JSON_OK)
    {
        fprintf(stderr,
                "DefIconsCLI: Error: Cannot export '%s': %s at offset %lu.\n",
                argv[2], deficons_json_status_message(json_status),
                (unsigned long)json_error.offset);
        fclose(output);
        output = NULL;
        remove(argv[2]);
        goto cleanup;
    }
    if (fflush(output) != 0 || fclose(output) != 0)
    {
        fprintf(stderr,
                "DefIconsCLI: Error: Cannot finish output '%s'.\n", argv[2]);
        output = NULL;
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
    free(input.data);
    return result;
}
