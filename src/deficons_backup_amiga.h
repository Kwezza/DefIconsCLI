#ifndef DEFICONS_BACKUP_AMIGA_H
#define DEFICONS_BACKUP_AMIGA_H

#include <stddef.h>

typedef enum DeficonsBackupStatus {
    DEFICONS_BACKUP_OK = 0,
    DEFICONS_BACKUP_WARNING,
    DEFICONS_BACKUP_ERROR,
    DEFICONS_BACKUP_OUT_OF_MEMORY
} DeficonsBackupStatus;

typedef enum DeficonsRestoreMode {
    DEFICONS_RESTORE_DRYRUN = 0,
    DEFICONS_RESTORE_APPLY,
    DEFICONS_RESTORE_SAVE,
    DEFICONS_RESTORE_LEGACY
} DeficonsRestoreMode;

DeficonsBackupStatus deficons_backup_run(
    const char *backup_path,
    const char *explicit_database_path);

DeficonsBackupStatus deficons_restore_run(
    const char *backup_path,
    const char *explicit_database_path);
DeficonsBackupStatus deficons_restore_run_mode(
    const char *backup_path,
    const char *explicit_database_path,
    DeficonsRestoreMode mode);

DeficonsBackupStatus deficons_install_generated_database(
    const unsigned char *data,
    size_t size,
    int save);

#endif
