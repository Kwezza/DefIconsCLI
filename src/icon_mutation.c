#include "icon_mutation.h"

#include <string.h>

typedef struct IconMutationWork {
    IconResolution active_resolution;
    IconResolution persistent_resolution;
    char active_canonical[DEFICONS_ICON_PATH_MAX];
    char persistent_canonical[DEFICONS_ICON_PATH_MAX];
    char source_canonical[DEFICONS_ICON_PATH_MAX];
    char selected_tool[DEFICONS_ICON_PATH_MAX];
    char persistent_selected_tool[DEFICONS_ICON_PATH_MAX];
} IconMutationWork;

static int append_archive_path(const char *destination,
                               char *path,
                               size_t path_size)
{
    const char *name = strrchr(destination, '/');
    static const char prefix[] =
        "SYS:Prefs/Env-Archive/Sys/";
    size_t prefix_size = sizeof(prefix) - 1;
    size_t name_size;

    if (name == NULL || name[1] == '\0')
    {
        return 0;
    }
    name++;
    name_size = strlen(name);
    if (prefix_size + name_size + 1 > path_size)
    {
        return 0;
    }
    memcpy(path, prefix, prefix_size);
    memcpy(path + prefix_size, name, name_size + 1);
    return 1;
}

int icon_mutation_library_version_supported(unsigned int version)
{
    return version >= 44;
}

static int copy_text(char *destination,
                     size_t destination_size,
                     const char *source)
{
    size_t source_size;

    if (destination == NULL || destination_size == 0 || source == NULL)
    {
        return 0;
    }
    source_size = strlen(source);
    if (source_size >= destination_size)
    {
        return 0;
    }
    memcpy(destination, source, source_size + 1);
    return 1;
}

static int build_destination(const char *root,
                             const char *type_name,
                             char *path,
                             size_t path_size)
{
    const char *character;
    size_t root_size = strlen(root);
    size_t type_size = strlen(type_name);
    static const char prefix[] = "/def_";
    static const char suffix[] = ".info";

    for (character = type_name; *character != '\0'; character++)
    {
        if (*character == '/' || *character == '\\' || *character == ':' ||
            *character == '*' || *character == '?' || *character == '#')
        {
            return 0;
        }
    }
    if (root_size + sizeof(prefix) - 1 + type_size + sizeof(suffix) >
        path_size)
    {
        return 0;
    }
    memcpy(path, root, root_size);
    memcpy(path + root_size, prefix, sizeof(prefix) - 1);
    memcpy(path + root_size + sizeof(prefix) - 1, type_name, type_size);
    memcpy(path + root_size + sizeof(prefix) - 1 + type_size,
           suffix, sizeof(suffix));
    return 1;
}

static char ascii_upper(char character)
{
    if (character >= 'a' && character <= 'z')
    {
        return (char)(character - 'a' + 'A');
    }
    return character;
}

static int paths_equal(const char *left, const char *right)
{
    while (*left != '\0' && *right != '\0')
    {
        char left_char = *left++;
        char right_char = *right++;

        if (left_char == '\\')
        {
            left_char = '/';
        }
        if (right_char == '\\')
        {
            right_char = '/';
        }
        if (ascii_upper(left_char) != ascii_upper(right_char))
        {
            return 0;
        }
    }
    return *left == '\0' && *right == '\0';
}

static int valid_tool_path(const char *path)
{
    const unsigned char *character = (const unsigned char *)path;

    if (path == NULL || path[0] == '\0')
    {
        return 0;
    }
    while (*character != '\0')
    {
        if (*character < 32 || *character == 127 || *character == '*' ||
            *character == '?' || *character == '#')
        {
            return 0;
        }
        character++;
    }
    return 1;
}

static void set_status(IconMutationReport *report,
                       IconMutationStatus status,
                       long error_code)
{
    report->status = status;
    report->error_code = error_code;
}

static IconMutationStatus inspect_target(
    const IconMutationFileOps *file_ops,
    const char *path,
    IconCloneTargetState *state,
    long *error_code_out,
    void *context)
{
    char canonical_path[DEFICONS_ICON_PATH_MAX];
    IconClonePathStatus status;

    *error_code_out = 0;
    status = file_ops->inspect(path, canonical_path,
                               sizeof(canonical_path), error_code_out,
                               context);
    if (status == ICON_CLONE_PATH_FOUND)
    {
        *state = ICON_CLONE_TARGET_PRESENT;
        return ICON_MUTATION_SUCCESS;
    }

    if (status == ICON_CLONE_PATH_MISSING)
    {
        *state = ICON_CLONE_TARGET_NOT_PRESENT;
        return ICON_MUTATION_SUCCESS;
    }
    *state = ICON_CLONE_TARGET_ERROR;
    return status == ICON_CLONE_PATH_OUT_OF_MEMORY
        ? ICON_MUTATION_OUT_OF_MEMORY : ICON_MUTATION_ERROR;
}

static IconMutationStatus classify_pair(
    const IconMutationFileOps *file_ops,
    const char *left,
    const char *right,
    IconMutationReport *report,
    void *context)
{
    IconClonePathRelation relation;
    long error_code = 0;

    relation = file_ops->classify_paths(left, right, &error_code, context);
    if (relation == ICON_CLONE_PATH_DISTINCT)
    {
        return ICON_MUTATION_SUCCESS;
    }
    if (relation == ICON_CLONE_PATH_ALIAS)
    {
        report->reason = ICON_CLONE_REASON_ALIAS;
        set_status(report, ICON_MUTATION_REFUSED, 0);
        return report->status;
    }
    set_status(report,
               relation == ICON_CLONE_PATH_RELATION_OUT_OF_MEMORY
                   ? ICON_MUTATION_OUT_OF_MEMORY : ICON_MUTATION_ERROR,
               error_code);
    report->reason = ICON_CLONE_REASON_PATH_ERROR;
    return report->status;
}

static IconMutationStatus classify_destinations(
    const IconMutationFileOps *file_ops,
    const char *active,
    const char *persistent,
    IconMutationReport *report,
    void *context)
{
    char archive[DEFICONS_ICON_PATH_MAX];
    IconMutationStatus status;

    status = classify_pair(file_ops, active, persistent, report, context);
    if (status != ICON_MUTATION_SUCCESS)
    {
        return status;
    }
    if (!append_archive_path(active, archive, sizeof(archive)))
    {
        set_status(report, ICON_MUTATION_ERROR, 0);
        return report->status;
    }
    return classify_pair(file_ops, active, archive, report, context);
}

