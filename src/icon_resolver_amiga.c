#include "icon_resolver_amiga.h"

#include "deficons_diagnostics.h"

#include <dos/dos.h>
#include <exec/libraries.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/icon.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <workbench/icon.h>

#define ICON_SCOPE_PREFIX_SIZE 64

struct Library *IconBase;

typedef struct IconProbeContext {
    struct Library *icon_library;
    int scope_checked[2];
    int scope_ready[2];
    int scope_fallback[2];
    IconScope source_scope[2];
    long scope_error[2];
    char search_prefix[2][ICON_SCOPE_PREFIX_SIZE];
} IconProbeContext;

static IconProbeContext probe_context;

static void report_probe_failure(const char *path, long error_code)
{
    if (error_code == ERROR_OBJECT_NOT_FOUND ||
        error_code == ERROR_DIR_NOT_FOUND)
    {
        return;
    }
    deficons_diagnostic_printf(
            "DefIconsCLI: Warning: Cannot inspect the default icon location.\n"
            "  Path: %s\n",
            path);
    deficons_diagnostic_dos_error(error_code);
}

static const char *primary_scope_root(IconScope scope)
{
    return scope == ICON_SCOPE_ACTIVE ? "ENV:Sys" : "ENVARC:Sys";
}

static const char *primary_scope_prefix(IconScope scope)
{
    return scope == ICON_SCOPE_ACTIVE ? "ENV:Sys/" : "ENVARC:Sys/";
}

int icon_resolver_open_library(void)
{
    memset(&probe_context, 0, sizeof(probe_context));
    IconBase = OpenLibrary((STRPTR)"icon.library", 0);
    probe_context.icon_library = IconBase;
    return IconBase != NULL;
}

void icon_resolver_close_library(void)
{
    if (IconBase != NULL)
    {
        CloseLibrary(IconBase);
        IconBase = NULL;
    }
    memset(&probe_context, 0, sizeof(probe_context));
}

unsigned int icon_resolver_library_version(void)
{
    return IconBase != NULL ? (unsigned int)IconBase->lib_Version : 0;
}

void *icon_resolver_library_context(void)
{
    return &probe_context;
}

static int copy_with_trailing_slash(const char *source,
                                    char *destination,
                                    size_t destination_size)
{
    size_t source_size = strlen(source);

    if (source_size + 2 > destination_size)
    {
        return 0;
    }
    memcpy(destination, source, source_size);
    if (source_size == 0 || source[source_size - 1] != '/')
    {
        destination[source_size++] = '/';
    }
    destination[source_size] = '\0';
    return 1;
}

static int inspect_root(const char *root,
                        char *physical_root,
                        size_t physical_root_size,
                        long *error_code_out,
                        const char **operation_out)
{
    BPTR lock;
    char path[DEFICONS_ICON_PATH_MAX];

    lock = Lock((STRPTR)root, ACCESS_READ);
    if (lock == 0)
    {
        *error_code_out = (long)IoErr();
        *operation_out = "Lock";
        return 0;
    }
    if (!NameFromLock(lock, (STRPTR)path, (LONG)sizeof(path)))
    {
        *error_code_out = (long)IoErr();
        *operation_out = "NameFromLock";
        UnLock(lock);
        return 0;
    }
    UnLock(lock);

    if (!copy_with_trailing_slash(path, physical_root,
                                  physical_root_size))
    {
        *error_code_out = (long)ERROR_LINE_TOO_LONG;
        *operation_out = "path construction";
        return 0;
    }
    *error_code_out = 0;
    return 1;
}

