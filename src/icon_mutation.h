#ifndef DEFICONS_ICON_MUTATION_H
#define DEFICONS_ICON_MUTATION_H

#include "icon_clone.h"

typedef enum IconMutationKind {
    ICON_MUTATION_SETICON = 0,
    ICON_MUTATION_SETTOOL
} IconMutationKind;

typedef enum IconMutationMode {
    ICON_MUTATION_DRYRUN = 0,
    ICON_MUTATION_APPLY,
    ICON_MUTATION_SAVE
} IconMutationMode;

typedef enum IconMutationPolicy {
    ICON_MUTATION_PRESERVE_TOOL = 0,
    ICON_MUTATION_USE_SOURCE
} IconMutationPolicy;

typedef enum IconMutationStatus {
    ICON_MUTATION_SUCCESS = 0,
    ICON_MUTATION_REFUSED,
    ICON_MUTATION_ERROR,
    ICON_MUTATION_PARTIAL,
    ICON_MUTATION_OUT_OF_MEMORY
} IconMutationStatus;

typedef enum IconMutationIconStatus {
    ICON_MUTATION_ICON_VALID = 0,
    ICON_MUTATION_ICON_INVALID,
    ICON_MUTATION_ICON_OUT_OF_MEMORY
} IconMutationIconStatus;

typedef enum IconMutationInstallStatus {
    ICON_MUTATION_INSTALL_FAILED = 0,
    ICON_MUTATION_INSTALL_SUCCESS,
    ICON_MUTATION_INSTALL_OUT_OF_MEMORY
} IconMutationInstallStatus;

typedef enum IconMutationTransactionState {
    ICON_MUTATION_TRANSACTION_UNKNOWN = 0,
    ICON_MUTATION_TRANSACTION_SUCCESS,
    ICON_MUTATION_TRANSACTION_COMMITTED_WITH_CLEANUP_ERROR,
    ICON_MUTATION_TRANSACTION_FAILED_WITHOUT_CHANGE,
    ICON_MUTATION_TRANSACTION_FAILED_ROLLED_BACK,
    ICON_MUTATION_TRANSACTION_FAILED_ROLLBACK,
    ICON_MUTATION_TRANSACTION_DESTINATION_UNVERIFIED
} IconMutationTransactionState;

typedef struct IconMutationTransaction {
    IconMutationTransactionState state;
    char phase[40];
    char operation[40];
    char source_path[DEFICONS_ICON_PATH_MAX];
    char destination_path[DEFICONS_ICON_PATH_MAX];
    char recovery_path[DEFICONS_ICON_PATH_MAX];
    char held_original_path[DEFICONS_ICON_PATH_MAX];
    long primary_error;
    long cleanup_error;
    long rollback_error;
    int destination_verified;
} IconMutationTransaction;

typedef struct IconMutationRequest {
    IconMutationKind kind;
    IconMutationMode mode;
    IconMutationPolicy policy;
    const char *type_name;
    const char *icon_path;
    const char *tool_path;
    int clear_default_tool;
    int replace;
} IconMutationRequest;

typedef struct IconMutationRoots {
    const char *active;
    const char *persistent;
} IconMutationRoots;

typedef struct IconMutationFileOps {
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
    IconMutationIconStatus (*inspect_icon)(const char *path,
                                           char *default_tool,
                                           size_t default_tool_size,
                                           long *error_code_out,
                                           void *context);
    int (*program_exists)(const char *path,
                          long *error_code_out,
                          void *context);
    IconMutationInstallStatus (*install_icon)(
        const char *source_path,
        const char *destination_path,
        int override_default_tool,
        const char *default_tool,
        int replace,
        char *backup_path,
        size_t backup_path_size,
        long *error_code_out,
        void *context);
    IconMutationInstallStatus (*install_icon_detailed)(
        const char *source_path,
        const char *destination_path,
        int override_default_tool,
        const char *default_tool,
        int replace,
        char *backup_path,
        size_t backup_path_size,
        IconMutationTransaction *transaction_out,
        void *context);
    IconMutationInstallStatus (*install_active_icon_detailed)(
        const char *source_path,
        const char *destination_path,
        int override_default_tool,
        const char *default_tool,
        int replace,
        char *backup_path,
        size_t backup_path_size,
        IconMutationTransaction *transaction_out,
        void *context);
    IconMutationIconStatus (*verify_icon)(
        const char *source_path,
        const char *destination_path,
        int override_default_tool,
        const char *default_tool,
        long *error_code_out,
        void *context);
} IconMutationFileOps;

typedef struct IconMutationReport {
    IconMutationStatus status;
    IconCloneReason reason;
    IconMutationKind kind;
    IconMutationMode mode;
    IconMutationPolicy policy;
    int clear_default_tool;
    char type_name[DEFICONS_MAX_TYPE_NAME];
    char source_path[DEFICONS_ICON_PATH_MAX];
    char effective_source_type[DEFICONS_MAX_TYPE_NAME];
    char active_destination[DEFICONS_ICON_PATH_MAX];
    char persistent_destination[DEFICONS_ICON_PATH_MAX];
    char active_backup[DEFICONS_ICON_PATH_MAX];
    char persistent_backup[DEFICONS_ICON_PATH_MAX];
    char source_default_tool[DEFICONS_ICON_PATH_MAX];
    char resulting_default_tool[DEFICONS_ICON_PATH_MAX];
    char persistent_default_tool[DEFICONS_ICON_PATH_MAX];
    IconCloneTargetState active_state;
    IconCloneTargetState persistent_state;
    long error_code;
    long active_error;
    long persistent_error;
    IconMutationTransaction active_transaction;
    IconMutationTransaction persistent_transaction;
    int program_missing;
} IconMutationReport;

int icon_mutation_library_version_supported(unsigned int version);

IconMutationStatus icon_mutation_run(
    IconResolver *resolver,
    const DeficonType *types,
    size_t type_count,
    size_t type_index,
    const IconMutationRequest *request,
    const IconMutationRoots *roots,
    const IconMutationFileOps *file_ops,
    void *file_context,
    IconMutationReport *report_out);

const char *icon_mutation_status_name(IconMutationStatus status);
const char *icon_mutation_transaction_state_name(
    IconMutationTransactionState state);

#endif