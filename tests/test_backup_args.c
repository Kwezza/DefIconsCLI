#include "deficons_backup_args.h"

#include <stdio.h>
#include <string.h>

static int expect(const char *label,
                  const char *file,
                  const char *database,
                  const char *raw_command_line,
                  DeficonsBackupArgsStatus expected)
{
    DeficonsBackupArgs arguments;
    DeficonsBackupArgsStatus actual;

    memset(&arguments, 0, sizeof(arguments));
    arguments.file = file;
    arguments.database = database;
    arguments.raw_command_line = raw_command_line;
    actual = deficons_backup_validate_args(&arguments);
    if (actual != expected)
    {
        fprintf(stderr, "FAIL %s: got %s\n", label,
                deficons_backup_args_status_message(actual));
        return 0;
    }
    printf("PASS %s\n", label);
    return 1;
}

int main(void)
{
    int success = 1;

    success &= expect("BACKUP file only", "RAM:DefIconsBackup",
                      NULL, "BACKUP FILE=RAM:DefIconsBackup",
                      DEFICONS_BACKUP_ARGS_OK);
    success &= expect("RESTORE file and database",
                      "Work:My Backups/deficons.prefs",
                      "RAM:restored.prefs",
                      "RESTORE FILE=\"Work:My Backups/deficons.prefs\" "
                      "DATABASE=RAM:restored.prefs",
                      DEFICONS_BACKUP_ARGS_OK);
    success &= expect("reversed argument ordering", "RAM:backup.prefs",
                      "RAM:source.prefs",
                      "BACKUP DATABASE=RAM:source.prefs "
                      "FILE=RAM:backup.prefs",
                      DEFICONS_BACKUP_ARGS_OK);
    success &= expect("missing FILE", NULL, NULL,
                      "BACKUP DATABASE=RAM:source.prefs",
                      DEFICONS_BACKUP_ARGS_MISSING_FILE);
    success &= expect("empty FILE", "", NULL,
                      "BACKUP FILE=",
                      DEFICONS_BACKUP_ARGS_EMPTY_FILE);
    success &= expect("empty DATABASE", "RAM:backup.prefs", "",
                      "BACKUP FILE=RAM:backup.prefs DATABASE=",
                      DEFICONS_BACKUP_ARGS_EMPTY_DATABASE);
    success &= expect("duplicate FILE", "RAM:two.prefs", NULL,
                      "BACKUP FILE=RAM:one.prefs FILE=RAM:two.prefs",
                      DEFICONS_BACKUP_ARGS_DUPLICATE);
    success &= expect("duplicate DATABASE", "RAM:backup.prefs",
                      "RAM:two.prefs",
                      "BACKUP FILE=RAM:backup.prefs "
                      "DATABASE=RAM:one.prefs DATABASE=RAM:two.prefs",
                      DEFICONS_BACKUP_ARGS_DUPLICATE);
    if (!success)
    {
        return 1;
    }
    printf("All BACKUP and RESTORE argument tests passed\n");
    return 0;
}
