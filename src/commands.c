#include "commands.h"
#include "deficons_diagnostics.h"
#include "deficons_version.h"

#include <stdio.h>
#include <string.h>


typedef struct CheckOutputContext {
    int failed;
    int findings_printed;
    int verbose;
} CheckOutputContext;

static int print_dos_error(long error_code, const char *label)
{
    char description[96];

    if (deficons_dos_error_text(error_code, description,
                                (unsigned long)sizeof(description)))
    {
        return printf("%s%ld (%s)\n", label, error_code,
                      description) >= 0;
    }
    return printf("%s%ld\n", label, error_code) >= 0;
}

static void print_check_finding(const DeficonsCheckFinding *finding,
                                void *context)
{
    CheckOutputContext *output = (CheckOutputContext *)context;

    if (output->failed ||
        (finding->severity == DEFICONS_CHECK_OK && !output->verbose))
    {
        return;
    }
    if (!output->findings_printed)
    {
        output->findings_printed = 1;
        if (printf("FINDINGS\n") < 0)
        {
            output->failed = 1;
            return;
        }
    }
    if (printf("  %s: TYPE=%s\n"
           "    Source: %s\n"
           "    Path:   %s\n"
           "    Detail: %s\n",
               deficons_check_severity_name(finding->severity),
               finding->type_name != NULL ? finding->type_name : "(none)",
               finding->source_type != NULL
                   ? finding->source_type : "(none)",
               finding->path != NULL ? finding->path : "(none)",
               finding->detail != NULL ? finding->detail : "(none)") < 0)
    {
        output->failed = 1;
        return;
    }
    if (finding->error_code != 0 &&
        !print_dos_error(finding->error_code, "    DOS error: "))
    {
        output->failed = 1;
        return;
    }
}

int command_check(const DeficonsDatabase *database,
                  IconResolver *resolver,
                  size_t selected_type_index,
                  int check_selected_type,
                  int verbose,
                  DeficonsCheckToolProbeFn tool_probe,
                  void *tool_probe_context,
                  const char *database_source)
{
    DeficonsCheckSummary summary;
    CheckOutputContext output;
    int completed;

    memset(&output, 0, sizeof(output));
    output.verbose = verbose;
    if (printf("DefIconsCLI %s - Configuration Check\n\n"
               "Database: %s\n\n"
               "DATABASE\n"
               "  Structure:             Valid\n"
               "  Recognition types:     %lu\n"
               "  Type hierarchy:        Valid\n\n",
               DEFICONS_CLI_VERSION, database_source,
               (unsigned long)database->type_count) < 0)
    {
        return COMMAND_OUTPUT_ERROR;
    }

    completed = deficons_check_run(
        database, resolver, selected_type_index, check_selected_type,
        verbose, tool_probe, tool_probe_context,
        print_check_finding, &output, &summary);
    if (!completed)
    {
        return COMMAND_OUT_OF_MEMORY;
    }
    if (output.failed)
    {
        return COMMAND_OUTPUT_ERROR;
    }
    if (printf("ICONS\n"
               "  Types checked:         %lu\n"
               "  Direct icons:          %lu\n"
               "  Inherited types:       %lu\n"
               "  Generic fallbacks:     %lu\n"
               "  Missing icons:         %lu\n"
               "  Invalid icons:         %lu\n"
               "  Unique icons inspected: %lu\n\n"
               "DEFAULT TOOLS\n"
               "  Unique tools checked:  %lu\n"
               "  Tools found:           %lu\n"
               "  Missing tools:         %lu\n"
               "  Unset tools:           %lu\n"
               "  Unverified tools:      %lu\n\n"
               "RESULT\n"
               "  Errors:                %lu\n"
               "  Warnings:              %lu\n"
               "  Unverified:            %lu\n\n"
               "No files modified.\n",
               (unsigned long)summary.types_checked,
               (unsigned long)summary.direct_icons,
               (unsigned long)summary.inherited_types,
               (unsigned long)summary.fallback_types,
               (unsigned long)summary.missing_icons,
               (unsigned long)summary.invalid_icons,
               (unsigned long)summary.unique_icons_checked,
               (unsigned long)summary.unique_tools_checked,
               (unsigned long)summary.tools_found,
               (unsigned long)summary.tools_missing,
               (unsigned long)summary.tools_unset,
               (unsigned long)summary.tools_unverified,
               (unsigned long)summary.errors,
               (unsigned long)summary.warnings,
               (unsigned long)summary.unverified) < 0 ||
        fflush(stdout) != 0 || ferror(stdout))
    {
        return COMMAND_OUTPUT_ERROR;
    }
    if (summary.errors != 0)
    {
        return COMMAND_RESOLUTION_ERROR;
    }
    if (summary.warnings != 0 || summary.unverified != 0)
    {
        return COMMAND_WARNINGS;
    }
    return COMMAND_SUCCESS;
}

