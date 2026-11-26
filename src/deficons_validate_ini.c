#include "deficons_ini.h"
#include "deficons_version.h"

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

    *data_out = NULL;
    *size_out = 0;
    if (file == NULL ||
        fseek(file, 0, SEEK_END) != 0 ||
        (length = ftell(file)) < 0 ||
        fseek(file, 0, SEEK_SET) != 0 ||
        (unsigned long)length > DEFICONS_INI_MAX_FILE_SIZE)
    {
        if (file != NULL)
        {
            fclose(file);
        }
        return 0;
    }
    data = (unsigned char *)malloc(length == 0 ? 1 : (size_t)length);
    if (data == NULL ||
        (length != 0 &&
         fread(data, 1, (size_t)length, file) != (size_t)length) ||
        fclose(file) != 0)
    {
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
    unsigned char *data = NULL;
    size_t size = 0;
    DeficonsImportedType imported;
    DeficonsIniError error;
    DeficonsIniStatus status;
    int show_hex = 0;
    const char *path;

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
        fprintf(stderr, "Usage: %s [--show-hex] FILE\n", argv[0]);
        return 2;
    }
    memset(&imported, 0, sizeof(imported));
    if (!read_file(path, &data, &size))
    {
        fprintf(stderr, "DefIconsCLI: Error: Cannot read input '%s'.\n", path);
        return 1;
    }
    status = deficons_ini_import_type(data, size, &imported, &error);
    if (status != DEFICONS_INI_OK)
    {
        fprintf(stderr,
                "DefIconsCLI: Error: Validation failed: %s at line %lu, byte %lu (%s).\n",
                error.field, (unsigned long)error.line,
                (unsigned long)error.offset,
                deficons_ini_status_message(status));
        free(data);
        deficons_ini_import_free(&imported);
        return 1;
    }
    printf("DefIconsCLI %s - Type Definition Validation\n",
           DEFICONS_CLI_VERSION);
    printf("Format: DefIcons INI v1\n");
    printf("Type definition: %s\n", imported.type_name);
    printf("Parent: %s\n",
           imported.has_parent ? imported.parent_name : "null");
    printf("Recognition rules: %lu\n", (unsigned long)imported.action_count);
    printf("Record bytes: %lu\n",
           (unsigned long)imported.record_size);
    printf("Status: Validation passed\n");
    if (show_hex)
    {
        print_hex(imported.record, imported.record_size);
    }
    deficons_ini_import_free(&imported);
    free(data);
    return 0;
}
