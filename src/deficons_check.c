#include "deficons_check.h"
#include "deficons_compatibility.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define WB_DISK 1
#define WB_PROJECT 4
#define WB_APPICON 8

typedef struct CheckedPaths {
    char *icons[DEFICONS_MAX_TYPES];
    size_t icon_count;
    char *tools[DEFICONS_MAX_TYPES];
    size_t tool_count;
    char *sources_without_tools[DEFICONS_MAX_TYPES];
    size_t source_without_tool_count;
    char *icon_error_keys[DEFICONS_MAX_TYPES];
    size_t icon_error_count;
} CheckedPaths;

typedef struct CompatibilityContext {
    DeficonsCheckSummary *summary;
    DeficonsCheckFindingFn callback;
    void *context;
    size_t selected_type_index;
    int check_selected_type;
} CompatibilityContext;

static void report_finding(
    const DeficonsCheckFinding *finding,
    DeficonsCheckFindingFn callback,
    void *context,
    DeficonsCheckSummary *summary)
{
    if (finding->severity == DEFICONS_CHECK_OK)
    {
        summary->ok_entries++;
    }
    else if (finding->severity == DEFICONS_CHECK_INFO)
    {
        summary->infos++;
    }
    else if (finding->severity == DEFICONS_CHECK_WARNING)
    {
        summary->warnings++;
    }
    else if (finding->severity == DEFICONS_CHECK_ERROR)
    {
        summary->errors++;
    }
    else
    {
        summary->unverified++;
    }
    if (callback != NULL)
    {
        callback(finding, context);
    }
}

static int path_was_checked(char *const *paths,
                            size_t count,
                            const char *path)
{
    size_t index;

    for (index = 0; index < count; index++)
    {
        if (icon_resolver_name_equal(paths[index], path))
        {
            return 1;
        }
    }
    return 0;
}

static int remember_path(char **paths,
                         size_t *count,
                         const char *path)
{
    size_t length;
    char *copy;

    if (path == NULL || path[0] == '\0' ||
        *count >= DEFICONS_MAX_TYPES)
    {
        return 0;
    }
    length = strlen(path) + 1;
    copy = (char *)malloc(length);
    if (copy == NULL)
    {
        return 0;
    }
    memcpy(copy, path, length);
    paths[*count] = copy;
    (*count)++;
    return 1;
}

static void release_checked_paths(CheckedPaths *checked)
{
    size_t index;

    for (index = 0; index < checked->icon_count; index++)
    {
        free(checked->icons[index]);
    }
    for (index = 0; index < checked->tool_count; index++)
    {
        free(checked->tools[index]);
    }
    for (index = 0; index < checked->source_without_tool_count; index++)
    {
        free(checked->sources_without_tools[index]);
    }
    for (index = 0; index < checked->icon_error_count; index++)
    {
        free(checked->icon_error_keys[index]);
    }
}

static int database_scope_valid(const DeficonsCheckDatabaseScope *scope)
{
    return scope != NULL &&
           scope->state == DEFICONS_CHECK_DATABASE_VALID &&
           scope->database != NULL;
}

static int database_payload_equal(const DeficonsDatabase *left,
                                  const DeficonsDatabase *right)
{
    size_t index;

    if (left->type_count != right->type_count)
    {
        return 0;
    }
    for (index = 0; index < left->type_count; index++)
    {
        const DeficonsRawRecord *left_record = &left->records[index];
        const DeficonsRawRecord *right_record = &right->records[index];
        size_t left_size = left_record->record_size +
                           left_record->transition_size;
        size_t right_size = right_record->record_size +
                            right_record->transition_size;

        /* Raw records contain names, operands and hierarchy transitions.
           Excluding trailing hunk padding makes historical padding harmless. */
        if (left_size != right_size ||
            memcmp(left->raw_data +
                       left->payload_offset +
                       left_record->payload_offset,
                   right->raw_data +
                       right->payload_offset +
                       right_record->payload_offset,
                   left_size) != 0)
        {
            return 0;
        }
    }
    return 1;
}

static int recovery_hex_character(char value)
{
    return (value >= '0' && value <= '9') ||
           (value >= 'a' && value <= 'f') ||
           (value >= 'A' && value <= 'F');
}