static int prepare_scope(IconProbeContext *context, IconScope scope)
{
    static const char *persistent_root = "SYS:Prefs/Env-Archive/Sys";
    static const char *persistent_prefix =
        "SYS:Prefs/Env-Archive/Sys/";
    char physical_root[DEFICONS_ICON_PATH_MAX];
    long primary_error = 0;
    long fallback_error = 0;
    const char *primary_operation = NULL;
    const char *fallback_operation = NULL;
    int physical_scope;
    size_t scope_index = (size_t)scope;

    if (context->scope_checked[scope_index])
    {
        return context->scope_ready[scope_index];
    }
    context->scope_checked[scope_index] = 1;
    context->source_scope[scope_index] = scope;

    if (inspect_root(primary_scope_root(scope), physical_root,
                     sizeof(physical_root), &primary_error,
                     &primary_operation))
    {
        physical_scope = icon_resolver_path_matches_scope(
            physical_root, scope);
        if (physical_scope == 1)
        {
            if (!copy_with_trailing_slash(primary_scope_prefix(scope),
                                          context->search_prefix[scope_index],
                                          sizeof(context->search_prefix[scope_index])))
            {
                context->scope_error[scope_index] =
                    (long)ERROR_LINE_TOO_LONG;
                return 0;
            }
            context->scope_ready[scope_index] = 1;
            return 1;
        }
    }

    context->scope_fallback[scope_index] = 1;
    if (primary_operation != NULL)
    {
        report_probe_failure(primary_scope_root(scope), primary_error);
    }
    if (!inspect_root(persistent_root, physical_root,
                      sizeof(physical_root), &fallback_error,
                      &fallback_operation))
    {
        report_probe_failure(persistent_root, fallback_error);
        context->scope_error[scope_index] =
            fallback_error != 0 ? fallback_error : primary_error;
        if (context->scope_error[scope_index] == 0)
        {
            context->scope_error[scope_index] =
                (long)ERROR_OBJECT_NOT_FOUND;
        }
        return 0;
    }

    physical_scope = icon_resolver_path_matches_scope(
        physical_root, ICON_SCOPE_PERSISTENT);
    if (physical_scope != 1)
    {
        context->scope_error[scope_index] =
            (long)ERROR_OBJECT_NOT_FOUND;
        return 0;
    }

    if (!copy_with_trailing_slash(persistent_prefix,
                                  context->search_prefix[scope_index],
                                  sizeof(context->search_prefix[scope_index])))
    {
        context->scope_error[scope_index] = (long)ERROR_LINE_TOO_LONG;
        return 0;
    }
    context->source_scope[scope_index] = ICON_SCOPE_PERSISTENT;
    context->scope_ready[scope_index] = 1;
    context->scope_fallback[scope_index] = 1;
    return 1;
}

static int append_info_suffix(const char *base_path,
                              char *file_path,
                              size_t file_path_size)
{
    size_t base_size = strlen(base_path);

    if (base_size + 6 > file_path_size)
    {
        return 0;
    }
    memcpy(file_path, base_path, base_size);
    memcpy(file_path + base_size, ".info", 6);
    return 1;
}

static int make_candidate_path(const char *prefix,
                               const char *requested_path,
                               char *candidate_path,
                               size_t candidate_path_size)
{
    const char *file_name = strrchr(requested_path, '/');
    size_t prefix_size = strlen(prefix);
    size_t file_size;

    if (file_name == NULL)
    {
        return 0;
    }
    file_name++;
    if (strncmp(file_name, "def_", 4) != 0)
    {
        return 0;
    }
    file_size = strlen(file_name);
    if (prefix_size + file_size + 1 > candidate_path_size)
    {
        return 0;
    }
    memcpy(candidate_path, prefix, prefix_size);
    memcpy(candidate_path + prefix_size, file_name, file_size + 1);
    return 1;
}

static int remove_info_suffix(char *path)
{
    size_t length = strlen(path);

    if (length < 5 ||
        !icon_resolver_name_equal(path + length - 5, ".info"))
    {
        return 0;
    }
    path[length - 5] = '\0';
    return 1;
}

