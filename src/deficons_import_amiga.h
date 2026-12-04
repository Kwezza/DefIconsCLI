#ifndef DEFICONS_IMPORT_AMIGA_H
#define DEFICONS_IMPORT_AMIGA_H

#include "deficons_merge.h"

typedef enum DeficonsImportAmigaStatus {
    DEFICONS_IMPORT_AMIGA_OK = 0,
    DEFICONS_IMPORT_AMIGA_WARNING,
    DEFICONS_IMPORT_AMIGA_ERROR,
    DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY
} DeficonsImportAmigaStatus;

typedef enum DeficonsDatabaseEditMode {
    DEFICONS_DATABASE_EDIT_OFFLINE = 0,
    DEFICONS_DATABASE_EDIT_DRYRUN,
    DEFICONS_DATABASE_EDIT_APPLY,
    DEFICONS_DATABASE_EDIT_SAVE
} DeficonsDatabaseEditMode;

DeficonsImportAmigaStatus deficons_import_amiga_run_mode(
    const char *definition_path,
    const char *database_path,
    const char *output_path,
    DeficonsDatabaseEditMode edit_mode,
    DeficonsMergePosition position,
    const char *reference_type,
    int replace);

DeficonsImportAmigaStatus deficons_import_amiga_run(
    const char *definition_path,
    const char *database_path,
    const char *output_path,
    DeficonsMergePosition position,
    const char *reference_type,
    int replace);

DeficonsImportAmigaStatus deficons_delete_amiga_run_mode(
    const char *type_name,
    const char *database_path,
    const char *output_path,
    DeficonsDatabaseEditMode edit_mode,
    int recursive);

DeficonsImportAmigaStatus deficons_delete_amiga_run(
    const char *type_name,
    const char *database_path,
    const char *output_path);

DeficonsImportAmigaStatus deficons_move_amiga_run_mode(
    const char *type_name,
    const char *parent_name,
    const char *database_path,
    const char *output_path,
    DeficonsDatabaseEditMode edit_mode,
    DeficonsMergePosition position,
    const char *reference_type);

DeficonsImportAmigaStatus deficons_rename_amiga_run_mode(
    const char *type_name,
    const char *new_name,
    const char *database_path,
    const char *output_path,
    DeficonsDatabaseEditMode edit_mode);

#endif
