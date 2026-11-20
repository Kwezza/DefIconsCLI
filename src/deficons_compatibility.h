#ifndef DEFICONS_COMPATIBILITY_H
#define DEFICONS_COMPATIBILITY_H

#include <stddef.h>

#include "deficons_parser.h"

#define DEFICONS_EDITOR_COMPAT_MAX_ESCAPED_LENGTH 80UL

typedef enum DeficonsCompatibilityStatus {
    DEFICONS_COMPATIBILITY_OK = 0,
    DEFICONS_COMPATIBILITY_NOT_APPLICABLE,
    DEFICONS_COMPATIBILITY_UNSAFE_EDITOR_RULE,
    DEFICONS_COMPATIBILITY_INVALID_ARGUMENT
} DeficonsCompatibilityStatus;

typedef struct DeficonsCompatibilityReport {
    DeficonsCompatibilityStatus status;
    size_t type_index;
    size_t absolute_offset;
    size_t payload_offset;
    size_t raw_length;
    size_t escaped_length;
    unsigned int opcode;
    char type_name[DEFICONS_MAX_TYPE_NAME];
} DeficonsCompatibilityReport;

typedef void (*DeficonsCompatibilityViolationCallback)(
    const DeficonsCompatibilityReport *report,
    void *context);

DeficonsCompatibilityStatus deficons_compatibility_check_raw(
    const unsigned char *data,
    size_t size,
    DeficonsCompatibilityReport *report_out);

DeficonsCompatibilityStatus deficons_compatibility_check_raw_all(
    const unsigned char *data,
    size_t size,
    DeficonsCompatibilityViolationCallback callback,
    void *callback_context,
    size_t *violation_count_out,
    DeficonsCompatibilityReport *first_report_out);

DeficonsCompatibilityStatus deficons_compatibility_check_database(
    const DeficonsDatabase *database,
    DeficonsCompatibilityReport *report_out);

DeficonsCompatibilityStatus deficons_compatibility_check_database_all(
    const DeficonsDatabase *database,
    DeficonsCompatibilityViolationCallback callback,
    void *callback_context,
    size_t *violation_count_out,
    DeficonsCompatibilityReport *first_report_out);

DeficonsCompatibilityStatus deficons_compatibility_check_record(
    const unsigned char *record,
    size_t record_size,
    const char *type_name,
    DeficonsCompatibilityReport *report_out);

DeficonsCompatibilityStatus deficons_compatibility_check_record_all(
    const unsigned char *record,
    size_t record_size,
    const char *type_name,
    DeficonsCompatibilityViolationCallback callback,
    void *callback_context,
    size_t *violation_count_out,
    DeficonsCompatibilityReport *first_report_out);

const char *deficons_compatibility_status_message(
    DeficonsCompatibilityStatus status);

#endif
