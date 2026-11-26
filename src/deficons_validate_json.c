#include "deficons_json_import.h"
#include "deficons_version.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void usage(const char *program)
{
    fprintf(stderr, "Usage: %s [--show-hex] FILE\n", program);
}

static int read_file(const char *path,
                     unsigned char **data_out,
                     size_t *size_out)
{
    FILE *file;
    long length;
    unsigned char *data;

    *data_out = NULL;
    *size_out = 0;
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
    if ((unsigned long)length > DEFICONS_JSON_IMPORT_MAX_FILE_SIZE)
    {
        fprintf(stderr,
                "DefIconsCLI: Error: Input '%s' exceeds the supported size limit.\n",
                path);
        fclose(file);
        return 0;
    }
    data = (unsigned char *)malloc(length == 0 ? 1 : (size_t)length);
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
    *data_out = data;
    *size_out = (size_t)length;
    return 1;
}

static void print_hex(const unsigned char *data, size_t size)
{
    static const char hex[] = "0123456789ABCDEF";
    size_t index;

    for (index = 0; index < size; index++)
    {
        putchar(hex[data[index] >> 4]);
        putchar(hex[data[index] & 15]);
    }
    putchar('\n');
}

int main(int argc, char **argv)
{
    const char *path;
    unsigned char *data = NULL;
    size_t size = 0;
    int show_hex = 0;
    int result = 1;
    DeficonsJsonImportType imported;
    DeficonsJsonImportError error;
    DeficonsJsonImportStatus status;

    memset(&imported, 0, sizeof(imported));
    if (argc == 2)
    {
        path = argv[1];
    }
    else if (argc == 3 && strcmp(argv[1], "--show-hex") == 0)
    {
        path = argv[2];
        show_hex = 1;
    }
    else
    {
        usage(argv[0]);
        return 2;
    }
    if (!read_file(path, &data, &size))
    {
        goto cleanup;
    }
    status = deficons_json_import_type(data, size, &imported, &error);
    if (status != DEFICONS_JSON_IMPORT_OK)
    {
        fprintf(stderr,
                "DefIconsCLI: Error: Validation failed: %s at byte %lu (%s).\n",
                error.field[0] == '\0' ? "$" : error.field,
                (unsigned long)error.offset,
                deficons_json_import_status_message(status));
        goto cleanup;
    }
    printf("DefIconsCLI %s - Type Definition Validation\n",
           DEFICONS_CLI_VERSION);
    printf("Format: DefIconsType JSON v1\n");
    printf("Type definition: %s\n", imported.type_name);
    printf("Parent: %s\n",
           imported.has_parent ? imported.parent_name : "null");
    printf("Recognition rules: %lu\n", (unsigned long)imported.action_count);
    printf("Record bytes: %lu\n", (unsigned long)imported.record_size);
    printf("Status: Validation passed\n");
    if (show_hex)
    {
        print_hex(imported.record, imported.record_size);
    }
    result = 0;

cleanup:
    deficons_json_import_free(&imported);
    free(data);
    return result;
}
