#include "icon_clone_amiga.h"
#include "icon_mutation.h"
#include "icon_resolver_amiga.h"

#include <dos/dos.h>
#include <proto/dos.h>
#include <proto/icon.h>
#include <stdio.h>
#include <string.h>
#include <workbench/icon.h>

void icon_clone_amiga_trace_phase(const char *phase);

static const char *state_name(IconCloneTargetState state)
{
    switch (state)
    {
        case ICON_CLONE_TARGET_UNKNOWN: return "UNKNOWN";
        case ICON_CLONE_TARGET_NOT_PRESENT: return "MISSING";
        case ICON_CLONE_TARGET_PRESENT: return "PRESENT";
        case ICON_CLONE_TARGET_CREATED: return "CREATED";
        case ICON_CLONE_TARGET_ERROR: return "ERROR";
        default: return "INVALID";
    }
}

static const char *icon_tool(const char *info_path,
                             char *tool, size_t tool_size,
                             long *error_out)
{
    char base[DEFICONS_ICON_PATH_MAX];
    struct DiskObject *object;
    size_t length = strlen(info_path);

    if (length <= 5 || length >= sizeof(base))
    {
        *error_out = ERROR_INVALID_COMPONENT_NAME;
        return NULL;
    }
    memcpy(base, info_path, length - 5);
    base[length - 5] = '\0';
    object = GetDiskObject((STRPTR)base);
    if (object == NULL)
    {
        *error_out = (long)IoErr();
        return NULL;
    }
    if (object->do_DefaultTool == NULL)
    {
        tool[0] = '\0';
    }
    else
    {
        size_t tool_length = strlen((const char *)object->do_DefaultTool);
        if (tool_length >= tool_size)
        {
            FreeDiskObject(object);
            *error_out = ERROR_LINE_TOO_LONG;
            return NULL;
        }
        memcpy(tool, object->do_DefaultTool, tool_length + 1);
    }
    FreeDiskObject(object);
    *error_out = 0;
    return tool;
}

static void print_icon(const char *label, const char *info_path)
{
    char tool[DEFICONS_ICON_PATH_MAX];
    long error = 0;
    const char *result = icon_tool(info_path, tool, sizeof(tool), &error);

    if (result == NULL)
    {
        printf("%s=MISSING DOS=%ld\n", label, error);
    }
    else
    {
        printf("%s=OK TOOL=%s\n", label, tool[0] != '\0' ? tool : "<unset>");
    }
}

static IconMutationMode parse_mode(const char *text)
{
    if (strcmp(text, "APPLY") == 0)
    {
        return ICON_MUTATION_APPLY;
    }
    if (strcmp(text, "SAVE") == 0)
    {
        return ICON_MUTATION_SAVE;
    }
    return ICON_MUTATION_DRYRUN;
}

int main(int argument_count, char **arguments)
{
    static DeficonType types[1];
    static IconResolver resolver;
    IconMutationRoots roots;
    IconMutationRequest request;
    IconMutationReport report;
    IconMutationStatus status;
    char active_path[DEFICONS_ICON_PATH_MAX];
    char persistent_path[DEFICONS_ICON_PATH_MAX];

    if (argument_count != 7 || !icon_resolver_open_library())
    {
        fprintf(stderr,
                "Usage: SaveMatrixProbe CASE MODE REPLACE source.info active-root persistent-root\n");
        return RETURN_ERROR;
    }

    memset(types, 0, sizeof(types));
    strcpy(types[0].type_name, "probe");
    types[0].parent_index = -1;
    memset(&resolver, 0, sizeof(resolver));
    memset(&request, 0, sizeof(request));
    request.kind = ICON_MUTATION_SETICON;
    request.mode = parse_mode(arguments[2]);
    request.policy = ICON_MUTATION_USE_SOURCE;
    request.type_name = "probe";
    request.icon_path = arguments[4];
    request.replace = strcmp(arguments[3], "REPLACE") == 0;
    roots.active = arguments[5];
    roots.persistent = arguments[6];

    sprintf(active_path, "%s/def_probe.info", roots.active);
    sprintf(persistent_path, "%s/def_probe.info", roots.persistent);
    printf("CASE=%s MODE=%s REPLACE=%d\n", arguments[1], arguments[2],
           request.replace);
    print_icon("INITIAL_PERSISTENT", persistent_path);
    if (strcmp(arguments[1], "S02") != 0)
    {
        print_icon("INITIAL_ACTIVE", active_path);
    }
    else
    {
        printf("INITIAL_ACTIVE=NOT_PROBED_FOR_S02\n");
    }

    icon_clone_amiga_trace_phase(arguments[1]);
    status = icon_mutation_run(
        &resolver, types, 1, 0, &request, &roots,
        icon_clone_amiga_mutation_file_ops(), NULL, &report);
    printf("MUTATION_STATUS=%s DOS=%ld PERSISTENT_DOS=%ld ACTIVE_DOS=%ld "
           "PERSISTENT_STATE=%s ACTIVE_STATE=%s\n",
           icon_mutation_status_name(status), report.error_code,
           report.persistent_error, report.active_error,
           state_name(report.persistent_state), state_name(report.active_state));
    printf("PERSISTENT_BACKUP=%s\n", report.persistent_backup);
    printf("ACTIVE_BACKUP=%s\n", report.active_backup);
    print_icon("FINAL_PERSISTENT", persistent_path);
    print_icon("FINAL_ACTIVE", active_path);
    icon_resolver_close_library();
    return status == ICON_MUTATION_SUCCESS ? RETURN_OK : RETURN_ERROR;
}
