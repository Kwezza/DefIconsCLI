#ifndef DEFICONS_INI_H
#define DEFICONS_INI_H

#include <stddef.h>

#include "deficons_imported_type.h"
#include "deficons_parser.h"

#define DEFICONS_INI_FORMAT_VERSION 1
#define DEFICONS_INI_MAX_FILE_SIZE (64UL * 1024UL)
#define DEFICONS_INI_MAX_RECORD_SIZE (16UL * 1024UL)
#define DEFICONS_INI_MAX_ACTIONS 256
#define DEFICONS_INI_MAX_OPERANDS 4096
#define DEFICONS_INI_MAX_LINE_LENGTH 8448
#define DEFICONS_INI_ERROR_FIELD_SIZE 48

typedef int (*DeficonsIniWriteFunction)(void *context,
                                        const char *data,
                                        size_t size);

typedef struct DeficonsIniWriter {
    DeficonsIniWriteFunction write;
    void *context;
} DeficonsIniWriter;

typedef enum DeficonsIniStatus {
    DEFICONS_INI_OK = 0,
    DEFICONS_INI_INVALID_ARGUMENT,
    DEFICONS_INI_SYNTAX,
    DEFICONS_INI_LIMIT_EXCEEDED,
    DEFICONS_INI_SCHEMA,
    DEFICONS_INI_DUPLICATE_PROPERTY,
    DEFICONS_INI_VALIDATION,
    DEFICONS_INI_OUT_OF_MEMORY,
    DEFICONS_INI_INVALID_DATABASE,
    DEFICONS_INI_OUTPUT_ERROR
} DeficonsIniStatus;

typedef struct DeficonsIniError {
    DeficonsIniStatus status;
    size_t offset;
    size_t line;
    unsigned long detail;
    char field[DEFICONS_INI_ERROR_FIELD_SIZE];
} DeficonsIniError;

typedef enum DeficonsIniScope {
    DEFICONS_INI_SCOPE_TYPE = 0,
    DEFICONS_INI_SCOPE_DATABASE
} DeficonsIniScope;

DeficonsIniStatus deficons_ini_detect_scope(
    const unsigned char *data,
    size_t data_size,
    DeficonsIniScope *scope_out,
    DeficonsIniError *error_out);

DeficonsIniStatus deficons_ini_import_type(
    const unsigned char *data,
    size_t data_size,
    DeficonsImportedType *type_out,
    DeficonsIniError *error_out);

DeficonsIniStatus deficons_ini_import_database(
    const unsigned char *data,
    size_t data_size,
    DeficonsDatabase **database_out,
    DeficonsIniError *error_out);

void deficons_ini_import_free(DeficonsImportedType *type);

DeficonsIniStatus deficons_ini_export(
    const DeficonsDatabase *database,
    const DeficonsIniWriter *writer,
    DeficonsIniError *error_out);

DeficonsIniStatus deficons_ini_export_type(
    const DeficonsDatabase *database,
    size_t type_index,
    const DeficonsIniWriter *writer,
    DeficonsIniError *error_out);

const char *deficons_ini_status_message(DeficonsIniStatus status);

#ifdef DEFICONS_INI_TEST_ALLOC
void deficons_ini_test_fail_allocations_after(size_t successful_allocations);
#endif

#endif