static int recovery_token_matches(const char *name, const char *prefix)
{
    size_t index;

    if (strlen(name) < 19)
    {
        return 0;
    }
    for (index = 0; index < 3; index++)
    {
        char actual = name[index];
        char expected = prefix[index];

        if (actual >= 'a' && actual <= 'z')
        {
            actual = (char)(actual - 'a' + 'A');
        }
        if (actual != expected)
        {
            return 0;
        }
    }
    for (index = 3; index < 19; index++)
    {
        if (!recovery_hex_character(name[index]))
        {
            return 0;
        }
    }
    return 1;
}

DeficonsCheckRecoveryKind deficons_check_classify_recovery_artifact(
    const char *name,
    int is_directory)
{
    size_t length;

    if (name == NULL)
    {
        return DEFICONS_CHECK_RECOVERY_NONE;
    }
    length = strlen(name);
    if (recovery_token_matches(name, "DIC") &&
        is_directory && length == 19)
    {
        return DEFICONS_CHECK_RECOVERY_TRANSACTION_DIRECTORY;
    }
    if (!recovery_token_matches(name, "DBK"))
    {
        return DEFICONS_CHECK_RECOVERY_NONE;
    }
    if (is_directory && length == 19)
    {
        return DEFICONS_CHECK_RECOVERY_TRANSACTION_DIRECTORY;
    }
    if (strcmp(name + 19, "-recovery.prefs") == 0)
    {
        return DEFICONS_CHECK_RECOVERY_RETAINED_FILE;
    }
    if (strcmp(name + 19, "-stage.prefs") == 0)
    {
        return DEFICONS_CHECK_RECOVERY_TEMPORARY_FILE;
    }
    if (strcmp(name + 19, "-held.prefs") == 0)
    {
        return DEFICONS_CHECK_RECOVERY_POSSIBLE_FILE;
    }
    return DEFICONS_CHECK_RECOVERY_NONE;
}

static const char *resolution_source(const IconResolution *resolution)
{
    return resolution->source_type[0] != '\0'
        ? resolution->source_type
        : "(none)";
}

static const char *resolution_path(const IconResolution *resolution)
{
    return resolution->icon_path[0] != '\0'
        ? resolution->icon_path
        : resolution->logical_path;
}

static void report_compatibility(
    const DeficonsCompatibilityReport *compatibility,
    void *context)
{
    DeficonsCheckFinding finding;
    CompatibilityContext *compatibility_context =
        (CompatibilityContext *)context;

    if (compatibility_context->check_selected_type &&
        compatibility->type_index !=
            compatibility_context->selected_type_index)
    {
        return;
    }
    memset(&finding, 0, sizeof(finding));
    finding.severity = DEFICONS_CHECK_WARNING;
    finding.type_name = compatibility->type_name;
    finding.source_type = compatibility->type_name;
    finding.path = "(database recognition rule)";
    finding.detail =
        "AmigaOS 3.2 Default Icons editor compatibility: "
        "recognition operand exceeds 80 escaped characters";
    report_finding(
        &finding, compatibility_context->callback,
        compatibility_context->context, compatibility_context->summary);
}

static size_t root_index(const DeficonType *types, size_t type_index)
{
    size_t visited = 0;
    int current = (int)type_index;

    while (current >= 0 &&
           (size_t)current < DEFICONS_MAX_TYPES &&
           visited++ < DEFICONS_MAX_TYPES)
    {
        if (types[current].parent_index < 0)
        {
            return (size_t)current;
        }
        current = types[current].parent_index;
    }
    return type_index;
}

