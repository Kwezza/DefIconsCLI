#include "deficons_import_amiga.h"

#include "deficons_backup_amiga.h"
#include "deficons_database.h"
#include "deficons_compatibility.h"
#include "deficons_diagnostics.h"
#include "deficons_ini.h"
#include "deficons_merge.h"
#include "deficons_output_protection.h"
#include "deficons_serializer.h"
#include "deficons_version.h"

#include <dos/dos.h>
#include <proto/dos.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef DEFICONS_DIRECT_NATIVE_TEST
#include "native_direct_paths.h"
#endif

#ifndef DATABASE_ACTIVE_PATH
#define DATABASE_ACTIVE_PATH "ENV:deficons.prefs"
#endif
#ifndef DATABASE_PERSISTENT_PATH
#define DATABASE_PERSISTENT_PATH "ENVARC:deficons.prefs"
#endif
#ifndef DATABASE_DEFAULT_PATH
#define DATABASE_DEFAULT_PATH "SYS:Prefs/Env-Archive/deficons.prefs"
#endif
#define IMPORT_TEMP_ATTEMPTS 32
#define IMPORT_PATH_MAX 512
#define IMPORT_WRITE_CHUNK 0x7fffffffL

typedef struct ImportInput {
    unsigned char *data;
    size_t size;
} ImportInput;

static int is_missing_error(LONG error)
{
    return error == ERROR_OBJECT_NOT_FOUND ||
           error == ERROR_DIR_NOT_FOUND;
}

static int read_input(const char *path,
                      size_t maximum_size,
                      const char *description,
                      ImportInput *result_out,
                      LONG *dos_error_out,
                      int quiet_missing)
{
    BPTR file;
    size_t capacity = maximum_size + 1;
    unsigned char *data;
    size_t size = 0;

    result_out->data = NULL;
    result_out->size = 0;
    *dos_error_out = 0;
    file = Open((STRPTR)path, MODE_OLDFILE);
    if (file == 0)
    {
        *dos_error_out = IoErr();
        if (!quiet_missing || !is_missing_error(*dos_error_out))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot open the %s.\n"
                    "  File: %s\n",
                    description, path);
            deficons_diagnostic_dos_error((long)*dos_error_out);
        }
        return 0;
    }
    data = (unsigned char *)malloc(capacity);
    if (data == NULL)
    {
        Close(file);
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Insufficient memory to read the %s.\n"
                "  File: %s.\n",
                description, path);
        return -1;
    }
    for (;;)
    {
        LONG count = Read(file, data + size,
                          (LONG)(capacity - size));
        if (count < 0)
        {
            *dos_error_out = IoErr();
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot read the %s.\n"
                    "  File: %s\n"
                    "  DOS error: %ld.\n",
                    description, path, (long)*dos_error_out);
            goto failure;
        }
        if (count == 0)
        {
            break;
        }
        size += (size_t)count;
        if (size > maximum_size)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: The %s exceeds the %lu-byte limit.\n"
                    "  File: %s.\n",
                    description, (unsigned long)maximum_size, path);
            goto failure;
        }
    }
    if (!Close(file))
    {
        *dos_error_out = IoErr();
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Cannot close the %s.\n"
                "  File: %s\n"
                "  DOS error: %ld.\n",
                description, path, (long)*dos_error_out);
        free(data);
        return 0;
    }
    result_out->data = data;
    result_out->size = size;
    return 1;

failure:
    Close(file);
    free(data);
    return 0;
}

static int split_path(const char *path,
                      char *parent,
                      size_t parent_size,
                      const char **name_out)
{
    const char *separator = NULL;
    const char *position;
    size_t length;

    for (position = path; *position != '\0'; position++)
    {
        if (*position == ':' || *position == '/')
        {
            separator = position;
        }
    }
    if (separator == NULL)
    {
        if (parent_size < 2)
        {
            return 0;
        }
        parent[0] = '.';
        parent[1] = '\0';
        if (name_out != NULL)
        {
            *name_out = path;
        }
        return path[0] != '\0';
    }
    length = (size_t)(separator - path + 1);
    if (length >= parent_size || separator[1] == '\0')
    {
        return 0;
    }
    memcpy(parent, path, length);
    parent[length] = '\0';
    if (name_out != NULL)
    {
        *name_out = separator + 1;
    }
    return 1;
}

static int append_component(const char *parent,
                            const char *component,
                            char *path,
                            size_t path_size)
{
    size_t parent_size = strlen(parent);
    size_t component_size = strlen(component);
    int slash_needed;

    slash_needed = parent_size != 0 &&
                   parent[parent_size - 1] != ':' &&
                   parent[parent_size - 1] != '/';
    if (parent_size + (slash_needed ? 1 : 0) +
            component_size + 1 > path_size)
    {
        return 0;
    }
    memcpy(path, parent, parent_size);
    if (slash_needed)
    {
        path[parent_size++] = '/';
    }
    memcpy(path + parent_size, component, component_size + 1);
    return 1;
}

static int check_output_path(const char *output,
                             const char *definition,
                             const char *database,
                             LONG *dos_error_out)
{
    DeficonsOutputProtectionResult result;

    *dos_error_out = 0;
    if (deficons_validate_create_only_output(
            output, database, definition,
            DEFICONS_OUTPUT_PARENT_CURRENT, &result) ==
        DEFICONS_OUTPUT_PROTECTION_OK)
    {
        return 1;
    }
    *dos_error_out = result.dos_error;
    switch (result.status)
    {
        case DEFICONS_OUTPUT_PROTECTION_INVALID:
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Invalid output path.\n"
                    "  Path: %s.\n", output);
            break;
        case DEFICONS_OUTPUT_PROTECTION_PROTECTED:
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: The output path is protected.\n"
                    "  Path: %s.\n", output);
            break;
        case DEFICONS_OUTPUT_PROTECTION_EXISTS:
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: The output file already exists.\n"
                    "  Path: %s.\n",
                    output);
            break;
        case DEFICONS_OUTPUT_PROTECTION_SOURCE_ALIAS:
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: The output aliases the source database.\n");
            break;
        case DEFICONS_OUTPUT_PROTECTION_SECONDARY_ALIAS:
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: The output aliases the INI definition.\n");
            break;
        case DEFICONS_OUTPUT_PROTECTION_DESTINATION_INSPECTION_FAILED:
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot inspect the output.\n"
                    "  Path: %s\n"
                    "  DOS error: %ld.\n",
                    result.problem_path, (long)result.dos_error);
            break;
        case DEFICONS_OUTPUT_PROTECTION_PARENT_INSPECTION_FAILED:
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot access the output directory.\n"
                    "  Path: %s\n"
                    "  DOS error: %ld.\n",
                    result.problem_path, (long)result.dos_error);
            break;
        case DEFICONS_OUTPUT_PROTECTION_PROTECTED_PARENT_INSPECTION_FAILED:
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot inspect the protected directory.\n"
                    "  Path: %s\n"
                    "  DOS error: %ld.\n",
                    result.problem_path, (long)result.dos_error);
            break;
        case DEFICONS_OUTPUT_PROTECTION_ALIAS_INSPECTION_FAILED:
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot inspect the input alias.\n"
                    "  Path: %s\n"
                    "  DOS error: %ld.\n",
                    result.problem_path, (long)result.dos_error);
            break;
        case DEFICONS_OUTPUT_PROTECTION_OK:
        default:
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Output validation failed.\n");
            break;
    }
    return 0;
}

typedef struct ImportDatabaseReadContext {
    ImportInput *input_out;
    int result;
    long dos_error;
    int quiet_missing;
} ImportDatabaseReadContext;

