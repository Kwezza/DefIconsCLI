#ifndef DEFICONS_CHECK_H
#define DEFICONS_CHECK_H

#include <stddef.h>

#include "deficons_parser.h"
#include "icon_resolver.h"

typedef enum DeficonsCheckSeverity {
    DEFICONS_CHECK_OK = 0,
    DEFICONS_CHECK_INFO,
    DEFICONS_CHECK_WARNING,
    DEFICONS_CHECK_ERROR,
    DEFICONS_CHECK_UNVERIFIED
} DeficonsCheckSeverity;

typedef enum DeficonsCheckToolStatus {
    DEFICONS_CHECK_TOOL_FOUND = 0,
    DEFICONS_CHECK_TOOL_MISSING,
    DEFICONS_CHECK_TOOL_ERROR,
    DEFICONS_CHECK_TOOL_UNVERIFIED
} DeficonsCheckToolStatus;

typedef enum DeficonsCheckDatabaseState {
    DEFICONS_CHECK_DATABASE_VALID = 0,
    DEFICONS_CHECK_DATABASE_UNAVAILABLE,
    DEFICONS_CHECK_DATABASE_READ_ERROR,
    DEFICONS_CHECK_DATABASE_INVALID,
    DEFICONS_CHECK_DATABASE_OUT_OF_MEMORY
} DeficonsCheckDatabaseState;

typedef enum DeficonsCheckDatabaseComparison {
    DEFICONS_CHECK_DATABASE_NOT_COMPARABLE = 0,
    DEFICONS_CHECK_DATABASE_IDENTICAL,
    DEFICONS_CHECK_DATABASE_EQUIVALENT,
    DEFICONS_CHECK_DATABASE_DIVERGENT
} DeficonsCheckDatabaseComparison;

typedef enum DeficonsCheckRecoveryKind {
    DEFICONS_CHECK_RECOVERY_NONE = 0,
    DEFICONS_CHECK_RECOVERY_TRANSACTION_DIRECTORY,
    DEFICONS_CHECK_RECOVERY_RETAINED_FILE,
    DEFICONS_CHECK_RECOVERY_TEMPORARY_FILE,
    DEFICONS_CHECK_RECOVERY_POSSIBLE_FILE
} DeficonsCheckRecoveryKind;

typedef struct DeficonsCheckDatabaseScope {
    const char *label;
    const char *path;
    DeficonsCheckDatabaseState state;
    long error_code;
    DeficonsParseStatus parse_status;
    size_t parse_offset;
    size_t type_count;
    DeficonsDatabase *database;
} DeficonsCheckDatabaseScope;

typedef struct DeficonsCheckSummary {
    size_t types_checked;
    size_t direct_icons;
    size_t inherited_types;
    size_t fallback_types;
    size_t missing_icons;
    size_t invalid_icons;
    size_t unique_icons_checked;
    size_t unique_tools_checked;
    size_t tools_found;
    size_t tools_missing;
    size_t tools_unset;
    size_t tools_unverified;
    size_t ok_entries;
    size_t infos;
    size_t warnings;
    size_t errors;
    size_t unverified;
    size_t active_overrides;
    size_t session_only_icons;
    size_t recovery_artifacts;
} DeficonsCheckSummary;

typedef struct DeficonsCheckFinding {
    DeficonsCheckSeverity severity;
    const char *type_name;
    const char *source_type;
    const char *path;
    const char *detail;
    long error_code;
} DeficonsCheckFinding;

typedef DeficonsCheckToolStatus (*DeficonsCheckToolProbeFn)(
    const char *tool_path,
    long *error_code_out,
    void *context);

typedef void (*DeficonsCheckFindingFn)(
    const DeficonsCheckFinding *finding,
    void *context);

typedef int (*DeficonsCheckRecoveryProbeFn)(
    DeficonsCheckFindingFn finding_callback,
    void *finding_context,
    DeficonsCheckSummary *summary);

DeficonsCheckRecoveryKind deficons_check_classify_recovery_artifact(
    const char *name,
    int is_directory);

int deficons_check_run(
    const DeficonsDatabase *database,
    IconResolver *resolver,
    size_t selected_type_index,
    int check_selected_type,
    int verbose,
    DeficonsCheckToolProbeFn tool_probe,
    void *tool_probe_context,
    DeficonsCheckFindingFn finding_callback,
    void *finding_context,
    DeficonsCheckSummary *summary_out);

int deficons_check_run_all(
    const DeficonsDatabase *database,
    IconResolver *resolver,
    int verbose,
    DeficonsCheckToolProbeFn tool_probe,
    void *tool_probe_context,
    DeficonsCheckFindingFn finding_callback,
    void *finding_context,
    DeficonsCheckSummary *summary_out);

DeficonsCheckDatabaseComparison deficons_check_compare_databases(
    const DeficonsCheckDatabaseScope *active,
    const DeficonsCheckDatabaseScope *persistent);

int deficons_check_run_database_scopes(
    const DeficonsCheckDatabaseScope *active,
    const DeficonsCheckDatabaseScope *persistent,
    int verbose,
    DeficonsCheckFindingFn finding_callback,
    void *finding_context,
    DeficonsCheckSummary *summary_out);

const char *deficons_check_database_state_name(
    DeficonsCheckDatabaseState state);
const char *deficons_check_database_comparison_name(
    DeficonsCheckDatabaseComparison comparison);

const char *deficons_check_severity_name(
    DeficonsCheckSeverity severity);

#endif
