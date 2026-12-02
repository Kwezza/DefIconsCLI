#include "commands.h"
#include "deficons_backup_amiga.h"
#include "deficons_backup_args.h"
#include "deficons_check_amiga.h"
#include "deficons_database.h"
#include "deficons_diagnostics.h"
#include "deficons_import_args.h"
#include "deficons_import_amiga.h"
#include "deficons_ini.h"
#include "deficons_merge.h"
#include "deficons_parser.h"
#include "deficons_test_amiga.h"
#include "deficons_workbench.h"
#include "icon_clone.h"
#include "icon_clone_amiga.h"
#include "icon_mutation.h"
#include "icon_resolver_amiga.h"

#include <dos/dos.h>
#include <exec/types.h>
#include <proto/dos.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DATABASE_ACTIVE_PATH "ENV:DefIcons.prefs"
#define DATABASE_PERSISTENT_PATH "ENVARC:deficons.prefs"
#define DATABASE_DEFAULT_PATH "SYS:Prefs/Env-Archive/deficons.prefs"
#define DATABASE_BUFFER_SIZE (DEFICONS_MAX_DATABASE_SIZE + 1UL)

const char version_tag[] = "\0$VER: DefIconsCLI 1.0 (2.12.2026)";

static void print_usage(void)
{
    deficons_diagnostic_printf(
            "Usage:\n"
            "  DefIconsCLI BACKUP FILE=<backup-file> [DATABASE=<path>]\n"
            "  DefIconsCLI RESTORE FILE=<backup-file> [DATABASE=<path>]\n"
            "  DefIconsCLI EXPORT INI [TYPE=<name>] [DATABASE=<path>]\n"
            "  DefIconsCLI IMPORT INI FILE=<ini-file> "
            "[DATABASE=<prefs-file>] [REPLACE|FIRST|LAST|BEFORE=<type>|AFTER=<type>] "
            "[OUTPUT=<prefs-file>|DRYRUN|APPLY|SAVE]\n"
            "  DefIconsCLI DELETE TYPE=<name> "
            "[DATABASE=<source-prefs-file>] "
            "[OUTPUT=<new-prefs-file>|DRYRUN|APPLY|SAVE]\n"
            "  DefIconsCLI LIST [FLAT|VERBOSE|ICONS|INHERITED] [DATABASE=<path>]\n"
            "  DefIconsCLI CHECK [VERBOSE] [TYPE=<name>] [DATABASE=<path>]\n"
            "  DefIconsCLI INFO TYPE=<name> [DATABASE=<path>]\n"
            "  DefIconsCLI TEST <filename> [EXPECT <type>]\n"
            "  DefIconsCLI CLONEICON TYPE=<name> [DRYRUN|APPLY|SAVE]\n"
            "  DefIconsCLI SETICON TYPE=<name> ICON=<path> [DRYRUN|APPLY|SAVE] [REPLACE] [USESOURCE]\n"
            "  DefIconsCLI SETTOOL TYPE=<name> {TOOL=<path>|CLEAR} [DRYRUN|APPLY|SAVE] [REPLACE]\n"
            "  BACKUP           Back up the selected DefIcons database to a new file\n"
            "  RESTORE          Restore a verified DefIcons database backup\n"
            "  EXPORT INI       Export the full database or one portable type as INI\n"
            "                   TYPE selects one type definition; DATABASE selects the input\n"
            "  IMPORT INI       Merge or replace a type; omitted output mode is DRYRUN\n"
            "  DELETE           Remove one leaf type; omitted output mode is DRYRUN\n"
            "  APPLY            Directly update ENV:DefIcons.prefs\n"
            "  SAVE             Update ENVARC:DefIcons.prefs and synchronise ENV:\n"
            "  LIST             Display the DefIcons type hierarchy\n"
            "  LIST FLAT        Print one type name per line\n"
            "  LIST VERBOSE     Include parent, generation and child status\n"
            "  LIST ICONS       Inspect persistent default icons\n"
            "  LIST INHERITED   List types without a dedicated persistent default icon\n"
            "  CHECK            Validate the database, icons, inheritance and Default Tools\n"
            "  INFO TYPE=<name> Inspect one type; DATABASE selects the hierarchy\n"
            "  TEST             Identify a file using the active DefIcons recognition system\n"
            "  CLONEICON        Create a dedicated default icon from an inherited icon; default mode is DRYRUN\n"
            "  SETICON          Install a supplied default icon; default mode is DRYRUN\n"
            "  SETTOOL          Set or CLEAR a default icon's Default Tool; default mode is DRYRUN\n"
            "  UNSAFE           Allow this invocation on Workbench below V47\n");
}

typedef struct DosOutput {
    BPTR handle;
    LONG error_code;
} DosOutput;

static int write_dos_output(void *context, const char *data, size_t size)
{
    DosOutput *output = (DosOutput *)context;
    size_t written = 0;

    while (written < size)
    {
        size_t remaining = size - written;
        LONG request = remaining > 0x7fffffffUL
            ? 0x7fffffffL
            : (LONG)remaining;
        LONG result = Write(output->handle,
                            (APTR)(data + written),
                            request);

        if (result <= 0)
        {
            output->error_code = IoErr();
            if (output->error_code == 0)
            {
                output->error_code = ERROR_DISK_FULL;
            }
            return 0;
        }
        written += (size_t)result;
    }
    return 1;
}

static int read_database_path(const char *database_path,
                         unsigned char **data_out,
                         size_t *size_out,
                         LONG *dos_error_out)
{
    BPTR file;
    unsigned char *data;
    size_t size = 0;
    int result = 0;

    *data_out = NULL;
    *size_out = 0;
    *dos_error_out = 0;

    file = Open((STRPTR)database_path, MODE_OLDFILE);
    if (file == 0)
    {
        *dos_error_out = IoErr();
        return 0;
    }

    data = (unsigned char *)malloc((size_t)DATABASE_BUFFER_SIZE);
    if (data == NULL)
    {
        Close(file);
        return -1;
    }

    for (;;)
    {
        size_t available = (size_t)DATABASE_BUFFER_SIZE - size;
        LONG bytes_read;

        bytes_read = Read(file, data + size, (LONG)available);
        if (bytes_read < 0)
        {
            *dos_error_out = IoErr();
            result = -3;
            goto cleanup;
        }
        if (bytes_read == 0)
        {
            break;
        }
        if ((size_t)bytes_read > available)
        {
            result = -3;
            goto cleanup;
        }

        size += (size_t)bytes_read;
        if (size > DEFICONS_MAX_DATABASE_SIZE)
        {
            result = -2;
            goto cleanup;
        }
    }
    *data_out = data;
    *size_out = size;
    data = NULL;
    result = 1;

cleanup:
    Close(file);
    free(data);
    return result;
}