static int read_database_candidate(const char *path, void *context)
{
    ImportDatabaseReadContext *read_context =
        (ImportDatabaseReadContext *)context;
    LONG dos_error = 0;

    read_context->result = read_input(
        path, DEFICONS_MAX_DATABASE_SIZE, "DefIcons database",
        read_context->input_out, &dos_error,
        read_context->quiet_missing);
    read_context->dos_error = (long)dos_error;
    if (read_context->result == 1)
    {
        return 1;
    }
    if (read_context->result < 0 ||
        !is_missing_error(dos_error))
    {
        return -1;
    }
    return 0;
}

static int read_database(const char *explicit_path,
                         ImportInput *input_out,
                         const char **selected_path_out)
{
    static const char *default_paths[] = {
        DATABASE_ACTIVE_PATH,
        DATABASE_PERSISTENT_PATH,
        DATABASE_DEFAULT_PATH
    };
    ImportDatabaseReadContext context;
    int result;

    memset(&context, 0, sizeof(context));
    context.input_out = input_out;
    context.quiet_missing = explicit_path == NULL;
    result = deficons_database_search(
        explicit_path, default_paths,
        sizeof(default_paths) / sizeof(default_paths[0]),
        read_database_candidate, &context, selected_path_out);
    if (result < 0)
    {
        return context.result;
    }
    if (result == 0 && explicit_path == NULL)
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: No DefIcons database was found.\n"
                "  Searched: ENV:, ENVARC:, %s.\n",
                DATABASE_DEFAULT_PATH);
    }
    return result;
}

static int create_temp_directory(const char *parent,
                                 char *directory,
                                 size_t directory_size,
                                 LONG *dos_error_out)
{
    struct DateStamp stamp;
    unsigned long attempt;

    DateStamp(&stamp);
    for (attempt = 0; attempt < IMPORT_TEMP_ATTEMPTS; attempt++)
    {
        char component[32];
        BPTR lock;
        int length = sprintf(component, "DIM%04lx%06lx%04lx%02lx",
                             (unsigned long)stamp.ds_Days,
                             (unsigned long)stamp.ds_Minute,
                             (unsigned long)stamp.ds_Tick,
                             attempt);
        if (length < 0 || (size_t)length >= sizeof(component) ||
            !append_component(parent, component, directory,
                              directory_size))
        {
            *dos_error_out = ERROR_LINE_TOO_LONG;
            return 0;
        }
        lock = CreateDir((STRPTR)directory);
        if (lock != 0)
        {
            UnLock(lock);
            return 1;
        }
        *dos_error_out = IoErr();
        lock = Lock((STRPTR)directory, ACCESS_READ);
        if (lock == 0)
        {
            return 0;
        }
        UnLock(lock);
    }
    *dos_error_out = ERROR_OBJECT_EXISTS;
    return 0;
}

static int write_all(BPTR file,
                     const unsigned char *data,
                     size_t size,
                     LONG *dos_error_out)
{
    size_t written = 0;
    while (written < size)
    {
        size_t remaining = size - written;
        LONG requested = remaining > (size_t)IMPORT_WRITE_CHUNK
            ? IMPORT_WRITE_CHUNK : (LONG)remaining;
        LONG count = Write(file, (APTR)(data + written), requested);
        if (count <= 0)
        {
            *dos_error_out = IoErr();
            if (*dos_error_out == 0)
            {
                *dos_error_out = ERROR_DISK_FULL;
            }
            return 0;
        }
        written += (size_t)count;
    }
    return 1;
}

static int output_bytes_equal(const char *path,
                              const unsigned char *data,
                              size_t size,
                              LONG *dos_error_out)
{
    unsigned char buffer[512];
    BPTR file = Open((STRPTR)path, MODE_OLDFILE);
    size_t offset = 0;

    *dos_error_out = 0;
    if (file == 0)
    {
        *dos_error_out = IoErr();
        return 0;
    }
    while (offset < size)
    {
        size_t remaining = size - offset;
        LONG count = Read(file, buffer,
                          remaining > sizeof(buffer)
                              ? (LONG)sizeof(buffer)
                              : (LONG)remaining);
        if (count <= 0 ||
            (size_t)count > remaining ||
            memcmp(buffer, data + offset, (size_t)count) != 0)
        {
            *dos_error_out = count < 0 ? IoErr()
                                      : ERROR_OBJECT_WRONG_TYPE;
            Close(file);
            return 0;
        }
        offset += (size_t)count;
    }
    {
        LONG extra = Read(file, buffer, 1);
        if (extra != 0)
        {
            *dos_error_out = extra < 0
                ? IoErr() : ERROR_OBJECT_WRONG_TYPE;
            Close(file);
            return 0;
        }
    }
    if (!Close(file))
    {
        *dos_error_out = IoErr();
        return 0;
    }
    return 1;
}

static int write_output(const char *output,
                        const unsigned char *data,
                        size_t size,
                        LONG *dos_error_out)
{
    char parent[IMPORT_PATH_MAX];
    char directory[IMPORT_PATH_MAX];
    char temporary[IMPORT_PATH_MAX];
    BPTR file = 0;
    int directory_created = 0;
    int temporary_created = 0;
    int committed = 0;
    int result = 0;

    *dos_error_out = 0;
    parent[0] = '\0';
    if (!split_path(output, parent, sizeof(parent), NULL))
    {
        *dos_error_out = ERROR_LINE_TOO_LONG;
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Cannot determine the output directory.\n"
                "  Output: %s\n",
                output);
        deficons_diagnostic_dos_error((long)*dos_error_out);
        return 0;
    }
    if (!create_temp_directory(parent, directory, sizeof(directory),
                               dos_error_out))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Cannot create the private staging directory.\n"
                "  Parent: %s\n"
                "  DOS error: %ld.\n",
                parent, (long)*dos_error_out);
        return 0;
    }
    directory_created = 1;
    if (!append_component(directory, "staged.prefs", temporary,
                          sizeof(temporary)))
    {
        *dos_error_out = ERROR_LINE_TOO_LONG;
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Cannot prepare the staged output path.\n"
                "  Output: %s\n",
                output);
        deficons_diagnostic_dos_error((long)*dos_error_out);
        goto cleanup;
    }
    file = Open((STRPTR)temporary, MODE_NEWFILE);
    if (file == 0)
    {
        *dos_error_out = IoErr();
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Cannot create the temporary output.\n"
                "  File: %s\n"
                "  DOS error: %ld.\n",
                temporary,
                (long)*dos_error_out);
        goto cleanup;
    }
    temporary_created = 1;
    if (!write_all(file, data, size, dos_error_out) || !Flush(file))
    {
        if (*dos_error_out == 0)
        {
            *dos_error_out = IoErr();
        }
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Cannot write the staged output database.\n"
                "  File: %s\n"
                "  DOS error: %ld.\n",
                temporary, (long)*dos_error_out);
        goto cleanup;
    }
    if (!Close(file))
    {
        file = 0;
        *dos_error_out = IoErr();
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Cannot close the staged output database.\n"
                "  File: %s\n"
                "  DOS error: %ld.\n",
                temporary, (long)*dos_error_out);
        goto cleanup;
    }
    file = 0;
    if (!output_bytes_equal(temporary, data, size, dos_error_out))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: The staged output database failed verification.\n"
                "  File: %s\n"
                "  DOS error: %ld.\n",
                temporary, (long)*dos_error_out);
        goto cleanup;
    }
    if (!Rename((STRPTR)temporary, (STRPTR)output))
    {
        *dos_error_out = IoErr();
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Cannot install the output database.\n"
                "  File: %s\n"
                "  DOS error: %ld.\n", output, (long)*dos_error_out);
        goto cleanup;
    }
    temporary_created = 0;
    committed = 1;
    if (!output_bytes_equal(output, data, size, dos_error_out))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: The committed output database failed verification.\n"
                "  File: %s\n"
                "  DOS error: %ld.\n", output, (long)*dos_error_out);
        goto cleanup;
    }
    result = 1;

