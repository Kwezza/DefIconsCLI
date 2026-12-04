#include "icon_clone.h"

#include <stdlib.h>
#include <string.h>

typedef struct IconCloneWork {
    IconResolution source;
    char source_canonical[DEFICONS_ICON_PATH_MAX];
    char active_canonical[DEFICONS_ICON_PATH_MAX];
    char persistent_canonical[DEFICONS_ICON_PATH_MAX];
} IconCloneWork;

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

static int build_destination(const char *scope_directory,
                             const char *type_name,
                             char *path,
                             size_t path_size)
{
    const char *character;
    size_t prefix_size = strlen(scope_directory);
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
    if (prefix_size + sizeof(prefix) - 1 + type_size +
            sizeof(suffix) > path_size)
    {
        return 0;
    }
    memcpy(path, scope_directory, prefix_size);
    memcpy(path + prefix_size, prefix, sizeof(prefix) - 1);
    memcpy(path + prefix_size + sizeof(prefix) - 1,
           type_name, type_size);
    memcpy(path + prefix_size + sizeof(prefix) - 1 + type_size,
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

static int canonical_paths_equal(const char *left, const char *right)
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

static void set_reason(IconCloneReport *report,
                       IconCloneStatus status,
                       IconCloneReason reason,
                       long error_code)
{
    report->status = status;
    report->reason = reason;
    report->error_code = error_code;
}

static IconCloneStatus inspect_destination(
    const IconCloneFileOps *file_ops,
    const char *path,
    IconCloneTargetState *state,
    long *error_code_out,
    void *context)
{
    char canonical_path[DEFICONS_ICON_PATH_MAX];
    IconClonePathStatus path_status;

    *error_code_out = 0;
    path_status = file_ops->inspect(path, canonical_path,
                                    sizeof(canonical_path),
                                    error_code_out, context);
    if (path_status == ICON_CLONE_PATH_FOUND)
    {
        *state = ICON_CLONE_TARGET_PRESENT;
        return ICON_CLONE_REFUSED;
    }
    if (path_status == ICON_CLONE_PATH_MISSING)
    {
        *state = ICON_CLONE_TARGET_NOT_PRESENT;
        return ICON_CLONE_SUCCESS;
    }
    *state = ICON_CLONE_TARGET_ERROR;
    return path_status == ICON_CLONE_PATH_OUT_OF_MEMORY
        ? ICON_CLONE_OUT_OF_MEMORY : ICON_CLONE_ERROR;
}

static IconCloneStatus classify_pair(
    const IconCloneFileOps *file_ops,
    const char *left,
    const char *right,
    IconCloneReport *report,
    void *context)
{
    IconClonePathRelation relation;
    long error_code = 0;

    relation = file_ops->classify_paths(
        left, right, &error_code, context);
    if (relation == ICON_CLONE_PATH_DISTINCT)
    {
        return ICON_CLONE_SUCCESS;
    }
    if (relation == ICON_CLONE_PATH_ALIAS)
    {
        set_reason(report, ICON_CLONE_REFUSED,
                   ICON_CLONE_REASON_ALIAS, 0);
        return report->status;
    }
    set_reason(report,
               relation == ICON_CLONE_PATH_RELATION_OUT_OF_MEMORY
                   ? ICON_CLONE_OUT_OF_MEMORY : ICON_CLONE_ERROR,
               ICON_CLONE_REASON_PATH_ERROR, error_code);
    return report->status;
}

static IconCloneStatus classify_destinations(
    const IconCloneFileOps *file_ops,
    const char *active,
    const char *persistent,
    IconCloneReport *report,
    void *context)
{
    char archive[DEFICONS_ICON_PATH_MAX];
    IconCloneStatus status;

    status = classify_pair(
        file_ops, active, persistent, report, context);
    if (status != ICON_CLONE_SUCCESS)
    {
        return status;
    }
    if (!append_archive_path(active, archive, sizeof(archive)))
    {
        set_reason(report, ICON_CLONE_ERROR,
                   ICON_CLONE_REASON_PATH_ERROR, 0);
        return report->status;
    }
    return classify_pair(file_ops, active, archive, report, context);
}

IconCloneStatus icon_clone_run_with_roots(
    IconResolver *resolver,
    const DeficonType *types,
    size_t type_count,
    size_t type_index,
    IconCloneMode mode,
    const IconCloneRoots *roots,
    const IconCloneFileOps *file_ops,
    void *file_context,
    IconCloneReport *report_out)
{
    IconCloneReport *report;
    IconCloneWork *work = NULL;
    IconClonePathStatus source_status;
    IconCloneOperationStatus operation_status;
    IconScope source_scope;
    size_t source_index;
    long error_code = 0;
    int writes_persistent;
    int active_already_verified = 0;
    IconCloneStatus clone_status;
    IconCloneCopyStatus copy_status;

    if (report_out == NULL)
    {
        return ICON_CLONE_ERROR;
    }
    report = report_out;
    memset(report, 0, sizeof(*report));
    report->status = ICON_CLONE_ERROR;
    report->mode = mode;

    if (resolver == NULL || types == NULL || roots == NULL ||
        roots->active == NULL || roots->persistent == NULL ||
        file_ops == NULL ||
        file_ops->inspect == NULL ||
        file_ops->canonicalize_target == NULL ||
        file_ops->classify_paths == NULL ||
        file_ops->copy_verified == NULL ||
        file_ops->verify_icon == NULL ||
        type_index >= type_count ||
        (mode != ICON_CLONE_DRYRUN &&
         mode != ICON_CLONE_APPLY &&
         mode != ICON_CLONE_SAVE))
    {
        set_reason(report, ICON_CLONE_ERROR,
                   ICON_CLONE_REASON_PATH_ERROR, 0);
        return report->status;
    }

    if (!copy_text(report->type_name, sizeof(report->type_name),
                   types[type_index].type_name) ||
        !build_destination(roots->active, types[type_index].type_name,
                           report->active_destination,
                           sizeof(report->active_destination)) ||
        !build_destination(roots->persistent, types[type_index].type_name,
                           report->persistent_destination,
                           sizeof(report->persistent_destination)))
    {
        set_reason(report, ICON_CLONE_ERROR,
                   ICON_CLONE_REASON_PATH_ERROR, 0);
        return report->status;
    }

    report->active_state = ICON_CLONE_TARGET_UNKNOWN;
    report->persistent_state = ICON_CLONE_TARGET_UNKNOWN;

    work = (IconCloneWork *)calloc(1, sizeof(*work));
    if (work == NULL)
    {
        set_reason(report, ICON_CLONE_OUT_OF_MEMORY,
                   ICON_CLONE_REASON_NONE, 0);
        return report->status;
    }

    clone_status = inspect_destination(
        file_ops, report->active_destination, &report->active_state,
        &report->active_error, file_context);
    if (clone_status == ICON_CLONE_REFUSED)
    {
        set_reason(report, clone_status,
                   ICON_CLONE_REASON_EXISTING_ICON, 0);
        goto cleanup;
    }
    if (clone_status != ICON_CLONE_SUCCESS)
    {
        set_reason(report, clone_status,
                   ICON_CLONE_REASON_PATH_ERROR, report->active_error);
        goto cleanup;
    }

    clone_status = classify_destinations(
        file_ops, report->active_destination,
        report->persistent_destination, report, file_context);
    if (clone_status != ICON_CLONE_SUCCESS)
    {
        goto cleanup;
    }

    clone_status = inspect_destination(
        file_ops, report->persistent_destination,
        &report->persistent_state, &report->persistent_error, file_context);
    if (clone_status == ICON_CLONE_REFUSED)
    {
        set_reason(report, clone_status,
                   ICON_CLONE_REASON_EXISTING_ICON, 0);
        goto cleanup;
    }
    if (clone_status != ICON_CLONE_SUCCESS)
    {
        set_reason(report, clone_status,
                   ICON_CLONE_REASON_PATH_ERROR, report->persistent_error);
        goto cleanup;
    }

    source_scope = mode == ICON_CLONE_APPLY
        ? ICON_SCOPE_ACTIVE
        : ICON_SCOPE_PERSISTENT;
    source_index = types[type_index].parent_index >= 0
        ? (size_t)types[type_index].parent_index
        : type_index;
    if (types[type_index].parent_index < -1 ||
        source_index >= type_count ||
        !icon_resolver_resolve(resolver, source_index, source_scope,
                               &work->source))
    {
        set_reason(report, ICON_CLONE_OUT_OF_MEMORY,
                   ICON_CLONE_REASON_SOURCE_ERROR, 0);
        goto cleanup;
    }

    if (work->source.status == ICON_STATUS_ERROR)
    {
        set_reason(report, ICON_CLONE_ERROR,
                   ICON_CLONE_REASON_SOURCE_ERROR,
                   work->source.error_code);
        goto cleanup;
    }
    if (work->source.status == ICON_STATUS_MISSING ||
        work->source.icon_path[0] == '\0')
    {
        set_reason(report, ICON_CLONE_ERROR,
                   ICON_CLONE_REASON_SOURCE_MISSING, 0);
        goto cleanup;
    }
    if (!copy_text(report->source_type, sizeof(report->source_type),
                   work->source.source_type) ||
        !copy_text(report->source_path, sizeof(report->source_path),
                   work->source.icon_path))
    {
        set_reason(report, ICON_CLONE_ERROR,
                   ICON_CLONE_REASON_PATH_ERROR, 0);
        goto cleanup;
    }
    report->source_scope = work->source.source_scope;
    report->source_used_fallback = work->source.used_fallback;
    report->source_is_generic_fallback =
        work->source.status == ICON_STATUS_FALLBACK;

    source_status = file_ops->inspect(
        report->source_path, work->source_canonical,
        sizeof(work->source_canonical),
        &error_code, file_context);
    if (source_status != ICON_CLONE_PATH_FOUND)
    {
        set_reason(report,
                   source_status == ICON_CLONE_PATH_OUT_OF_MEMORY
                       ? ICON_CLONE_OUT_OF_MEMORY : ICON_CLONE_ERROR,
                   source_status == ICON_CLONE_PATH_MISSING
                       ? ICON_CLONE_REASON_SOURCE_MISSING
                       : ICON_CLONE_REASON_SOURCE_ERROR,
                   error_code);
        goto cleanup;
    }
    report->source_validated = 1;

    writes_persistent = mode != ICON_CLONE_APPLY;
    operation_status = file_ops->canonicalize_target(
        report->active_destination, work->active_canonical,
        sizeof(work->active_canonical), &error_code, file_context);
    if (operation_status != ICON_CLONE_OPERATION_SUCCESS)
    {
        set_reason(report,
                   operation_status == ICON_CLONE_OPERATION_OUT_OF_MEMORY
                       ? ICON_CLONE_OUT_OF_MEMORY : ICON_CLONE_ERROR,
                   ICON_CLONE_REASON_PATH_ERROR, error_code);
        goto cleanup;
    }
    if (canonical_paths_equal(work->source_canonical,
                              work->active_canonical))
    {
        set_reason(report, ICON_CLONE_REFUSED,
                   ICON_CLONE_REASON_ALIAS, 0);
        goto cleanup;
    }
    clone_status = classify_pair(
        file_ops, work->source.icon_path, report->active_destination,
        report, file_context);
    if (clone_status != ICON_CLONE_SUCCESS)
    {
        goto cleanup;
    }

    operation_status = file_ops->canonicalize_target(
        report->persistent_destination,
        work->persistent_canonical,
        sizeof(work->persistent_canonical),
        &error_code, file_context);
    if (operation_status != ICON_CLONE_OPERATION_SUCCESS)
    {
        set_reason(report,
                   operation_status == ICON_CLONE_OPERATION_OUT_OF_MEMORY
                       ? ICON_CLONE_OUT_OF_MEMORY : ICON_CLONE_ERROR,
                   ICON_CLONE_REASON_PATH_ERROR, error_code);
        goto cleanup;
    }
    if (canonical_paths_equal(work->source_canonical,
                              work->persistent_canonical) ||
        canonical_paths_equal(work->active_canonical,
                              work->persistent_canonical))
    {
        set_reason(report, ICON_CLONE_REFUSED,
                   ICON_CLONE_REASON_ALIAS, 0);
        goto cleanup;
    }
    clone_status = classify_pair(
        file_ops, work->source.icon_path,
        report->persistent_destination, report, file_context);
    if (clone_status != ICON_CLONE_SUCCESS)
    {
        goto cleanup;
    }

    if (mode == ICON_CLONE_DRYRUN)
    {
        set_reason(report, ICON_CLONE_SUCCESS,
                   ICON_CLONE_REASON_NONE, 0);
        goto cleanup;
    }

    clone_status = classify_destinations(
        file_ops, report->active_destination,
        report->persistent_destination, report, file_context);
    if (clone_status != ICON_CLONE_SUCCESS)
    {
        goto cleanup;
    }

    if (writes_persistent)
    {
        int destination_created = 0;

        report->persistent_state = ICON_CLONE_TARGET_ERROR;
        copy_status = file_ops->copy_verified(
            report->source_path, report->persistent_destination,
            &destination_created, &report->persistent_error,
            file_context);
        if (copy_status == ICON_CLONE_COPY_SUCCESS)
        {
            report->persistent_state = ICON_CLONE_TARGET_CREATED;
        }
        else
        {
            report->persistent_state = destination_created
                ? ICON_CLONE_TARGET_CREATED
                : ICON_CLONE_TARGET_ERROR;
            set_reason(report,
                       destination_created
                           ? ICON_CLONE_PARTIAL
                           : (copy_status == ICON_CLONE_COPY_OUT_OF_MEMORY
                                  ? ICON_CLONE_OUT_OF_MEMORY
                                  : ICON_CLONE_ERROR),
                       ICON_CLONE_REASON_COPY_ERROR,
                       report->persistent_error);
            goto cleanup;
        }

        if (file_ops->verify_icon != NULL)
        {
            IconCloneVerifyStatus verify_status =
                file_ops->verify_icon(
                    report->source_path, report->active_destination,
                    &report->active_error, file_context);
            if (verify_status == ICON_CLONE_VERIFY_VALID)
            {
                active_already_verified = 1;
                report->active_state = ICON_CLONE_TARGET_PRESENT;
            }
            else if (verify_status == ICON_CLONE_VERIFY_OUT_OF_MEMORY)
            {
                set_reason(report, ICON_CLONE_OUT_OF_MEMORY,
                           ICON_CLONE_REASON_COPY_ERROR,
                           report->active_error);
                goto cleanup;
            }
        }
    }

    if (!active_already_verified)
    {
        int destination_created = 0;

        report->active_state = ICON_CLONE_TARGET_ERROR;
        copy_status = file_ops->copy_verified(
            report->source_path, report->active_destination,
            &destination_created, &report->active_error,
            file_context);
        if (copy_status != ICON_CLONE_COPY_SUCCESS)
        {
            report->active_state = destination_created
                ? ICON_CLONE_TARGET_CREATED
                : ICON_CLONE_TARGET_ERROR;
            set_reason(report,
                       writes_persistent || destination_created
                           ? ICON_CLONE_PARTIAL
                           : (copy_status == ICON_CLONE_COPY_OUT_OF_MEMORY
                                  ? ICON_CLONE_OUT_OF_MEMORY
                                  : ICON_CLONE_ERROR),
                       ICON_CLONE_REASON_COPY_ERROR, report->active_error);
            goto cleanup;
        }
        report->active_state = ICON_CLONE_TARGET_CREATED;
    }
    set_reason(report, ICON_CLONE_SUCCESS,
               ICON_CLONE_REASON_NONE, 0);

cleanup:
    clone_status = report->status;
    free(work);
    return clone_status;
}

IconCloneStatus icon_clone_run(IconResolver *resolver,
                               const DeficonType *types,
                               size_t type_count,
                               size_t type_index,
                               IconCloneMode mode,
                               const IconCloneFileOps *file_ops,
                               void *file_context,
                               IconCloneReport *report_out)
{
    static const IconCloneRoots production_roots = {
        "ENV:Sys",
        "ENVARC:Sys"
    };

    return icon_clone_run_with_roots(
        resolver, types, type_count, type_index, mode, &production_roots,
        file_ops, file_context, report_out);
}

const char *icon_clone_mode_name(IconCloneMode mode)
{
    switch (mode)
    {
        case ICON_CLONE_APPLY:
            return "APPLY";
        case ICON_CLONE_SAVE:
            return "SAVE";
        case ICON_CLONE_DRYRUN:
        default:
            return "DRYRUN";
    }
}

const char *icon_clone_status_name(IconCloneStatus status)
{
    switch (status)
    {
        case ICON_CLONE_SUCCESS:
            return "SUCCESS";
        case ICON_CLONE_REFUSED:
            return "REFUSED";
        case ICON_CLONE_PARTIAL:
            return "PARTIAL";
        case ICON_CLONE_OUT_OF_MEMORY:
            return "OUT OF MEMORY";
        case ICON_CLONE_ERROR:
        default:
            return "ERROR";
    }
}

const char *icon_clone_reason_name(IconCloneReason reason)
{
    switch (reason)
    {
        case ICON_CLONE_REASON_EXISTING_ICON:
            return "A dedicated icon already exists";
        case ICON_CLONE_REASON_SOURCE_MISSING:
            return "No readable ancestor or generic fallback icon was found";
        case ICON_CLONE_REASON_SOURCE_ERROR:
            return "The selected source icon could not be validated";
        case ICON_CLONE_REASON_PATH_ERROR:
            return "A destination path is inaccessible or invalid";
        case ICON_CLONE_REASON_ALIAS:
            return "A source or destination path aliases another target";
        case ICON_CLONE_REASON_COPY_ERROR:
            return "The verified file copy failed";
        case ICON_CLONE_REASON_NONE:
        default:
            return "None";
    }
}

const char *icon_clone_target_state_name(IconCloneTargetState state)
{
    switch (state)
    {
        case ICON_CLONE_TARGET_NOT_PRESENT:
            return "Not present";
        case ICON_CLONE_TARGET_PRESENT:
            return "Present";
        case ICON_CLONE_TARGET_CREATED:
            return "Created";
        case ICON_CLONE_TARGET_ERROR:
            return "Error";
        case ICON_CLONE_TARGET_UNKNOWN:
        default:
            return "Not checked";
    }
}
