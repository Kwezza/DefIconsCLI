#ifndef DEFICONS_ICON_CLONE_H
#define DEFICONS_ICON_CLONE_H

#include <stddef.h>

#include "icon_resolver.h"

typedef enum IconCloneMode {
    ICON_CLONE_DRYRUN = 0,
    ICON_CLONE_APPLY,
    ICON_CLONE_SAVE
} IconCloneMode;

typedef enum IconCloneStatus {
    ICON_CLONE_SUCCESS = 0,
    ICON_CLONE_REFUSED,
    ICON_CLONE_ERROR,
    ICON_CLONE_PARTIAL,
    ICON_CLONE_OUT_OF_MEMORY
} IconCloneStatus;

typedef enum IconClonePathStatus {
    ICON_CLONE_PATH_FOUND = 0,
    ICON_CLONE_PATH_MISSING,
    ICON_CLONE_PATH_ERROR,
    ICON_CLONE_PATH_OUT_OF_MEMORY
} IconClonePathStatus;

typedef enum IconCloneOperationStatus {
    ICON_CLONE_OPERATION_SUCCESS = 0,
    ICON_CLONE_OPERATION_ERROR,
    ICON_CLONE_OPERATION_OUT_OF_MEMORY
} IconCloneOperationStatus;

typedef enum IconCloneTargetState {
    ICON_CLONE_TARGET_UNKNOWN = 0,
    ICON_CLONE_TARGET_NOT_PRESENT,
    ICON_CLONE_TARGET_PRESENT,
    ICON_CLONE_TARGET_CREATED,
    ICON_CLONE_TARGET_ERROR
} IconCloneTargetState;

typedef enum IconCloneCopyStatus {
    ICON_CLONE_COPY_FAILED = 0,
    ICON_CLONE_COPY_SUCCESS,
    ICON_CLONE_COPY_OUT_OF_MEMORY
} IconCloneCopyStatus;

typedef enum IconCloneVerifyStatus {
    ICON_CLONE_VERIFY_VALID = 0,
    ICON_CLONE_VERIFY_INVALID,
    ICON_CLONE_VERIFY_OUT_OF_MEMORY
} IconCloneVerifyStatus;

typedef enum IconClonePathRelation {
    ICON_CLONE_PATH_DISTINCT = 0,
    ICON_CLONE_PATH_ALIAS,
    ICON_CLONE_PATH_INDETERMINATE,
    ICON_CLONE_PATH_RELATION_OUT_OF_MEMORY
} IconClonePathRelation;

typedef enum IconCloneReason {
    ICON_CLONE_REASON_NONE = 0,
    ICON_CLONE_REASON_EXISTING_ICON,
    ICON_CLONE_REASON_SOURCE_MISSING,
    ICON_CLONE_REASON_SOURCE_ERROR,
    ICON_CLONE_REASON_PATH_ERROR,
    ICON_CLONE_REASON_ALIAS,
    ICON_CLONE_REASON_COPY_ERROR
} IconCloneReason;

typedef struct IconCloneFileOps {
    IconClonePathStatus (*inspect)(const char *path,
                                   char *canonical_path,
                                   size_t canonical_path_size,
                                   long *error_code_out,
                                   void *context);
    IconCloneOperationStatus (*canonicalize_target)(
        const char *path,
        char *canonical_path,
        size_t canonical_path_size,
        long *error_code_out,
        void *context);
    IconClonePathRelation (*classify_paths)(
        const char *left,
        const char *right,
        long *error_code_out,
        void *context);
    IconCloneCopyStatus (*copy_verified)(const char *source_path,
                                         const char *destination_path,
                                         int *destination_created_out,
                                         long *error_code_out,
                                         void *context);
    IconCloneVerifyStatus (*verify_icon)(const char *source_path,
                                         const char *destination_path,
                                         long *error_code_out,
                                         void *context);
} IconCloneFileOps;

typedef struct IconCloneRoots {
    const char *active;
    const char *persistent;
} IconCloneRoots;

typedef struct IconCloneReport {
    IconCloneStatus status;
    IconCloneReason reason;
    IconCloneMode mode;
    char type_name[DEFICONS_MAX_TYPE_NAME];
    char source_type[DEFICONS_MAX_TYPE_NAME];
    char source_path[DEFICONS_ICON_PATH_MAX];
    char active_destination[DEFICONS_ICON_PATH_MAX];
    char persistent_destination[DEFICONS_ICON_PATH_MAX];
    IconScope source_scope;
    int source_used_fallback;
    int source_is_generic_fallback;
    int source_validated;
    IconCloneTargetState active_state;
    IconCloneTargetState persistent_state;
    long error_code;
    long active_error;
    long persistent_error;
} IconCloneReport;

IconCloneStatus icon_clone_run(IconResolver *resolver,
                               const DeficonType *types,
                               size_t type_count,
                               size_t type_index,
                               IconCloneMode mode,
                               const IconCloneFileOps *file_ops,
                               void *file_context,
                               IconCloneReport *report_out);

IconCloneStatus icon_clone_run_with_roots(
    IconResolver *resolver,
    const DeficonType *types,
    size_t type_count,
    size_t type_index,
    IconCloneMode mode,
    const IconCloneRoots *roots,
    const IconCloneFileOps *file_ops,
    void *file_context,
    IconCloneReport *report_out);

const char *icon_clone_mode_name(IconCloneMode mode);
const char *icon_clone_status_name(IconCloneStatus status);
const char *icon_clone_reason_name(IconCloneReason reason);
const char *icon_clone_target_state_name(IconCloneTargetState state);

#endif
