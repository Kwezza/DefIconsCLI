#ifndef DEFICONS_JSON_IMPORT_H
#define DEFICONS_JSON_IMPORT_H

#include <stddef.h>

#include "deficons_types.h"

#define DEFICONS_JSON_IMPORT_MAX_FILE_SIZE (64UL * 1024UL)
#define DEFICONS_JSON_IMPORT_MAX_RECORD_SIZE (16UL * 1024UL)
#define DEFICONS_JSON_IMPORT_MAX_ACTIONS 256
#define DEFICONS_JSON_IMPORT_MAX_OPERANDS 4096
#define DEFICONS_JSON_IMPORT_MAX_NESTING 8
#define DEFICONS_JSON_IMPORT_ERROR_FIELD_SIZE 96

typedef enum DeficonsJsonImportStatus {
    DEFICONS_JSON_IMPORT_OK = 0,
    DEFICONS_JSON_IMPORT_INVALID_ARGUMENT,
    DEFICONS_JSON_IMPORT_SYNTAX,
    DEFICONS_JSON_IMPORT_LIMIT_EXCEEDED,
    DEFICONS_JSON_IMPORT_SCHEMA,
    DEFICONS_JSON_IMPORT_DUPLICATE_PROPERTY,
    DEFICONS_JSON_IMPORT_VALIDATION,
    DEFICONS_JSON_IMPORT_OUT_OF_MEMORY
} DeficonsJsonImportStatus;

typedef struct DeficonsJsonImportError {
    DeficonsJsonImportStatus status;
    size_t offset;
    char field[DEFICONS_JSON_IMPORT_ERROR_FIELD_SIZE];
} DeficonsJsonImportError;

typedef struct DeficonsJsonImportType {
    char type_name[DEFICONS_MAX_TYPE_NAME];
    char parent_name[DEFICONS_MAX_TYPE_NAME];
    int has_parent;
    unsigned char *record;
    size_t record_size;
    size_t action_count;
} DeficonsJsonImportType;

DeficonsJsonImportStatus deficons_json_import_type(
    const unsigned char *data,
    size_t data_size,
    DeficonsJsonImportType *type_out,
    DeficonsJsonImportError *error_out);

void deficons_json_import_free(DeficonsJsonImportType *type);

const char *deficons_json_import_status_message(
    DeficonsJsonImportStatus status);

#endif