static IconMutationStatus resolve_icon(IconResolver *resolver,
                                       size_t type_index,
                                       IconScope scope,
                                       IconResolution *resolution,
                                       IconMutationReport *report)
{
    if (!icon_resolver_resolve(resolver, type_index, scope, resolution))
    {
        set_status(report, ICON_MUTATION_OUT_OF_MEMORY, 0);
        return report->status;
    }
    if (resolution->status == ICON_STATUS_ERROR)
    {
        set_status(report, ICON_MUTATION_ERROR, resolution->error_code);
        return report->status;
    }
    if (resolution->status == ICON_STATUS_MISSING ||
        resolution->icon_path[0] == '\0')
    {
        set_status(report, ICON_MUTATION_ERROR, 0);
        return report->status;
    }
    return ICON_MUTATION_SUCCESS;
}

static IconMutationStatus read_tool(const IconMutationFileOps *file_ops,
                                    const char *path,
                                    char *tool,
                                    size_t tool_size,
                                    long *error_code_out,
                                    void *context)
{
    IconMutationIconStatus status;

    tool[0] = '\0';
    status = file_ops->inspect_icon(path, tool, tool_size,
                                    error_code_out, context);
    if (status == ICON_MUTATION_ICON_VALID)
    {
        return ICON_MUTATION_SUCCESS;
    }
    if (status == ICON_MUTATION_ICON_OUT_OF_MEMORY)
    {
        return ICON_MUTATION_OUT_OF_MEMORY;
    }
    return ICON_MUTATION_ERROR;
}

static IconMutationInstallStatus install_icon(
    const IconMutationFileOps *file_ops,
    const char *source_path,
    const char *destination_path,
    int override_default_tool,
    const char *default_tool,
    int replace,
    char *backup_path,
    size_t backup_path_size,
    IconMutationTransaction *transaction,
    long *error_code_out,
    int active_destination,
    const char *metadata_source_path,
    const IconMutationRequest *request,
    void *context)
{
    IconMutationInstallStatus status;

    if (request->kind == ICON_MUTATION_SETICON &&
        request->policy == ICON_MUTATION_PRESERVE_TOOL &&
        file_ops->install_seticon_detailed != NULL)
    {
        status = file_ops->install_seticon_detailed(
            source_path, metadata_source_path, destination_path,
            override_default_tool, default_tool, replace,
            backup_path, backup_path_size, transaction,
            active_destination, context);
        *error_code_out = transaction->primary_error != 0
            ? transaction->primary_error : transaction->cleanup_error;
        return status;
    }
    if ((request->kind == ICON_MUTATION_SETTOOLTYPE ||
         request->kind == ICON_MUTATION_DELETETOOLTYPE) &&
        file_ops->install_tooltype_detailed != NULL)
    {
        status = file_ops->install_tooltype_detailed(
            source_path, destination_path, &request->tooltype_change,
            replace, backup_path, backup_path_size, transaction,
            active_destination, context);
        *error_code_out = transaction->primary_error != 0
            ? transaction->primary_error : transaction->cleanup_error;
        return status;
    }
    if (active_destination &&
        file_ops->install_active_icon_detailed != NULL)
    {
        status = file_ops->install_active_icon_detailed(
            source_path, destination_path, override_default_tool, default_tool,
            replace, backup_path, backup_path_size, transaction, context);
        *error_code_out = transaction->primary_error != 0
            ? transaction->primary_error : transaction->cleanup_error;
        return status;
    }
    if (file_ops->install_icon_detailed != NULL)
    {
        status = file_ops->install_icon_detailed(
            source_path, destination_path, override_default_tool, default_tool,
            replace, backup_path, backup_path_size, transaction, context);
        *error_code_out = transaction->primary_error != 0
            ? transaction->primary_error : transaction->cleanup_error;
        return status;
    }
    memset(transaction, 0, sizeof(*transaction));
    copy_text(transaction->source_path, sizeof(transaction->source_path),
              source_path);
    copy_text(transaction->destination_path,
              sizeof(transaction->destination_path), destination_path);
    status = file_ops->install_icon(
        source_path, destination_path, override_default_tool, default_tool,
        replace, backup_path, backup_path_size, error_code_out, context);
    transaction->primary_error = *error_code_out;
    transaction->state = status == ICON_MUTATION_INSTALL_SUCCESS
        ? ICON_MUTATION_TRANSACTION_SUCCESS
        : ICON_MUTATION_TRANSACTION_FAILED_WITHOUT_CHANGE;
    return status;
}

static IconMutationStatus select_preserved_tool(
    IconResolver *resolver,
    size_t type_index,
    IconScope scope,
    IconCloneTargetState target_state,
    const char *destination,
    IconResolution *resolution,
    const IconMutationFileOps *file_ops,
    void *file_context,
    IconMutationReport *report,
    char *tool,
    size_t tool_size)
{
    const char *icon_path = destination;
    IconMutationStatus status;
    long error_code = 0;

    if (target_state != ICON_CLONE_TARGET_PRESENT)
    {
        status = resolve_icon(resolver, type_index, scope, resolution, report);
        if (status != ICON_MUTATION_SUCCESS)
        {
            return status;
        }
        icon_path = resolution->icon_path;
        if (!copy_text(report->effective_source_type,
                       sizeof(report->effective_source_type),
                       resolution->source_type))
        {
            set_status(report, ICON_MUTATION_ERROR, 0);
            return report->status;
        }
    }
    status = read_tool(file_ops, icon_path, tool, tool_size, &error_code,
                       file_context);
    if (status != ICON_MUTATION_SUCCESS)
    {
        set_status(report, status, error_code);
    }
    return status;
}

static IconMutationStatus resolve_icon_for_scope(
    IconResolver *resolver,
    size_t type_index,
    IconScope scope,
    IconResolution *resolution_out,
    IconMutationReport *report)
{
    if (!icon_resolver_resolve(resolver, type_index, scope, resolution_out))
    {
        set_status(report, ICON_MUTATION_OUT_OF_MEMORY, 0);
        return report->status;
    }
    if (resolution_out->status == ICON_STATUS_ERROR)
    {
        set_status(report, ICON_MUTATION_ERROR, resolution_out->error_code);
        report->reason = ICON_CLONE_REASON_SOURCE_ERROR;
        return report->status;
    }
    if (resolution_out->status == ICON_STATUS_MISSING ||
        resolution_out->icon_path[0] == '\0')
    {
        set_status(report, ICON_MUTATION_ERROR, 0);
        report->reason = ICON_CLONE_REASON_SOURCE_MISSING;
        return report->status;
    }
    return ICON_MUTATION_SUCCESS;
}