int command_check_all(const DeficonsDatabase *database,
                      IconResolver *resolver,
                      int verbose,
                      int quiet,
                      DeficonsCheckToolProbeFn tool_probe,
                      void *tool_probe_context,
                      DeficonsCheckRecoveryProbeFn recovery_probe,
                      const DeficonsCheckDatabaseScope *active_database,
                      const DeficonsCheckDatabaseScope *persistent_database,
                      const char *database_source)
{
    DeficonsCheckSummary summary;
    DeficonsCheckSummary database_summary;
    CheckOutputContext output;
    int completed;
    DeficonsCheckDatabaseComparison comparison =
        deficons_check_compare_databases(
            active_database, persistent_database);

    memset(&output, 0, sizeof(output));
    output.verbose = verbose && !quiet;
    if (printf("DefIconsCLI %s - Comprehensive DefIcons Health Check\n\n"
               "Recognition databases\n"
               "  Active:                %s (%s, %lu types)\n"
               "  Persistent:            %s (%s, %lu types)\n"
               "  Comparison:            %s\n"
               "  Icon-check source:     %s\n\n",
               DEFICONS_CLI_VERSION,
               active_database->path,
               deficons_check_database_state_name(active_database->state),
               (unsigned long)active_database->type_count,
               persistent_database->path,
               deficons_check_database_state_name(
                   persistent_database->state),
               (unsigned long)persistent_database->type_count,
               deficons_check_database_comparison_name(comparison),
               database_source) < 0)
    {
        return COMMAND_OUTPUT_ERROR;
    }

    if (!deficons_check_run_database_scopes(
            active_database, persistent_database, output.verbose,
            print_check_finding, &output, &database_summary))
    {
        return COMMAND_OUT_OF_MEMORY;
    }
    memset(&summary, 0, sizeof(summary));
    if (database != NULL && resolver != NULL)
    {
        completed = deficons_check_run_all(
            database, resolver, output.verbose,
            tool_probe, tool_probe_context,
            print_check_finding, &output, &summary);
        if (!completed)
        {
            return COMMAND_OUT_OF_MEMORY;
        }
    }
    summary.ok_entries += database_summary.ok_entries;
    summary.infos += database_summary.infos;
    summary.warnings += database_summary.warnings;
    summary.errors += database_summary.errors;
    summary.unverified += database_summary.unverified;
    if (recovery_probe != NULL &&
        !recovery_probe(
            print_check_finding, &output, &summary))
    {
        return COMMAND_OUT_OF_MEMORY;
    }
    if (output.failed)
    {
        return COMMAND_OUTPUT_ERROR;
    }
    if (printf("Default icons\n"
               "  Types checked:         %lu\n"
               "  Dedicated icons:       %lu\n"
               "  Inherited types:       %lu\n"
               "  Missing effective:     %lu\n"
               "  Corrupt icons:         %lu\n"
               "  Active overrides:      %lu\n"
               "  Session-only icons:    %lu\n\n"
               "Recovery artifacts\n"
               "  Possible artifacts:     %lu\n\n"
               "Default Tools\n"
               "  Missing applications:  %lu\n"
               "  Unverified paths:      %lu\n"
               "  Unset applications:    %lu\n\n"
               "Health check complete\n"
               "  Errors:                %lu\n"
               "  Warnings:              %lu\n"
               "  Unverified findings:   %lu\n"
               "  Informational findings:%lu\n\n"
               "No configuration files modified.\n",
               (unsigned long)summary.types_checked,
               (unsigned long)summary.direct_icons,
               (unsigned long)summary.inherited_types,
               (unsigned long)summary.missing_icons,
               (unsigned long)summary.invalid_icons,
               (unsigned long)summary.active_overrides,
               (unsigned long)summary.session_only_icons,
               (unsigned long)summary.recovery_artifacts,
               (unsigned long)summary.tools_missing,
               (unsigned long)summary.tools_unverified,
               (unsigned long)summary.tools_unset,
               (unsigned long)summary.errors,
               (unsigned long)summary.warnings,
               (unsigned long)summary.unverified,
               (unsigned long)summary.infos) < 0 ||
        fflush(stdout) != 0 || ferror(stdout))
    {
        return COMMAND_OUTPUT_ERROR;
    }
    if (summary.errors != 0)
    {
        return COMMAND_RESOLUTION_ERROR;
    }
    if (summary.warnings != 0 || summary.unverified != 0)
    {
        return COMMAND_WARNINGS;
    }
    return COMMAND_SUCCESS;
}

static const char *default_tool_text(const char *default_tool)
{
    return default_tool != NULL ? default_tool : "(not set)";
}

static const char *workbench_type_name(int icon_type)
{
    switch (icon_type)
    {
        case 1:
            return "WBDISK";
        case 2:
            return "WBDRAWER";
        case 3:
            return "WBTOOL";
        case 4:
            return "WBPROJECT";
        case 5:
            return "WBGARBAGE";
        case 6:
            return "WBDEVICE";
        case 7:
            return "WBKICK";
        default:
            return "UNKNOWN";
    }
}

static int print_test_icon(const char *label, const DeficonsTestIcon *icon)
{
    size_t index;

    if (printf("%s\n", label) < 0)
    {
        return 0;
    }
    if (!icon->available)
    {
        if (printf("  Available:     No\n") < 0)
        {
            return 0;
        }
        return print_dos_error(icon->error_code, "  DOS error:     ");
    }
    if (printf("  Available:     Yes\n"
               "  Kind:          %s\n"
               "  Workbench:     %s (%d)\n"
               "  Default Tool:  %s\n"
               "  Stack:         %lu\n"
               "  Dimensions:    %ux%u\n"
               "  ToolTypes:     %lu\n",
               icon->generated_default
                   ? "generated/default DiskObject"
                   : "real icon DiskObject",
               workbench_type_name(icon->workbench_type),
               icon->workbench_type,
               default_tool_text(icon->default_tool),
               icon->stack_size, icon->width, icon->height,
               (unsigned long)icon->tooltype_count) < 0)
    {
        return 0;
    }
    for (index = 0; index < icon->tooltype_count; index++)
    {
        const char *tooltype = icon->tooltypes[index];

        if (printf("    [%lu] %s\n", (unsigned long)(index + 1),
                   tooltype[0] != '\0' ? tooltype : "(empty)") < 0)
        {
            return 0;
        }
    }
    return 1;
}

static const char *test_status_text(
    DeficonsTestIdentificationStatus status)
{
    switch (status)
    {
        case DEFICONS_TEST_IDENTIFIED:
            return "Identified";
        case DEFICONS_TEST_MISSING:
            return "Missing file";
        case DEFICONS_TEST_NOT_FILE:
            return "Not a file";
        case DEFICONS_TEST_UNSUPPORTED_LIBRARY:
            return "Unsupported icon.library";
        case DEFICONS_TEST_UNSUPPORTED_PROVIDER:
            return "Unsupported identification provider";
        case DEFICONS_TEST_OUT_OF_MEMORY:
            return "Out of memory";
        case DEFICONS_TEST_IDENTIFICATION_FAILED:
        default:
            return "Identification failed";
    }
}

static int print_test_resolution(const char *label,
                                 const IconResolution *resolution)
{
    if (resolution == NULL)
    {
        return printf("  %s: unavailable (type absent from database)\n",
                      label) >= 0;
    }
    return printf("  %s: %s; source=%s; logical=%s; candidate=%s\n",
                  label,
                  icon_status_name(resolution->status),
                  resolution->source_type[0] != '\0'
                      ? resolution->source_type : "(none)",
                  resolution->logical_path[0] != '\0'
                      ? resolution->logical_path : "(none)",
                  resolution->icon_path[0] != '\0'
                      ? resolution->icon_path : "(none)") >= 0;
}