cleanup:
    if (file != 0)
    {
        Close(file);
    }
    if (temporary_created)
    {
        DeleteFile((STRPTR)temporary);
    }
    if (directory_created)
    {
        if (!DeleteFile((STRPTR)directory))
        {
            LONG cleanup_error = IoErr();
            deficons_diagnostic_printf(
                    "DefIconsCLI: Warning: Cannot remove the temporary directory %s.\n"
                    "  DOS error: %ld.\n", directory,
                    (long)cleanup_error);
            result = 0;
        }
    }
    if (committed && !result)
    {
        if (!DeleteFile((STRPTR)output))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot remove the invalid output %s.\n"
                    "  DOS error: %ld.\n", output, (long)IoErr());
        }
    }
    return result;
}

static void report_compatibility_violation(
    const DeficonsCompatibilityReport *report,
    void *context)
{
    const char *description = (const char *)context;

    deficons_diagnostic_printf(
            "DefIconsCLI: Error: Compatibility violation in %s: type '%s', "
            "opcode %lu at byte %lu expands to %lu characters "
            "(limit %lu).\n",
            description,
            report->type_name,
            (unsigned long)report->opcode,
            (unsigned long)report->absolute_offset,
            (unsigned long)report->escaped_length,
            DEFICONS_EDITOR_COMPAT_MAX_ESCAPED_LENGTH);
}

static const char *previous_sibling_name(
    const DeficonsDatabase *database,
    size_t index)
{
    int parent = database->types[index].parent_index;
    while (index != 0)
    {
        index--;
        if (database->types[index].parent_index == parent)
        {
            return database->types[index].type_name;
        }
    }
    return NULL;
}

static const char *next_sibling_name(
    const DeficonsDatabase *database,
    size_t index)
{
    int parent = database->types[index].parent_index;
    size_t cursor;

    for (cursor = index + 1; cursor < database->type_count; cursor++)
    {
        if (database->types[cursor].parent_index == parent)
        {
            return database->types[cursor].type_name;
        }
    }
    return NULL;
}

static const char *database_edit_mode_name(
    DeficonsDatabaseEditMode mode)
{
    switch (mode)
    {
        case DEFICONS_DATABASE_EDIT_APPLY: return "APPLY";
        case DEFICONS_DATABASE_EDIT_SAVE: return "SAVE";
        case DEFICONS_DATABASE_EDIT_DRYRUN: return "DRYRUN";
        case DEFICONS_DATABASE_EDIT_OFFLINE:
        default: return "OUTPUT";
    }
}

static void report_direct_destinations(DeficonsDatabaseEditMode mode,
                                       int committed,
                                       const char *selected_database,
                                       int explicit_database)
{
    if (mode == DEFICONS_DATABASE_EDIT_DRYRUN)
    {
        if (explicit_database)
        {
            FPrintf(Output(),
                    "Destinations\n"
                    "  %s: Selected DATABASE remains unchanged\n"
                    "  Installed databases: Not targeted by this offline preview\n",
                    selected_database);
        }
        else
        {
            FPrintf(Output(),
                    "Destinations\n"
                    "  ENV:DefIcons.prefs: Would be updated by APPLY\n"
                    "  ENVARC:DefIcons.prefs and ENV:DefIcons.prefs: "
                    "Would be updated by SAVE\n");
        }
    }
    else if (mode == DEFICONS_DATABASE_EDIT_APPLY)
    {
        FPrintf(Output(), "Destination: ENV:DefIcons.prefs (%s)\n",
                committed ? "updated and verified" : "not updated");
    }
    else if (mode == DEFICONS_DATABASE_EDIT_SAVE)
    {
        FPrintf(Output(),
                "Destination: ENVARC:DefIcons.prefs (%s)\n"
                "Destination: ENV:DefIcons.prefs (%s)\n",
                committed ? "updated and verified" : "not updated",
                committed ? "synchronised and verified" : "not updated");
    }
}