static IconMutationStatus run_backupicon(
    IconResolver *resolver,
    size_t type_index,
    const IconMutationRequest *request,
    const IconMutationFileOps *file_ops,
    void *file_context,
    IconMutationReport *report,
    IconMutationWork *work)
{
    IconMutationStatus status;
    IconResolution resolution;
    IconResolution persistent_resolution;
    IconScope requested_scope = ICON_SCOPE_ACTIVE;
    IconClonePathStatus path_status;
    IconCloneOperationStatus operation_status;
    IconMutationInstallStatus install_status;
    int destination_present_before = 0;
    long error_code = 0;

    memset(&resolution, 0, sizeof(resolution));
    if (!copy_text(report->backup_file, sizeof(report->backup_file),
                   request->backup_path))
    {
        set_status(report, ICON_MUTATION_ERROR, 0);
        return report->status;
    }
    copy_text(report->active_destination, sizeof(report->active_destination),
              request->backup_path);
    report->persistent_destination[0] = '\0';
    report->backup_scope = request->backup_scope;

    if (request->backup_scope == ICON_BACKUP_SCOPE_ACTIVE)
    {
        requested_scope = ICON_SCOPE_ACTIVE;
        status = resolve_icon_for_scope(
            resolver, type_index, requested_scope, &resolution, report);
    }
    else if (request->backup_scope == ICON_BACKUP_SCOPE_PERSISTENT)
    {
        requested_scope = ICON_SCOPE_PERSISTENT;
        status = resolve_icon_for_scope(
            resolver, type_index, requested_scope, &resolution, report);
    }
    else
    {
        status = resolve_icon_for_scope(
            resolver, type_index, ICON_SCOPE_ACTIVE, &resolution, report);
        requested_scope = ICON_SCOPE_ACTIVE;
        if (status != ICON_MUTATION_SUCCESS)
        {
            report->reason = ICON_CLONE_REASON_NONE;
            status = resolve_icon_for_scope(
                resolver, type_index, ICON_SCOPE_PERSISTENT,
                &persistent_resolution, report);
            requested_scope = ICON_SCOPE_PERSISTENT;
            if (status == ICON_MUTATION_SUCCESS)
            {
                resolution = persistent_resolution;
            }
        }
        else
        {
            IconMutationStatus persistent_status;

            report->reason = ICON_CLONE_REASON_NONE;
            persistent_status = resolve_icon_for_scope(
                resolver, type_index, ICON_SCOPE_PERSISTENT,
                &persistent_resolution, report);
            if (persistent_status == ICON_MUTATION_SUCCESS &&
                strcmp(persistent_resolution.source_type,
                       request->type_name) == 0 &&
                strcmp(resolution.source_type,
                       request->type_name) != 0)
            {
                resolution = persistent_resolution;
                requested_scope = ICON_SCOPE_PERSISTENT;
            }
        }
    }
    if (status != ICON_MUTATION_SUCCESS)
    {
        return status;
    }
    report->source_scope = resolution.source_scope;
    report->source_used_fallback = resolution.used_fallback;
    if (!copy_text(report->effective_source_type,
                   sizeof(report->effective_source_type),
                   resolution.source_type) ||
        !copy_text(report->source_path, sizeof(report->source_path),
                   resolution.icon_path))
    {
        set_status(report, ICON_MUTATION_ERROR, 0);
        return report->status;
    }

    path_status = file_ops->inspect(
        report->source_path, work->source_canonical,
        sizeof(work->source_canonical), &error_code, file_context);
    if (path_status != ICON_CLONE_PATH_FOUND)
    {
        status = path_status == ICON_CLONE_PATH_OUT_OF_MEMORY
            ? ICON_MUTATION_OUT_OF_MEMORY : ICON_MUTATION_ERROR;
        set_status(report, status, error_code);
        report->reason = ICON_CLONE_REASON_SOURCE_ERROR;
        return status;
    }
    /* The resolver has already loaded this DiskObject and reported its
       physical path; reopening that path through GetDiskObject can lose
       the assignment context. Raw backup validation below uses the
       resolver result and verified source bytes instead. */
    copy_text(report->source_default_tool,
              sizeof(report->source_default_tool),
              resolution.default_tool != NULL
                  ? resolution.default_tool : "");

    status = inspect_target(file_ops, request->backup_path,
                            &report->active_state, &report->active_error,
                            file_context);
    if (status != ICON_MUTATION_SUCCESS)
    {
        set_status(report, status, report->active_error);
        return status;
    }
    destination_present_before =
        report->active_state == ICON_CLONE_TARGET_PRESENT;
    if (destination_present_before && !request->replace)
    {
        set_status(report, ICON_MUTATION_REFUSED, 0);
        report->reason = ICON_CLONE_REASON_EXISTING_ICON;
        return report->status;
    }

    operation_status = file_ops->canonicalize_target(
        request->backup_path, work->active_canonical,
        sizeof(work->active_canonical), &error_code, file_context);
    if (operation_status != ICON_CLONE_OPERATION_SUCCESS)
    {
        status = operation_status == ICON_CLONE_OPERATION_OUT_OF_MEMORY
            ? ICON_MUTATION_OUT_OF_MEMORY : ICON_MUTATION_ERROR;
        set_status(report, status, error_code);
        report->reason = ICON_CLONE_REASON_PATH_ERROR;
        return status;
    }
    if (paths_equal(work->source_canonical, work->active_canonical))
    {
        set_status(report, ICON_MUTATION_REFUSED, 0);
        report->reason = ICON_CLONE_REASON_ALIAS;
        return report->status;
    }
    status = classify_pair(
        file_ops, report->source_path, request->backup_path,
        report, file_context);
    if (status != ICON_MUTATION_SUCCESS)
    {
        return status;
    }

    install_status = file_ops->install_exact_icon_detailed(
        report->source_path, request->backup_path, request->replace,
        report->active_backup, sizeof(report->active_backup),
        &report->active_transaction, file_context);
    if (install_status != ICON_MUTATION_INSTALL_SUCCESS)
    {
        set_status(report,
                   install_status == ICON_MUTATION_INSTALL_OUT_OF_MEMORY
                       ? ICON_MUTATION_OUT_OF_MEMORY
                       : ICON_MUTATION_ERROR,
                   report->active_transaction.primary_error);
        report->active_state = destination_present_before
            ? ICON_CLONE_TARGET_PRESENT
            : ICON_CLONE_TARGET_ERROR;
        return report->status;
    }
    report->active_state = destination_present_before
        ? ICON_CLONE_TARGET_PRESENT
        : ICON_CLONE_TARGET_CREATED;
    set_status(report, ICON_MUTATION_SUCCESS, 0);
    report->mode = requested_scope == ICON_SCOPE_ACTIVE
        ? ICON_MUTATION_APPLY
        : ICON_MUTATION_SAVE;
    return report->status;
}