static int report_icon_failure(
    const DeficonType *types,
    size_t type_index,
    const IconResolution *resolution,
    CheckedPaths *checked,
    DeficonsCheckFindingFn callback,
    void *context,
    DeficonsCheckSummary *summary)
{
    size_t report_index = root_index(types, type_index);
    const char *failure_key;
    DeficonsCheckFinding finding;

    failure_key = resolution->source_type[0] != '\0'
        ? resolution->source_type
        : types[report_index].type_name;
    if (path_was_checked(
            checked->icon_error_keys, checked->icon_error_count,
            failure_key))
    {
        return 1;
    }
    if (!remember_path(
            checked->icon_error_keys, &checked->icon_error_count,
            failure_key))
    {
        return 0;
    }

    memset(&finding, 0, sizeof(finding));
    finding.severity = resolution->status == ICON_STATUS_UNAVAILABLE
        ? DEFICONS_CHECK_UNVERIFIED : DEFICONS_CHECK_ERROR;
    finding.type_name = types[type_index].type_name;
    finding.source_type = resolution->source_type[0] != '\0'
        ? resolution->source_type
        : types[report_index].type_name;
    finding.path = resolution_path(resolution);
    finding.detail = resolution->status == ICON_STATUS_ERROR
        ? "existing effective icon could not be loaded by icon.library"
        : resolution->status == ICON_STATUS_UNAVAILABLE
            ? "effective icon location could not be inspected"
            : "no direct, inherited, or generic default icon is available";
    finding.error_code = resolution->error_code;
    report_finding(&finding, callback, context, summary);
    return 1;
}

static int report_icon_metadata(
    const DeficonType *types,
    size_t type_index,
    const IconResolution *resolution,
    CheckedPaths *checked,
    DeficonsCheckFindingFn callback,
    void *context,
    DeficonsCheckSummary *summary)
{
    DeficonsCheckFinding finding;
    IconToolTypeSummary tooltype_summary;
    char duplicate_detail[256];
    const char *path = resolution_path(resolution);

    if (path[0] == '\0' ||
        path_was_checked(checked->icons, checked->icon_count, path))
    {
        return 1;
    }
    if (!remember_path(checked->icons, &checked->icon_count, path))
    {
        return 0;
    }
    summary->unique_icons_checked++;

    if (resolution->icon_type < WB_DISK ||
        resolution->icon_type > WB_APPICON)
    {
        memset(&finding, 0, sizeof(finding));
        finding.severity = DEFICONS_CHECK_ERROR;
        finding.type_name = types[type_index].type_name;
        finding.source_type = resolution_source(resolution);
        finding.path = path;
        finding.detail = "DiskObject has an unrecognised Workbench icon type";
        report_finding(&finding, callback, context, summary);
        summary->invalid_icons++;
    }
    if (!resolution->tooltypes_readable)
    {
        memset(&finding, 0, sizeof(finding));
        finding.severity = DEFICONS_CHECK_UNVERIFIED;
        finding.type_name = types[type_index].type_name;
        finding.source_type = resolution_source(resolution);
        finding.path = path;
        finding.detail =
            "ToolTypes traversal exceeded the conservative safety bound";
        report_finding(&finding, callback, context, summary);
    }
    else if (resolution->empty_tooltype_count != 0)
    {
        memset(&finding, 0, sizeof(finding));
        finding.severity = DEFICONS_CHECK_WARNING;
        finding.type_name = types[type_index].type_name;
        finding.source_type = resolution_source(resolution);
        finding.path = path;
        finding.detail = "DiskObject contains empty ToolType entries";
        report_finding(&finding, callback, context, summary);
    }
    if (resolution->tooltypes_readable &&
        icon_tooltype_summarize(resolution->tooltypes, &tooltype_summary))
    {
        if (tooltype_summary.duplicate_count != 0)
        {
            memset(&finding, 0, sizeof(finding));
            finding.severity = DEFICONS_CHECK_ERROR;
            finding.type_name = types[type_index].type_name;
            finding.source_type = resolution_source(resolution);
            finding.path = path;
            (void)snprintf(
                duplicate_detail, sizeof(duplicate_detail),
                "DiskObject contains duplicate application ToolType key '%s' "
                "(%lu duplicate occurrence%s)",
                tooltype_summary.duplicate_key,
                (unsigned long)tooltype_summary.duplicate_count,
                tooltype_summary.duplicate_count == 1 ? "" : "s");
            finding.detail = duplicate_detail;
            report_finding(&finding, callback, context, summary);
        }
        if (tooltype_summary.malformed_count != 0)
        {
            memset(&finding, 0, sizeof(finding));
            finding.severity = DEFICONS_CHECK_ERROR;
            finding.type_name = types[type_index].type_name;
            finding.source_type = resolution_source(resolution);
            finding.path = path;
            finding.detail =
                "DiskObject contains malformed application ToolTypes";
            report_finding(&finding, callback, context, summary);
        }
    }
    return 1;
}