typedef struct MainDatabaseReadContext {
    unsigned char **data_out;
    size_t *size_out;
    long *dos_error_out;
    long errors[3];
    int results[3];
    size_t attempted;
} MainDatabaseReadContext;

static int read_database_candidate(const char *path, void *context)
{
    MainDatabaseReadContext *read_context =
        (MainDatabaseReadContext *)context;
    LONG dos_error = 0;
    int result = read_database_path(
        path, read_context->data_out, read_context->size_out, &dos_error);
    size_t index = read_context->attempted++;

    read_context->errors[index] = (long)dos_error;
    read_context->results[index] = result;
    *read_context->dos_error_out = dos_error;
    return result == -3 ? 0 : result;
}

static int read_database(unsigned char **data_out,
                         size_t *size_out,
                         LONG *dos_error_out,
                         const char **source_path_out)
{
    static const char *database_paths[] = {
        DATABASE_ACTIVE_PATH,
        DATABASE_PERSISTENT_PATH,
        DATABASE_DEFAULT_PATH
    };
    MainDatabaseReadContext context;
    size_t index;
    int result;

    *source_path_out = NULL;
    memset(&context, 0, sizeof(context));
    context.data_out = data_out;
    context.size_out = size_out;
    context.dos_error_out = dos_error_out;
    result = deficons_database_search(
        NULL, database_paths,
        sizeof(database_paths) / sizeof(database_paths[0]),
        read_database_candidate, &context, source_path_out);

    for (index = 0; index < context.attempted; index++)
    {
        if (context.results[index] == -3 ||
            (context.results[index] == 0 &&
             context.errors[index] != ERROR_OBJECT_NOT_FOUND &&
             context.errors[index] != ERROR_DIR_NOT_FOUND))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Warning: The database lookup failed.\n"
                    "  Operation: %s\n"
                    "  Path: %s\n"
                    "  Alternative database search: %s\n",
                    context.results[index] == -3 ? "Read" : "Open",
                    database_paths[index],
                    context.attempted > 1 ? "yes" : "no");
            deficons_diagnostic_dos_error(context.errors[index]);
        }
    }
    if (result == 1)
    {
        *dos_error_out = 0;
    }
    return result;
}