DeficonsImportAmigaStatus deficons_import_amiga_run_mode(
    const char *definition_path,
    const char *database_path,
    const char *output_path,
    DeficonsDatabaseEditMode edit_mode,
    DeficonsMergePosition position,
    const char *reference_type,
    int replace)
{
    ImportInput definition_input = { NULL, 0 };
    ImportInput database_input = { NULL, 0 };
    ImportInput persistent_input = { NULL, 0 };
    DeficonsImportedType imported;
    DeficonsIniError import_error;
    DeficonsIniScope definition_scope = DEFICONS_INI_SCOPE_TYPE;
    DeficonsDatabase *destination = NULL;
    DeficonsDatabase *imported_database = NULL;
    DeficonsDatabase *verified = NULL;
    DeficonsParseError parse_error;
    DeficonsIniStatus import_status;
    DeficonsParseStatus parse_status;
    DeficonsCompatibilityStatus compatibility_status;
    DeficonsCompatibilityReport compatibility;
    DeficonsMergeError merge_error;
    DeficonsMergeResult merge_result;
    DeficonsReplaceResult replace_result;
    DeficonsDatabase *generated = NULL;
    DeficonsSerializeError serialize_error;
    DeficonsSerializeStatus serialize_status;
    unsigned char *serialized = NULL;
    size_t serialized_size = 0;
    const char *selected_database = NULL;
    const char *operation_name = "IMPORT";
    size_t violation_count = 0;
    LONG dos_error = 0;
    int read_result;
    int saved_database_difference = 0;
    DeficonsImportAmigaStatus result = DEFICONS_IMPORT_AMIGA_ERROR;

    memset(&imported, 0, sizeof(imported));
    memset(&merge_result, 0, sizeof(merge_result));
    memset(&replace_result, 0, sizeof(replace_result));
    read_result = read_input(definition_path,
                             DEFICONS_INI_MAX_FILE_SIZE,
                             "INI definition", &definition_input,
                             &dos_error, 0);
    if (read_result < 0)
    {
        result = DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY;
        goto cleanup;
    }
    if (read_result == 0)
    {
        goto cleanup;
    }
    if (edit_mode == DEFICONS_DATABASE_EDIT_SAVE)
    {
        LONG persistent_error = 0;
        int persistent_result = read_input(
            DATABASE_PERSISTENT_PATH, DEFICONS_MAX_DATABASE_SIZE,
            "persistent DefIcons database", &persistent_input,
            &persistent_error, 1);
        if (persistent_result < 0)
        {
            result = DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY;
            goto cleanup;
        }
        if (persistent_result == 0 &&
            persistent_error != ERROR_OBJECT_NOT_FOUND &&
            persistent_error != ERROR_DIR_NOT_FOUND)
        {
            saved_database_difference = -1;
        }
        else
        {
            saved_database_difference =
                persistent_result != 1 ||
                persistent_input.size != database_input.size ||
                memcmp(persistent_input.data, database_input.data,
                       database_input.size) != 0;
        }
    }
    import_status = deficons_ini_detect_scope(
        definition_input.data, definition_input.size,
        &definition_scope, &import_error);
    if (import_status != DEFICONS_INI_OK)
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Invalid INI definition.\n"
                "  File: %s\n"
                "  Field: %s\n"
                "  Reason: %s\n"
                "  Line: %lu\n"
                "  Byte: %lu.\n",
                definition_path,
                import_error.field,
                deficons_ini_status_message(import_status),
                (unsigned long)import_error.line,
                (unsigned long)import_error.offset);
        if (import_status == DEFICONS_INI_OUT_OF_MEMORY)
        {
            result = DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY;
        }
        goto cleanup;
    }
    if (definition_scope == DEFICONS_INI_SCOPE_DATABASE)
    {
        if (!replace)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Scope=Database import requires REPLACE.\n");
            goto cleanup;
        }
        if (position != DEFICONS_MERGE_LAST_CHILD ||
            reference_type != NULL)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Scope=Database import does not accept FIRST, LAST, BEFORE or AFTER.\n");
            goto cleanup;
        }
        import_status = deficons_ini_import_database(
            definition_input.data, definition_input.size,
            &imported_database, &import_error);
        if (import_status != DEFICONS_INI_OK)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Invalid INI definition.\n"
                    "  File: %s\n"
                    "  Field: %s\n"
                    "  Reason: %s\n"
                    "  Line: %lu\n"
                    "  Byte: %lu.\n",
                    definition_path,
                    import_error.field,
                    deficons_ini_status_message(import_status),
                    (unsigned long)import_error.line,
                    (unsigned long)import_error.offset);
            if (import_status == DEFICONS_INI_OUT_OF_MEMORY)
            {
                result = DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY;
            }
            goto cleanup;
        }
        compatibility_status =
            deficons_compatibility_check_database_all(
                imported_database, report_compatibility_violation,
                definition_path, &violation_count, &compatibility);
        if (compatibility_status ==
                DEFICONS_COMPATIBILITY_UNSAFE_EDITOR_RULE)
        {
            goto cleanup;
        }
    }
    else
    {
        import_status = deficons_ini_import_type(
            definition_input.data, definition_input.size,
            &imported, &import_error);
        if (import_status != DEFICONS_INI_OK)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Invalid INI definition.\n"
                    "  File: %s\n"
                    "  Field: %s\n"
                    "  Reason: %s\n"
                    "  Line: %lu\n"
                    "  Byte: %lu.\n",
                    definition_path,
                    import_error.field,
                    deficons_ini_status_message(import_status),
                    (unsigned long)import_error.line,
                    (unsigned long)import_error.offset);
            if (import_status == DEFICONS_INI_OUT_OF_MEMORY)
            {
                result = DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY;
            }
            goto cleanup;
        }
        compatibility_status = deficons_compatibility_check_record_all(
            imported.record, imported.record_size,
            imported.type_name, report_compatibility_violation,
            definition_path,
            &violation_count, &compatibility);
        if (compatibility_status ==
                DEFICONS_COMPATIBILITY_UNSAFE_EDITOR_RULE)
        {
            goto cleanup;
        }
    }
    free(definition_input.data);
    definition_input.data = NULL;

    read_result = read_database(database_path, &database_input,
                                &selected_database);
    if (read_result < 0)
    {
        result = DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY;
        goto cleanup;
    }
    if (read_result == 0)
    {
        goto cleanup;
    }
    if (!replace)
    {
        compatibility_status = deficons_compatibility_check_raw_all(
            database_input.data, database_input.size,
            report_compatibility_violation, selected_database,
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
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Invalid DefIcons database.\n"
                "  File: %s\n"
                "  Reason: %s\n"
                "  Byte: %lu.\n",
                selected_database,
                deficons_parse_status_message(parse_status),
                (unsigned long)parse_error.offset);
        if (parse_status == DEFICONS_PARSE_OUT_OF_MEMORY)
        {
            result = DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY;
        }
        goto cleanup;
    }
    free(database_input.data);
    database_input.data = NULL;

    if (edit_mode == DEFICONS_DATABASE_EDIT_OFFLINE &&
        !check_output_path(output_path, definition_path, selected_database,
                           &dos_error))
    {
        goto cleanup;
    }
    if (definition_scope == DEFICONS_INI_SCOPE_DATABASE)
    {
        generated = imported_database;
        operation_name = "REPLACE DATABASE";
    }
    else if (replace)
    {
        if (deficons_merge_replace_type(
                destination, &imported, &replace_result,
                &merge_error) != DEFICONS_MERGE_OK)
        {
            if (merge_error.status ==
                    DEFICONS_MERGE_PARENT_MISMATCH)
            {
                int parent = destination->types[
                    replace_result.replaced_index].parent_index;
                deficons_diagnostic_printf(
                        "DefIconsCLI: Error: Cannot replace type \"%s\".\n\n"
                        "Existing parent: %s\n"
                        "Imported parent: %s\n\n"
                        "REPLACE cannot change the parent of an existing "
                        "type.\nNo output created.\n",
                        imported.type_name,
                        parent < 0 ? "(root)" :
                            destination->types[parent].type_name,
                        imported.has_parent
                            ? imported.parent_name : "(root)");
            }
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot replace type '%s': %s.\n",
                    imported.type_name,
                    deficons_merge_status_message(merge_error.status));
            if (merge_error.status == DEFICONS_MERGE_OUT_OF_MEMORY)
            {
                result = DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY;
            }
            goto cleanup;
        }
        generated = replace_result.database;
        operation_name = "REPLACE";
    }
    else
    {
        if (deficons_merge_insert_type(
                destination, &imported, position, reference_type,
                &merge_result, &merge_error) != DEFICONS_MERGE_OK)
        {
            if (merge_error.status ==
                    DEFICONS_MERGE_REFERENCE_NOT_SIBLING &&
                reference_type != NULL)
            {
                deficons_diagnostic_printf(
                        "DefIconsCLI: Error: Cannot insert \"%s\" %s \"%s\".\n\n"
                        "Imported parent: %s\n"
                        "The reference type must be an immediate sibling.\n"
                        "No output created.\n",
                        imported.type_name,
                        position == DEFICONS_MERGE_BEFORE_TYPE
                            ? "BEFORE" : "AFTER",
                        reference_type, imported.parent_name);
            }
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot import the type definition.\n"
                    "  Type: %s\n"
                    "  Reason: %s.\n",
                    imported.type_name,
                    deficons_merge_status_message(merge_error.status));
            if (merge_error.status == DEFICONS_MERGE_OUT_OF_MEMORY)
            {
                result = DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY;
            }
            goto cleanup;
        }
        generated = merge_result.database;
        operation_name = "IMPORT";
    }
    serialize_status = deficons_serialize_size(
        generated, &serialized_size, &serialize_error);
    if (serialize_status != DEFICONS_SERIALIZE_OK)
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Cannot determine the generated database size: %s.\n",
                deficons_serialize_status_message(serialize_status));
        goto cleanup;
    }
    serialized = (unsigned char *)malloc(serialized_size);
    if (serialized == NULL)
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Insufficient memory for the generated output database.\n");
        result = DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY;
        goto cleanup;
    }
    serialize_status = deficons_serialize(
        generated, serialized, serialized_size,
        &serialized_size, &serialize_error);
    if (serialize_status != DEFICONS_SERIALIZE_OK)
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Cannot write the generated database: %s.\n",
                deficons_serialize_status_message(serialize_status));
        goto cleanup;
    }
    parse_status = deficons_parse_database(
        serialized, serialized_size, &verified, &parse_error);
    if (parse_status != DEFICONS_PARSE_OK ||
        verified->type_count != generated->type_count)
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: The generated database failed final validation.\n");
        if (parse_status == DEFICONS_PARSE_OUT_OF_MEMORY)
        {
            result = DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY;
        }
        goto cleanup;
    }
    if (edit_mode == DEFICONS_DATABASE_EDIT_OFFLINE &&
        !write_output(output_path, serialized, serialized_size, &dos_error))
    {
        goto cleanup;
    }
    if (edit_mode == DEFICONS_DATABASE_EDIT_APPLY ||
        edit_mode == DEFICONS_DATABASE_EDIT_SAVE)
    {
        DeficonsBackupStatus install_status =
            deficons_install_generated_database(
                serialized, serialized_size,
                edit_mode == DEFICONS_DATABASE_EDIT_SAVE);
        if (install_status == DEFICONS_BACKUP_ERROR ||
            install_status == DEFICONS_BACKUP_OUT_OF_MEMORY)
        {
            if (install_status == DEFICONS_BACKUP_OUT_OF_MEMORY)
            {
                result = DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY;
            }
            goto cleanup;
        }
        if (install_status == DEFICONS_BACKUP_WARNING)
        {
            result = DEFICONS_IMPORT_AMIGA_WARNING;
        }
    }

    if (edit_mode != DEFICONS_DATABASE_EDIT_OFFLINE)
    {
        if (definition_scope == DEFICONS_INI_SCOPE_DATABASE)
        {
            FPrintf(Output(),
                    "DefIconsCLI %s - Replace Database Definition\n\n"
                    "Operation: %s\n"
                    "Database used: %s\n"
                    "Mode: %s\n"
                    "Original types: %lu\n"
                    "Resulting types: %lu\n"
                    "Generated database validation: Passed\n"
                    "Default icons: Unchanged\n",
                    DEFICONS_CLI_VERSION, operation_name,
                    selected_database,
                    database_edit_mode_name(edit_mode),
                    (unsigned long)destination->type_count,
                    (unsigned long)generated->type_count);
        }
        else
        {
            FPrintf(Output(),
                    "DefIconsCLI %s - %s Type Definition\n\n"
                    "Operation: %s\n"
                    "Database used: %s\n"
                    "Type affected: %s\n"
                    "Mode: %s\n"
                    "Original types: %lu\n"
                    "Resulting types: %lu\n"
                    "Generated database validation: Passed\n"
                    "Default icons: Unchanged\n",
                    DEFICONS_CLI_VERSION,
                    replace ? "Replace" : "Import",
                    operation_name, selected_database, imported.type_name,
                    database_edit_mode_name(edit_mode),
                    (unsigned long)destination->type_count,
                    (unsigned long)generated->type_count);
        }
        if (edit_mode == DEFICONS_DATABASE_EDIT_SAVE)
        {
            FPrintf(Output(),
                    "Pre-save active/persistent difference: %s\n",
                    saved_database_difference < 0
                        ? "Unable to determine"
                        : saved_database_difference
                            ? "Yes; session-only database content is being saved"
                            : "No");
        }
        report_direct_destinations(
            edit_mode, edit_mode != DEFICONS_DATABASE_EDIT_DRYRUN,
            selected_database, database_path != NULL);
        FPrintf(Output(),
                "Recognition engine activation: Not established\n"
                "DefIcons may require restarting, or the Amiga may require rebooting.\n"
                "Status: %s\n",
                edit_mode == DEFICONS_DATABASE_EDIT_DRYRUN
                    ? "Preview completed successfully"
                    : result == DEFICONS_IMPORT_AMIGA_WARNING
                        ? "Completed with cleanup warning"
                        : "Completed successfully");
        if (result != DEFICONS_IMPORT_AMIGA_WARNING)
        {
            result = DEFICONS_IMPORT_AMIGA_OK;
        }
        goto cleanup;
    }
    if (definition_scope == DEFICONS_INI_SCOPE_DATABASE)
    {
        FPrintf(Output(),
                "DefIconsCLI %s - Import Database Definition\n\n"
                "Source database: %s\n"
                "Operation: %s\n\n"
                "Original types: %lu\n"
                "Resulting types: %lu\n"
                "Hierarchy validation: Passed\n"
                "Output verification: Passed\n\n"
                "Results\n"
                "  Output database: Created and verified\n"
                "  Selected source database: Unchanged\n"
                "  Active DefIcons database: Unchanged\n"
                "  Default icons: Unchanged\n\n"
                "Output: %s\n"
                "Status: Completed successfully\n",
                DEFICONS_CLI_VERSION, selected_database, operation_name,
                (unsigned long)destination->type_count,
                (unsigned long)generated->type_count,
                output_path);
    }
    else if (replace)
    {
        const char *previous = previous_sibling_name(
            generated, replace_result.replaced_index);
        const char *next = next_sibling_name(
            generated, replace_result.replaced_index);
        int parent = generated->types[
            replace_result.replaced_index].parent_index;
        FPrintf(Output(),
                "DefIconsCLI %s - Import Type Definition\n\n"
                "Source database: %s\n"
                "Imported type: %s\n"
                "Operation: REPLACE\n\n"
                "Existing type: %s\n"
                "Existing parent: %s\n"
                "Previous sibling: %s\n"
                "Next sibling: %s\n"
                "Immediate children: %lu\n"
                "Descendants: %lu\n\n"
                "Original types: %lu\n"
                "Resulting types: %lu\n\n"
                "Original recognition record: %lu bytes\n"
                "Replacement recognition record: %lu bytes\n"
                "%s"
                "Unrelated records preserved: %lu\n"
                "Hierarchy validation: Passed\n"
                "Position validation: Passed\n"
                "Output verification: Passed\n\n"
                "Results\n"
                "  Output database: Created and verified\n"
                "  Selected source database: Unchanged\n"
                "  Active DefIcons database: Unchanged\n"
                "  Default icons: Unchanged\n\n"
                "Output: %s\n"
                "Status: Completed successfully\n",
                DEFICONS_CLI_VERSION, selected_database, imported.type_name,
                generated->types[replace_result.replaced_index].type_name,
                parent < 0 ? "(root)" :
                    generated->types[parent].type_name,
                previous != NULL ? previous : "(none)",
                next != NULL ? next : "(none)",
                (unsigned long)replace_result.immediate_child_count,
                (unsigned long)replace_result.descendant_count,
                (unsigned long)replace_result.original_type_count,
                (unsigned long)generated->type_count,
                (unsigned long)replace_result.original_record_size,
                (unsigned long)replace_result.replacement_record_size,
                replace_result.identical_record
                    ? "Recognition definition: unchanged\n" : "",
                (unsigned long)(generated->type_count - 1),
                output_path);
        if (replace_result.name_spelling_preserved)
        {
            FPrintf(Output(), "Existing type-name spelling retained: %s\n",
                    generated->types[
                        replace_result.replaced_index].type_name);
        }
    }
    else
    {
    FPrintf(Output(),
            "DefIconsCLI %s - Import Type Definition\n\n"
            "Source database: %s\n"
            "Imported type: %s\n"
            "Parent: %s\n\n"
            "Insertion mode: %s\n",
            DEFICONS_CLI_VERSION, selected_database, imported.type_name,
            imported.parent_name,
            position == DEFICONS_MERGE_FIRST_CHILD ? "FIRST" :
            position == DEFICONS_MERGE_BEFORE_TYPE ? "BEFORE" :
            position == DEFICONS_MERGE_AFTER_TYPE ? "AFTER" : "LAST");
    if (reference_type != NULL)
    {
        const char *resolved_reference =
            position == DEFICONS_MERGE_BEFORE_TYPE
                ? next_sibling_name(
                    merge_result.database, merge_result.inserted_index)
                : previous_sibling_name(
                    merge_result.database, merge_result.inserted_index);
        FPrintf(Output(), "Reference type: %s\n",
                resolved_reference != NULL
                    ? resolved_reference : reference_type);
    }
    {
        const char *previous = previous_sibling_name(
            merge_result.database, merge_result.inserted_index);
        const char *next = next_sibling_name(
            merge_result.database, merge_result.inserted_index);
        FPrintf(Output(), "\nPrevious sibling: %s\n"
                        "Next sibling: %s\n",
                previous != NULL ? previous : "(none)",
                next != NULL ? next : "(none)");
    }
    FPrintf(Output(),
            "\nOriginal types: %lu\n"
            "Resulting types: %lu\n"
            "Recognition types preserved: %lu\n"
            "Hierarchy validation: Passed\n"
            "Position validation: Passed\n"
            "Output verification: Passed\n\n"
            "Results\n"
            "  Output database: Created and verified\n"
            "  Selected source database: Unchanged\n"
            "  Active DefIcons database: Unchanged\n"
            "  Default icons: Unchanged\n\n"
            "Output: %s\n"
            "Status: Completed successfully\n",
            (unsigned long)merge_result.original_type_count,
            (unsigned long)merge_result.database->type_count,
            (unsigned long)merge_result.original_type_count,
            output_path);
    }
    result = DEFICONS_IMPORT_AMIGA_OK;