static IconMutationStatus run_restoreicon(
    IconResolver *resolver,
    size_t type_index,
    const IconMutationRequest *request,
    const IconMutationFileOps *file_ops,
    void *file_context,
    IconMutationReport *report,
    IconMutationWork *work)
{
    IconMutationStatus status;
    IconClonePathStatus source_status;
    IconMutationIconStatus icon_status;
    IconMutationInstallStatus install_status;
    int writes_persistent;
    int active_present_before_save;
    int persistent_created_by_save = 0;
    long error_code = 0;

    if (!copy_text(report->backup_file, sizeof(report->backup_file),
                   request->backup_path) ||
        !copy_text(report->source_path, sizeof(report->source_path),
                   request->backup_path))
    {
        set_status(report, ICON_MUTATION_ERROR, 0);
        return report->status;
    }
    report->backup_scope = ICON_BACKUP_SCOPE_EFFECTIVE;
    report->source_scope = request->mode == ICON_MUTATION_APPLY
        ? ICON_SCOPE_ACTIVE
        : ICON_SCOPE_PERSISTENT;
    status = resolve_icon_for_scope(
        resolver, type_index, report->source_scope,
        &work->active_resolution, report);
    if (status == ICON_MUTATION_SUCCESS)
    {
        copy_text(report->effective_source_type,
                  sizeof(report->effective_source_type),
                  work->active_resolution.source_type);
        report->source_scope = work->active_resolution.source_scope;
        report->source_used_fallback = work->active_resolution.used_fallback;
    }
    else
    {
        report->reason = ICON_CLONE_REASON_NONE;
        report->error_code = 0;
        report->status = ICON_MUTATION_ERROR;
    }
    status = inspect_target(file_ops, report->active_destination,
                            &report->active_state, &report->active_error,
                            file_context);
    if (status != ICON_MUTATION_SUCCESS)
    {
        set_status(report, status, report->active_error);
        return status;
    }
    status = inspect_target(file_ops, report->persistent_destination,
                            &report->persistent_state,
                            &report->persistent_error, file_context);
    if (status != ICON_MUTATION_SUCCESS)
    {
        set_status(report, status, report->persistent_error);
        return status;
    }
    if (!request->replace &&
        ((request->mode == ICON_MUTATION_APPLY &&
          report->active_state == ICON_CLONE_TARGET_PRESENT) ||
         (request->mode == ICON_MUTATION_SAVE &&
          (report->active_state == ICON_CLONE_TARGET_PRESENT ||
           report->persistent_state == ICON_CLONE_TARGET_PRESENT))))
    {
        set_status(report, ICON_MUTATION_REFUSED, 0);
        report->reason = ICON_CLONE_REASON_EXISTING_ICON;
        return report->status;
    }

    source_status = file_ops->inspect(
        request->backup_path, work->source_canonical,
        sizeof(work->source_canonical), &error_code, file_context);
    if (source_status != ICON_CLONE_PATH_FOUND)
    {
        status = source_status == ICON_CLONE_PATH_OUT_OF_MEMORY
            ? ICON_MUTATION_OUT_OF_MEMORY : ICON_MUTATION_ERROR;
        set_status(report, status, error_code);
        report->reason = ICON_CLONE_REASON_SOURCE_MISSING;
        return status;
    }
    icon_status = file_ops->inspect_icon(
        request->backup_path, report->source_default_tool,
        sizeof(report->source_default_tool),
        &error_code, file_context);
    if (icon_status != ICON_MUTATION_ICON_VALID)
    {
        set_status(report,
                   icon_status == ICON_MUTATION_ICON_OUT_OF_MEMORY
                       ? ICON_MUTATION_OUT_OF_MEMORY
                       : ICON_MUTATION_ERROR,
                   error_code);
        report->reason = ICON_CLONE_REASON_SOURCE_ERROR;
        return report->status;
    }

    status = classify_pair(
        file_ops, request->backup_path, report->active_destination,
        report, file_context);
    if (status != ICON_MUTATION_SUCCESS)
    {
        return status;
    }
    status = classify_pair(
        file_ops, request->backup_path, report->persistent_destination,
        report, file_context);
    if (status != ICON_MUTATION_SUCCESS)
    {
        return status;
    }
    status = classify_destinations(
        file_ops, report->active_destination,
        report->persistent_destination, report, file_context);
    if (status != ICON_MUTATION_SUCCESS)
    {
        return status;
    }

    if (request->mode == ICON_MUTATION_DRYRUN)
    {
        set_status(report, ICON_MUTATION_SUCCESS, 0);
        return report->status;
    }

    writes_persistent = request->mode == ICON_MUTATION_SAVE;
    active_present_before_save =
        report->active_state == ICON_CLONE_TARGET_PRESENT;
    if (writes_persistent)
    {
        int persistent_present_before =
            report->persistent_state == ICON_CLONE_TARGET_PRESENT;

        install_status = file_ops->install_exact_icon_detailed(
            request->backup_path, report->persistent_destination,
            request->replace, report->persistent_backup,
            sizeof(report->persistent_backup),
            &report->persistent_transaction, file_context);
        if (install_status != ICON_MUTATION_INSTALL_SUCCESS)
        {
            set_status(report,
                       install_status == ICON_MUTATION_INSTALL_OUT_OF_MEMORY
                           ? ICON_MUTATION_OUT_OF_MEMORY
                           : ICON_MUTATION_ERROR,
                       report->persistent_transaction.primary_error);
            report->persistent_state = ICON_CLONE_TARGET_ERROR;
            return report->status;
        }
        report->persistent_state = persistent_present_before
            ? ICON_CLONE_TARGET_PRESENT
            : ICON_CLONE_TARGET_CREATED;
        persistent_created_by_save =
            report->persistent_state == ICON_CLONE_TARGET_CREATED;
    }

    install_status = file_ops->install_exact_icon_detailed(
        request->backup_path, report->active_destination,
        request->replace ||
            (persistent_created_by_save && !active_present_before_save),
        report->active_backup, sizeof(report->active_backup),
        &report->active_transaction, file_context);
    if (install_status != ICON_MUTATION_INSTALL_SUCCESS)
    {
        report->active_state = ICON_CLONE_TARGET_ERROR;
        report->status = writes_persistent
            ? ICON_MUTATION_PARTIAL
            : (install_status == ICON_MUTATION_INSTALL_OUT_OF_MEMORY
                   ? ICON_MUTATION_OUT_OF_MEMORY
                   : ICON_MUTATION_ERROR);
        report->error_code = report->active_transaction.primary_error;
        return report->status;
    }
    report->active_state = active_present_before_save
        ? ICON_CLONE_TARGET_PRESENT
        : ICON_CLONE_TARGET_CREATED;
    set_status(report, ICON_MUTATION_SUCCESS, 0);
    return report->status;
}