int command_test(const DeficonsTestReport *report,
                 const char *expected_type,
                 const DeficonType *types,
                 size_t type_count,
                 const IconResolution *active_resolution,
                 const IconResolution *persistent_resolution,
                 const char *database_source)
{
    size_t type_index = 0;
    int found_type = 0;
    int expected_matches = 1;
    const char *parent = "(none)";
    const char *root = "(none)";
    const DeficonType *type = NULL;

    if (report == NULL)
    {
        return COMMAND_OUTPUT_ERROR;
    }
    if (report->status == DEFICONS_TEST_IDENTIFIED)
    {
        found_type = icon_resolver_find_type(
            types, type_count, report->identified_type, &type_index) > 0;
        if (found_type)
        {
            int current = (int)type_index;
            size_t visited = 0;

            type = &types[type_index];
            if (type->parent_index >= 0 &&
                (size_t)type->parent_index < type_count)
            {
                parent = types[type->parent_index].type_name;
            }
            while (current >= 0 && (size_t)current < type_count &&
                   visited++ < type_count)
            {
                const DeficonType *entry = &types[current];
                root = entry->type_name;
                if (entry->parent_index < 0)
                {
                    break;
                }
                current = entry->parent_index;
            }
        }
    }

    if (printf("DefIconsCLI %s - File Identification Test\n\n"
               "File:              %s\n"
               "Identification:    %s\n"
               "Identification hook: %s\n"
               "Identified type:   %s\n"
               "Parent type:       %s\n"
               "Root category:     %s\n"
               "Real .info file:   %s\n"
               "Hierarchy source:  %s\n",
               DEFICONS_CLI_VERSION,
               report->file_path,
               test_status_text(report->status),
               report->identification_hook_available
                   ? "Available" : "Unavailable",
               report->identified_type[0] != '\0'
                   ? report->identified_type : "(none)",
               found_type ? parent : "(not in parsed database)",
               found_type ? root : "(not in parsed database)",
               report->real_info_present ? "Yes" : "No",
               database_source) < 0)
    {
        return COMMAND_OUTPUT_ERROR;
    }
    if (report->status != DEFICONS_TEST_IDENTIFIED)
    {
        if (report->file_error_code != 0 &&
            !print_dos_error(report->file_error_code,
                             "DOS error:         "))
        {
            return COMMAND_OUTPUT_ERROR;
        }
        if (report->identification_error_code != 0 &&
            !print_dos_error(report->identification_error_code,
                             "Identification error: "))
        {
            return COMMAND_OUTPUT_ERROR;
        }
        if (expected_type != NULL &&
            printf("\nExpected type:   %s\n"
                   "Identified type: %s\n"
                   "Result:          FAIL\n",
                   expected_type,
                   report->identified_type[0] != '\0'
                       ? report->identified_type : "(none)") < 0)
        {
            return COMMAND_OUTPUT_ERROR;
        }
        if (fflush(stdout) != 0 || ferror(stdout))
        {
            return COMMAND_OUTPUT_ERROR;
        }
        if (report->status == DEFICONS_TEST_UNSUPPORTED_LIBRARY ||
            report->status == DEFICONS_TEST_UNSUPPORTED_PROVIDER)
        {
            return COMMAND_UNSUPPORTED;
        }
        if (report->status == DEFICONS_TEST_OUT_OF_MEMORY)
        {
            return COMMAND_OUT_OF_MEMORY;
        }
        return COMMAND_RESOLUTION_ERROR;
    }

    if (putchar('\n') == EOF ||
        !print_test_icon("FILE-ASSOCIATED ICON", &report->file_icon) ||
        putchar('\n') == EOF ||
        !print_test_icon("NATIVE DEFAULT TEMPLATE", &report->template_icon) ||
        putchar('\n') == EOF ||
        printf("INFERRED TEMPLATE CANDIDATES\n"
               "  Basis: Filesystem and hierarchy inference only.\n"
               "  Runtime icon source: Not established by this section.\n") < 0 ||
        !print_test_resolution("Active (ENV:Sys)", active_resolution) ||
        !print_test_resolution("Persistent (ENVARC:Sys)",
                               persistent_resolution))
    {
        return COMMAND_OUTPUT_ERROR;
    }

    if (expected_type != NULL)
    {
        expected_matches =
            deficons_test_expected_matches(report->identified_type,
                                           expected_type);
        if (printf("\nExpected type:   %s\n"
                   "Identified type: %s\n"
                   "Result:          %s\n",
                   expected_type, report->identified_type,
                   expected_matches ? "PASS" : "FAIL") < 0)
        {
            return COMMAND_OUTPUT_ERROR;
        }
    }
    if (printf("\nNo files modified.\n") < 0 ||
        fflush(stdout) != 0 || ferror(stdout))
    {
        return COMMAND_OUTPUT_ERROR;
    }
    if (!expected_matches || !report->file_icon.available ||
        !report->template_icon.available)
    {
        return COMMAND_WARNINGS;
    }
    return COMMAND_SUCCESS;
}

static const char *resolution_data_scope(const IconResolution *resolution)
{
    return resolution->used_fallback
        ? "Persistent fallback"
        : icon_scope_name(resolution->source_scope);
}

static int print_resolution_line(const char *label,
                                 const IconResolution *resolution)
{
    const char *source = resolution->source_type[0] != '\0'
        ? resolution->source_type
        : "(none)";
    const char *path = resolution->icon_path[0] != '\0'
        ? resolution->icon_path
        : "(none)";

    if (printf("%s - %s\n", label,
               icon_status_name(resolution->status)) < 0 ||
        printf("  Source type:  %s\n", source) < 0 ||
        printf("  Logical path: %s\n", resolution->logical_path[0] != '\0'
                   ? resolution->logical_path
                   : "(none)") < 0 ||
        printf("  Physical path: %s\n", path) < 0)
    {
        return 0;
    }
    if (resolution->used_fallback &&
        printf("  Data source:  SYS:Prefs/Env-Archive fallback\n") < 0)
    {
        return 0;
    }

    if (resolution->status == ICON_STATUS_ERROR)
    {
        if (!print_dos_error(resolution->error_code,
                             "  DOS error:    "))
        {
            return 0;
        }
    }
    else if (resolution->status != ICON_STATUS_MISSING)
    {
        IconToolTypeSummary tooltype_summary;
        size_t tooltype_index;
        if (printf("  Icon type: %d\n", resolution->icon_type) < 0 ||
            printf("  Default Tool: %s\n",
                   default_tool_text(resolution->default_tool)) < 0 ||
            printf("  ToolTypes: %lu total, %lu empty; %s\n",
                   (unsigned long)resolution->tooltype_count,
                   (unsigned long)resolution->empty_tooltype_count,
                   resolution->tooltypes_readable
                       ? "readable (graphical payloads omitted)"
                       : "not fully readable") < 0)
        {
            return 0;
        }
        if (resolution->tooltypes_readable &&
            icon_tooltype_summarize(
                resolution->tooltypes, &tooltype_summary))
        {
            if (printf("\n  Application ToolTypes:\n") < 0)
            {
                return 0;
            }
            if (tooltype_summary.application_count == 0 &&
                printf("    (none)\n") < 0)
            {
                return 0;
            }
            for (tooltype_index = 0;
                 tooltype_index < resolution->tooltype_count;
                 tooltype_index++)
            {
                char key[DEFICONS_TOOLTYPE_KEY_MAX];
                const char *entry =
                    resolution->tooltypes[tooltype_index];
                if (icon_tooltype_classify(
                        entry, key, sizeof(key), NULL) > 0 &&
                    printf("    %s\n", entry) < 0)
                {
                    return 0;
                }
            }
            if (printf("  Graphical ToolTypes: %s\n"
                       "  Duplicate application keys: %s%s%s\n",
                       tooltype_summary.graphical_count != 0
                           ? "Present" : "None",
                       tooltype_summary.duplicate_count != 0
                           ? tooltype_summary.duplicate_key : "None",
                       tooltype_summary.duplicate_count > 1
                           ? " (+additional)" : "",
                       tooltype_summary.malformed_count != 0
                           ? "; malformed entries present" : "") < 0)
            {
                return 0;
            }
        }
    }
    return 1;
}

