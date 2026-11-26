#include "commands.h"

#include <stdio.h>
#include <string.h>

#define DEFICONS_CLI_VERSION "0.8.0"

typedef struct CheckOutputContext {
    int failed;
    int findings_printed;
    int verbose;
} CheckOutputContext;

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
    if (printf("  %s TYPE=%s\n"
               "    Source: %s\n"
               "    Path: %s\n"
               "    %s",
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
        printf(" (DOS error %ld)", finding->error_code) < 0)
    {
        output->failed = 1;
        return;
    }
    if (putchar('\n') == EOF)
    {
        output->failed = 1;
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
               "  Structure:             OK (production parser)\n"
               "  Recognition types:    %lu\n"
               "  Hierarchy:             OK (production parser)\n\n",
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
        return printf("  Available:     No (DOS error %ld)\n",
                      icon->error_code) >= 0;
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
            return "OK";
        case DEFICONS_TEST_MISSING:
            return "MISSING FILE";
        case DEFICONS_TEST_NOT_FILE:
            return "NOT A FILE";
        case DEFICONS_TEST_UNSUPPORTED_LIBRARY:
            return "UNSUPPORTED ICON.LIBRARY";
        case DEFICONS_TEST_UNSUPPORTED_PROVIDER:
            return "UNSUPPORTED IDENTIFICATION PROVIDER";
        case DEFICONS_TEST_OUT_OF_MEMORY:
            return "OUT OF MEMORY";
        case DEFICONS_TEST_IDENTIFICATION_FAILED:
        default:
            return "IDENTIFICATION FAILED";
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

    if (printf("DefIconsCLI %s - Native identification test\n\n"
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
                   ? "available" : "unavailable",
               report->identified_type[0] != '\0'
                   ? report->identified_type : "(none)",
               found_type ? parent : "(not in parsed database)",
               found_type ? root : "(not in parsed database)",
               report->real_info_present ? "YES" : "NO",
               database_source) < 0)
    {
        return COMMAND_OUTPUT_ERROR;
    }
    if (report->status != DEFICONS_TEST_IDENTIFIED)
    {
        if (report->file_error_code != 0 &&
            printf("DOS error:         %ld\n",
                   report->file_error_code) < 0)
        {
            return COMMAND_OUTPUT_ERROR;
        }
        if (report->identification_error_code != 0 &&
            printf("Identification error: %ld\n",
                   report->identification_error_code) < 0)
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
               "  Provenance: filesystem/hierarchy inference only; "
               "not the runtime icon source.\n") < 0 ||
        !print_test_resolution("Active ENV:Sys", active_resolution) ||
        !print_test_resolution("Persistent ENVARC:Sys",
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
        ? "PERSISTENT FALLBACK"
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

    if (printf("%s: %s\n", label,
               icon_status_name(resolution->status)) < 0 ||
        printf("  Source: %s\n", source) < 0 ||
        printf("  Logical path: %s\n", resolution->logical_path[0] != '\0'
                   ? resolution->logical_path
                   : "(none)") < 0 ||
        printf("  Physical path: %s\n", path) < 0 ||
        printf("  Physical scope: %s\n",
               icon_scope_name(resolution->source_scope)) < 0)
    {
        return 0;
    }
    if (resolution->used_fallback &&
        printf("  Data source: SYS:Prefs/Env-Archive fallback\n") < 0)
    {
        return 0;
    }

    if (resolution->status == ICON_STATUS_ERROR)
    {
        if (printf("  Error: DOS error %ld\n",
                   resolution->error_code) < 0)
        {
            return 0;
        }
    }
    else if (resolution->status != ICON_STATUS_MISSING)
    {
        if (printf("  Icon type: %d\n", resolution->icon_type) < 0 ||
            printf("  Default Tool: %s\n",
                   default_tool_text(resolution->default_tool)) < 0)
        {
            return 0;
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

    if (printf("%s data=%s %s source=%s logical=%s physical=%s tool=%s",
               icon_scope_name(resolution->scope),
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
    if (resolution->status == ICON_STATUS_ERROR &&
        printf(" dos-error=%ld", resolution->error_code) < 0)
    {
        return 0;
    }
    return 1;
}

static int print_icon_list_header(const char *database_source)
{
    return printf("DefIconsCLI %s\n"
                  "Database: %s\n"
                  "Resolution: filesystem-derived; not the live Workbench cache\n"
                  "Inventory: PERSISTENT=ENVARC:Sys; ENV: is not probed\n"
                  "Active metadata can be inspected with INFO TYPE=<name>.\n\n",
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
        if (printf("DefIconsCLI %s\nSource: %s\n\n",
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
            printf(" | ACTIVE=NOT INSPECTED\n") < 0)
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

    if (printf("DefIconsCLI %s\n"
               "Database: %s\n"
               "Scope: PERSISTENT (ENVARC:Sys; filesystem-derived)\n"
               "Types without a verified direct persistent icon:\n\n",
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

    if (printf("\nTotal without verified direct persistent icons: %lu\n",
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

    if (printf("DefIconsCLI %s\n\n"
               "Database:       %s\n"
               "Type:           %s\n"
               "Parent:         %s\n"
               "Generation:     %u\n"
               "Has children:   %s\n\n"
               "Resolution basis: filesystem-derived; not the live Workbench cache\n\n",
               DEFICONS_CLI_VERSION, database_source, type->type_name, parent_name,
               type->generation,
               type->has_children ? "Yes" : "No") < 0 ||
        !print_resolution_line("ACTIVE icon status", &active) ||
        printf("  Scope: ACTIVE (%s)\n\n",
               icon_scope_directory(ICON_SCOPE_ACTIVE)) < 0 ||
        !print_resolution_line("PERSISTENT icon status", &persistent) ||
        printf("  Scope: PERSISTENT (%s)\n\n",
               icon_scope_directory(ICON_SCOPE_PERSISTENT)) < 0 ||
        printf("Active/persistent association: %s\n",
               comparison > 0
                   ? "SAME"
                   : (comparison == 0
                          ? "DIFFERENT"
                          : "NOT COMPARABLE")) < 0 ||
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
                       "DefIconsCLI: %s.\nDestination: %s\nNo changes made.\n",
                       icon_clone_reason_name(report->reason),
                       destination) >= 0;
    }
    if (report->error_code != 0)
    {
        return fprintf(stderr,
                       "DefIconsCLI: %s (DOS error %ld).\n",
                       icon_clone_reason_name(report->reason),
                       report->error_code) >= 0;
    }
    if (report->active_error != 0 || report->persistent_error != 0)
    {
        long error_code = report->active_error != 0
            ? report->active_error
            : report->persistent_error;
        return fprintf(stderr,
                       "DefIconsCLI: %s (DOS error %ld).\n",
                       icon_clone_reason_name(report->reason),
                       error_code) >= 0;
    }
    if (report->status == ICON_CLONE_REFUSED ||
        (report->active_state != ICON_CLONE_TARGET_CREATED &&
         report->persistent_state != ICON_CLONE_TARGET_CREATED))
    {
        return fprintf(stderr, "DefIconsCLI: %s.\nNo changes made.\n",
                       icon_clone_reason_name(report->reason)) >= 0;
    }
    return fprintf(stderr, "DefIconsCLI: %s.\n",
                   icon_clone_reason_name(report->reason)) >= 0;
}

int command_cloneicon(const IconCloneReport *report,
                      const char *database_source)
{
    if (report == NULL ||
        printf("DefIconsCLI %s\n\n"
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
               report != NULL
                   ? icon_clone_status_name(report->status) : "(none)",
               report != NULL && report->source_type[0] != '\0'
                   ? report->source_type : "(none)",
               report != NULL && report->source_path[0] != '\0'
                   ? report->source_path : "(none)",
               report != NULL && report->source_validated
                   ? "VALID" : "NOT VALIDATED",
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
            if (printf("Action:          Would create a dedicated icon\n"
                       "No changes made.\n") < 0)
            {
                return COMMAND_OUTPUT_ERROR;
            }
        }
        else if (report->mode == ICON_CLONE_APPLY)
        {
            if (printf("Action:          Created for this session only\n"
                       "The active icon may be lost after a restart.\n") < 0)
            {
                return COMMAND_OUTPUT_ERROR;
            }
        }
        else if (printf("Action:          Saved and activated\n") < 0)
        {
            return COMMAND_OUTPUT_ERROR;
        }
    }
    else if (report->status == ICON_CLONE_PARTIAL)
    {
        if (report->persistent_state == ICON_CLONE_TARGET_CREATED)
        {
            if (printf("Action:          Persistent copy committed; active update did not complete\n"
                       "The archived icon remains in place.\n") < 0)
            {
                return COMMAND_OUTPUT_ERROR;
            }
        }
        else
        {
            if (printf("Action:          Active copy committed but the operation did not complete cleanly\n") < 0)
            {
                return COMMAND_OUTPUT_ERROR;
            }
        }
        if (fflush(stdout) != 0 || ferror(stdout))
        {
            return COMMAND_OUTPUT_ERROR;
        }
    }
    else if (printf("Action:          Refused or failed; no existing icon was overwritten\n") < 0)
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

int command_icon_mutation(const IconMutationReport *report,
                          const char *database_source)
{
    const char *operation;
    const char *policy;

    if (report == NULL)
    {
        return COMMAND_OUTPUT_ERROR;
    }
    operation = report->kind == ICON_MUTATION_SETICON
        ? "SETICON" : "SETTOOL";
    policy = report->kind == ICON_MUTATION_SETTOOL
        ? "CHANGE DEFAULT TOOL"
        : (report->policy == ICON_MUTATION_USE_SOURCE
               ? "USESOURCE" : "PRESERVETOOL");

    if (printf("DefIconsCLI %s\n\n"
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
               DEFICONS_CLI_VERSION, database_source, operation,
               report->type_name, mutation_mode_name(report->mode),
               icon_mutation_status_name(report->status),
               report->source_path[0] != '\0'
                   ? report->source_path : "(none)",
               report->effective_source_type[0] != '\0'
                   ? report->effective_source_type : "(none)",
               report->resulting_default_tool[0] != '\0'
                   ? report->resulting_default_tool : "(not set)",
               report->persistent_default_tool[0] != '\0'
                   ? report->persistent_default_tool
                   : (report->mode == ICON_MUTATION_APPLY
                          ? "(unchanged)" : "(not set)"),
               policy,
               report->active_destination,
               icon_clone_target_state_name(report->active_state),
               report->persistent_destination,
               icon_clone_target_state_name(report->persistent_state)) < 0)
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
        printf("No changes made.\n") < 0)
    {
        return COMMAND_OUTPUT_ERROR;
    }
    if (report->mode == ICON_MUTATION_APPLY &&
        report->status == ICON_MUTATION_SUCCESS &&
        printf("Only the active ENV: icon is changed.\n") < 0)
    {
        return COMMAND_OUTPUT_ERROR;
    }
    if (report->mode == ICON_MUTATION_SAVE &&
        report->status == ICON_MUTATION_PARTIAL &&
        printf("Persistent result is retained; active activation failed.\n"
               "Restore from the reported backup, or rerun SAVE after fixing the active destination.\n") < 0)
    {
        return COMMAND_OUTPUT_ERROR;
    }
    if (report->mode == ICON_MUTATION_SAVE &&
        report->status == ICON_MUTATION_SUCCESS &&
        printf("Persistent and active results verified.\n") < 0)
    {
        return COMMAND_OUTPUT_ERROR;
    }
    if (report->program_missing)
    {
        fprintf(stderr,
                "DefIconsCLI: warning: Default Tool path does not currently resolve to a file: %s\n",
                report->resulting_default_tool);
    }
    if (report->status != ICON_MUTATION_SUCCESS)
    {
        fprintf(stderr, "DefIconsCLI: %s failed", operation);
        if (report->reason != ICON_CLONE_REASON_NONE)
        {
            fprintf(stderr, ": %s",
                    icon_clone_reason_name(report->reason));
        }
        if (report->error_code != 0)
        {
            fprintf(stderr, " (DOS error %ld)", report->error_code);
        }
        fprintf(stderr, ".\n");
    }
    if (fflush(stdout) != 0 || ferror(stdout))
    {
        return COMMAND_OUTPUT_ERROR;
    }
    return report->status == ICON_MUTATION_SUCCESS
        ? COMMAND_SUCCESS : COMMAND_RESOLUTION_ERROR;
}
