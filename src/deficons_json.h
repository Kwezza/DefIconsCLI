#ifndef DEFICONS_JSON_H
#define DEFICONS_JSON_H

#include <stddef.h>

#include "deficons_parser.h"

#define DEFICONS_JSON_SCHEMA_VERSION 1

typedef int (*DeficonsJsonWriteFunction)(void *context,
                                         const char *data,
                                         size_t size);

typedef struct DeficonsJsonWriter {
    DeficonsJsonWriteFunction write;
    void *context;
} DeficonsJsonWriter;

typedef enum DeficonsJsonStatus {
    DEFICONS_JSON_OK = 0,
    DEFICONS_JSON_INVALID_ARGUMENT,
    DEFICONS_JSON_INVALID_DATABASE,
    DEFICONS_JSON_OUTPUT_ERROR
} DeficonsJsonStatus;

typedef struct DeficonsJsonError {
    DeficonsJsonStatus status;
    size_t offset;
    unsigned long detail;
} DeficonsJsonError;

DeficonsJsonStatus deficons_json_export(
    const DeficonsDatabase *database,
    const DeficonsJsonWriter *writer,
    DeficonsJsonError *error_out);

DeficonsJsonStatus deficons_json_export_type(
    const DeficonsDatabase *database,
    size_t type_index,
    const DeficonsJsonWriter *writer,
    DeficonsJsonError *error_out);

const char *deficons_json_status_message(DeficonsJsonStatus status);

#endif