IconMutationStatus icon_mutation_run(
    IconResolver *resolver,
    const DeficonType *types,
    size_t type_count,
    size_t type_index,
    const IconMutationRequest *request,
    const IconMutationRoots *roots,
    const IconMutationFileOps *file_ops,
    void *file_context,
    IconMutationReport *report_out)
{
    IconMutationReport *report = report_out;
    IconMutationWork work;
    IconMutationRequest owned_request;
    IconMutationStatus status;
    IconMutationIconStatus icon_status;
    IconClonePathStatus path_status;
    IconCloneOperationStatus operation_status;
    const char *source_path;
    const char *override_tool = NULL;
    const char *persistent_override_tool = NULL;
    const char *active_metadata_source = NULL;
    const char *persistent_metadata_source = NULL;
    int override_default_tool = 0;
    int writes_persistent;
    int active_already_verified = 0;
    int active_present_before_save = 0;
    int persistent_created_by_save = 0;
    int persistent_tooltype_no_change = 0;
    long error_code = 0;

    if (report == NULL)
    {
        return ICON_MUTATION_ERROR;
    }
    memset(report, 0, sizeof(*report));
    memset(&work, 0, sizeof(work));
    if (request != NULL)
    {
        owned_request = *request;
        if ((owned_request.kind == ICON_MUTATION_SETTOOLTYPE ||
             owned_request.kind == ICON_MUTATION_DELETETOOLTYPE) &&
            owned_request.tooltype_change.key != NULL)
        {
            if (!copy_text(
                    report->tooltype_key, sizeof(report->tooltype_key),
                    owned_request.tooltype_change.key) ||
                (owned_request.tooltype_change.value != NULL &&
                 !copy_text(
                     report->tooltype_value,
                     sizeof(report->tooltype_value),
                     owned_request.tooltype_change.value)))
            {
                set_status(report, ICON_MUTATION_ERROR, 0);
                return report->status;
            }
            owned_request.tooltype_change.key = report->tooltype_key;
            if (owned_request.tooltype_change.value != NULL)
            {
                owned_request.tooltype_change.value = report->tooltype_value;
            }
        }
        request = &owned_request;
    }
    report->status = ICON_MUTATION_ERROR;
    report->active_state = ICON_CLONE_TARGET_UNKNOWN;
    report->persistent_state = ICON_CLONE_TARGET_UNKNOWN;
    if (request != NULL)
    {
        report->kind = request->kind;
        report->mode = request->mode;
        report->policy = request->policy;
        report->clear_default_tool = request->clear_default_tool;
    }
    if (types != NULL && type_index < type_count &&
        roots != NULL && roots->active != NULL &&
        roots->persistent != NULL)
    {
        copy_text(report->type_name, sizeof(report->type_name),
                  types[type_index].type_name);
        build_destination(roots->active, types[type_index].type_name,
                          report->active_destination,
                          sizeof(report->active_destination));
        build_destination(roots->persistent, types[type_index].type_name,
                          report->persistent_destination,
                          sizeof(report->persistent_destination));
    }

    if (resolver == NULL || types == NULL || type_index >= type_count ||
        request == NULL || roots == NULL || roots->active == NULL ||
        roots->persistent == NULL || file_ops == NULL ||
        file_ops->inspect == NULL || file_ops->canonicalize_target == NULL ||
        file_ops->classify_paths == NULL ||
        file_ops->inspect_icon == NULL || file_ops->install_icon == NULL ||
        request->kind < ICON_MUTATION_SETICON ||
        request->kind > ICON_MUTATION_RESTOREICON ||
        request->mode < ICON_MUTATION_DRYRUN ||
        request->mode > ICON_MUTATION_SAVE ||
        request->policy < ICON_MUTATION_PRESERVE_TOOL ||
        request->policy > ICON_MUTATION_USE_SOURCE ||
        (request->kind == ICON_MUTATION_SETICON &&
         (request->icon_path == NULL || request->icon_path[0] == '\0' ||
          request->clear_default_tool)) ||
        (request->kind == ICON_MUTATION_SETTOOL &&
         ((request->clear_default_tool &&
           request->tool_path != NULL) ||
          (!request->clear_default_tool &&
           !valid_tool_path(request->tool_path)))) ||
        (request->kind == ICON_MUTATION_SETTOOL &&
         request->policy != ICON_MUTATION_PRESERVE_TOOL) ||
        ((request->kind == ICON_MUTATION_SETTOOLTYPE ||
          request->kind == ICON_MUTATION_DELETETOOLTYPE) &&
         (request->tooltype_change.key == NULL ||
          file_ops->inspect_tooltype_change == NULL ||
         file_ops->install_tooltype_detailed == NULL)) ||
        (request->kind == ICON_MUTATION_DELETEICON &&
         file_ops->delete_icon_detailed == NULL) ||
        (request->kind == ICON_MUTATION_BACKUPICON &&
         (request->backup_path == NULL ||
          request->backup_path[0] == '\0' ||
          request->mode != ICON_MUTATION_DRYRUN ||
          request->backup_scope < ICON_BACKUP_SCOPE_EFFECTIVE ||
          request->backup_scope > ICON_BACKUP_SCOPE_PERSISTENT ||
          file_ops->install_exact_icon_detailed == NULL)) ||
        (request->kind == ICON_MUTATION_RESTOREICON &&
         (request->backup_path == NULL ||
          request->backup_path[0] == '\0' ||
          file_ops->install_exact_icon_detailed == NULL)))
    {
        return report->status;
    }

    report->kind = request->kind;
    report->mode = request->mode;
    report->policy = request->policy;
    if (!copy_text(report->type_name, sizeof(report->type_name),
                   types[type_index].type_name) ||
        !build_destination(roots->active, types[type_index].type_name,
                           report->active_destination,
                           sizeof(report->active_destination)) ||
        !build_destination(roots->persistent, types[type_index].type_name,
                           report->persistent_destination,
                           sizeof(report->persistent_destination)))
    {
        return report->status;
    }

    if (request->kind == ICON_MUTATION_BACKUPICON)
    {
        return run_backupicon(resolver, type_index, request, file_ops,
                              file_context, report, &work);
    }
    if (request->kind == ICON_MUTATION_RESTOREICON)
    {
        return run_restoreicon(resolver, type_index, request, file_ops,
                               file_context, report, &work);
    }

    status = inspect_target(file_ops, report->active_destination,
                            &report->active_state, &report->active_error,
                            file_context);
    if (status != ICON_MUTATION_SUCCESS)
    {
        set_status(report, status, report->active_error);
        return status;
    }
    status = inspect_target(file_ops, report->persistent_destination,
                            &report->persistent_state,
                            &report->persistent_error, file_context);
    if (status != ICON_MUTATION_SUCCESS)
    {
        set_status(report, status, report->persistent_error);
        return status;
    }
    if (request->kind != ICON_MUTATION_DELETEICON &&
        !request->replace &&
        (report->active_state == ICON_CLONE_TARGET_PRESENT ||
         report->persistent_state == ICON_CLONE_TARGET_PRESENT))
    {
        report->reason = ICON_CLONE_REASON_EXISTING_ICON;
        set_status(report, ICON_MUTATION_REFUSED, 0);
        return report->status;
    }

    status = classify_destinations(
        file_ops, report->active_destination,
        report->persistent_destination, report, file_context);
    if (status != ICON_MUTATION_SUCCESS)
    {
        return status;
    }

    operation_status = file_ops->canonicalize_target(
        report->active_destination, work.active_canonical,
        sizeof(work.active_canonical), &error_code, file_context);
    if (operation_status != ICON_CLONE_OPERATION_SUCCESS)
    {
        status = operation_status == ICON_CLONE_OPERATION_OUT_OF_MEMORY
            ? ICON_MUTATION_OUT_OF_MEMORY : ICON_MUTATION_ERROR;
        set_status(report, status, error_code);
        return status;
    }
    operation_status = file_ops->canonicalize_target(
        report->persistent_destination, work.persistent_canonical,
        sizeof(work.persistent_canonical), &error_code, file_context);
    if (operation_status != ICON_CLONE_OPERATION_SUCCESS)
    {
        status = operation_status == ICON_CLONE_OPERATION_OUT_OF_MEMORY
            ? ICON_MUTATION_OUT_OF_MEMORY : ICON_MUTATION_ERROR;
        set_status(report, status, error_code);
        return status;
    }
    if (paths_equal(work.active_canonical, work.persistent_canonical))
    {
        report->reason = ICON_CLONE_REASON_ALIAS;
        set_status(report, ICON_MUTATION_REFUSED, 0);
        return report->status;
    }

    if (request->kind == ICON_MUTATION_DELETEICON)
    {
        size_t expected_index = types[type_index].parent_index >= 0
            ? (size_t)types[type_index].parent_index : type_index;
        IconResolution expected;
        int deletes_persistent = request->mode == ICON_MUTATION_SAVE;

        if (!icon_resolver_resolve(
                resolver, expected_index,
                request->mode == ICON_MUTATION_APPLY
                    ? ICON_SCOPE_ACTIVE : ICON_SCOPE_PERSISTENT,
                &expected))
        {
            set_status(report, ICON_MUTATION_OUT_OF_MEMORY, 0);
            return report->status;
        }
        copy_text(report->effective_source_type,
                  sizeof(report->effective_source_type),
                  expected.source_type);
        copy_text(report->source_path, sizeof(report->source_path),
                  expected.icon_path);
        if (request->mode == ICON_MUTATION_APPLY &&
            report->persistent_state == ICON_CLONE_TARGET_PRESENT)
        {
            report->reason = ICON_CLONE_REASON_ALIAS;
            set_status(report, ICON_MUTATION_REFUSED, 0);
            return report->status;
        }
        if (request->mode == ICON_MUTATION_DRYRUN)
        {
            set_status(report, ICON_MUTATION_SUCCESS, 0);
            return report->status;
        }
        if (deletes_persistent &&
            report->persistent_state == ICON_CLONE_TARGET_PRESENT)
        {
            IconMutationInstallStatus deleted =
                file_ops->delete_icon_detailed(
                    report->persistent_destination,
                    report->persistent_backup,
                    sizeof(report->persistent_backup),
                    &report->persistent_transaction, file_context);
            if (deleted != ICON_MUTATION_INSTALL_SUCCESS)
            {
                set_status(report, ICON_MUTATION_ERROR,
                           report->persistent_transaction.primary_error);
                return report->status;
            }
            report->persistent_state = ICON_CLONE_TARGET_NOT_PRESENT;
        }
        if (report->active_state == ICON_CLONE_TARGET_PRESENT)
        {
            IconMutationInstallStatus deleted =
                file_ops->delete_icon_detailed(
                    report->active_destination, report->active_backup,
                    sizeof(report->active_backup),
                    &report->active_transaction, file_context);
            if (deleted != ICON_MUTATION_INSTALL_SUCCESS)
            {
                if (deletes_persistent &&
                    report->persistent_backup[0] != '\0' &&
                    file_ops->install_icon_detailed != NULL)
                {
                    char rollback_backup[DEFICONS_ICON_PATH_MAX];
                    IconMutationTransaction rollback_transaction;
                    IconMutationInstallStatus rollback_status =
                        file_ops->install_icon_detailed(
                            report->persistent_backup,
                            report->persistent_destination,
                            0, NULL, 1,
                            rollback_backup, sizeof(rollback_backup),
                            &rollback_transaction, file_context);
                    report->persistent_transaction.rollback_error =
                        rollback_transaction.primary_error;
                    if (rollback_status == ICON_MUTATION_INSTALL_SUCCESS)
                    {
                        report->persistent_transaction.state =
                            ICON_MUTATION_TRANSACTION_FAILED_ROLLED_BACK;
                        report->persistent_state =
                            ICON_CLONE_TARGET_PRESENT;
                    }
                    else
                    {
                        report->persistent_transaction.state =
                            ICON_MUTATION_TRANSACTION_FAILED_ROLLBACK;
                    }
                }
                report->status = deletes_persistent
                    ? ICON_MUTATION_PARTIAL : ICON_MUTATION_ERROR;
                report->error_code =
                    report->active_transaction.primary_error;
                return report->status;
            }
            report->active_state = ICON_CLONE_TARGET_NOT_PRESENT;
        }
        set_status(report, ICON_MUTATION_SUCCESS, 0);
        return report->status;
    }

    if (request->kind == ICON_MUTATION_SETICON)
    {
        source_path = request->icon_path;
        path_status = file_ops->inspect(
            source_path, work.source_canonical,
            sizeof(work.source_canonical), &error_code, file_context);
        if (path_status != ICON_CLONE_PATH_FOUND)
        {
            status = path_status == ICON_CLONE_PATH_OUT_OF_MEMORY
                ? ICON_MUTATION_OUT_OF_MEMORY : ICON_MUTATION_ERROR;
            set_status(report, status, error_code);
            return status;
        }
        if (paths_equal(work.source_canonical, work.active_canonical) ||
            paths_equal(work.source_canonical, work.persistent_canonical))
        {
            report->reason = ICON_CLONE_REASON_ALIAS;
            set_status(report, ICON_MUTATION_REFUSED, 0);
            return report->status;
        }
        status = classify_pair(
            file_ops, source_path, report->active_destination,
            report, file_context);
        if (status != ICON_MUTATION_SUCCESS)
        {
            return status;
        }
        status = classify_pair(
            file_ops, source_path, report->persistent_destination,
            report, file_context);
        if (status != ICON_MUTATION_SUCCESS)
        {
            return status;
        }
    }
    else if (request->kind == ICON_MUTATION_SETTOOL)
    {
        IconScope source_scope = request->mode == ICON_MUTATION_APPLY
            ? ICON_SCOPE_ACTIVE : ICON_SCOPE_PERSISTENT;
        IconResolution *resolution = source_scope == ICON_SCOPE_ACTIVE
            ? &work.active_resolution : &work.persistent_resolution;

        status = resolve_icon(resolver, type_index, source_scope, resolution,
                              report);
        if (status != ICON_MUTATION_SUCCESS)
        {
            return status;
        }
        source_path = resolution->icon_path;
        if (!copy_text(report->effective_source_type,
                       sizeof(report->effective_source_type),
                       resolution->source_type))
        {
            set_status(report, ICON_MUTATION_ERROR, 0);
            return report->status;
        }
        if (!request->clear_default_tool &&
            !valid_tool_path(request->tool_path))
        {
            set_status(report, ICON_MUTATION_ERROR, 0);
            return report->status;
        }
        override_default_tool = 1;
        override_tool = request->clear_default_tool
            ? NULL : request->tool_path;
        if (!request->clear_default_tool &&
            file_ops->program_exists != NULL)
        {
            int exists = file_ops->program_exists(request->tool_path,
                                                  &error_code,
                                                  file_context);
            if (exists == 0)
            {
                report->program_missing = 1;
            }
        }
    }
    else
    {
        IconScope source_scope = request->mode == ICON_MUTATION_APPLY
            ? ICON_SCOPE_ACTIVE : ICON_SCOPE_PERSISTENT;
        IconResolution *resolution = source_scope == ICON_SCOPE_ACTIVE
            ? &work.active_resolution : &work.persistent_resolution;

        status = resolve_icon(resolver, type_index, source_scope, resolution,
                              report);
        if (status != ICON_MUTATION_SUCCESS)
        {
            return status;
        }
        source_path = resolution->icon_path;
        if (!copy_text(report->effective_source_type,
                       sizeof(report->effective_source_type),
                       resolution->source_type) ||
            !copy_text(report->tooltype_key, sizeof(report->tooltype_key),
                       request->tooltype_change.key) ||
            (request->tooltype_change.value != NULL &&
             !copy_text(report->tooltype_value,
                        sizeof(report->tooltype_value),
                        request->tooltype_change.value)))
        {
            set_status(report, ICON_MUTATION_ERROR, 0);
            return report->status;
        }
        report->tooltype_action = request->tooltype_change.action;
    }

    icon_status = file_ops->inspect_icon(
        source_path, report->source_default_tool,
        sizeof(report->source_default_tool), &error_code, file_context);
    if (icon_status != ICON_MUTATION_ICON_VALID)
    {
        status = icon_status == ICON_MUTATION_ICON_OUT_OF_MEMORY
            ? ICON_MUTATION_OUT_OF_MEMORY : ICON_MUTATION_ERROR;
        set_status(report, status, error_code);
        return status;
    }
    if (!copy_text(report->source_path, sizeof(report->source_path),
                   source_path))
    {
        set_status(report, ICON_MUTATION_ERROR, 0);
        return report->status;
    }

    if (request->kind == ICON_MUTATION_SETTOOLTYPE ||
        request->kind == ICON_MUTATION_DELETETOOLTYPE)
    {
        IconToolTypeStatus tooltype_status = file_ops->inspect_tooltype_change(
            source_path, &request->tooltype_change, &error_code,
            file_context);
        report->tooltype_status = tooltype_status;
        if (tooltype_status != ICON_TOOLTYPE_OK &&
            tooltype_status != ICON_TOOLTYPE_NO_CHANGE)
        {
            set_status(report, ICON_MUTATION_REFUSED, error_code);
            return report->status;
        }
        if (tooltype_status == ICON_TOOLTYPE_NO_CHANGE &&
            request->mode != ICON_MUTATION_SAVE)
        {
            set_status(report, ICON_MUTATION_SUCCESS, 0);
            return report->status;
        }
        persistent_tooltype_no_change =
            tooltype_status == ICON_TOOLTYPE_NO_CHANGE;
    }

    if (request->kind == ICON_MUTATION_SETICON &&
        request->policy == ICON_MUTATION_PRESERVE_TOOL)
    {
        status = select_preserved_tool(
            resolver, type_index, ICON_SCOPE_ACTIVE, report->active_state,
            report->active_destination, &work.active_resolution, file_ops,
            file_context, report, work.selected_tool,
            sizeof(work.selected_tool));
        if (status != ICON_MUTATION_SUCCESS)
        {
            return status;
        }
        active_metadata_source =
            report->active_state == ICON_CLONE_TARGET_PRESENT
                ? report->active_destination
                : work.active_resolution.icon_path;
        override_default_tool = 1;
        override_tool = work.selected_tool;
        if (request->mode != ICON_MUTATION_APPLY)
        {
            status = select_preserved_tool(
                resolver, type_index, ICON_SCOPE_PERSISTENT,
                report->persistent_state, report->persistent_destination,
                &work.persistent_resolution, file_ops, file_context, report,
                work.persistent_selected_tool,
                sizeof(work.persistent_selected_tool));
            if (status != ICON_MUTATION_SUCCESS)
            {
                return status;
            }
            persistent_metadata_source =
                report->persistent_state == ICON_CLONE_TARGET_PRESENT
                    ? report->persistent_destination
                    : work.persistent_resolution.icon_path;
            persistent_override_tool = work.persistent_selected_tool;
        }
    }
    else if (request->kind == ICON_MUTATION_SETICON)
    {
        override_default_tool = 0;
    }

    if (override_tool != NULL &&
        !copy_text(report->resulting_default_tool,
                   sizeof(report->resulting_default_tool), override_tool))
    {
        set_status(report, ICON_MUTATION_ERROR, 0);
        return report->status;
    }
    if (persistent_override_tool != NULL &&
        !copy_text(report->persistent_default_tool,
                   sizeof(report->persistent_default_tool),
                   persistent_override_tool))
    {
        set_status(report, ICON_MUTATION_ERROR, 0);
        return report->status;
    }
    if (!override_default_tool &&
        !copy_text(report->resulting_default_tool,
                   sizeof(report->resulting_default_tool),
                   report->source_default_tool))
    {
        set_status(report, ICON_MUTATION_ERROR, 0);
        return report->status;
    }
    if (!override_default_tool &&
        !copy_text(report->persistent_default_tool,
                   sizeof(report->persistent_default_tool),
                   report->source_default_tool))
    {
        set_status(report, ICON_MUTATION_ERROR, 0);
        return report->status;
    }
    if (request->kind == ICON_MUTATION_SETTOOL &&
        !request->clear_default_tool &&
        request->mode != ICON_MUTATION_APPLY)
    {
        if (!copy_text(report->persistent_default_tool,
                       sizeof(report->persistent_default_tool),
                       request->tool_path))
        {
            set_status(report, ICON_MUTATION_ERROR, 0);
            return report->status;
        }
    }

    if (request->kind == ICON_MUTATION_SETICON)
    {
        path_status = file_ops->inspect(
            source_path, work.source_canonical,
            sizeof(work.source_canonical), &error_code, file_context);
        if (path_status != ICON_CLONE_PATH_FOUND)
        {
            set_status(report, ICON_MUTATION_ERROR, error_code);
            return report->status;
        }
    }
    if (request->mode == ICON_MUTATION_DRYRUN)
    {
        set_status(report, ICON_MUTATION_SUCCESS, 0);
        return report->status;
    }

    status = classify_destinations(
        file_ops, report->active_destination,
        report->persistent_destination, report, file_context);
    if (status != ICON_MUTATION_SUCCESS)
    {
        return status;
    }

    writes_persistent = request->mode == ICON_MUTATION_SAVE;
    active_present_before_save =
        report->active_state == ICON_CLONE_TARGET_PRESENT;
    if (writes_persistent && !persistent_tooltype_no_change)
    {
        IconMutationInstallStatus install_status = install_icon(
            file_ops,
            source_path, report->persistent_destination,
            override_default_tool,
            persistent_override_tool != NULL ? persistent_override_tool :
                (override_tool != NULL ? override_tool : ""),
            request->replace, report->persistent_backup,
            sizeof(report->persistent_backup),
            &report->persistent_transaction,
            &report->persistent_error,
            0,
            persistent_metadata_source,
            request,
            file_context);

        if (install_status != ICON_MUTATION_INSTALL_SUCCESS)
        {
            status = install_status == ICON_MUTATION_INSTALL_OUT_OF_MEMORY
                ? ICON_MUTATION_OUT_OF_MEMORY : ICON_MUTATION_ERROR;
            set_status(report, status, report->persistent_error);
            report->persistent_state = ICON_CLONE_TARGET_ERROR;
            return status;
        }
        report->persistent_state = report->persistent_state ==
                                       ICON_CLONE_TARGET_PRESENT
            ? ICON_CLONE_TARGET_PRESENT : ICON_CLONE_TARGET_CREATED;
        persistent_created_by_save =
            report->persistent_state == ICON_CLONE_TARGET_CREATED;
    }
    if (writes_persistent && file_ops->verify_icon != NULL)
    {
        long verification_error = 0;
        IconMutationIconStatus verification_status =
            file_ops->verify_icon(
                source_path, report->active_destination,
                override_default_tool,
                override_tool != NULL ? override_tool : "",
                &verification_error, file_context);

        if (verification_status == ICON_MUTATION_ICON_VALID)
        {
            active_already_verified = 1;
            report->active_state = ICON_CLONE_TARGET_PRESENT;
            report->active_transaction.state =
                ICON_MUTATION_TRANSACTION_SUCCESS;
            report->active_transaction.destination_verified = 1;
            copy_text(report->active_transaction.phase,
                      sizeof(report->active_transaction.phase),
                      "post-save verification");
            copy_text(report->active_transaction.operation,
                      sizeof(report->active_transaction.operation),
                      "Compare complete icon semantics");
            copy_text(report->active_transaction.source_path,
                      sizeof(report->active_transaction.source_path),
                      source_path);
            copy_text(report->active_transaction.destination_path,
                      sizeof(report->active_transaction.destination_path),
                      report->active_destination);
        }
        else if (verification_status ==
                 ICON_MUTATION_ICON_OUT_OF_MEMORY)
        {
            set_status(report, ICON_MUTATION_OUT_OF_MEMORY,
                       verification_error);
            return report->status;
        }
    }

    if (!active_already_verified)
    {
        IconMutationInstallStatus install_status = install_icon(
            file_ops,
            source_path, report->active_destination,
            override_default_tool, override_tool != NULL ? override_tool : "",
            /* A fresh persistent icon may make a previously absent lazy ENV
               path appear.  That is our own newly-created target, so the
               active shadow stage must replace it without requiring REPLACE. */
            request->replace ||
                (persistent_created_by_save && !active_present_before_save),
            report->active_backup,
            sizeof(report->active_backup), &report->active_transaction,
            &report->active_error,
            1,
            active_metadata_source,
            request,
            file_context);

        if (install_status != ICON_MUTATION_INSTALL_SUCCESS)
        {
            status = install_status == ICON_MUTATION_INSTALL_OUT_OF_MEMORY
                ? ICON_MUTATION_OUT_OF_MEMORY : ICON_MUTATION_ERROR;
            report->active_state = ICON_CLONE_TARGET_ERROR;
            report->status = writes_persistent
                ? ICON_MUTATION_PARTIAL : status;
            report->error_code = report->active_error;
            return report->status;
        }
        report->active_state = report->active_state ==
                                   ICON_CLONE_TARGET_PRESENT
            ? ICON_CLONE_TARGET_PRESENT : ICON_CLONE_TARGET_CREATED;
    }
    set_status(report, ICON_MUTATION_SUCCESS, 0);
    return report->status;
}