static int print_compact_resolution(const IconResolution *resolution)
{
    const char *source = resolution->source_type[0] != '\0'
        ? resolution->source_type
        : "(none)";
    const char *path = resolution->icon_path[0] != '\0'
        ? resolution->icon_path
        : "(none)";

    if (printf("data=%s %s | source=%s | logical=%s | physical=%s | Default Tool=%s",
               resolution_data_scope(resolution),
               icon_status_name(resolution->status),
               source,
               resolution->logical_path[0] != '\0'
                   ? resolution->logical_path : "(none)",
               path,
               default_tool_text(resolution->default_tool)) < 0)
    {
        return 0;
    }
    if (resolution->status == ICON_STATUS_ERROR)
    {
        char description[96];
        if (deficons_dos_error_text(
                resolution->error_code, description,
                (unsigned long)sizeof(description)))
        {
            if (printf(" | DOS error=%ld (%s)",
                       resolution->error_code, description) < 0)
            {
                return 0;
            }
        }
        else if (printf(" | DOS error=%ld",
                        resolution->error_code) < 0)
        {
            return 0;
        }
    }
    return 1;
}

static int print_icon_list_header(const char *database_source)
{
    return printf("DefIconsCLI %s - Default Icon Inventory\n"
                  "Database: %s\n"
                  "Scope: Persistent default icons (ENVARC:Sys)\n"
                  "Basis: Filesystem-derived; not the live Workbench cache\n"
                  "Active icons: Not inspected\n"
                  "Use INFO TYPE=<name> to inspect active icon metadata.\n\n",
                  DEFICONS_CLI_VERSION, database_source) >= 0;
}

static int print_indent(unsigned int generation)
{
    unsigned int spaces = generation > 0 ? (generation - 1) * 2 : 0;
    unsigned int index;

    for (index = 0; index < spaces; index++)
    {
        if (putchar(' ') == EOF)
        {
            return 0;
        }
    }
    return 1;
}

int command_list(const DeficonType *types,
                 size_t count,
                 DeficonsListMode mode,
                 const char *database_source)
{
    size_t index;

    if (mode != DEFICONS_LIST_FLAT)
    {
        if (printf("DefIconsCLI %s - Type Hierarchy\nDatabase: %s\n\n",
                   DEFICONS_CLI_VERSION, database_source) < 0)
        {
            return 0;
        }
    }

    for (index = 0; index < count; index++)
    {
        if (mode == DEFICONS_LIST_FLAT)
        {
            if (printf("%s\n", types[index].type_name) < 0)
            {
                return 0;
            }
        }
        else
        {
            const char *parent_name = "(none)";
            if (!print_indent(types[index].generation))
            {
                return 0;
            }
            if (mode == DEFICONS_LIST_VERBOSE &&
                types[index].parent_index >= 0)
            {
                parent_name = types[types[index].parent_index].type_name;
            }

            if (mode == DEFICONS_LIST_VERBOSE)
            {
                if (printf("%s (parent: %s, generation: %u, children: %s)\n",
                           types[index].type_name, parent_name,
                           types[index].generation,
                           types[index].has_children ? "yes" : "no") < 0)
                {
                    return 0;
                }
            }
            else if (printf("%s\n", types[index].type_name) < 0)
            {
                return 0;
            }
        }
    }

    if (mode != DEFICONS_LIST_FLAT &&
        printf("\nTotal types: %lu\n", (unsigned long)count) < 0)
    {
        return 0;
    }

    return fflush(stdout) == 0 && !ferror(stdout);
}

int command_list_icons(IconResolver *resolver,
                       const DeficonType *types,
                       size_t count,
                       const char *database_source)
{
    size_t index;
    size_t errors = 0;

    if (!print_icon_list_header(database_source))
    {
        return COMMAND_OUTPUT_ERROR;
    }

    for (index = 0; index < count; index++)
    {
        IconResolution persistent;

        if (!icon_resolver_resolve(resolver, index, ICON_SCOPE_PERSISTENT,
                                   &persistent))
        {
            return COMMAND_OUT_OF_MEMORY;
        }
        if (persistent.status == ICON_STATUS_ERROR)
        {
            errors++;
        }

        if (printf("%s | ", types[index].type_name) < 0 ||
            !print_compact_resolution(&persistent) ||
            putchar('\n') == EOF)
        {
            return COMMAND_OUTPUT_ERROR;
        }
    }

    if (printf("\nTotal types: %lu\n",
               (unsigned long)count) < 0 ||
        fflush(stdout) != 0 || ferror(stdout))
    {
        return COMMAND_OUTPUT_ERROR;
    }
    return errors != 0 ? COMMAND_RESOLUTION_ERROR : COMMAND_SUCCESS;
}

int command_list_inherited(IconResolver *resolver,
                           const DeficonType *types,
                           size_t count,
                           const char *database_source)
{
    size_t index;
    size_t listed = 0;
    size_t errors = 0;

    if (printf("DefIconsCLI %s - Inherited Default Icons\n"
               "Database: %s\n"
               "Scope: Persistent default icons (ENVARC:Sys)\n"
               "Basis: Filesystem-derived; not the live Workbench cache\n"
               "Types without a verified dedicated persistent icon:\n\n",
               DEFICONS_CLI_VERSION, database_source) < 0)
    {
        return COMMAND_OUTPUT_ERROR;
    }

    for (index = 0; index < count; index++)
    {
        IconResolution resolution;

        if (!icon_resolver_resolve(resolver, index, ICON_SCOPE_PERSISTENT,
                                   &resolution))
        {
            return COMMAND_OUT_OF_MEMORY;
        }
        if (resolution.direct_status == ICON_PROBE_FOUND)
        {
            continue;
        }

        listed++;
        if (resolution.status == ICON_STATUS_ERROR)
        {
            errors++;
        }
        if (printf("%s | ", types[index].type_name) < 0 ||
            !print_compact_resolution(&resolution) ||
            putchar('\n') == EOF)
        {
            return COMMAND_OUTPUT_ERROR;
        }
    }

    if (printf("\nTotal without verified dedicated persistent icons: %lu\n",
               (unsigned long)listed) < 0 ||
        fflush(stdout) != 0 || ferror(stdout))
    {
        return COMMAND_OUTPUT_ERROR;
    }
    return errors != 0 ? COMMAND_RESOLUTION_ERROR : COMMAND_SUCCESS;
}

