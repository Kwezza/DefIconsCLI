#include "commands.h"

#include <stdio.h>
#include <string.h>

#define DEFICONS_CLI_VERSION "0.2.1"

static const char *default_tool_text(const char *default_tool)
{
    return default_tool != NULL ? default_tool : "(not set)";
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
