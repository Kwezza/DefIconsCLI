#ifndef DEFICONS_PARSER_H
#define DEFICONS_PARSER_H

#include <stddef.h>
#include "deficons_types.h"

#define DEFICONS_DATABASE_COOKIE 0x44494643UL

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

typedef struct DeficonsRawRecord {
    size_t payload_offset;
    size_t record_size;
    size_t transition_size;
} DeficonsRawRecord;

typedef struct DeficonsDatabase {
    DeficonType *types;
    size_t type_count;
    DeficonsRawRecord *records;
    unsigned char *raw_data;
    size_t raw_size;
    size_t payload_offset;
    size_t payload_size;
    size_t hunk_size_field_offset;
    size_t hunk_data_size_field_offset;
    unsigned long hunk_kind;
    unsigned long validation_cookie;
} DeficonsDatabase;

DeficonsParseStatus deficons_parse(const unsigned char *data,
                                   size_t data_size,
                                   DeficonType **types_out,
                                   size_t *count_out,
                                   DeficonsParseError *error_out);

DeficonsParseStatus deficons_parse_database(
    const unsigned char *data,
    size_t data_size,
    DeficonsDatabase **database_out,
    DeficonsParseError *error_out);

void deficons_free_types(DeficonType *types);
void deficons_free_database(DeficonsDatabase *database);
const char *deficons_parse_status_message(DeficonsParseStatus status);

#endif