int command_info(IconResolver *resolver,
                 const DeficonType *types,
                 size_t count,
                 size_t type_index,
                 const char *database_source)
{
    IconResolution active;
    IconResolution persistent;
    const DeficonType *type;
    const char *parent_name = "(none)";
    int comparison;

    if (type_index >= count)
    {
        return COMMAND_OUTPUT_ERROR;
    }
    type = &types[type_index];
    if (type->parent_index >= 0 &&
        (size_t)type->parent_index < count)
    {
        parent_name = types[type->parent_index].type_name;
    }

    if (!icon_resolver_resolve(resolver, type_index, ICON_SCOPE_ACTIVE,
                               &active) ||
        !icon_resolver_resolve(resolver, type_index, ICON_SCOPE_PERSISTENT,
                               &persistent))
    {
        return COMMAND_OUT_OF_MEMORY;
    }
    comparison = icon_resolutions_equivalent(&active, &persistent);

    if (printf("DefIconsCLI %s - Type Information\n\n"
               "Database:       %s\n"
               "Type:           %s\n"
               "Parent:         %s\n"
               "Generation:     %u\n"
               "Has children:   %s\n\n"
               "Resolution basis: filesystem-derived; not the live Workbench cache\n\n",
               DEFICONS_CLI_VERSION, database_source, type->type_name, parent_name,
               type->generation,
               type->has_children ? "Yes" : "No") < 0 ||
        !print_resolution_line("ACTIVE (ENV:Sys)", &active) ||
        putchar('\n') == EOF ||
        !print_resolution_line("PERSISTENT (ENVARC:Sys)", &persistent) ||
        putchar('\n') == EOF ||
        printf("Active/persistent association: %s\n",
               comparison > 0
                   ? "Same"
                   : (comparison == 0
                          ? "Different"
                          : "Not comparable")) < 0 ||
        fflush(stdout) != 0 || ferror(stdout))
    {
        return COMMAND_OUTPUT_ERROR;
    }

    if (active.status == ICON_STATUS_ERROR ||
        persistent.status == ICON_STATUS_ERROR)
    {
        return COMMAND_RESOLUTION_ERROR;
    }
    return COMMAND_SUCCESS;
}

static int print_clone_error(const IconCloneReport *report)
{
    const char *destination = NULL;

    if (report->active_state == ICON_CLONE_TARGET_PRESENT)
    {
        destination = report->active_destination;
    }
    else if (report->persistent_state == ICON_CLONE_TARGET_PRESENT)
    {
        destination = report->persistent_destination;
    }
    if (report->status == ICON_CLONE_SUCCESS)
    {
        return 1;
    }

    if (destination != NULL)
    {
        return fprintf(stderr,
                       "DefIconsCLI: Error: %s.\n"
                       "  Destination: %s\n"
                       "No icon files changed.\n",
                       icon_clone_reason_name(report->reason),
                       destination) >= 0;
    }
    if (report->error_code != 0)
    {
        int result = fprintf(stderr,
                              "DefIconsCLI: Error: %s.\n",
                              icon_clone_reason_name(report->reason));
        return result >= 0 &&
            deficons_diagnostic_dos_error(report->error_code) >= 0;
    }
    if (report->active_error != 0 || report->persistent_error != 0)
    {
        long error_code = report->active_error != 0
            ? report->active_error
            : report->persistent_error;
        int result = fprintf(stderr,
                              "DefIconsCLI: Error: %s.\n",
                              icon_clone_reason_name(report->reason));
        return result >= 0 &&
            deficons_diagnostic_dos_error(error_code) >= 0;
    }
    if (report->status == ICON_CLONE_REFUSED ||
        (report->active_state != ICON_CLONE_TARGET_CREATED &&
         report->persistent_state != ICON_CLONE_TARGET_CREATED))
    {
        return fprintf(stderr,
                       "DefIconsCLI: Error: %s.\nNo icon files changed.\n",
                       icon_clone_reason_name(report->reason)) >= 0;
    }
    return fprintf(stderr, "DefIconsCLI: Error: %s.\n",
                   icon_clone_reason_name(report->reason)) >= 0;
}

static const char *clone_report_status(const IconCloneReport *report)
{
    if (report->status == ICON_CLONE_SUCCESS)
    {
        return report->mode == ICON_CLONE_DRYRUN
            ? "Validation passed" : "Completed successfully";
    }
    if (report->status == ICON_CLONE_PARTIAL)
    {
        return "Partially completed";
    }
    if (report->status == ICON_CLONE_REFUSED)
    {
        return "Refused";
    }
    if (report->mode == ICON_CLONE_DRYRUN)
    {
        return "Validation failed";
    }
    return "Failed";
}