int main(void)
{
    LONG arguments[20] = {
        0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0
    };
    struct RDArgs *read_args;
    const char *command;
    const char *mode_text;
    const char *type_text;
    const char *icon_path_text;
    const char *tool_path_text;
    const char *database_path_text;
    const char *ini_path_text;
    const char *file_path_text;
    const char *output_path_text;
    const char *expected_type_text;
    const char *reference_type_text = NULL;
    const char *raw_command_line;
    char type_text_copy[DEFICONS_MAX_TYPE_NAME];
    char icon_path_copy[DEFICONS_ICON_PATH_MAX];
    char tool_path_copy[DEFICONS_ICON_PATH_MAX];
    char database_path_copy[DEFICONS_ICON_PATH_MAX];
    char ini_path_copy[DEFICONS_ICON_PATH_MAX];
    char file_path_copy[DEFICONS_ICON_PATH_MAX];
    char output_path_copy[DEFICONS_ICON_PATH_MAX];
    char expected_type_copy[DEFICONS_MAX_TYPE_NAME];
    char reference_type_copy[DEFICONS_MAX_TYPE_NAME];
    DeficonsListMode mode = DEFICONS_LIST_TREE;
    int is_info_command = 0;
    int is_clone_command = 0;
    int is_mutation_command = 0;
    int is_export_command = 0;
    int is_import_command = 0;
    int is_delete_command = 0;
    int is_backup_command = 0;
    int is_restore_command = 0;
    int is_check_command = 0;
    int is_test_command = 0;
    int uses_icon_resolver = 0;
    IconCloneMode clone_mode = ICON_CLONE_DRYRUN;
    IconMutationMode mutation_mode = ICON_MUTATION_DRYRUN;
    IconMutationKind mutation_kind = ICON_MUTATION_SETICON;
    IconMutationPolicy mutation_policy = ICON_MUTATION_PRESERVE_TOOL;
    unsigned char *database = NULL;
    size_t database_size = 0;
    LONG dos_error = 0;
    const char *database_source = NULL;
    int read_result;
    DeficonType *types = NULL;
    size_t type_count = 0;
    DeficonsParseError parse_error;
    DeficonsParseStatus parse_status;
    DeficonsDatabase *parsed_database = NULL;
    DosOutput ini_output;
    DeficonsIniWriter ini_writer;
    DeficonsIniError ini_error;
    DeficonsIniStatus ini_status;
    DeficonsImportArgsStatus import_args_status;
    DeficonsDeleteArgsStatus delete_args_status;
    DeficonsImportAmigaStatus import_status;
    DeficonsImportArgs import_arguments;
    DeficonsDeleteArgs delete_arguments;
    DeficonsMergePosition import_position = DEFICONS_MERGE_LAST_CHILD;
    size_t info_type_index = 0;
    int type_lookup;
    int command_result;
    int exit_code = RETURN_ERROR;
    int selected_clone_modes;
    int selected_mutation_flags;
    int selected_position_args;
    int mutation_replace = 0;
    int mutation_usesource = 0;
    int mutation_clear = 0;
    int check_verbose = 0;
    int unsafe_enabled = 0;
    DeficonsWorkbenchVersions workbench_versions;
    DeficonsWorkbenchDecision workbench_decision;
    static IconCloneReport clone_report;
    static IconMutationReport mutation_report;
    static DeficonsTestReport test_report;
    IconMutationRequest mutation_request;
#ifdef DEFICONS_NATIVE_MUTATION_TEST
    /* Isolate native CLI write tests without replacing system assignments. */
    static const IconMutationRoots mutation_roots = {
        "RAM:DefIconsCLI-P2-Native-CLI/Active/Sys",
        "Workbench:DefIconsCLI-Phase2-Completion-20261127/NativeCLI/Persistent/Sys"
    };
#else
    static const IconMutationRoots mutation_roots = {
        "ENV:Sys",
        "ENVARC:Sys"
    };
#endif
    IconResolver resolver;
    int resolver_initialized = 0;
    int icon_library_open = 0;
    int database_available = 1;
    DeficonsDatabaseEditMode database_edit_mode =
        DEFICONS_DATABASE_EDIT_OFFLINE;

    memset(&resolver, 0, sizeof(resolver));
    raw_command_line = (const char *)GetArgStr();
    read_args = ReadArgs(DEFICONS_READARGS_TEMPLATE, arguments, NULL);
    if (read_args == NULL)
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Invalid command-line arguments.\n");
        print_usage();
        return RETURN_ERROR;
    }

    command = (const char *)(ULONG)arguments[0];
    if (arguments[19] != 0 &&
        !icon_resolver_name_equal(command, "SETTOOL"))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: CLEAR is valid only for SETTOOL.\n");
        print_usage();
        FreeArgs(read_args);
        return RETURN_ERROR;
    }
    unsafe_enabled = arguments[18] != 0;
    if (unsafe_enabled && !deficons_command_accepts_unsafe(command))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Unsupported command: %s.\n",
                command);
        print_usage();
        FreeArgs(read_args);
        return RETURN_ERROR;
    }
    deficons_workbench_probe_amiga(&workbench_versions);
    workbench_decision =
        deficons_workbench_decide(&workbench_versions, unsafe_enabled);
    if (!deficons_workbench_print_diagnostic(
            stderr, &workbench_versions, workbench_decision) &&
        workbench_decision != DEFICONS_WORKBENCH_ACCEPTED)
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Cannot write the Workbench compatibility diagnostic.\n");
        FreeArgs(read_args);
        return RETURN_ERROR;
    }
    if (workbench_decision == DEFICONS_WORKBENCH_REJECTED)
    {
        FreeArgs(read_args);
        return (int)deficons_workbench_return_code(workbench_decision);
    }

    mode_text = (const char *)(ULONG)arguments[1];
    type_text = (const char *)(ULONG)arguments[2];
    icon_path_text = (const char *)(ULONG)arguments[3];
    tool_path_text = (const char *)(ULONG)arguments[4];
    database_path_text = (const char *)(ULONG)arguments[10];
    ini_path_text = (const char *)(ULONG)arguments[11];
    file_path_text = (const char *)(ULONG)arguments[11];
    output_path_text = (const char *)(ULONG)arguments[12];
    expected_type_text = (const char *)(ULONG)arguments[17];
    selected_clone_modes = (arguments[5] != 0) +
                           (arguments[6] != 0) +
                           (arguments[7] != 0);
    selected_mutation_flags = selected_clone_modes;
    selected_position_args = (arguments[13] != 0) +
                             (arguments[14] != 0) +
                             (arguments[15] != 0) +
                             (arguments[16] != 0);
    if (expected_type_text != NULL &&
        !icon_resolver_name_equal(command, "TEST"))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: EXPECT is only valid with TEST.\n");
        print_usage();
        FreeArgs(read_args);
        return RETURN_ERROR;
    }
    if (icon_resolver_name_equal(command, "EXPORT"))
    {
        is_export_command = 1;
        if (mode_text == NULL ||
            !icon_resolver_name_equal(mode_text, "INI") ||
            icon_path_text != NULL ||
            tool_path_text != NULL || ini_path_text != NULL ||
            output_path_text != NULL || selected_clone_modes != 0 ||
            arguments[8] != 0 || arguments[9] != 0 ||
            selected_position_args != 0)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: EXPORT requires INI and accepts only TYPE=<name> and DATABASE=<path>.\n");
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
    }
    else if (icon_resolver_name_equal(command, "IMPORT"))
    {
        is_import_command = 1;
        import_arguments.mode = mode_text;
        import_arguments.file = ini_path_text;
        import_arguments.output = output_path_text;
        import_arguments.database = database_path_text;
        import_arguments.first = arguments[13] != 0;
        import_arguments.last = arguments[14] != 0;
        import_arguments.before = (const char *)(ULONG)arguments[15];
        import_arguments.after = (const char *)(ULONG)arguments[16];
        import_arguments.type = type_text;
        import_arguments.icon = icon_path_text;
        import_arguments.tool = tool_path_text;
        import_arguments.replace = arguments[8] != 0;
        import_arguments.dryrun = arguments[5] != 0;
        import_arguments.apply = arguments[6] != 0;
        import_arguments.save = arguments[7] != 0;
        import_arguments.forbidden_switches = arguments[9] != 0;
        import_arguments.raw_command_line = raw_command_line;
        import_args_status =
            deficons_import_validate_args(&import_arguments);
        if (import_args_status != DEFICONS_IMPORT_ARGS_OK)
        {
            deficons_diagnostic_printf( "DefIconsCLI: Error: %s.\n",
                    deficons_import_args_status_message(
                        import_args_status));
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        database_edit_mode = arguments[6] != 0
            ? DEFICONS_DATABASE_EDIT_APPLY
            : arguments[7] != 0
                ? DEFICONS_DATABASE_EDIT_SAVE
                : output_path_text == NULL
                    ? DEFICONS_DATABASE_EDIT_DRYRUN
                    : DEFICONS_DATABASE_EDIT_OFFLINE;
        if (import_arguments.first)
        {
            import_position = DEFICONS_MERGE_FIRST_CHILD;
        }
        else if (import_arguments.before != NULL)
        {
            import_position = DEFICONS_MERGE_BEFORE_TYPE;
            reference_type_text = import_arguments.before;
        }
        else if (import_arguments.after != NULL)
        {
            import_position = DEFICONS_MERGE_AFTER_TYPE;
            reference_type_text = import_arguments.after;
        }
    }
    else if (icon_resolver_name_equal(command, "DELETE"))
    {
        is_delete_command = 1;
        delete_arguments.type = type_text;
        delete_arguments.output = output_path_text;
        delete_arguments.database = database_path_text;
        delete_arguments.mode = mode_text;
        delete_arguments.file = ini_path_text;
        delete_arguments.icon = icon_path_text;
        delete_arguments.tool = tool_path_text;
        delete_arguments.first = arguments[13] != 0;
        delete_arguments.last = arguments[14] != 0;
        delete_arguments.before = (const char *)(ULONG)arguments[15];
        delete_arguments.after = (const char *)(ULONG)arguments[16];
        delete_arguments.dryrun = arguments[5] != 0;
        delete_arguments.apply = arguments[6] != 0;
        delete_arguments.save = arguments[7] != 0;
        delete_arguments.forbidden_switches =
            arguments[8] != 0 || arguments[9] != 0;
        delete_arguments.raw_command_line = raw_command_line;
        delete_args_status =
            deficons_delete_validate_args(&delete_arguments);
        if (delete_args_status != DEFICONS_DELETE_ARGS_OK)
        {
            deficons_diagnostic_printf( "DefIconsCLI: Error: %s.\n",
                    deficons_delete_args_status_message(
                        delete_args_status));
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        database_edit_mode = arguments[6] != 0
            ? DEFICONS_DATABASE_EDIT_APPLY
            : arguments[7] != 0
                ? DEFICONS_DATABASE_EDIT_SAVE
                : output_path_text == NULL
                    ? DEFICONS_DATABASE_EDIT_DRYRUN
                    : DEFICONS_DATABASE_EDIT_OFFLINE;
    }
    else if (icon_resolver_name_equal(command, "BACKUP"))
    {
        is_backup_command = 1;
        {
            DeficonsBackupArgs backup_arguments;
            DeficonsBackupArgsStatus backup_args_status;
            backup_arguments.file = file_path_text;
            backup_arguments.database = database_path_text;
            backup_arguments.raw_command_line = raw_command_line;
            backup_args_status =
                deficons_backup_validate_args(&backup_arguments);
            if (backup_args_status != DEFICONS_BACKUP_ARGS_OK)
            {
                deficons_diagnostic_printf("DefIconsCLI: Error: %s.\n",
                    deficons_backup_args_status_message(
                        backup_args_status));
                print_usage();
                FreeArgs(read_args);
                return RETURN_ERROR;
            }
        }
        if (file_path_text == NULL ||
            mode_text != NULL || type_text != NULL ||
            icon_path_text != NULL || tool_path_text != NULL ||
            selected_clone_modes != 0 || arguments[8] != 0 ||
            arguments[9] != 0 || output_path_text != NULL ||
            selected_position_args != 0)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: BACKUP requires FILE=<backup-file> and accepts only DATABASE=<path>.\n");
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
    }
    else if (icon_resolver_name_equal(command, "RESTORE"))
    {
        is_restore_command = 1;
        {
            DeficonsBackupArgs restore_arguments;
            DeficonsBackupArgsStatus restore_args_status;
            restore_arguments.file = file_path_text;
            restore_arguments.database = database_path_text;
            restore_arguments.raw_command_line = raw_command_line;
            restore_args_status =
                deficons_backup_validate_args(&restore_arguments);
            if (restore_args_status != DEFICONS_BACKUP_ARGS_OK)
            {
                deficons_diagnostic_printf("DefIconsCLI: Error: %s.\n",
                    deficons_backup_args_status_message(
                        restore_args_status));
                print_usage();
                FreeArgs(read_args);
                return RETURN_ERROR;
            }
        }
        if (file_path_text == NULL ||
            mode_text != NULL || type_text != NULL ||
            icon_path_text != NULL || tool_path_text != NULL ||
            selected_clone_modes != 0 || arguments[8] != 0 ||
            arguments[9] != 0 || output_path_text != NULL ||
            selected_position_args != 0)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: RESTORE requires FILE=<backup-file> and accepts only DATABASE=<path>.\n");
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
    }
    else if (icon_resolver_name_equal(command, "TEST"))
    {
        is_test_command = 1;
        if (database_path_text != NULL)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: DATABASE cannot be used with TEST. "
                    "TEST operates exclusively on the active DefIcons database.\n");
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        if (mode_text == NULL || type_text != NULL ||
            icon_path_text != NULL || tool_path_text != NULL ||
            selected_clone_modes != 0 || arguments[8] != 0 ||
            arguments[9] != 0 || ini_path_text != NULL ||
            output_path_text != NULL || selected_position_args != 0)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: TEST requires <filename> and optionally EXPECT <type>.\n");
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        if (strlen(mode_text) >= sizeof(file_path_copy))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: The file path exceeds %u characters.\n",
                    (unsigned int)(sizeof(file_path_copy) - 1));
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        if (expected_type_text != NULL &&
            strlen(expected_type_text) >= DEFICONS_MAX_TYPE_NAME)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: The EXPECT type exceeds %u characters.\n",
                    (unsigned int)(DEFICONS_MAX_TYPE_NAME - 1));
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        if (expected_type_text != NULL)
        {
            strcpy(expected_type_copy, expected_type_text);
            expected_type_text = expected_type_copy;
        }
        strcpy(file_path_copy, mode_text);
        mode_text = NULL;
        uses_icon_resolver = 1;
    }
    else if (icon_resolver_name_equal(command, "INFO"))
    {
        is_info_command = 1;
        if (mode_text != NULL || type_text == NULL ||
            selected_clone_modes != 0 || icon_path_text != NULL ||
            tool_path_text != NULL || arguments[8] != 0 ||
            arguments[9] != 0 ||
            ini_path_text != NULL || output_path_text != NULL ||
            selected_position_args != 0)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: INFO requires TYPE=<name> and optionally DATABASE=<path>.\n");
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        uses_icon_resolver = 1;
    }
    else if (icon_resolver_name_equal(command, "CHECK"))
    {
        is_check_command = 1;
        if ((mode_text != NULL &&
             !icon_resolver_name_equal(mode_text, "VERBOSE")) ||
            icon_path_text != NULL || tool_path_text != NULL ||
            selected_clone_modes != 0 || arguments[8] != 0 ||
            arguments[9] != 0 || ini_path_text != NULL ||
            output_path_text != NULL || selected_position_args != 0)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: CHECK accepts only VERBOSE, TYPE=<name> and DATABASE=<path>.\n");
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        check_verbose =
            mode_text != NULL &&
            icon_resolver_name_equal(mode_text, "VERBOSE");
        uses_icon_resolver = 1;
    }
    else if (icon_resolver_name_equal(command, "CLONEICON"))
    {
        is_clone_command = 1;
        if (mode_text != NULL || type_text == NULL ||
            selected_clone_modes > 1 || icon_path_text != NULL ||
            tool_path_text != NULL || arguments[8] != 0 ||
            arguments[9] != 0 || database_path_text != NULL ||
            ini_path_text != NULL || output_path_text != NULL ||
            selected_position_args != 0)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: CLONEICON requires TYPE=<name> and at most one mode.\n");
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        if (arguments[6] != 0)
        {
            clone_mode = ICON_CLONE_APPLY;
        }
        else if (arguments[7] != 0)
        {
            clone_mode = ICON_CLONE_SAVE;
        }
        uses_icon_resolver = 1;
    }
    else if (icon_resolver_name_equal(command, "SETICON") ||
             icon_resolver_name_equal(command, "SETTOOL"))
    {
        is_mutation_command = 1;
        mutation_kind = icon_resolver_name_equal(command, "SETICON")
            ? ICON_MUTATION_SETICON : ICON_MUTATION_SETTOOL;
        mutation_replace = arguments[8] != 0;
        mutation_usesource = arguments[9] != 0;
        mutation_clear = arguments[19] != 0;
        if (mode_text != NULL || type_text == NULL ||
            selected_mutation_flags > 1 ||
            (mutation_kind == ICON_MUTATION_SETICON &&
             (icon_path_text == NULL || tool_path_text != NULL)) ||
            (mutation_kind == ICON_MUTATION_SETTOOL &&
            (((tool_path_text == NULL) != mutation_clear) ||
             icon_path_text != NULL ||
              mutation_usesource)) ||
            selected_position_args != 0 ||
            database_path_text != NULL || ini_path_text != NULL ||
            output_path_text != NULL)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: %s requires TYPE and its matching ICON or TOOL argument, with at most one mode.\n",
                    command);
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        if (arguments[6] != 0)
        {
            mutation_mode = ICON_MUTATION_APPLY;
        }
        else if (arguments[7] != 0)
        {
            mutation_mode = ICON_MUTATION_SAVE;
        }
        if (mutation_usesource)
        {
            mutation_policy = ICON_MUTATION_USE_SOURCE;
        }
        uses_icon_resolver = 1;
    }
    else if (!icon_resolver_name_equal(command, "LIST"))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Unsupported command: %s.\n", command);
        print_usage();
        FreeArgs(read_args);
        return RETURN_ERROR;
    }
    else if (type_text != NULL || selected_clone_modes != 0 ||
             icon_path_text != NULL || tool_path_text != NULL ||
             arguments[8] != 0 || arguments[9] != 0 ||
             selected_position_args != 0 ||
             ini_path_text != NULL || output_path_text != NULL)
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: LIST accepts only one display mode and DATABASE=<path>.\n");
        print_usage();
        FreeArgs(read_args);
        return RETURN_ERROR;
    }
    else if (mode_text != NULL)
    {
        if (icon_resolver_name_equal(mode_text, "FLAT"))
        {
            mode = DEFICONS_LIST_FLAT;
        }
        else if (icon_resolver_name_equal(mode_text, "VERBOSE"))
        {
            mode = DEFICONS_LIST_VERBOSE;
        }
        else if (icon_resolver_name_equal(mode_text, "ICONS"))
        {
            mode = DEFICONS_LIST_ICONS;
            uses_icon_resolver = 1;
        }
        else if (icon_resolver_name_equal(mode_text, "INHERITED"))
        {
            mode = DEFICONS_LIST_INHERITED;
            uses_icon_resolver = 1;
        }
        else
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Unsupported LIST mode: %s.\n",
                    mode_text);
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
    }
    if (type_text != NULL)
    {
        size_t type_text_length = strlen(type_text);
        if (type_text_length >= sizeof(type_text_copy))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: The TYPE name exceeds %u characters.\n",
                    (unsigned int)(sizeof(type_text_copy) - 1));
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        memcpy(type_text_copy, type_text, type_text_length + 1);
        type_text = type_text_copy;
    }
    if (icon_path_text != NULL)
    {
        size_t path_length = strlen(icon_path_text);
        if (path_length >= sizeof(icon_path_copy))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: The ICON path exceeds %u characters.\n",
                    (unsigned int)(sizeof(icon_path_copy) - 1));
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        memcpy(icon_path_copy, icon_path_text, path_length + 1);
        icon_path_text = icon_path_copy;
    }
    if (tool_path_text != NULL)
    {
        size_t path_length = strlen(tool_path_text);
        if (path_length >= sizeof(tool_path_copy))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: The TOOL path exceeds %u characters.\n",
                    (unsigned int)(sizeof(tool_path_copy) - 1));
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        memcpy(tool_path_copy, tool_path_text, path_length + 1);
        tool_path_text = tool_path_copy;
    }
    if (database_path_text != NULL)
    {
        size_t path_length = strlen(database_path_text);
        if (path_length >= sizeof(database_path_copy))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: The DATABASE path exceeds %u characters.\n",
                    (unsigned int)(sizeof(database_path_copy) - 1));
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        memcpy(database_path_copy, database_path_text, path_length + 1);
        database_path_text = database_path_copy;
    }
    if (ini_path_text != NULL)
    {
        size_t path_length = strlen(ini_path_text);
        if (path_length >= sizeof(ini_path_copy))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: The FILE path exceeds %u characters.\n",
                    (unsigned int)(sizeof(ini_path_copy) - 1));
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        memcpy(ini_path_copy, ini_path_text, path_length + 1);
        ini_path_text = ini_path_copy;
        if (is_backup_command || is_restore_command)
        {
            memcpy(file_path_copy, ini_path_text, path_length + 1);
            file_path_text = file_path_copy;
        }
    }
    if (output_path_text != NULL)
    {
        size_t path_length = strlen(output_path_text);
        if (path_length >= sizeof(output_path_copy))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: The OUTPUT path exceeds %u characters.\n",
                    (unsigned int)(sizeof(output_path_copy) - 1));
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        memcpy(output_path_copy, output_path_text, path_length + 1);
        output_path_text = output_path_copy;
    }
    if (reference_type_text != NULL)
    {
        size_t reference_length = strlen(reference_type_text);
        if (reference_length >= sizeof(reference_type_copy))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: The position reference exceeds %u characters.\n",
                    (unsigned int)(sizeof(reference_type_copy) - 1));
            return RETURN_ERROR;
        }
        memcpy(reference_type_copy, reference_type_text,
               reference_length + 1);
        reference_type_text = reference_type_copy;
    }
    FreeArgs(read_args);

    if (is_backup_command)
    {
        DeficonsBackupStatus backup_status =
            deficons_backup_run(file_path_text, database_path_text);
        return backup_status == DEFICONS_BACKUP_OK
            ? RETURN_OK
            : backup_status == DEFICONS_BACKUP_OUT_OF_MEMORY
                ? RETURN_FAIL : RETURN_ERROR;
    }
    if (is_restore_command)
    {
        DeficonsBackupStatus restore_status =
            deficons_restore_run(file_path_text, database_path_text);
        return restore_status == DEFICONS_BACKUP_OK
            ? RETURN_OK
            : restore_status == DEFICONS_BACKUP_OUT_OF_MEMORY
                ? RETURN_FAIL : RETURN_ERROR;
    }
    if (is_import_command)
    {
        const char *source_path = database_path_text;
        if (database_edit_mode != DEFICONS_DATABASE_EDIT_OFFLINE &&
            database_edit_mode != DEFICONS_DATABASE_EDIT_DRYRUN &&
            source_path == NULL)
        {
            source_path = DATABASE_ACTIVE_PATH;
        }
        else if (database_edit_mode == DEFICONS_DATABASE_EDIT_DRYRUN &&
                 source_path == NULL)
        {
            source_path = DATABASE_ACTIVE_PATH;
        }
        import_status = deficons_import_amiga_run_mode(
            ini_path_text, source_path, output_path_text,
            database_edit_mode,
            import_position, reference_type_text,
            import_arguments.replace);
        return import_status == DEFICONS_IMPORT_AMIGA_OK
            ? RETURN_OK
            : import_status == DEFICONS_IMPORT_AMIGA_WARNING
                ? RETURN_WARN
            : import_status == DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY
                ? RETURN_FAIL : RETURN_ERROR;
    }
    if (is_delete_command)
    {
        const char *source_path = database_path_text;
        if (database_edit_mode != DEFICONS_DATABASE_EDIT_OFFLINE &&
            source_path == NULL)
        {
            source_path = DATABASE_ACTIVE_PATH;
        }
        import_status = deficons_delete_amiga_run_mode(
            type_text, source_path, output_path_text,
            database_edit_mode);
        return import_status == DEFICONS_IMPORT_AMIGA_OK
            ? RETURN_OK
            : import_status == DEFICONS_IMPORT_AMIGA_WARNING
                ? RETURN_WARN
            : import_status == DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY
                ? RETURN_FAIL : RETURN_ERROR;
    }

    if (is_test_command)
    {
        database_source = DATABASE_ACTIVE_PATH;
        read_result = read_database_path(database_source,
                                         &database, &database_size,
                                         &dos_error);
    }
    else if (database_path_text != NULL)
    {
        database_source = database_path_text;
        read_result = read_database_path(database_path_text,
                                         &database, &database_size,
                                         &dos_error);
    }
    else
    {
        read_result = read_database(&database, &database_size, &dos_error,
                                    &database_source);
    }
    if (read_result == 0)
    {
        if (is_test_command)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Warning: The active DefIcons database is unavailable.\n"
                    "  File: %s\n"
                    "  DOS error: %ld\n"
                    "  Type hierarchy: Not included in the TEST report.\n",
                    DATABASE_ACTIVE_PATH, (long)dos_error);
        }
        else if (database_path_text != NULL)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot open the DefIcons database.\n"
                    "  File: %s\n",
                    database_path_text);
            deficons_diagnostic_dos_error((long)dos_error);
        }
        else if (dos_error == ERROR_OBJECT_NOT_FOUND ||
            dos_error == ERROR_DIR_NOT_FOUND)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: No DefIcons database was found.\n"
                    "  Searched: ENV:, ENVARC:, %s.\n",
                    DATABASE_DEFAULT_PATH);
        }
        else
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot open a DefIcons database.\n"
                    "  Searched: ENV:, ENVARC:, %s\n",
                    DATABASE_DEFAULT_PATH);
            deficons_diagnostic_dos_error((long)dos_error);
        }
        if (!is_test_command)
        {
            return RETURN_ERROR;
        }
        database_available = 0;
    }
    if (read_result == -1)
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Insufficient memory to read the DefIcons database.\n");
        if (!is_test_command)
        {
            return RETURN_FAIL;
        }
        database_available = 0;
    }
    if (read_result == -2)
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: The DefIcons database exceeds the %lu-byte limit.\n",
                (unsigned long)DEFICONS_MAX_DATABASE_SIZE);
        if (!is_test_command)
        {
            return RETURN_ERROR;
        }
        database_available = 0;
    }
    if (read_result == -3)
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Cannot read the DefIcons database.\n"
                "  File: %s\n",
                database_source);
        deficons_diagnostic_dos_error((long)dos_error);
        if (!is_test_command)
        {
            return RETURN_ERROR;
        }
        database_available = 0;
    }
    if (database_available && !is_test_command &&
        database_path_text == NULL &&
        strcmp(database_source, DATABASE_ACTIVE_PATH) != 0)
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Info: The active database is unavailable.\n"
                "  Using persistent database: %s.\n",
                database_source);
    }

    if (!database_available)
    {
        parse_status = DEFICONS_PARSE_OK;
        database_source = "(DefIcons database unavailable; hierarchy omitted)";
    }
    else if (is_export_command || is_check_command)
    {
        parse_status = deficons_parse_database(database, database_size,
                                               &parsed_database,
                                               &parse_error);
        if (parse_status == DEFICONS_PARSE_OK)
        {
            types = parsed_database->types;
            type_count = parsed_database->type_count;
        }
    }
    else
    {
        parse_status = deficons_parse(database, database_size,
                                      &types, &type_count, &parse_error);
    }
    free(database);
    if (parse_status != DEFICONS_PARSE_OK)
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Cannot parse the DefIcons database.\n"
                "  File: %s\n"
                "  Reason: %s\n"
                "  Byte: %lu.\n",
                database_source,
                deficons_parse_status_message(parse_status),
                (unsigned long)parse_error.offset);
        if (is_test_command)
        {
            type_count = 0;
            types = NULL;
            parse_status = DEFICONS_PARSE_OK;
            database_source =
                "(DefIcons database unreadable; hierarchy omitted)";
        }
        else if (parse_status == DEFICONS_PARSE_OUT_OF_MEMORY)
        {
            return RETURN_FAIL;
        }
        else
        {
            return RETURN_ERROR;
        }
    }

    if (is_export_command)
    {
        if (type_text != NULL)
        {
            type_lookup = icon_resolver_find_type(types, type_count,
                                                  type_text,
                                                  &info_type_index);
            if (type_lookup == 0)
            {
                deficons_diagnostic_printf(
                        "DefIconsCLI: Error: Unknown DefIcons type: %s.\n",
                        type_text);
                deficons_free_database(parsed_database);
                return RETURN_ERROR;
            }
            if (type_lookup < 0)
            {
                deficons_diagnostic_printf(
                        "DefIconsCLI: Error: Ambiguous DefIcons type name: %s.\n",
                        type_text);
                deficons_free_database(parsed_database);
                return RETURN_ERROR;
            }
        }
        ini_output.handle = Output();
        ini_output.error_code = 0;
        ini_writer.write = write_dos_output;
        ini_writer.context = &ini_output;
        if (type_text == NULL)
        {
            ini_status = deficons_ini_export(
                parsed_database, &ini_writer, &ini_error);
        }
        else
        {
            ini_status = deficons_ini_export_type(
                parsed_database, info_type_index, &ini_writer, &ini_error);
        }
        if (ini_status != DEFICONS_INI_OK)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot complete INI export.\n"
                    "  Reason: %s\n"
                    "  Byte: %lu",
                    deficons_ini_status_message(ini_status),
                    (unsigned long)ini_error.offset);
            if (ini_output.error_code != 0)
            {
                deficons_diagnostic_printf( "\n  DOS error: %ld",
                        (long)ini_output.error_code);
            }
            deficons_diagnostic_printf( "\n");
            deficons_free_database(parsed_database);
            return RETURN_ERROR;
        }
        if (!Flush(ini_output.handle))
        {
            LONG flush_error = IoErr();
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot complete INI export.\n"
                    "  DOS error: %ld.\n",
                    (long)flush_error);
            deficons_free_database(parsed_database);
            return RETURN_ERROR;
        }
        deficons_free_database(parsed_database);
        return type_count == 0 ? RETURN_WARN : RETURN_OK;
    }

    if (is_info_command || is_clone_command || is_mutation_command ||
        (is_check_command && type_text != NULL))
    {
        type_lookup = icon_resolver_find_type(types, type_count,
                                              type_text, &info_type_index);
        if (type_lookup == 0)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Unknown DefIcons type: %s.\n",
                    type_text);
            if (is_check_command)
            {
                deficons_free_database(parsed_database);
            }
            else
            {
                deficons_free_types(types);
            }
            return RETURN_ERROR;
        }
        if (type_lookup < 0)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Ambiguous DefIcons type name: %s.\n",
                    type_text);
            if (is_check_command)
            {
                deficons_free_database(parsed_database);
            }
            else
            {
                deficons_free_types(types);
            }
            return RETURN_ERROR;
        }
    }

    if (!uses_icon_resolver)
    {
        if (!command_list(types, type_count, mode, database_source))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot write the LIST report to stdout.\n");
            if (is_check_command)
            {
                deficons_free_database(parsed_database);
            }
            else
            {
                deficons_free_types(types);
            }
            return RETURN_ERROR;
        }
        exit_code = type_count == 0 ? RETURN_WARN : RETURN_OK;
    }
    else
    {
        if (!icon_resolver_open_library())
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot open icon.library.\n");
            if (is_check_command)
            {
                deficons_free_database(parsed_database);
            }
            else
            {
                deficons_free_types(types);
            }
            return RETURN_ERROR;
        }
        icon_library_open = 1;
        if (!icon_resolver_init(&resolver, types, type_count,
                                icon_resolver_probe_amiga,
                                icon_resolver_library_context()))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Insufficient memory to initialise icon inspection.\n");
            exit_code = RETURN_FAIL;
        }
        else
        {
            resolver_initialized = 1;
            if (is_test_command)
            {
                IconResolution active;
                IconResolution persistent;
                size_t identified_type_index = 0;
                int identified_type_found;

                deficons_test_report_init(&test_report);
                deficons_test_identify_amiga(file_path_copy, &test_report);
                identified_type_found = icon_resolver_find_type(
                    types, type_count, test_report.identified_type,
                    &identified_type_index);
                if (test_report.status == DEFICONS_TEST_IDENTIFIED &&
                    identified_type_found > 0)
                {
                    if (!icon_resolver_resolve(
                            &resolver, identified_type_index,
                            ICON_SCOPE_ACTIVE, &active) ||
                        !icon_resolver_resolve(
                            &resolver, identified_type_index,
                            ICON_SCOPE_PERSISTENT, &persistent))
                    {
                        command_result = COMMAND_OUT_OF_MEMORY;
                    }
                    else
                    {
                        const char *template_type =
                            active.source_type[0] != '\0'
                                ? active.source_type
                                : test_report.identified_type;

                        if (deficons_test_load_template_amiga(
                                template_type,
                                &test_report.template_icon) < 0)
                        {
                            test_report.status =
                                DEFICONS_TEST_OUT_OF_MEMORY;
                        }
                        command_result = command_test(
                            &test_report, expected_type_text,
                            types, type_count, &active, &persistent,
                            database_source);
                    }
                }
                else
                {
                    if (test_report.status == DEFICONS_TEST_IDENTIFIED &&
                        deficons_test_load_template_amiga(
                            test_report.identified_type,
                            &test_report.template_icon) < 0)
                    {
                        test_report.status = DEFICONS_TEST_OUT_OF_MEMORY;
                    }
                    command_result = command_test(
                        &test_report, expected_type_text,
                        types, type_count, NULL, NULL, database_source);
                }
            }
            else if (is_info_command)
            {
                command_result = command_info(&resolver, types, type_count,
                                              info_type_index, database_source);
            }
            else if (is_clone_command)
            {
                IconCloneStatus clone_status = icon_clone_run(
                    &resolver, types, type_count, info_type_index, clone_mode,
                    icon_clone_amiga_file_ops(), NULL, &clone_report);

                if (command_cloneicon(&clone_report, database_source) !=
                    COMMAND_SUCCESS)
                {
                    deficons_diagnostic_printf(
                            "DefIconsCLI: Error: Cannot write the CLONEICON report.\n");
                    command_result = COMMAND_OUTPUT_ERROR;
                }
                else if (clone_status == ICON_CLONE_OUT_OF_MEMORY)
                {
                    command_result = COMMAND_OUT_OF_MEMORY;
                }
                else if (clone_status == ICON_CLONE_SUCCESS)
                {
                    command_result = COMMAND_SUCCESS;
                }
                else
                {
                    command_result = COMMAND_RESOLUTION_ERROR;
                }
            }
            else if (is_mutation_command)
            {
                IconMutationStatus mutation_status;

                if (!icon_mutation_library_version_supported(
                        icon_resolver_library_version()))
                {
                    deficons_diagnostic_printf(
                            "DefIconsCLI: Error: SETICON and SETTOOL require icon.library V44 or newer.\n");
                    command_result = COMMAND_RESOLUTION_ERROR;
                }
                else
                {
                    int mutation_report_result;

                    memset(&mutation_request, 0, sizeof(mutation_request));
                    mutation_request.kind = mutation_kind;
                    mutation_request.mode = mutation_mode;
                    mutation_request.policy = mutation_policy;
                    mutation_request.type_name = type_text;
                    mutation_request.icon_path = icon_path_text;
                    mutation_request.tool_path = tool_path_text;
                    mutation_request.clear_default_tool = mutation_clear;
                    mutation_request.replace = mutation_replace;
                    mutation_status = icon_mutation_run(
                        &resolver, types, type_count, info_type_index,
                        &mutation_request, &mutation_roots,
                        icon_clone_amiga_mutation_file_ops(), NULL,
                        &mutation_report);
                    mutation_report_result = command_icon_mutation(
                        &mutation_report, database_source);
                    if (mutation_report_result == COMMAND_OUTPUT_ERROR)
                    {
                        command_result = COMMAND_OUTPUT_ERROR;
                    }
                    else if (mutation_status == ICON_MUTATION_OUT_OF_MEMORY)
                    {
                        command_result = COMMAND_OUT_OF_MEMORY;
                    }
                    else if (mutation_status != ICON_MUTATION_SUCCESS)
                    {
                        command_result = COMMAND_RESOLUTION_ERROR;
                    }
                    else
                    {
                        command_result = mutation_report_result;
                    }
                }
            }
            else if (is_check_command)
            {
                command_result = command_check(
                    parsed_database, &resolver, info_type_index,
                    type_text != NULL, check_verbose,
                    deficons_check_probe_tool_amiga, NULL,
                    database_source);
            }
            else if (mode == DEFICONS_LIST_ICONS)
            {
                command_result = command_list_icons(&resolver, types,
                                                    type_count,
                                                    database_source);
            }
            else
            {
                command_result = command_list_inherited(&resolver, types,
                                                        type_count,
                                                        database_source);
            }

            if (command_result == COMMAND_OUT_OF_MEMORY)
            {
                deficons_diagnostic_printf(
                        "DefIconsCLI: Error: Insufficient memory during icon inspection.\n");
                exit_code = RETURN_FAIL;
            }
            else if (command_result == COMMAND_UNSUPPORTED)
            {
                exit_code = RETURN_FAIL;
            }
            else if (command_result == COMMAND_OUTPUT_ERROR)
            {
                deficons_diagnostic_printf(
                        "DefIconsCLI: Error: Cannot write the inspection report.\n");
                exit_code = RETURN_ERROR;
            }
            else if (command_result == COMMAND_RESOLUTION_ERROR)
            {
                if (!is_clone_command && !is_mutation_command &&
                    !is_check_command && !is_test_command)
                {
                    deficons_diagnostic_printf(
                            "DefIconsCLI: Error: One or more icon files could not be inspected reliably.\n");
                }
                exit_code = RETURN_ERROR;
            }
            else if (command_result == COMMAND_WARNINGS)
            {
                exit_code = RETURN_WARN;
            }
            else
            {
                exit_code =
                    type_count == 0 && !is_test_command
                        ? RETURN_WARN
                        : RETURN_OK;
            }
        }
    }

    if (resolver_initialized)
    {
        icon_resolver_dispose(&resolver);
    }
    if (icon_library_open)
    {
        icon_resolver_close_library();
    }
    if (is_test_command)
    {
        deficons_test_report_dispose(&test_report);
    }
    if (is_check_command)
    {
        deficons_free_database(parsed_database);
    }
    else
    {
        deficons_free_types(types);
    }
    return exit_code;
}
