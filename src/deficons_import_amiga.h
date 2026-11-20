#ifndef DEFICONS_IMPORT_AMIGA_H
#define DEFICONS_IMPORT_AMIGA_H

typedef enum DeficonsImportAmigaStatus {
    DEFICONS_IMPORT_AMIGA_OK = 0,
    DEFICONS_IMPORT_AMIGA_ERROR,
    DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY
} DeficonsImportAmigaStatus;

DeficonsImportAmigaStatus deficons_import_amiga_run(
    const char *json_path,
    const char *database_path,
    const char *output_path);

#endif
