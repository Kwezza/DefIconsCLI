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

const char *deficons_check_severity_name(
    DeficonsCheckSeverity severity);

#endif
