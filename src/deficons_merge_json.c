#include "deficons_compatibility.h"
#include "deficons_json_import.h"
#include "deficons_merge.h"
#include "deficons_parser.h"
#include "deficons_serializer.h"
#include "deficons_version.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <windows.h>
#include <io.h>
#endif

typedef struct FileRead {
    unsigned char *data;
    size_t size;
} FileRead;

static void usage(const char *program)
{
    fprintf(stderr,
            "Usage: %s INPUT_DATABASE TYPE_JSON OUTPUT_DATABASE "
            "[--overwrite] [REPLACE|FIRST|LAST|BEFORE=<type>|AFTER=<type>]\n",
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

#ifdef _WIN32
static int same_path(const char *first, const char *second)
{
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
    first_handle = CreateFileA(
        first, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    second_handle = CreateFileA(
        second, 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
        NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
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
}
#else
static int same_path(const char *first, const char *second)
{
    char *first_absolute = realpath(first, NULL);
    char *second_absolute = realpath(second, NULL);
    int result;

    result = first_absolute != NULL && second_absolute != NULL &&
             strcmp(first_absolute, second_absolute) == 0;
    free(first_absolute);
    free(second_absolute);
    return result;
}
#endif

static int starts_with_ignore_case(const char *text,
                                   const char *prefix)
{
    while (*prefix != '\0')
    {
        char left = *text++;
        char right = *prefix++;
        if (left >= 'a' && left <= 'z')
        {
            left = (char)(left - 'a' + 'A');
        }
        if (right >= 'a' && right <= 'z')
        {
            right = (char)(right - 'a' + 'A');
        }
        if (left != right)
        {
            return 0;
        }
    }
    return 1;
}

static int is_live_preferences_path(const char *path)
{
    return starts_with_ignore_case(path, "ENV:") ||
           starts_with_ignore_case(path, "ENVARC:");
}

static int text_equal_ignore_case(const char *left, const char *right)
{
    return strlen(left) == strlen(right) &&
           starts_with_ignore_case(left, right);
}

static int read_file(const char *path,
                     size_t maximum_size,
                     FileRead *result)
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
    if ((unsigned long)length > maximum_size)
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
    result->data = data;
    result->size = (size_t)length;
    return 1;
}

static int make_temporary_path(const char *output,
                               char *temporary,
                               size_t temporary_size)
{
#ifdef _WIN32
    char absolute[32768];
    char directory[32768];
    char drive[4];
    char path_part[32768];
    char name[32768];
    char extension[32768];
    size_t length;

    if (_fullpath(absolute, output, sizeof(absolute)) == NULL)
    {
        return 0;
    }
    _splitpath(absolute, drive, directory, name, extension);
    if (strlen(drive) + strlen(directory) >= sizeof(path_part))
    {
        return 0;
    }
    strcpy(path_part, drive);
    strcat(path_part, directory);
    if (path_part[0] == '\0')
    {
        strcpy(path_part, ".");
    }
    length = strlen(path_part);
    if (GetTempFileNameA(path_part, "DIC", 0, temporary) == 0)
    {
        return 0;
    }
    (void)name;
    (void)extension;
    (void)length;
    (void)temporary_size;
    return 1;
#else
    if (strlen(output) + 20 >= temporary_size)
    {
        return 0;
    }
    sprintf(temporary, "%s.merge.tmp", output);
    return 1;
#endif
}

static int finish_output(const char *temporary,
                         const char *output,
                         int overwrite)
{
#ifdef _WIN32
    DWORD flags = MOVEFILE_WRITE_THROUGH;
    if (overwrite)
    {
        flags |= MOVEFILE_REPLACE_EXISTING;
    }
    return MoveFileExA(temporary, output, flags) != 0;
#else
    if (!overwrite && path_exists(output))
    {
        return 0;
    }
    return rename(temporary, output) == 0;
#endif
}

static int write_output(const char *output,
                        int overwrite,
                        const unsigned char *data,
                        size_t size)
{
    char temporary[32768];
    FILE *file = NULL;
    int result = 0;

    temporary[0] = '\0';
    if (!make_temporary_path(output, temporary, sizeof(temporary)))
    {
        fprintf(stderr,
                "DefIconsCLI: Error: Cannot create a temporary output for '%s'.\n",
                output);
        return 0;
    }
    file = fopen(temporary, "wb");
    if (file == NULL)
    {
        fprintf(stderr,
                "DefIconsCLI: Error: Cannot open temporary output '%s'.\n",
                temporary);
        goto cleanup;
    }
    if (size != 0 && fwrite(data, 1, size, file) != size)
    {
        fprintf(stderr,
                "DefIconsCLI: Error: Cannot write complete output '%s'.\n",
                output);
        goto cleanup;
    }
    if (fflush(file) != 0)
    {
        fprintf(stderr, "DefIconsCLI: Error: Cannot flush output '%s'.\n",
                output);
        goto cleanup;
    }
#ifdef _WIN32
    if (_commit(_fileno(file)) != 0)
    {
        fprintf(stderr, "DefIconsCLI: Error: Cannot commit output '%s'.\n",
                output);
        goto cleanup;
    }
#endif
    if (fclose(file) != 0)
    {
        file = NULL;
        fprintf(stderr, "DefIconsCLI: Error: Cannot close output '%s'.\n",
                output);
        goto cleanup;
    }
    file = NULL;
    if (same_path(output, temporary))
    {
        fprintf(stderr,
                "DefIconsCLI: Error: Refusing an unsafe output replacement.\n");
        goto cleanup;
    }
    if (!finish_output(temporary, output, overwrite))
    {
        fprintf(stderr, "DefIconsCLI: Error: Cannot install output '%s'.\n",
                output);
        goto cleanup;
    }
    temporary[0] = '\0';
    result = 1;

cleanup:
    if (file != NULL)
    {
        fclose(file);
    }
    if (temporary[0] != '\0')
    {
        if (remove(temporary) != 0)
        {
            fprintf(stderr,
                    "DefIconsCLI: Warning: Cannot remove the temporary output '%s'.\n",
                    temporary);
        }
    }
    return result;
}

static void report_compatibility_violation(
    const DeficonsCompatibilityReport *report,
    void *context)
{
    const char *description = (const char *)context;

    fprintf(stderr,
            "DefIconsCLI: Error: Compatibility violation in '%s': type '%s', opcode %u "
            "at byte %lu has an escaped length of %lu characters "
            "(limit %lu).\n",
            description, report->type_name, report->opcode,
            (unsigned long)report->absolute_offset,
            (unsigned long)report->escaped_length,
            DEFICONS_EDITOR_COMPAT_MAX_ESCAPED_LENGTH);
}

int main(int argc, char **argv)
{
    FileRead database_input;
    FileRead json_input;
    DeficonsDatabase *destination = NULL;
    DeficonsJsonImportType imported;
    DeficonsJsonImportError import_error;
    DeficonsParseError parse_error;
    DeficonsMergeError merge_error;
    DeficonsMergeResult merge_result;
    DeficonsReplaceResult replace_result;
    DeficonsSerializeError serialize_error;
    DeficonsParseStatus parse_status;
    DeficonsJsonImportStatus import_status;
    DeficonsMergeStatus merge_status;
    DeficonsSerializeStatus serialize_status;
    DeficonsCompatibilityStatus compatibility_status;
    DeficonsCompatibilityReport compatibility;
    unsigned char *output_data = NULL;
    size_t output_size = 0;
    size_t violation_count = 0;
    int overwrite = 0;
    int position_count = 0;
    int replace_count = 0;
    int argument_index;
    DeficonsMergePosition position = DEFICONS_MERGE_LAST_CHILD;
    const char *reference_type = NULL;
    int result = 1;

    database_input.data = NULL;
    database_input.size = 0;
    json_input.data = NULL;
    json_input.size = 0;
    memset(&imported, 0, sizeof(imported));
    memset(&merge_result, 0, sizeof(merge_result));
    memset(&replace_result, 0, sizeof(replace_result));

    if (argc < 4)
    {
        usage(argv[0]);
        return 2;
    }
    for (argument_index = 4; argument_index < argc; argument_index++)
    {
        const char *argument = argv[argument_index];

        if (strcmp(argument, "--overwrite") == 0)
        {
            overwrite = 1;
        }
        else if (text_equal_ignore_case(argument, "REPLACE") ||
                 text_equal_ignore_case(argument, "--replace"))
        {
            replace_count++;
        }
        else if (text_equal_ignore_case(argument, "FIRST") ||
                 text_equal_ignore_case(argument, "--first"))
        {
            position = DEFICONS_MERGE_FIRST_CHILD;
            position_count++;
        }
        else if (text_equal_ignore_case(argument, "LAST") ||
                 text_equal_ignore_case(argument, "--last"))
        {
            position = DEFICONS_MERGE_LAST_CHILD;
            position_count++;
        }
        else if (starts_with_ignore_case(argument, "BEFORE=") &&
                 argument[7] != '\0')
        {
            position = DEFICONS_MERGE_BEFORE_TYPE;
            reference_type = argument + 7;
            position_count++;
        }
        else if (starts_with_ignore_case(argument, "--before=") &&
                 argument[9] != '\0')
        {
            position = DEFICONS_MERGE_BEFORE_TYPE;
            reference_type = argument + 9;
            position_count++;
        }
        else if (starts_with_ignore_case(argument, "AFTER=") &&
                 argument[6] != '\0')
        {
            position = DEFICONS_MERGE_AFTER_TYPE;
            reference_type = argument + 6;
            position_count++;
        }
        else if (starts_with_ignore_case(argument, "--after=") &&
                 argument[8] != '\0')
        {
            position = DEFICONS_MERGE_AFTER_TYPE;
            reference_type = argument + 8;
            position_count++;
        }
        else
        {
            usage(argv[0]);
            return 2;
        }
    }
    if (replace_count > 1)
    {
        fprintf(stderr,
                "DefIconsCLI: Error: REPLACE must not be repeated.\n");
        return 2;
    }
    if (position_count > 1 ||
        (replace_count != 0 && position_count != 0))
    {
        fprintf(stderr,
                "DefIconsCLI: Error: REPLACE and insertion modes are mutually exclusive.\n");
        return 2;
    }
    if (same_path(argv[1], argv[3]) ||
        same_path(argv[2], argv[3]))
    {
        fprintf(stderr,
                "DefIconsCLI: Error: Refusing to overwrite an input file.\n");
        goto cleanup;
    }
    if (is_live_preferences_path(argv[3]))
    {
        fprintf(stderr,
                "DefIconsCLI: Error: Refusing to write into ENV: or ENVARC:.\n");
        goto cleanup;
    }
    if (!overwrite && path_exists(argv[3]))
    {
        fprintf(stderr,
                "DefIconsCLI: Error: Output '%s' already exists; use --overwrite to replace it.\n",
                argv[3]);
        goto cleanup;
    }
    if (!read_file(argv[1], DEFICONS_MAX_DATABASE_SIZE,
                   &database_input) ||
        !read_file(argv[2], DEFICONS_JSON_IMPORT_MAX_FILE_SIZE,
                   &json_input))
    {
        goto cleanup;
    }
    if (replace_count == 0)
    {
        compatibility_status = deficons_compatibility_check_raw_all(
            database_input.data, database_input.size,
            report_compatibility_violation, argv[1],
            &violation_count, &compatibility);
        if (compatibility_status ==
                DEFICONS_COMPATIBILITY_UNSAFE_EDITOR_RULE)
        {
            goto cleanup;
        }
    }
    parse_status = deficons_parse_database(
        database_input.data, database_input.size,
        &destination, &parse_error);
    if (parse_status != DEFICONS_PARSE_OK)
    {
        fprintf(stderr,
                "DefIconsCLI: Error: Cannot parse '%s': %s at offset %lu.\n",
                argv[1], deficons_parse_status_message(parse_status),
                (unsigned long)parse_error.offset);
        goto cleanup;
    }
    import_status = deficons_json_import_type(
        json_input.data, json_input.size, &imported, &import_error);
    if (import_status != DEFICONS_JSON_IMPORT_OK)
    {
        fprintf(stderr,
                "DefIconsCLI: Error: Cannot import '%s': %s at offset %lu (%s).\n",
                argv[2],
                deficons_json_import_status_message(import_status),
                (unsigned long)import_error.offset,
                import_error.field);
        goto cleanup;
    }
    compatibility_status = deficons_compatibility_check_record_all(
        imported.record, imported.record_size,
        imported.type_name, report_compatibility_violation, argv[2],
        &violation_count, &compatibility);
    if (compatibility_status ==
            DEFICONS_COMPATIBILITY_UNSAFE_EDITOR_RULE)
    {
        goto cleanup;
    }
    merge_status = replace_count != 0
        ? deficons_merge_replace_type(
            destination, &imported, &replace_result, &merge_error)
        : deficons_merge_insert_type(
            destination, &imported, position, reference_type,
            &merge_result, &merge_error);
    if (merge_status != DEFICONS_MERGE_OK)
    {
        if (merge_status == DEFICONS_MERGE_REFERENCE_NOT_SIBLING &&
            reference_type != NULL)
        {
            fprintf(stderr,
                    "DefIconsCLI: Error: Cannot insert '%s' %s '%s': imported parent '%s'; "
                    "the reference must be an immediate sibling.\n",
                    imported.type_name,
                    position == DEFICONS_MERGE_BEFORE_TYPE
                        ? "BEFORE" : "AFTER",
                    reference_type, imported.parent_name);
        }
        fprintf(stderr,
                "DefIconsCLI: Error: Cannot %s the type definition.\n"
                "  Type: %s\n"
                "  Reason: %s.\n",
                replace_count != 0 ? "replace" : "merge",
                imported.type_name,
                deficons_merge_status_message(merge_status));
        goto cleanup;
    }
    serialize_status = deficons_serialize_size(
        replace_count != 0 ? replace_result.database : merge_result.database,
        &output_size, &serialize_error);
    if (serialize_status != DEFICONS_SERIALIZE_OK)
    {
        fprintf(stderr,
                "DefIconsCLI: Error: Cannot size merged database: %s.\n",
                deficons_serialize_status_message(serialize_status));
        goto cleanup;
    }
    output_data = (unsigned char *)malloc(output_size);
    if (output_data == NULL)
    {
        fprintf(stderr,
                "DefIconsCLI: Error: Insufficient memory for merged output.\n");
        goto cleanup;
    }
    serialize_status = deficons_serialize(
        replace_count != 0 ? replace_result.database : merge_result.database,
        output_data, output_size, &output_size,
        &serialize_error);
    if (serialize_status != DEFICONS_SERIALIZE_OK)
    {
        fprintf(stderr,
                "DefIconsCLI: Error: Cannot serialize merged database: %s.\n",
                deficons_serialize_status_message(serialize_status));
        goto cleanup;
    }
    if (!write_output(argv[3], overwrite, output_data, output_size))
    {
        goto cleanup;
    }
    printf("DefIconsCLI %s - Import Type Definition\n\n",
           DEFICONS_CLI_VERSION);
    if (replace_count != 0)
    {
        printf("Replaced: %s\n",
               replace_result.database->types[
                   replace_result.replaced_index].type_name);
        printf("Parent: %s\n",
               replace_result.database->types[
                   replace_result.replaced_index].parent_index < 0
                   ? "(root)"
                   : replace_result.database->types[
                       replace_result.database->types[
                           replace_result.replaced_index].parent_index]
                         .type_name);
        printf("Type count: %lu\n",
               (unsigned long)replace_result.database->type_count);
        if (replace_result.identical_record)
        {
            printf("Recognition definition unchanged.\n");
        }
        if (replace_result.name_spelling_preserved)
        {
            printf("Existing type-name spelling retained.\n");
        }
    }
    else
    {
        printf("Inserted: %s\n", imported.type_name);
        printf("Parent: %s\n", imported.parent_name);
        printf("Placement: %s (index %lu)\n",
               position == DEFICONS_MERGE_FIRST_CHILD ? "FIRST" :
               position == DEFICONS_MERGE_BEFORE_TYPE ? "BEFORE" :
               position == DEFICONS_MERGE_AFTER_TYPE ? "AFTER" : "LAST",
               (unsigned long)merge_result.inserted_index);
        printf("Type count: %lu\n",
               (unsigned long)merge_result.database->type_count);
    }
    result = 0;

cleanup:
    free(output_data);
    deficons_merge_result_free(&merge_result);
    deficons_replace_result_free(&replace_result);
    deficons_json_import_free(&imported);
    deficons_free_database(destination);
    free(json_input.data);
    free(database_input.data);
    return result;
}
