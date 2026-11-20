#ifndef DEFICONS_IMPORT_ARGS_H
#define DEFICONS_IMPORT_ARGS_H

typedef enum DeficonsImportArgsStatus {
    DEFICONS_IMPORT_ARGS_OK = 0,
    DEFICONS_IMPORT_ARGS_MISSING_MODE,
    DEFICONS_IMPORT_ARGS_MISSING_FILE,
    DEFICONS_IMPORT_ARGS_EMPTY_FILE,
    DEFICONS_IMPORT_ARGS_MISSING_OUTPUT,
    DEFICONS_IMPORT_ARGS_EMPTY_OUTPUT,
    DEFICONS_IMPORT_ARGS_EMPTY_DATABASE,
    DEFICONS_IMPORT_ARGS_UNKNOWN_ARGUMENTS,
    DEFICONS_IMPORT_ARGS_DUPLICATE
} DeficonsImportArgsStatus;

typedef struct DeficonsImportArgs {
    const char *mode;
    const char *file;
    const char *output;
    const char *database;
    const char *type;
    const char *icon;
    const char *tool;
    int forbidden_switches;
    const char *raw_command_line;
} DeficonsImportArgs;

DeficonsImportArgsStatus deficons_import_validate_args(
    const DeficonsImportArgs *arguments);
const char *deficons_import_args_status_message(
    DeficonsImportArgsStatus status);

#endif