static int check_default_tool(
    const DeficonType *types,
    size_t type_index,
    const IconResolution *resolution,
    CheckedPaths *checked,
    DeficonsCheckToolProbeFn tool_probe,
    void *tool_probe_context,
    DeficonsCheckFindingFn callback,
    void *context,
    DeficonsCheckSummary *summary)
{
    DeficonsCheckToolStatus status;
    DeficonsCheckFinding finding;
    long error_code = 0;

    if (resolution->default_tool == NULL ||
        resolution->default_tool[0] == '\0')
    {
        const char *source_path = resolution_path(resolution);

        if (path_was_checked(
                checked->sources_without_tools,
                checked->source_without_tool_count, source_path))
        {
            return 1;
        }
        if (!remember_path(
                checked->sources_without_tools,
                &checked->source_without_tool_count, source_path))
        {
            return 0;
        }
        summary->tools_unset++;
        memset(&finding, 0, sizeof(finding));
        finding.type_name = types[type_index].type_name;
        finding.source_type = resolution_source(resolution);
        finding.path = resolution_path(resolution);
        if (resolution->icon_type == WB_PROJECT)
        {
            finding.severity = DEFICONS_CHECK_WARNING;
            finding.detail =
                "Default Tool: <unset>; associated project files may not open";
        }
        else
        {
            finding.severity = DEFICONS_CHECK_INFO;
            finding.detail = resolution->used_fallback
                ? "Default Tool: <unset> (generic fallback icon)"
                : "Default Tool: <unset> (resolved icon)";
        }
        report_finding(&finding, callback, context, summary);
        return 1;
    }
    if (path_was_checked(checked->tools, checked->tool_count,
                         resolution->default_tool))
    {
        return 1;
    }
    if (!remember_path(checked->tools, &checked->tool_count,
                       resolution->default_tool))
    {
        return 0;
    }

    summary->unique_tools_checked++;
    status = tool_probe(
        resolution->default_tool, &error_code, tool_probe_context);
    memset(&finding, 0, sizeof(finding));
    finding.type_name = types[type_index].type_name;
    finding.source_type = resolution_source(resolution);
    finding.path = resolution->default_tool;
    finding.error_code = error_code;
    if (status == DEFICONS_CHECK_TOOL_FOUND)
    {
        finding.severity = DEFICONS_CHECK_OK;
        finding.detail = "Default Tool path exists";
        summary->tools_found++;
    }
    else if (status == DEFICONS_CHECK_TOOL_MISSING)
    {
        finding.severity = DEFICONS_CHECK_WARNING;
        finding.detail = "Default Tool path does not exist";
        summary->tools_missing++;
    }
    else if (status == DEFICONS_CHECK_TOOL_ERROR)
    {
        finding.severity = DEFICONS_CHECK_UNVERIFIED;
        finding.detail = "Default Tool location could not be accessed";
        summary->tools_unverified++;
    }
    else
    {
        finding.severity = DEFICONS_CHECK_UNVERIFIED;
        finding.detail =
            "bare or relative Default Tool requires shell command-path resolution";
        summary->tools_unverified++;
    }
    report_finding(&finding, callback, context, summary);
    return 1;
}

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
    DeficonsCheckSummary *summary_out)
{
    static CheckedPaths checked;
    DeficonsCheckFinding finding;
    CompatibilityContext compatibility_context;
    size_t index;
    size_t other;

    if (database == NULL || resolver == NULL || summary_out == NULL ||
        tool_probe == NULL ||
        (check_selected_type &&
         selected_type_index >= database->type_count))
    {
        return 0;
    }
    memset(summary_out, 0, sizeof(*summary_out));
    memset(&checked, 0, sizeof(checked));
    compatibility_context.summary = summary_out;
    compatibility_context.callback = finding_callback;
    compatibility_context.context = finding_context;
    compatibility_context.selected_type_index = selected_type_index;
    compatibility_context.check_selected_type = check_selected_type;

    for (index = 0; index < database->type_count; index++)
    {
        for (other = index + 1; other < database->type_count; other++)
        {
            if (icon_resolver_name_equal(
                    database->types[index].type_name,
                    database->types[other].type_name))
            {
                memset(&finding, 0, sizeof(finding));
                finding.severity = DEFICONS_CHECK_ERROR;
                finding.type_name = database->types[other].type_name;
                finding.source_type = database->types[index].type_name;
                finding.path = "(database type-name lookup)";
                finding.detail =
                    "type name is ambiguous under Amiga case-insensitive lookup";
                report_finding(
                    &finding, finding_callback, finding_context,
                    summary_out);
            }
        }
    }

    deficons_compatibility_check_database_all(
        database, report_compatibility, &compatibility_context,
        NULL, NULL);

    for (index = check_selected_type ? selected_type_index : 0;
         index < database->type_count;
         index += check_selected_type ? database->type_count : 1)
    {
        IconResolution resolution;
        int resolved = icon_resolver_resolve(
            resolver, index, ICON_SCOPE_PERSISTENT, &resolution);

        if (!resolved)
        {
            release_checked_paths(&checked);
            return 0;
        }
        summary_out->types_checked++;
        if (resolution.status == ICON_STATUS_OWN)
        {
            summary_out->direct_icons++;
        }
        else if (resolution.status == ICON_STATUS_INHERITED)
        {
            summary_out->inherited_types++;
        }
        else if (resolution.status == ICON_STATUS_FALLBACK)
        {
            summary_out->fallback_types++;
        }
        else if (resolution.status == ICON_STATUS_MISSING)
        {
            summary_out->missing_icons++;
            if (!report_icon_failure(
                database->types, index,
                &resolution, &checked,
                finding_callback, finding_context, summary_out))
            {
                release_checked_paths(&checked);
                return 0;
            }
        }
        else if (resolution.status == ICON_STATUS_ERROR)
        {
            summary_out->invalid_icons++;
            if (!report_icon_failure(
                database->types, index,
                &resolution, &checked,
                finding_callback, finding_context, summary_out))
            {
                release_checked_paths(&checked);
                return 0;
            }
        }
        else
        {
            if (!report_icon_failure(
                    database->types, index,
                    &resolution, &checked,
                    finding_callback, finding_context, summary_out))
            {
                release_checked_paths(&checked);
                return 0;
            }
        }

        if (resolution.status == ICON_STATUS_OWN ||
            resolution.status == ICON_STATUS_INHERITED ||
            resolution.status == ICON_STATUS_FALLBACK)
        {
            if (!report_icon_metadata(
                database->types, index, &resolution, &checked,
                finding_callback, finding_context, summary_out) ||
                !check_default_tool(
                    database->types, index, &resolution, &checked,
                    tool_probe, tool_probe_context,
                    finding_callback, finding_context, summary_out))
            {
                release_checked_paths(&checked);
                return 0;
            }
            if (verbose)
            {
                memset(&finding, 0, sizeof(finding));
                finding.severity = DEFICONS_CHECK_OK;
                finding.type_name = database->types[index].type_name;
                finding.source_type = resolution_source(&resolution);
                finding.path = resolution_path(&resolution);
                finding.detail = icon_status_name(resolution.status);
                report_finding(
                    &finding, finding_callback, finding_context,
                    summary_out);
            }
        }
        if (check_selected_type)
        {
            break;
        }
    }
    release_checked_paths(&checked);
    return 1;
}

