#ifndef DEFICONS_BACKUP_ARGS_H
#define DEFICONS_BACKUP_ARGS_H

typedef enum DeficonsBackupArgsStatus {
    DEFICONS_BACKUP_ARGS_OK = 0,
    DEFICONS_BACKUP_ARGS_MISSING_FILE,
    DEFICONS_BACKUP_ARGS_EMPTY_FILE,
    DEFICONS_BACKUP_ARGS_EMPTY_DATABASE,
    DEFICONS_BACKUP_ARGS_UNKNOWN_ARGUMENTS,
    DEFICONS_BACKUP_ARGS_DUPLICATE
} DeficonsBackupArgsStatus;

typedef struct DeficonsBackupArgs {
    const char *file;
    const char *database;
    const char *raw_command_line;
} DeficonsBackupArgs;

DeficonsBackupArgsStatus deficons_backup_validate_args(
    const DeficonsBackupArgs *arguments);
const char *deficons_backup_args_status_message(
    DeficonsBackupArgsStatus status);

#endif
