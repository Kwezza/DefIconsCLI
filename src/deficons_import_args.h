#ifndef DEFICONS_IMPORT_ARGS_H
#define DEFICONS_IMPORT_ARGS_H

typedef enum DeficonsImportArgsStatus {
    DEFICONS_IMPORT_ARGS_OK = 0,
    DEFICONS_IMPORT_ARGS_MISSING_MODE,
    DEFICONS_IMPORT_ARGS_MISSING_FILE,
    DEFICONS_IMPORT_ARGS_EMPTY_FILE,
    DEFICONS_IMPORT_ARGS_EMPTY_OUTPUT,
    DEFICONS_IMPORT_ARGS_EMPTY_DATABASE,
    DEFICONS_IMPORT_ARGS_UNKNOWN_ARGUMENTS,
    DEFICONS_IMPORT_ARGS_DUPLICATE,
    DEFICONS_IMPORT_ARGS_MISSING_BEFORE,
    DEFICONS_IMPORT_ARGS_MISSING_AFTER,
    DEFICONS_IMPORT_ARGS_CONFLICTING_POSITION,
    DEFICONS_IMPORT_ARGS_POSITION_SWITCH_VALUE,
    DEFICONS_IMPORT_ARGS_REPLACE_SWITCH_VALUE,
    DEFICONS_IMPORT_ARGS_REPLACE_POSITION_CONFLICT,
    DEFICONS_IMPORT_ARGS_MODE_CONFLICT,
    DEFICONS_IMPORT_ARGS_DATABASE_WITH_DIRECT_MODE
} DeficonsImportArgsStatus;

typedef struct DeficonsImportArgs {
    const char *mode;
    const char *file;
    const char *output;
    const char *database;
    int first;
    int last;
    const char *before;
    const char *after;
    int replace;
    int dryrun;
    int apply;
    int save;
    const char *type;
    const char *icon;
    const char *tool;
    int forbidden_switches;
    const char *raw_command_line;
} DeficonsImportArgs;

typedef enum DeficonsDeleteArgsStatus {
    DEFICONS_DELETE_ARGS_OK = 0,
    DEFICONS_DELETE_ARGS_MISSING_TYPE,
    DEFICONS_DELETE_ARGS_EMPTY_TYPE,
    DEFICONS_DELETE_ARGS_EMPTY_OUTPUT,
    DEFICONS_DELETE_ARGS_EMPTY_DATABASE,
    DEFICONS_DELETE_ARGS_UNKNOWN_ARGUMENTS,
    DEFICONS_DELETE_ARGS_DUPLICATE,
    DEFICONS_DELETE_ARGS_MODE_CONFLICT,
    DEFICONS_DELETE_ARGS_DATABASE_WITH_DIRECT_MODE
} DeficonsDeleteArgsStatus;

typedef struct DeficonsDeleteArgs {
    const char *type;
    const char *output;
    const char *database;
    const char *mode;
    const char *file;
    const char *icon;
    const char *tool;
    int first;
    int last;
    const char *before;
    const char *after;
    int forbidden_switches;
    int dryrun;
    int apply;
    int save;
    int recursive;
    const char *raw_command_line;
} DeficonsDeleteArgs;

typedef struct DeficonsMoveArgs {
    const char *type;
    const char *parent;
    int first;
    int last;
    const char *before;
    const char *after;
    const char *output;
    const char *database;
    int dryrun;
    int apply;
    int save;
    int forbidden_switches;
    const char *raw_command_line;
} DeficonsMoveArgs;

typedef struct DeficonsRenameArgs {
    const char *type;
    const char *new_name;
    const char *output;
    const char *database;
    int dryrun;
    int apply;
    int save;
    int forbidden_switches;
    const char *raw_command_line;
} DeficonsRenameArgs;

DeficonsImportArgsStatus deficons_import_validate_args(
    const DeficonsImportArgs *arguments);
const char *deficons_import_args_status_message(
    DeficonsImportArgsStatus status);
DeficonsDeleteArgsStatus deficons_delete_validate_args(
    const DeficonsDeleteArgs *arguments);
const char *deficons_delete_args_status_message(
    DeficonsDeleteArgsStatus status);
DeficonsDeleteArgsStatus deficons_move_validate_args(
    const DeficonsMoveArgs *arguments);
DeficonsDeleteArgsStatus deficons_rename_validate_args(
    const DeficonsRenameArgs *arguments);

#endif
