#ifndef DEFICONS_TEST_H
#define DEFICONS_TEST_H

#include <stddef.h>

#include "deficons_types.h"

typedef enum DeficonsTestIdentificationStatus {
    DEFICONS_TEST_IDENTIFIED = 0,
    DEFICONS_TEST_MISSING,
    DEFICONS_TEST_NOT_FILE,
    DEFICONS_TEST_UNSUPPORTED_LIBRARY,
    DEFICONS_TEST_UNSUPPORTED_PROVIDER,
    DEFICONS_TEST_IDENTIFICATION_FAILED,
    DEFICONS_TEST_OUT_OF_MEMORY
} DeficonsTestIdentificationStatus;

typedef struct DeficonsTestIcon {
    int available;
    int generated_default;
    int workbench_type;
    unsigned long stack_size;
    unsigned int width;
    unsigned int height;
    char *default_tool;
    char **tooltypes;
    size_t tooltype_count;
    long error_code;
} DeficonsTestIcon;

typedef struct DeficonsTestReport {
    DeficonsTestIdentificationStatus status;
    char file_path[512];
    char identified_type[DEFICONS_MAX_TYPE_NAME];
    int identification_hook_available;
    int real_info_present;
    long file_error_code;
    long identification_error_code;
    DeficonsTestIcon file_icon;
    DeficonsTestIcon template_icon;
} DeficonsTestReport;

void deficons_test_report_init(DeficonsTestReport *report);
void deficons_test_report_dispose(DeficonsTestReport *report);
void deficons_test_icon_dispose(DeficonsTestIcon *icon);
int deficons_test_expected_matches(const char *identified_type,
                                   const char *expected_type);

#endif