int deficons_check_run_all(
    const DeficonsDatabase *database,
    IconResolver *resolver,
    int verbose,
    DeficonsCheckToolProbeFn tool_probe,
    void *tool_probe_context,
    DeficonsCheckFindingFn finding_callback,
    void *finding_context,
    DeficonsCheckSummary *summary_out)
{
    DeficonsCheckFinding finding;
    CheckedPaths active_checked;
    size_t index;

    if (!deficons_check_run(
            database, resolver, 0, 0, verbose,
            tool_probe, tool_probe_context,
            finding_callback, finding_context, summary_out))
    {
        return 0;
    }

    memset(&active_checked, 0, sizeof(active_checked));

    /* Active dedicated icons can differ from archived defaults without being
       corrupt. Validate an actual active override independently when present. */
    for (index = 0; index < database->type_count; index++)
    {
        IconResolution active;
        IconResolution persistent;
        int equivalent;

        if (!icon_resolver_resolve(
                resolver, index, ICON_SCOPE_ACTIVE, &active) ||
            !icon_resolver_resolve(
                resolver, index, ICON_SCOPE_PERSISTENT, &persistent))
        {
            release_checked_paths(&active_checked);
            return 0;
        }
        equivalent = icon_resolutions_equivalent(&active, &persistent);
        if (active.direct_status == ICON_PROBE_ERROR)
        {
            summary_out->invalid_icons++;
            if (!report_icon_failure(
                    database->types, index, &active, &active_checked,
                    finding_callback, finding_context, summary_out))
            {
                release_checked_paths(&active_checked);
                return 0;
            }
        }
        else if (active.direct_status == ICON_PROBE_UNAVAILABLE)
        {
            if (!report_icon_failure(
                    database->types, index, &active, &active_checked,
                    finding_callback, finding_context, summary_out))
            {
                release_checked_paths(&active_checked);
                return 0;
            }
        }
        else if (active.status == ICON_STATUS_OWN &&
                 active.source_scope == ICON_SCOPE_ACTIVE &&
                 equivalent == 0 &&
                 (!report_icon_metadata(
                     database->types, index, &active, &active_checked,
                     finding_callback, finding_context, summary_out) ||
                  !check_default_tool(
                     database->types, index, &active, &active_checked,
                     tool_probe, tool_probe_context,
                     finding_callback, finding_context, summary_out)))
        {
            release_checked_paths(&active_checked);
            return 0;
        }
        if (equivalent)
        {
            continue;
        }

        memset(&finding, 0, sizeof(finding));
        finding.severity = DEFICONS_CHECK_INFO;
        finding.type_name = database->types[index].type_name;
        finding.source_type = active.source_type[0] != '\0'
            ? active.source_type : persistent.source_type;
        finding.path = active.icon_path[0] != '\0'
            ? active.icon_path : persistent.icon_path;
        if (active.status == ICON_STATUS_OWN &&
            active.direct_status == ICON_PROBE_FOUND &&
            active.source_scope == ICON_SCOPE_ACTIVE &&
            persistent.status != ICON_STATUS_OWN)
        {
            summary_out->session_only_icons++;
            finding.detail =
                "active dedicated icon has no equivalent persistent icon";
        }
        else
        {
            summary_out->active_overrides++;
            finding.detail =
                "active and persistent icon resolution differ";
        }
        report_finding(
            &finding, finding_callback, finding_context, summary_out);
    }
    release_checked_paths(&active_checked);
    return 1;
}