const char *icon_mutation_status_name(IconMutationStatus status)
{
    switch (status)
    {
        case ICON_MUTATION_SUCCESS:
            return "SUCCESS";
        case ICON_MUTATION_REFUSED:
            return "REFUSED";
        case ICON_MUTATION_PARTIAL:
            return "PARTIAL";
        case ICON_MUTATION_OUT_OF_MEMORY:
            return "OUT OF MEMORY";
        case ICON_MUTATION_ERROR:
        default:
            return "ERROR";
    }
}

const char *icon_mutation_transaction_state_name(
    IconMutationTransactionState state)
{
    switch (state)
    {
        case ICON_MUTATION_TRANSACTION_SUCCESS:
            return "SUCCESS";
        case ICON_MUTATION_TRANSACTION_COMMITTED_WITH_CLEANUP_ERROR:
            return "COMMITTED WITH CLEANUP ERROR";
        case ICON_MUTATION_TRANSACTION_FAILED_WITHOUT_CHANGE:
            return "FAILED WITHOUT CHANGE";
        case ICON_MUTATION_TRANSACTION_FAILED_ROLLED_BACK:
            return "FAILED, ROLLED BACK";
        case ICON_MUTATION_TRANSACTION_FAILED_ROLLBACK:
            return "FAILED, ROLLBACK FAILED";
        case ICON_MUTATION_TRANSACTION_DESTINATION_UNVERIFIED:
            return "DESTINATION UNVERIFIED";
        case ICON_MUTATION_TRANSACTION_UNKNOWN:
        default:
            return "UNKNOWN";
    }
}