cleanup:
    deficons_free_database(verified);
    deficons_free_database(imported_database);
    free(serialized);
    deficons_merge_result_free(&merge_result);
    deficons_replace_result_free(&replace_result);
    deficons_free_database(destination);
    deficons_ini_import_free(&imported);
    free(database_input.data);
    free(persistent_input.data);
    free(definition_input.data);
    return result;
}

DeficonsImportAmigaStatus deficons_import_amiga_run(
    const char *definition_path,
    const char *database_path,
    const char *output_path,
    DeficonsMergePosition position,
    const char *reference_type,
    int replace)
{
    return deficons_import_amiga_run_mode(
        definition_path, database_path, output_path,
        DEFICONS_DATABASE_EDIT_OFFLINE,
        position, reference_type, replace);
}

DeficonsImportAmigaStatus deficons_delete_amiga_run_mode(
    const char *type_name,
    const char *database_path,
    const char *output_path,
    DeficonsDatabaseEditMode edit_mode,
    int recursive)
{
    ImportInput database_input = { NULL, 0 };
    ImportInput persistent_input = { NULL, 0 };
    DeficonsDatabase *source = NULL;
    DeficonsDatabase *verified = NULL;
    DeficonsDeleteResult delete_result;
    DeficonsMergeError delete_error;
    DeficonsParseError parse_error;
    DeficonsSerializeError serialize_error;
    DeficonsParseStatus parse_status;
    DeficonsSerializeStatus serialize_status;
    unsigned char *serialized = NULL;
    size_t serialized_size = 0;
    const char *selected_database = NULL;
    LONG dos_error = 0;
    int read_result;
    int saved_database_difference = 0;
    DeficonsImportAmigaStatus result = DEFICONS_IMPORT_AMIGA_ERROR;

    memset(&delete_result, 0, sizeof(delete_result));
    read_result = read_database(database_path, &database_input,
                                &selected_database);
    if (read_result < 0)
    {
        result = DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY;
        goto cleanup;
    }
    if (read_result == 0)
    {
        goto cleanup;
    }
    if (edit_mode == DEFICONS_DATABASE_EDIT_SAVE)
    {
        LONG persistent_error = 0;
        int persistent_result = read_input(
            DATABASE_PERSISTENT_PATH, DEFICONS_MAX_DATABASE_SIZE,
            "persistent DefIcons database", &persistent_input,
            &persistent_error, 1);
        if (persistent_result < 0)
        {
            result = DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY;
            goto cleanup;
        }
        if (persistent_result == 0 &&
            persistent_error != ERROR_OBJECT_NOT_FOUND &&
            persistent_error != ERROR_DIR_NOT_FOUND)
        {
            saved_database_difference = -1;
        }
        else
        {
            saved_database_difference =
                persistent_result != 1 ||
                persistent_input.size != database_input.size ||
                memcmp(persistent_input.data, database_input.data,
                       database_input.size) != 0;
        }
    }
    parse_status = deficons_parse_database(
        database_input.data, database_input.size, &source, &parse_error);
    if (parse_status != DEFICONS_PARSE_OK)
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Invalid DefIcons database.\n"
                "  File: %s\n"
                "  Reason: %s\n"
                "  Byte: %lu.\n",
                selected_database,
                deficons_parse_status_message(parse_status),
                (unsigned long)parse_error.offset);
        if (parse_status == DEFICONS_PARSE_OUT_OF_MEMORY)
        {
            result = DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY;
        }
        goto cleanup;
    }
    free(database_input.data);
    database_input.data = NULL;

    if (edit_mode == DEFICONS_DATABASE_EDIT_OFFLINE &&
        !check_output_path(output_path, NULL, selected_database,
                           &dos_error))
    {
        goto cleanup;
    }
    if ((recursive
            ? deficons_merge_delete_subtree(
                source, type_name, &delete_result, &delete_error)
            : deficons_merge_delete_leaf(
                source, type_name, &delete_result, &delete_error)) !=
        DEFICONS_MERGE_OK)
    {
        if (delete_error.status == DEFICONS_MERGE_TYPE_HAS_CHILDREN)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot delete type \"%s\".\n"
                    "The type has descendants.\n"
                    "Use RECURSIVE to explicitly delete the entire subtree.\n"
                    "No output created.\n",
                    type_name);
        }
        else
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot delete type '%s': %s.\n",
                    type_name,
                    deficons_merge_status_message(delete_error.status));
        }
        if (delete_error.status == DEFICONS_MERGE_OUT_OF_MEMORY)
        {
            result = DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY;
        }
        goto cleanup;
    }
    serialize_status = deficons_serialize_size(
        delete_result.database, &serialized_size, &serialize_error);
    if (serialize_status != DEFICONS_SERIALIZE_OK)
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Cannot determine the generated database size: %s.\n",
                deficons_serialize_status_message(serialize_status));
        goto cleanup;
    }
    serialized = (unsigned char *)malloc(serialized_size);
    if (serialized == NULL)
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Insufficient memory for the generated output database.\n");
        result = DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY;
        goto cleanup;
    }
    serialize_status = deficons_serialize(
        delete_result.database, serialized, serialized_size,
        &serialized_size, &serialize_error);
    if (serialize_status != DEFICONS_SERIALIZE_OK)
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Cannot write the generated database: %s.\n",
                deficons_serialize_status_message(serialize_status));
        goto cleanup;
    }
    parse_status = deficons_parse_database(
        serialized, serialized_size, &verified, &parse_error);
    if (parse_status == DEFICONS_PARSE_OUT_OF_MEMORY)
    {
        result = DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY;
    }
    if (parse_status != DEFICONS_PARSE_OK ||
        verified->type_count != delete_result.database->type_count)
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: The generated database failed final validation.\n");
        goto cleanup;
    }
    if (edit_mode == DEFICONS_DATABASE_EDIT_OFFLINE &&
        !write_output(output_path, serialized, serialized_size, &dos_error))
    {
        goto cleanup;
    }
    if (edit_mode == DEFICONS_DATABASE_EDIT_APPLY ||
        edit_mode == DEFICONS_DATABASE_EDIT_SAVE)
    {
        DeficonsBackupStatus install_status =
            deficons_install_generated_database(
                serialized, serialized_size,
                edit_mode == DEFICONS_DATABASE_EDIT_SAVE);
        if (install_status == DEFICONS_BACKUP_ERROR ||
            install_status == DEFICONS_BACKUP_OUT_OF_MEMORY)
        {
            if (install_status == DEFICONS_BACKUP_OUT_OF_MEMORY)
            {
                result = DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY;
            }
            goto cleanup;
        }
        if (install_status == DEFICONS_BACKUP_WARNING)
        {
            result = DEFICONS_IMPORT_AMIGA_WARNING;
        }
    }

    if (edit_mode != DEFICONS_DATABASE_EDIT_OFFLINE)
    {
        FPrintf(Output(),
                "DefIconsCLI %s - Delete Type Definition\n\n"
                "Operation: DELETE\n"
                "Database used: %s\n"
                "Type selected: %s\n"
                "Descendants removed: %lu\n"
                "Total entries removed: %lu\n"
                "Mode: %s\n"
                "Original types: %lu\n"
                "Resulting types: %lu\n"
                "Generated database validation: Passed\n"
                "Default icon file: Unchanged\n",
                DEFICONS_CLI_VERSION, selected_database,
                source->types[delete_result.deleted_index].type_name,
                (unsigned long)(delete_result.deleted_count == 0
                    ? 0 : delete_result.deleted_count - 1),
                (unsigned long)(delete_result.deleted_count == 0
                    ? 1 : delete_result.deleted_count),
                database_edit_mode_name(edit_mode),
                (unsigned long)delete_result.original_type_count,
                (unsigned long)delete_result.database->type_count);
        if (edit_mode == DEFICONS_DATABASE_EDIT_DRYRUN)
        {
            size_t delete_index;
            size_t delete_end = delete_result.deleted_count == 0
                ? delete_result.deleted_index + 1
                : delete_result.deleted_end_index;
            unsigned int root_generation =
                source->types[delete_result.deleted_index].generation;
            FPrintf(Output(), "Types to be removed:\n");
            for (delete_index = delete_result.deleted_index;
                 delete_index < delete_end; delete_index++)
            {
                unsigned int depth =
                    source->types[delete_index].generation -
                    root_generation;
                while (depth-- != 0)
                {
                    FPrintf(Output(), "    ");
                }
                FPrintf(Output(), "%s\n",
                        source->types[delete_index].type_name);
            }
        }
        if (edit_mode == DEFICONS_DATABASE_EDIT_SAVE)
        {
            FPrintf(Output(),
                    "Pre-save active/persistent difference: %s\n",
                    saved_database_difference < 0
                        ? "Unable to determine"
                        : saved_database_difference
                            ? "Yes; session-only database content is being saved"
                            : "No");
        }
        report_direct_destinations(
            edit_mode, edit_mode != DEFICONS_DATABASE_EDIT_DRYRUN,
            selected_database, database_path != NULL);
        FPrintf(Output(),
                "Recognition engine activation: Not established\n"
                "DefIcons may require restarting, or the Amiga may require rebooting.\n"
                "Status: %s\n",
                edit_mode == DEFICONS_DATABASE_EDIT_DRYRUN
                    ? "Preview completed successfully"
                    : result == DEFICONS_IMPORT_AMIGA_WARNING
                        ? "Completed with cleanup warning"
                        : "Completed successfully");
        if (result != DEFICONS_IMPORT_AMIGA_WARNING)
        {
            result = DEFICONS_IMPORT_AMIGA_OK;
        }
        goto cleanup;
    }

    FPrintf(Output(),
            "DefIconsCLI %s - Delete Type Definition\n\n"
            "Source database: %s\n"
            "Type deleted: %s\n"
            "Descendants deleted: %lu\n"
            "Total entries deleted: %lu\n\n"
            "Original types: %lu\n"
            "Remaining types: %lu\n"
            "Hierarchy validation: Passed\n"
            "Output verification: Passed\n\n"
            "Results\n"
            "  Output database: Created and verified\n"
            "  Selected source database: Unchanged\n"
            "  Active DefIcons database: Unchanged\n"
            "  Default icons: Unchanged\n\n"
            "Output: %s\n"
            "Status: Completed successfully\n",
            DEFICONS_CLI_VERSION, selected_database,
            source->types[delete_result.deleted_index].type_name,
            (unsigned long)(delete_result.deleted_count == 0
                ? 0 : delete_result.deleted_count - 1),
            (unsigned long)(delete_result.deleted_count == 0
                ? 1 : delete_result.deleted_count),
            (unsigned long)delete_result.original_type_count,
            (unsigned long)delete_result.database->type_count,
            output_path);
    result = DEFICONS_IMPORT_AMIGA_OK;

