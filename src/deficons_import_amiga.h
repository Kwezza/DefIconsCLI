#ifndef DEFICONS_IMPORT_AMIGA_H
#define DEFICONS_IMPORT_AMIGA_H

#include "deficons_merge.h"

typedef enum DeficonsImportAmigaStatus {
    DEFICONS_IMPORT_AMIGA_OK = 0,
    DEFICONS_IMPORT_AMIGA_ERROR,
    DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY
} DeficonsImportAmigaStatus;

DeficonsImportAmigaStatus deficons_import_amiga_run(
    const char *definition_path,
    const char *database_path,
    const char *output_path,
    DeficonsMergePosition position,
    const char *reference_type,
    int replace);

DeficonsImportAmigaStatus deficons_delete_amiga_run(
    const char *type_name,
    const char *database_path,
    const char *output_path);

#endif