DeficonsCheckDatabaseComparison deficons_check_compare_databases(
    const DeficonsCheckDatabaseScope *active,
    const DeficonsCheckDatabaseScope *persistent)
{
    if (!database_scope_valid(active) ||
        !database_scope_valid(persistent))
    {
        return DEFICONS_CHECK_DATABASE_NOT_COMPARABLE;
    }
    if (active->database->raw_size == persistent->database->raw_size &&
        memcmp(active->database->raw_data,
               persistent->database->raw_data,
               active->database->raw_size) == 0)
    {
        return DEFICONS_CHECK_DATABASE_IDENTICAL;
    }
    return database_payload_equal(active->database, persistent->database)
        ? DEFICONS_CHECK_DATABASE_EQUIVALENT
        : DEFICONS_CHECK_DATABASE_DIVERGENT;
}

int deficons_check_run_database_scopes(
    const DeficonsCheckDatabaseScope *active,
    const DeficonsCheckDatabaseScope *persistent,
    int verbose,
    DeficonsCheckFindingFn finding_callback,
    void *finding_context,
    DeficonsCheckSummary *summary_out)
{
    const DeficonsCheckDatabaseScope *scopes[2];
    DeficonsCheckDatabaseComparison comparison;
    DeficonsCheckFinding finding;
    size_t index;

    if (active == NULL || persistent == NULL || summary_out == NULL)
    {
        return 0;
    }
    memset(summary_out, 0, sizeof(*summary_out));
    scopes[0] = active;
    scopes[1] = persistent;

    for (index = 0; index < 2; index++)
    {
        const DeficonsCheckDatabaseScope *scope = scopes[index];

        memset(&finding, 0, sizeof(finding));
        finding.type_name = "(database)";
        finding.source_type = scope->label;
        finding.path = scope->path;
        finding.error_code = scope->error_code;
        if (scope->state == DEFICONS_CHECK_DATABASE_VALID)
        {
            finding.severity = DEFICONS_CHECK_OK;
            finding.detail = "recognition database is readable and valid";
            if (verbose)
            {
                report_finding(
                    &finding, finding_callback, finding_context,
                    summary_out);
            }
        }
        else
        {
            finding.severity = DEFICONS_CHECK_ERROR;
            switch (scope->state)
            {
                case DEFICONS_CHECK_DATABASE_UNAVAILABLE:
                    finding.detail = "recognition database is unavailable";
                    break;
                case DEFICONS_CHECK_DATABASE_READ_ERROR:
                    finding.detail = "recognition database could not be read";
                    break;
                case DEFICONS_CHECK_DATABASE_INVALID:
                    finding.detail =
                        "recognition database is structurally invalid";
                    finding.error_code = 0;
                    break;
                case DEFICONS_CHECK_DATABASE_OUT_OF_MEMORY:
                    finding.detail =
                        "recognition database check ran out of memory";
                    finding.error_code = 0;
                    break;
                default:
                    finding.detail =
                        "recognition database state is unknown";
            }
            report_finding(
                &finding, finding_callback, finding_context,
                summary_out);
        }
    }

    comparison = deficons_check_compare_databases(active, persistent);
    if (comparison == DEFICONS_CHECK_DATABASE_DIVERGENT)
    {
        memset(&finding, 0, sizeof(finding));
        finding.severity = DEFICONS_CHECK_INFO;
        finding.type_name = "(database)";
        finding.source_type = "Active vs persistent";
        finding.path = active->path;
        finding.detail =
            "valid recognition databases contain different semantics";
        report_finding(
            &finding, finding_callback, finding_context, summary_out);
    }
    return 1;
}

