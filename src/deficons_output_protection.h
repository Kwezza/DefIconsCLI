#ifndef DEFICONS_OUTPUT_PROTECTION_H
#define DEFICONS_OUTPUT_PROTECTION_H

#include <dos/dos.h>

typedef enum DeficonsOutputParentMode {
    DEFICONS_OUTPUT_PARENT_EXPLICIT = 0,
    DEFICONS_OUTPUT_PARENT_CURRENT
} DeficonsOutputParentMode;

typedef enum DeficonsOutputProtectionStatus {
    DEFICONS_OUTPUT_PROTECTION_OK = 0,
    DEFICONS_OUTPUT_PROTECTION_INVALID,
    DEFICONS_OUTPUT_PROTECTION_PROTECTED,
    DEFICONS_OUTPUT_PROTECTION_EXISTS,
    DEFICONS_OUTPUT_PROTECTION_SOURCE_ALIAS,
    DEFICONS_OUTPUT_PROTECTION_SECONDARY_ALIAS,
    DEFICONS_OUTPUT_PROTECTION_DESTINATION_INSPECTION_FAILED,
    DEFICONS_OUTPUT_PROTECTION_PARENT_INSPECTION_FAILED,
    DEFICONS_OUTPUT_PROTECTION_PROTECTED_PARENT_INSPECTION_FAILED,
    DEFICONS_OUTPUT_PROTECTION_ALIAS_INSPECTION_FAILED
} DeficonsOutputProtectionStatus;

typedef struct DeficonsOutputProtectionResult {
    DeficonsOutputProtectionStatus status;
    LONG dos_error;
    const char *problem_path;
} DeficonsOutputProtectionResult;

DeficonsOutputProtectionStatus deficons_validate_create_only_output(
    const char *output,
    const char *source,
    const char *secondary,
    DeficonsOutputParentMode parent_mode,
    DeficonsOutputProtectionResult *result);

#endif