cleanup:
    free(serialized);
    deficons_free_database(verified);
    deficons_delete_result_free(&delete_result);
    deficons_free_database(source);
    free(database_input.data);
    free(persistent_input.data);
    return result;
}

DeficonsImportAmigaStatus deficons_delete_amiga_run(
    const char *type_name,
    const char *database_path,
    const char *output_path)
{
    return deficons_delete_amiga_run_mode(
        type_name, database_path, output_path,
        DEFICONS_DATABASE_EDIT_OFFLINE, 0);
}

static DeficonsImportAmigaStatus deficons_hierarchy_amiga_run_mode(
    const char *operation,
    const char *type_name,
    const char *second_name,
    const char *database_path,
    const char *output_path,
    DeficonsDatabaseEditMode edit_mode,
    DeficonsMergePosition position,
    const char *reference_type)
{
    ImportInput database_input = { NULL, 0 };
    ImportInput persistent_input = { NULL, 0 };
    DeficonsDatabase *source = NULL;
    DeficonsDatabase *verified = NULL;
    DeficonsHierarchyResult hierarchy_result;
    DeficonsMergeError hierarchy_error;
    DeficonsParseError parse_error;
    DeficonsSerializeError serialize_error;
    DeficonsParseStatus parse_status;
    unsigned char *serialized = NULL;
    size_t serialized_size = 0;
    const char *selected_database = NULL;
    LONG dos_error = 0;
    int saved_database_difference = 0;
    int read_result;
    int is_move = strcmp(operation, "MOVE") == 0;
    DeficonsMergeStatus mutation_status;
    DeficonsImportAmigaStatus result = DEFICONS_IMPORT_AMIGA_ERROR;

    memset(&hierarchy_result, 0, sizeof(hierarchy_result));
    read_result = read_database(database_path, &database_input,
                                &selected_database);
    if (read_result < 0)
    {
        result = DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY;
        goto cleanup;
    }
    if (read_result == 0)
    {
        goto cleanup;
    }
    if (edit_mode == DEFICONS_DATABASE_EDIT_SAVE)
    {
        LONG persistent_error = 0;
        int persistent_result = read_input(
            DATABASE_PERSISTENT_PATH, DEFICONS_MAX_DATABASE_SIZE,
            "persistent DefIcons database", &persistent_input,
            &persistent_error, 1);
        if (persistent_result < 0)
        {
            result = DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY;
            goto cleanup;
        }
        if (persistent_result == 0 &&
            persistent_error != ERROR_OBJECT_NOT_FOUND &&
            persistent_error != ERROR_DIR_NOT_FOUND)
        {
            saved_database_difference = -1;
        }
        else
        {
            saved_database_difference =
                persistent_result != 1 ||
                persistent_input.size != database_input.size ||
                memcmp(persistent_input.data, database_input.data,
                       database_input.size) != 0;
        }
    }
    parse_status = deficons_parse_database(
        database_input.data, database_input.size, &source, &parse_error);
    if (parse_status != DEFICONS_PARSE_OK)
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Invalid DefIcons database.\n"
                "  File: %s\n"
                "  Reason: %s\n"
                "  Byte: %lu.\n",
                selected_database,
                deficons_parse_status_message(parse_status),
                (unsigned long)parse_error.offset);
        if (parse_status == DEFICONS_PARSE_OUT_OF_MEMORY)
        {
            result = DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY;
        }
        goto cleanup;
    }
    free(database_input.data);
    database_input.data = NULL;

    if (edit_mode == DEFICONS_DATABASE_EDIT_OFFLINE &&
        !check_output_path(output_path, NULL, selected_database,
                           &dos_error))
    {
        goto cleanup;
    }
    mutation_status = is_move
        ? deficons_merge_move_subtree(
            source, type_name, second_name,
            position, reference_type,
            &hierarchy_result, &hierarchy_error)
        : deficons_merge_rename_type(
            source, type_name, second_name,
            &hierarchy_result, &hierarchy_error);
    if (mutation_status != DEFICONS_MERGE_OK)
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Cannot %s type '%s': %s.\n",
                operation, type_name,
                deficons_merge_status_message(hierarchy_error.status));
        if (hierarchy_error.status == DEFICONS_MERGE_OUT_OF_MEMORY)
        {
            result = DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY;
        }
        goto cleanup;
    }
    if (!hierarchy_result.changed)
    {
        FPrintf(Output(),
                "DefIconsCLI %s - %s Type Definition\n\n"
                "Operation: %s\n"
                "Database used: %s\n"
                "Selected type: %s\n"
                "Validation: PASSED\n"
                "Requested active database mutation: No change necessary\n"
                "Default icon files: Unchanged\n",
                DEFICONS_CLI_VERSION, operation, operation,
                selected_database, type_name);
        result = DEFICONS_IMPORT_AMIGA_OK;
        if (edit_mode != DEFICONS_DATABASE_EDIT_SAVE ||
            saved_database_difference == 0)
        {
            goto cleanup;
        }
        if (deficons_serialize_size(
                source, &serialized_size, &serialize_error) !=
                DEFICONS_SERIALIZE_OK ||
            (serialized = (unsigned char *)malloc(serialized_size)) == NULL ||
            deficons_serialize(
                source, serialized, serialized_size, &serialized_size,
                &serialize_error) != DEFICONS_SERIALIZE_OK)
        {
            result = DEFICONS_IMPORT_AMIGA_ERROR;
            goto cleanup;
        }
        {
            DeficonsBackupStatus install_status =
                deficons_install_generated_database(
                    serialized, serialized_size, 1);
            if (install_status == DEFICONS_BACKUP_ERROR ||
                install_status == DEFICONS_BACKUP_OUT_OF_MEMORY)
            {
                if (install_status == DEFICONS_BACKUP_OUT_OF_MEMORY)
                {
                    result = DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY;
                }
                goto cleanup;
            }
            result = install_status == DEFICONS_BACKUP_WARNING
                ? DEFICONS_IMPORT_AMIGA_WARNING
                : DEFICONS_IMPORT_AMIGA_OK;
        }
        FPrintf(Output(),
                "Persistent database synchronized from the current active "
                "state; active hierarchy was already correct.\n");
        goto cleanup;
    }
    if (deficons_serialize_size(
            hierarchy_result.database, &serialized_size,
            &serialize_error) != DEFICONS_SERIALIZE_OK)
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Cannot determine generated database size.\n");
        goto cleanup;
    }
    serialized = (unsigned char *)malloc(serialized_size);
    if (serialized == NULL)
    {
        result = DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY;
        goto cleanup;
    }
    if (deficons_serialize(
            hierarchy_result.database, serialized, serialized_size,
            &serialized_size, &serialize_error) !=
            DEFICONS_SERIALIZE_OK ||
        deficons_parse_database(
            serialized, serialized_size, &verified, &parse_error) !=
            DEFICONS_PARSE_OK ||
        verified->type_count != source->type_count)
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: The generated database failed final validation.\n");
        goto cleanup;
    }
    if (edit_mode == DEFICONS_DATABASE_EDIT_OFFLINE &&
        !write_output(output_path, serialized, serialized_size, &dos_error))
    {
        goto cleanup;
    }
    if (edit_mode == DEFICONS_DATABASE_EDIT_APPLY ||
        edit_mode == DEFICONS_DATABASE_EDIT_SAVE)
    {
        DeficonsBackupStatus install_status =
            deficons_install_generated_database(
                serialized, serialized_size,
                edit_mode == DEFICONS_DATABASE_EDIT_SAVE);
        if (install_status == DEFICONS_BACKUP_ERROR ||
            install_status == DEFICONS_BACKUP_OUT_OF_MEMORY)
        {
            if (install_status == DEFICONS_BACKUP_OUT_OF_MEMORY)
            {
                result = DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY;
            }
            goto cleanup;
        }
        if (install_status == DEFICONS_BACKUP_WARNING)
        {
            result = DEFICONS_IMPORT_AMIGA_WARNING;
        }
    }

    FPrintf(Output(),
            "DefIconsCLI %s - %s Type Definition\n\n"
            "Operation: %s\n"
            "Database used: %s\n"
            "Selected type: %s\n"
            "Original parent: %s\n"
            "Proposed parent: %s\n"
            "Descendants: %lu\n"
            "Mode: %s\n"
            "Original database entries: %lu\n"
            "Proposed database entries: %lu\n"
            "Validation: PASSED\n"
            "Default icon files: Unchanged\n",
            DEFICONS_CLI_VERSION, operation, operation, selected_database,
            is_move ? type_name : type_name,
            hierarchy_result.original_parent_index == (size_t)-1
                ? "(top level)"
                : source->types[hierarchy_result.original_parent_index].
                    type_name,
            is_move
                ? hierarchy_result.destination_parent_index == (size_t)-1
                    ? "(top level)"
                    : source->types[
                        hierarchy_result.destination_parent_index].type_name
                : hierarchy_result.original_parent_index == (size_t)-1
                    ? "(top level)"
                    : source->types[hierarchy_result.original_parent_index].
                        type_name,
            (unsigned long)hierarchy_result.descendant_count,
            database_edit_mode_name(edit_mode),
            (unsigned long)source->type_count,
            (unsigned long)hierarchy_result.database->type_count);
    if (!is_move)
    {
        FPrintf(Output(), "New name: %s\n", second_name);
    }
    FPrintf(Output(),
            "Warning: Hierarchy or name changes may alter recognition "
            "behaviour, inherited icons and Default Tools.\n");
    if (edit_mode == DEFICONS_DATABASE_EDIT_SAVE)
    {
        FPrintf(Output(),
                "Pre-save active/persistent difference: %s\n",
                saved_database_difference < 0
                    ? "Unable to determine"
                    : saved_database_difference
                        ? "Yes; session-only database content is being saved"
                        : "No");
    }
    if (edit_mode != DEFICONS_DATABASE_EDIT_OFFLINE)
    {
        report_direct_destinations(
            edit_mode, edit_mode != DEFICONS_DATABASE_EDIT_DRYRUN,
            selected_database, database_path != NULL);
    }
    else
    {
        FPrintf(Output(),
                "Output: %s\n"
                "Selected source database: Unchanged\n",
                output_path);
    }
    FPrintf(Output(),
            "Recognition engine activation: Not established\n"
            "Status: %s\n",
            edit_mode == DEFICONS_DATABASE_EDIT_DRYRUN
                ? "Preview completed successfully"
                : result == DEFICONS_IMPORT_AMIGA_WARNING
                    ? "Completed with cleanup warning"
                    : "Completed successfully");
    if (result != DEFICONS_IMPORT_AMIGA_WARNING)
    {
        result = DEFICONS_IMPORT_AMIGA_OK;
    }

cleanup:
    free(serialized);
    deficons_free_database(verified);
    deficons_hierarchy_result_free(&hierarchy_result);
    deficons_free_database(source);
    free(database_input.data);
    free(persistent_input.data);
    return result;
}

DeficonsImportAmigaStatus deficons_move_amiga_run_mode(
    const char *type_name,
    const char *parent_name,
    const char *database_path,
    const char *output_path,
    DeficonsDatabaseEditMode edit_mode,
    DeficonsMergePosition position,
    const char *reference_type)
{
    return deficons_hierarchy_amiga_run_mode(
        "MOVE", type_name, parent_name,
        database_path, output_path,
        edit_mode, position, reference_type);
}

DeficonsImportAmigaStatus deficons_rename_amiga_run_mode(
    const char *type_name,
    const char *new_name,
    const char *database_path,
    const char *output_path,
    DeficonsDatabaseEditMode edit_mode)
{
    return deficons_hierarchy_amiga_run_mode(
        "RENAME", type_name, new_name, database_path, output_path,
        edit_mode, DEFICONS_MERGE_LAST_CHILD, NULL);
}