const char *deficons_check_database_state_name(
    DeficonsCheckDatabaseState state)
{
    switch (state)
    {
        case DEFICONS_CHECK_DATABASE_VALID:
            return "Valid";
        case DEFICONS_CHECK_DATABASE_UNAVAILABLE:
            return "Unavailable";
        case DEFICONS_CHECK_DATABASE_READ_ERROR:
            return "Unreadable";
        case DEFICONS_CHECK_DATABASE_INVALID:
            return "Invalid";
        case DEFICONS_CHECK_DATABASE_OUT_OF_MEMORY:
            return "Out of memory";
        default:
            return "Unknown";
    }
}

const char *deficons_check_database_comparison_name(
    DeficonsCheckDatabaseComparison comparison)
{
    switch (comparison)
    {
        case DEFICONS_CHECK_DATABASE_IDENTICAL:
            return "Byte-identical";
        case DEFICONS_CHECK_DATABASE_EQUIVALENT:
            return "Semantically equivalent";
        case DEFICONS_CHECK_DATABASE_DIVERGENT:
            return "Semantically divergent";
        case DEFICONS_CHECK_DATABASE_NOT_COMPARABLE:
        default:
            return "Not comparable";
    }
}

const char *deficons_check_severity_name(
    DeficonsCheckSeverity severity)
{
    switch (severity)
    {
        case DEFICONS_CHECK_OK:
            return "OK";
        case DEFICONS_CHECK_INFO:
            return "INFO";
        case DEFICONS_CHECK_WARNING:
            return "WARNING";
        case DEFICONS_CHECK_ERROR:
            return "ERROR";
        case DEFICONS_CHECK_UNVERIFIED:
        default:
            return "UNVERIFIED";
    }
}