static int inspect_tooltypes(const struct DiskObject *disk_object,
                             char ***copy_out,
                             size_t *count_out,
                             size_t *empty_count_out)
{
    STRPTR *tooltype;
    size_t count = 0;
    size_t empty_count = 0;
    int graphical_payload = 0;
    char **copy = NULL;
    size_t index;

    tooltype = disk_object->do_ToolTypes;
    while (tooltype != NULL && *tooltype != NULL &&
           count < DEFICONS_ICON_TOOLTYPE_ENTRY_MAX)
    {
        size_t length = 0;

        while (length <= DEFICONS_ICON_TOOLTYPE_TEXT_MAX &&
               (*tooltype)[length] != '\0')
        {
            length++;
        }
        if (length > DEFICONS_ICON_TOOLTYPE_TEXT_MAX)
        {
            return 0;
        }
        if (length == 0)
        {
            empty_count++;
        }
        if (length >= 4 &&
            ((*tooltype)[0] == 'I') &&
            ((*tooltype)[1] == 'M') &&
            (*tooltype)[2] >= '1' && (*tooltype)[2] <= '8' &&
            (*tooltype)[3] == '=')
        {
            graphical_payload = 1;
        }
        count++;
        tooltype++;
    }
    if (tooltype != NULL && *tooltype != NULL)
    {
        return 0;
    }
    copy = (char **)calloc(count + 1, sizeof(char *));
    if (copy == NULL && count != 0)
    {
        return 0;
    }
    tooltype = disk_object->do_ToolTypes;
    for (index = 0; index < count; index++)
    {
        size_t size = strlen(tooltype[index]) + 1;
        copy[index] = (char *)malloc(size);
        if (copy[index] == NULL)
        {
            icon_tooltype_free(copy);
            return 0;
        }
        memcpy(copy[index], tooltype[index], size);
    }
    *count_out = count;
    *empty_count_out = graphical_payload ? 0 : empty_count;
    *copy_out = copy;
    return 1;
}