int command_cloneicon(const IconCloneReport *report,
                      const char *database_source)
{
    if (report == NULL ||
        printf("DefIconsCLI %s - Clone Default Icon\n\n"
               "Database:        %s\n"
               "Operation:       CLONEICON\n"
               "Type:            %s\n"
               "Mode:            %s\n"
               "Status:          %s\n\n"
               "Source type:     %s\n"
               "Source icon:     %s\n"
               "Source status:   %s\n"
               "Source scope:    %s%s%s\n"
               "Active target:   %s (%s)\n"
               "Persistent target: %s (%s)\n",
               DEFICONS_CLI_VERSION, database_source,
               report != NULL ? report->type_name : "(none)",
               report != NULL ? icon_clone_mode_name(report->mode) : "(none)",
               report != NULL ? clone_report_status(report) : "(none)",
               report != NULL && report->source_type[0] != '\0'
                   ? report->source_type : "(none)",
               report != NULL && report->source_path[0] != '\0'
                   ? report->source_path : "(none)",
               report != NULL && report->source_validated
                   ? "Valid" : "Not validated",
               report != NULL
                   ? icon_scope_name(report->source_scope) : "(none)",
               report != NULL && report->source_used_fallback
                   ? " (persistent fallback)" : "",
               report != NULL && report->source_is_generic_fallback
                   ? " (generic fallback)" : "",
               report != NULL ? report->active_destination : "(none)",
               report != NULL
                   ? icon_clone_target_state_name(report->active_state)
                   : "(none)",
               report != NULL ? report->persistent_destination : "(none)",
               report != NULL
                   ? icon_clone_target_state_name(report->persistent_state)
                   : "(none)") < 0 ||
        fflush(stdout) != 0 || ferror(stdout))
    {
        return COMMAND_OUTPUT_ERROR;
    }

    if (report->status == ICON_CLONE_SUCCESS)
    {
        if (report->mode == ICON_CLONE_DRYRUN)
        {
            if (printf("Action:          Would create a dedicated default icon\n"
                       "No icon files changed.\n") < 0)
            {
                return COMMAND_OUTPUT_ERROR;
            }
        }
        else if (report->mode == ICON_CLONE_APPLY)
        {
            if (printf("\nResults\n"
                       "  Active (ENV:):        Created and verified\n"
                       "  Persistent (ENVARC:): Not changed\n\n"
                       "This active icon may be lost after a restart.\n") < 0)
            {
                return COMMAND_OUTPUT_ERROR;
            }
        }
        else if (printf("\nResults\n"
                        "  Persistent (ENVARC:): Saved and verified\n"
                        "  Active (ENV:):        Updated and verified\n\n") < 0)
        {
            return COMMAND_OUTPUT_ERROR;
        }
    }
    else if (report->status == ICON_CLONE_PARTIAL)
    {
        if (report->persistent_state == ICON_CLONE_TARGET_CREATED)
        {
            if (printf("\nResults\n"
                       "  Persistent (ENVARC:): Saved and verified\n"
                       "  Active (ENV:):        Update failed\n\n") < 0)
            {
                return COMMAND_OUTPUT_ERROR;
            }
        }
        else
        {
            if (printf("\nResults\n"
                       "  Persistent (ENVARC:): Update failed\n"
                       "  Active (ENV:):        Updated and verified\n\n") < 0)
            {
                return COMMAND_OUTPUT_ERROR;
            }
        }
        if (fflush(stdout) != 0 || ferror(stdout))
        {
            return COMMAND_OUTPUT_ERROR;
        }
    }
    else if (printf("Action:          No existing icon was overwritten\n") < 0)
    {
        return COMMAND_OUTPUT_ERROR;
    }

    if (fflush(stdout) != 0 || ferror(stdout))
    {
        return COMMAND_OUTPUT_ERROR;
    }
    return print_clone_error(report)
        ? COMMAND_SUCCESS
        : COMMAND_OUTPUT_ERROR;
}

static const char *mutation_mode_name(IconMutationMode mode)
{
    switch (mode)
    {
        case ICON_MUTATION_APPLY:
            return "APPLY";
        case ICON_MUTATION_SAVE:
            return "SAVE";
        case ICON_MUTATION_DRYRUN:
        default:
            return "DRYRUN";
    }
}

static const char *mutation_report_status(const IconMutationReport *report)
{
    if (report->status == ICON_MUTATION_SUCCESS)
    {
        return report->mode == ICON_MUTATION_DRYRUN
            ? "Validation passed" : "Completed successfully";
    }
    if (report->status == ICON_MUTATION_PARTIAL)
    {
        return "Partially completed";
    }
    if (report->status == ICON_MUTATION_REFUSED)
    {
        return "Refused";
    }
    if (report->mode == ICON_MUTATION_DRYRUN)
    {
        return "Validation failed";
    }
    return "Failed";
}

static const char *mutation_default_tool_text(
    const IconMutationReport *report,
    const char *value,
    int persistent)
{
    if (value != NULL && value[0] != '\0')
    {
        return value;
    }
    if (report->status == ICON_MUTATION_REFUSED)
    {
        return "(not established)";
    }
    if (persistent && report->mode == ICON_MUTATION_APPLY)
    {
        return "(unchanged)";
    }
    return "(not set)";
}

static int mutation_transaction_has_warning(
    const IconMutationTransaction *transaction)
{
    return transaction->state ==
        ICON_MUTATION_TRANSACTION_COMMITTED_WITH_CLEANUP_ERROR;
}

static int print_mutation_transaction(
    const char *label,
    const IconMutationTransaction *transaction)
{
    if (transaction == NULL ||
        transaction->state == ICON_MUTATION_TRANSACTION_UNKNOWN)
    {
        return 1;
    }
    if (printf("\n%s transaction:\n"
               "  Result: %s\n"
               "  Phase: %s\n"
               "  Operation: %s\n"
               "  Source: %s\n"
               "  Destination: %s\n"
               "  Verification: %s\n",
               label,
               icon_mutation_transaction_state_name(transaction->state),
               transaction->phase[0] != '\0'
                   ? transaction->phase : "(not recorded)",
               transaction->operation[0] != '\0'
                   ? transaction->operation : "(not recorded)",
               transaction->source_path[0] != '\0'
                   ? transaction->source_path : "(not recorded)",
               transaction->destination_path[0] != '\0'
                   ? transaction->destination_path : "(not recorded)",
               transaction->destination_verified ? "verified" : "unverified") < 0)
    {
        return 0;
    }
    if (transaction->primary_error != 0)
    {
        printf("  Primary DOS error: %ld\n", transaction->primary_error);
    }
    if (transaction->cleanup_error != 0)
    {
        printf("  Cleanup DOS error: %ld\n", transaction->cleanup_error);
    }
    if (transaction->rollback_error != 0)
    {
        printf("  Rollback DOS error: %ld\n", transaction->rollback_error);
    }
    if (transaction->recovery_path[0] != '\0')
    {
        printf("  Recovery copy: %s\n", transaction->recovery_path);
    }
    if (transaction->held_original_path[0] != '\0')
    {
        printf("  Held original: %s\n", transaction->held_original_path);
    }
    return 1;
}

static const char *backup_scope_name(IconBackupScope scope)
{
    switch (scope)
    {
        case ICON_BACKUP_SCOPE_ACTIVE:
            return "ACTIVE";
        case ICON_BACKUP_SCOPE_PERSISTENT:
            return "PERSISTENT";
        case ICON_BACKUP_SCOPE_EFFECTIVE:
        default:
            return "EFFECTIVE";
    }
}

