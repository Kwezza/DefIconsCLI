#ifndef DEFICONS_SERIALIZER_H
#define DEFICONS_SERIALIZER_H

#include <stddef.h>

#include "deficons_parser.h"

typedef enum DeficonsSerializeStatus {
    DEFICONS_SERIALIZE_OK = 0,
    DEFICONS_SERIALIZE_INVALID_ARGUMENT,
    DEFICONS_SERIALIZE_INVALID_DATABASE,
    DEFICONS_SERIALIZE_OVERFLOW,
    DEFICONS_SERIALIZE_BUFFER_TOO_SMALL
} DeficonsSerializeStatus;

typedef struct DeficonsSerializeError {
    DeficonsSerializeStatus status;
    size_t offset;
    unsigned long detail;
} DeficonsSerializeError;

DeficonsSerializeStatus deficons_serialize_size(
    const DeficonsDatabase *database,
    size_t *output_size_out,
    DeficonsSerializeError *error_out);

DeficonsSerializeStatus deficons_serialize(
    const DeficonsDatabase *database,
    unsigned char *output,
    size_t output_capacity,
    size_t *output_size_out,
    DeficonsSerializeError *error_out);

const char *deficons_serialize_status_message(
    DeficonsSerializeStatus status);

#endif
