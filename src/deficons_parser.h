#ifndef DEFICONS_PARSER_H
#define DEFICONS_PARSER_H

#include <stddef.h>
#include "deficons_types.h"

typedef enum DeficonsParseStatus {
    DEFICONS_PARSE_OK = 0,
    DEFICONS_PARSE_INVALID_ARGUMENT,
    DEFICONS_PARSE_INVALID_HEADER,
    DEFICONS_PARSE_UNSUPPORTED_FORMAT,
    DEFICONS_PARSE_TRUNCATED,
    DEFICONS_PARSE_MALFORMED,
    DEFICONS_PARSE_LIMIT_EXCEEDED,
    DEFICONS_PARSE_OUT_OF_MEMORY
} DeficonsParseStatus;

typedef struct DeficonsParseError {
    DeficonsParseStatus status;
    size_t offset;
    unsigned long detail;
} DeficonsParseError;

DeficonsParseStatus deficons_parse(const unsigned char *data,
                                   size_t data_size,
                                   DeficonType **types_out,
                                   size_t *count_out,
                                   DeficonsParseError *error_out);

void deficons_free_types(DeficonType *types);
const char *deficons_parse_status_message(DeficonsParseStatus status);

#endif