IconProbeStatus icon_resolver_probe_amiga(const char *icon_path_without_info,
                                          int *icon_type_out,
                                          IconScope *source_scope_out,
                                          int *used_fallback_out,
                                          char **resolved_path_out,
                                          char **default_tool_out,
                                          char ***tooltypes_out,
                                          size_t *tooltype_count_out,
                                          size_t *empty_tooltype_count_out,
                                          int *tooltypes_readable_out,
                                          long *error_code_out,
                                          void *context_pointer)
{
    IconProbeContext *context = (IconProbeContext *)context_pointer;
    IconScope requested_scope;
    IconScope source_scope;
    char candidate_path[DEFICONS_ICON_PATH_MAX];
    char file_path[DEFICONS_ICON_PATH_MAX];
    char physical_path[DEFICONS_ICON_PATH_MAX];
    char icon_load_path[DEFICONS_ICON_PATH_MAX];
    BPTR file;
    BPTR file_lock;
    struct DiskObject *disk_object;
    char *path_copy;
    char *tool_copy = NULL;
    char **tooltypes_copy = NULL;
    long error_code;
    int scope_match;

    *icon_type_out = 0;
    *source_scope_out = ICON_SCOPE_ACTIVE;
    *used_fallback_out = 0;
    *resolved_path_out = NULL;
    *default_tool_out = NULL;
    *tooltypes_out = NULL;
    *tooltype_count_out = 0;
    *empty_tooltype_count_out = 0;
    *tooltypes_readable_out = 0;
    *error_code_out = 0;

    if (IconBase == NULL || context != &probe_context ||
        context->icon_library != IconBase)
    {
        return ICON_PROBE_ERROR;
    }
    if (icon_resolver_path_matches_scope(
            icon_path_without_info, ICON_SCOPE_ACTIVE) == 1)
    {
        requested_scope = ICON_SCOPE_ACTIVE;
    }
    else if (icon_resolver_path_matches_scope(
                 icon_path_without_info, ICON_SCOPE_PERSISTENT) == 1)
    {
        requested_scope = ICON_SCOPE_PERSISTENT;
    }
    else
    {
        return ICON_PROBE_ERROR;
    }

    if (!prepare_scope(context, requested_scope))
    {
        *source_scope_out = context->source_scope[requested_scope];
        *used_fallback_out = context->scope_fallback[requested_scope];
        *error_code_out = context->scope_error[requested_scope];
        return ICON_PROBE_ERROR;
    }
    source_scope = context->source_scope[requested_scope];
    *source_scope_out = source_scope;
    *used_fallback_out = context->scope_fallback[requested_scope];

    if (!make_candidate_path(context->search_prefix[requested_scope],
                             icon_path_without_info, candidate_path,
                             sizeof(candidate_path)) ||
        !append_info_suffix(candidate_path, file_path, sizeof(file_path)))
    {
        return ICON_PROBE_ERROR;
    }

    file = Open((STRPTR)file_path, MODE_OLDFILE);
    if (file == 0)
    {
        error_code = IoErr();
        *error_code_out = (long)error_code;
        if (error_code == ERROR_OBJECT_NOT_FOUND ||
            error_code == ERROR_DIR_NOT_FOUND)
        {
            return ICON_PROBE_MISSING;
        }
        report_probe_failure(file_path, (long)error_code);
        return ICON_PROBE_ERROR;
    }
    Close(file);

    file_lock = Lock((STRPTR)file_path, ACCESS_READ);
    if (file_lock == 0)
    {
        *error_code_out = (long)IoErr();
        report_probe_failure(file_path, *error_code_out);
        return ICON_PROBE_ERROR;
    }
    if (!NameFromLock(file_lock, (STRPTR)physical_path,
                      (LONG)sizeof(physical_path)))
    {
        *error_code_out = (long)IoErr();
        report_probe_failure(file_path, *error_code_out);
        UnLock(file_lock);
        return ICON_PROBE_ERROR;
    }
    UnLock(file_lock);

    scope_match = icon_resolver_path_matches_scope(physical_path,
                                                    source_scope);
    if (scope_match == 0)
    {
        if (requested_scope == ICON_SCOPE_ACTIVE &&
            source_scope == ICON_SCOPE_ACTIVE &&
            icon_resolver_path_matches_scope(
                physical_path, ICON_SCOPE_PERSISTENT) == 1)
        {
            source_scope = ICON_SCOPE_PERSISTENT;
            *source_scope_out = source_scope;
        }
        else
        {
            return ICON_PROBE_MISSING;
        }
    }
    if (scope_match < 0)
    {
        *error_code_out = (long)ERROR_OBJECT_NOT_FOUND;
        return ICON_PROBE_ERROR;
    }

    if (strlen(physical_path) >= sizeof(icon_load_path))
    {
        *error_code_out = (long)ERROR_LINE_TOO_LONG;
        return ICON_PROBE_ERROR;
    }
    strcpy(icon_load_path, physical_path);
    if (!remove_info_suffix(icon_load_path))
    {
        *error_code_out = (long)ERROR_OBJECT_WRONG_TYPE;
        return ICON_PROBE_ERROR;
    }

    disk_object = GetDiskObject((STRPTR)icon_load_path);
    if (disk_object == NULL)
    {
        *error_code_out = (long)IoErr();
        report_probe_failure(icon_load_path, *error_code_out);
        return ICON_PROBE_ERROR;
    }

    path_copy = (char *)malloc(strlen(physical_path) + 1);
    if (path_copy == NULL)
    {
        FreeDiskObject(disk_object);
        return ICON_PROBE_OUT_OF_MEMORY;
    }
    strcpy(path_copy, physical_path);

    if (disk_object->do_DefaultTool != NULL &&
        disk_object->do_DefaultTool[0] != '\0')
    {
        size_t tool_size = strlen(disk_object->do_DefaultTool) + 1;
        tool_copy = (char *)malloc(tool_size);
        if (tool_copy == NULL)
        {
            FreeDiskObject(disk_object);
            free(path_copy);
            return ICON_PROBE_OUT_OF_MEMORY;
        }
        memcpy(tool_copy, disk_object->do_DefaultTool, tool_size);
    }

    *icon_type_out = (int)disk_object->do_Type;
    *tooltypes_readable_out = inspect_tooltypes(
        disk_object, &tooltypes_copy, tooltype_count_out,
        empty_tooltype_count_out);
    *tooltypes_out = tooltypes_copy;
    *resolved_path_out = path_copy;
    *default_tool_out = tool_copy;
    FreeDiskObject(disk_object);
    return ICON_PROBE_FOUND;
}