int command_icon_mutation(const IconMutationReport *report,
                          const char *database_source)
{
    const char *operation;
    const char *policy;

    if (report == NULL)
    {
        return COMMAND_OUTPUT_ERROR;
    }
    if (report->kind == ICON_MUTATION_BACKUPICON ||
        report->kind == ICON_MUTATION_RESTOREICON)
    {
        int print_result;

        if (report->kind == ICON_MUTATION_BACKUPICON)
        {
            print_result = printf(
                "DefIconsCLI %s - Backup Default Icon\n\n"
                "Database:          %s\n"
                "Operation:         BACKUPICON\n"
                "Type:              %s\n"
                "Mode:              IMMEDIATE BACKUP\n"
                "Status:            %s\n"
                "Selected scope:    %s\n"
                "Source icon:       %s\n"
                "Effective source:  %s\n"
                "Resolved scope:    %s\n"
                "Backup destination: %s\n",
                DEFICONS_CLI_VERSION, database_source,
                report->type_name, mutation_report_status(report),
                backup_scope_name(report->backup_scope),
                report->source_path[0] != '\0'
                    ? report->source_path : "(none)",
                report->effective_source_type[0] != '\0'
                    ? report->effective_source_type : "(none)",
                icon_scope_name(report->source_scope),
                report->backup_file[0] != '\0'
                    ? report->backup_file : "(none)");
        }
        else
        {
            print_result = printf(
                "DefIconsCLI %s - Restore Default Icon\n\n"
                "Database:          %s\n"
                "Operation:         RESTOREICON\n"
                "Type:              %s\n"
                "Mode:              %s\n"
                "Status:            %s\n"
                "Backup source:     %s\n"
                "Current source:    %s\n"
                "Resolved scope:    %s\n"
                "Active target:     %s (%s)\n"
                "Persistent target: %s (%s)\n",
                DEFICONS_CLI_VERSION, database_source,
                report->type_name, mutation_mode_name(report->mode),
                mutation_report_status(report),
                report->backup_file[0] != '\0'
                    ? report->backup_file : "(none)",
                report->effective_source_type[0] != '\0'
                    ? report->effective_source_type : "(none)",
                icon_scope_name(report->source_scope),
                report->active_destination,
                icon_clone_target_state_name(report->active_state),
                report->persistent_destination,
                icon_clone_target_state_name(report->persistent_state));
        }
        if (print_result < 0)
        {
            return COMMAND_OUTPUT_ERROR;
        }
        if (report->active_backup[0] != '\0' &&
            printf("Active backup:     %s\n", report->active_backup) < 0)
        {
            return COMMAND_OUTPUT_ERROR;
        }
        if (report->persistent_backup[0] != '\0' &&
            printf("Persistent backup: %s\n", report->persistent_backup) < 0)
        {
            return COMMAND_OUTPUT_ERROR;
        }
        if (report->status != ICON_MUTATION_SUCCESS ||
            mutation_transaction_has_warning(&report->active_transaction) ||
            mutation_transaction_has_warning(
                &report->persistent_transaction))
        {
            if (!print_mutation_transaction("Persistent",
                                            &report->persistent_transaction) ||
                !print_mutation_transaction("Active",
                                            &report->active_transaction))
            {
                return COMMAND_OUTPUT_ERROR;
            }
        }
        if (report->status != ICON_MUTATION_SUCCESS)
        {
            if (report->reason == ICON_CLONE_REASON_EXISTING_ICON &&
                report->kind == ICON_MUTATION_RESTOREICON)
            {
                fprintf(stderr,
                        "DefIconsCLI: Error: RESTOREICON refused: "
                        "Type '%s' already has a dedicated icon.\n"
                        "Specify REPLACE to restore over the existing icon.\n"
                        "No changes were made.\n",
                        report->type_name);
            }
            else if (report->reason == ICON_CLONE_REASON_EXISTING_ICON)
            {
                fprintf(stderr,
                        "DefIconsCLI: Error: BACKUPICON refused: "
                        "the backup destination already exists.\n"
                        "Specify REPLACE to overwrite the backup.\n"
                        "No changes were made.\n");
            }
            else
            {
                fprintf(stderr, "DefIconsCLI: Error: %s failed.\n",
                        report->kind == ICON_MUTATION_BACKUPICON
                            ? "BACKUPICON"
                            : "RESTOREICON");
            }
            if (report->reason != ICON_CLONE_REASON_NONE)
            {
                fprintf(stderr, "  Reason: %s.\n",
                        icon_clone_reason_name(report->reason));
            }
            if (report->error_code != 0)
            {
                deficons_diagnostic_dos_error(report->error_code);
            }
        }
        if (fflush(stdout) != 0 || ferror(stdout))
        {
            return COMMAND_OUTPUT_ERROR;
        }
        if (report->status != ICON_MUTATION_SUCCESS)
        {
            return COMMAND_RESOLUTION_ERROR;
        }
        return mutation_transaction_has_warning(&report->active_transaction) ||
               mutation_transaction_has_warning(
                   &report->persistent_transaction)
            ? COMMAND_WARNINGS : COMMAND_SUCCESS;
    }
    operation = report->kind == ICON_MUTATION_SETICON
        ? "SETICON"
        : report->kind == ICON_MUTATION_SETTOOL
            ? "SETTOOL"
            : report->kind == ICON_MUTATION_SETTOOLTYPE
                ? "SETTOOLTYPE"
                : report->kind == ICON_MUTATION_DELETETOOLTYPE
                    ? "DELETETOOLTYPE"
                    : report->kind == ICON_MUTATION_DELETEICON
                        ? "DELETEICON" : "UNKNOWN";
    policy = report->kind == ICON_MUTATION_SETTOOL
        ? (report->clear_default_tool
               ? "CLEAR DEFAULT TOOL" : "CHANGE DEFAULT TOOL")
        : report->kind == ICON_MUTATION_SETTOOLTYPE ||
          report->kind == ICON_MUTATION_DELETETOOLTYPE
            ? "PRESERVE ICON METADATA"
            : report->kind == ICON_MUTATION_DELETEICON
                ? "REMOVE DEDICATED ICON"
            : (report->policy == ICON_MUTATION_USE_SOURCE
                   ? "USESOURCE" : "PRESERVETOOL");

    if (printf("DefIconsCLI %s - %s\n\n"
               "Database:          %s\n"
               "Operation:         %s\n"
               "Type:              %s\n"
               "Mode:              %s\n"
               "Status:            %s\n"
               "Source icon:       %s\n"
               "Effective source:  %s\n"
               "Active Default Tool: %s\n"
               "Persistent Default Tool: %s\n"
               "Policy:            %s\n"
               "Active target:     %s (%s)\n"
               "Persistent target: %s (%s)\n",
               DEFICONS_CLI_VERSION,
               report->kind == ICON_MUTATION_SETICON
                   ? "Set Default Icon"
                   : report->kind == ICON_MUTATION_DELETEICON
                       ? "Delete Default Icon"
                       : report->kind == ICON_MUTATION_SETTOOL
                           ? "Set Default Tool"
                           : report->kind == ICON_MUTATION_SETTOOLTYPE
                               ? "Set Tool Type"
                               : "Delete Tool Type",
               database_source, operation,
               report->type_name, mutation_mode_name(report->mode),
               mutation_report_status(report),
               report->source_path[0] != '\0'
                   ? report->source_path : "(none)",
               report->effective_source_type[0] != '\0'
                   ? report->effective_source_type : "(none)",
               mutation_default_tool_text(
                   report, report->resulting_default_tool, 0),
               mutation_default_tool_text(
                   report, report->persistent_default_tool, 1),
               policy,
               report->active_destination,
               icon_clone_target_state_name(report->active_state),
               report->persistent_destination,
               icon_clone_target_state_name(report->persistent_state)) < 0)
    {
        return COMMAND_OUTPUT_ERROR;
    }
    if ((report->kind == ICON_MUTATION_SETTOOLTYPE ||
         report->kind == ICON_MUTATION_DELETETOOLTYPE) &&
        printf("ToolType key:      %s\n"
               "ToolType action:   %s\n"
               "ToolType result:   %s\n",
               report->tooltype_key,
               report->tooltype_action == ICON_TOOLTYPE_VALUE
                   ? "VALUE"
                   : report->tooltype_action == ICON_TOOLTYPE_FLAG
                       ? "FLAG"
                       : report->tooltype_action == ICON_TOOLTYPE_ENABLE
                           ? "ENABLE"
                           : report->tooltype_action ==
                             ICON_TOOLTYPE_DISABLE
                               ? "DISABLE" : "DELETE",
               report->status == ICON_MUTATION_REFUSED
                   ? "Not inspected"
                   : icon_tooltype_status_name(
                         report->tooltype_status)) < 0)
    {
        return COMMAND_OUTPUT_ERROR;
    }

    if (report->active_backup[0] != '\0' &&
        printf("Active backup:     %s\n", report->active_backup) < 0)
    {
        return COMMAND_OUTPUT_ERROR;
    }
    if (report->persistent_backup[0] != '\0' &&
        printf("Persistent backup: %s\n", report->persistent_backup) < 0)
    {
        return COMMAND_OUTPUT_ERROR;
    }
    if (report->mode == ICON_MUTATION_DRYRUN &&
        report->status == ICON_MUTATION_SUCCESS &&
        (report->kind == ICON_MUTATION_DELETEICON &&
         report->active_state == ICON_CLONE_TARGET_NOT_PRESENT &&
         report->persistent_state == ICON_CLONE_TARGET_NOT_PRESENT
             ? printf("\nAction: No dedicated icon is present; no change is necessary.\n") < 0
             : printf("\nAction: Would update the %s.\n",
                      report->kind == ICON_MUTATION_SETICON
                          ? "default icon"
                          : report->kind == ICON_MUTATION_SETTOOL
                              ? "Default Tool"
                              : report->kind == ICON_MUTATION_DELETEICON
                                  ? "dedicated icon" : "ToolTypes") < 0))
    {
        return COMMAND_OUTPUT_ERROR;
    }
    if (report->mode == ICON_MUTATION_DRYRUN &&
        printf("No icon files or Default Tools changed.\n") < 0)
    {
        return COMMAND_OUTPUT_ERROR;
    }
    if (report->mode == ICON_MUTATION_APPLY &&
        report->status == ICON_MUTATION_SUCCESS &&
        printf("\nResults\n"
               "  Active (ENV:):        Updated and verified\n"
               "  Persistent (ENVARC:): Not changed\n\n"
               "This active change may be lost after a restart.\n") < 0)
    {
        return COMMAND_OUTPUT_ERROR;
    }
    if (report->mode == ICON_MUTATION_SAVE &&
        report->status == ICON_MUTATION_PARTIAL)
    {
        int persistent_rolled_back =
            report->persistent_transaction.state ==
                ICON_MUTATION_TRANSACTION_FAILED_ROLLED_BACK;
        int persistent_recovery_failed =
            report->persistent_transaction.state ==
                ICON_MUTATION_TRANSACTION_FAILED_ROLLBACK;
        if (printf("\nResults\n"
                   "  Persistent (ENVARC:): %s\n"
                   "  Active (ENV:):        %s\n",
                   persistent_rolled_back ? "Restored after rollback"
                       : persistent_recovery_failed
                           ? "Rollback incomplete"
                           : "Saved and verified",
                   report->kind == ICON_MUTATION_DELETEICON
                       ? "Deletion failed" : "Update failed") < 0)
        {
            return COMMAND_OUTPUT_ERROR;
        }
        if (report->kind != ICON_MUTATION_DELETEICON &&
            report->active_backup[0] != '\0' &&
            printf("\nRestore the active icon from the reported backup, or rerun SAVE "
                   "after fixing the active destination.\n") < 0)
        {
            return COMMAND_OUTPUT_ERROR;
        }
    }
    if (report->mode == ICON_MUTATION_SAVE &&
        report->status == ICON_MUTATION_SUCCESS &&
        printf("\nResults\n"
               "  Persistent (ENVARC:): Saved and verified\n"
               "  Active (ENV:):        Updated and verified\n") < 0)
    {
        return COMMAND_OUTPUT_ERROR;
    }
    if (report->program_missing)
    {
        fprintf(stderr,
                "DefIconsCLI: Warning: The Default Tool path does not currently resolve to a file: %s.\n",
                report->resulting_default_tool);
    }
    if (report->status != ICON_MUTATION_SUCCESS ||
        mutation_transaction_has_warning(&report->active_transaction) ||
        mutation_transaction_has_warning(&report->persistent_transaction))
    {
        if (!print_mutation_transaction("Persistent",
                                        &report->persistent_transaction) ||
            !print_mutation_transaction("Active",
                                        &report->active_transaction))
        {
            return COMMAND_OUTPUT_ERROR;
        }
    }
    if (report->status != ICON_MUTATION_SUCCESS)
    {
        if (report->reason == ICON_CLONE_REASON_EXISTING_ICON)
        {
            fprintf(stderr,
                    "DefIconsCLI: Error: %s refused: Type '%s' already "
                    "has a dedicated icon.\n"
                    "Specify REPLACE to modify the existing icon.\n"
                    "No changes were made.\n",
                    operation, report->type_name);
        }
        else
        {
            fprintf(stderr, "DefIconsCLI: Error: %s failed.\n", operation);
        }
        if (report->reason != ICON_CLONE_REASON_NONE)
        {
            fprintf(stderr, "  Reason: %s.\n",
                    icon_clone_reason_name(report->reason));
        }
        if (report->error_code != 0)
        {
            deficons_diagnostic_dos_error(report->error_code);
        }
    }
    if (fflush(stdout) != 0 || ferror(stdout))
    {
        return COMMAND_OUTPUT_ERROR;
    }
    if (report->status != ICON_MUTATION_SUCCESS)
    {
        return COMMAND_RESOLUTION_ERROR;
    }
    return mutation_transaction_has_warning(&report->active_transaction) ||
           mutation_transaction_has_warning(&report->persistent_transaction)
        ? COMMAND_WARNINGS : COMMAND_SUCCESS;
}
