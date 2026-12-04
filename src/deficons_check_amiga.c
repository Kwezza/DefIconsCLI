#include "deficons_check_amiga.h"

#include <dos/dos.h>
#include <proto/dos.h>
#include <string.h>
#include <stdlib.h>

DeficonsCheckToolStatus deficons_check_probe_tool_amiga(
    const char *tool_path,
    long *error_code_out,
    void *context)
{
    BPTR file;

    *error_code_out = 0;
    if (tool_path == NULL || tool_path[0] == '\0')
    {
        return DEFICONS_CHECK_TOOL_UNVERIFIED;
    }
    if (strchr(tool_path, ':') == NULL &&
        strchr(tool_path, '/') == NULL)
    {
        return DEFICONS_CHECK_TOOL_UNVERIFIED;
    }
    file = Open((STRPTR)tool_path, MODE_OLDFILE);
    if (file != 0)
    {
        Close(file);
        return DEFICONS_CHECK_TOOL_FOUND;
    }
    *error_code_out = (long)IoErr();
    if (*error_code_out == ERROR_OBJECT_NOT_FOUND ||
        *error_code_out == ERROR_DIR_NOT_FOUND)
    {
        return DEFICONS_CHECK_TOOL_MISSING;
    }
    return DEFICONS_CHECK_TOOL_ERROR;
}

static int append_recovery_path(char *path, size_t path_size,
                                const char *directory,
                                const char *name)
{
    size_t directory_size = strlen(directory);
    size_t name_size = strlen(name);
    int slash = directory_size != 0 &&
                directory[directory_size - 1] != ':' &&
                directory[directory_size - 1] != '/';

    if (directory_size + (size_t)slash + name_size + 1 > path_size)
    {
        return 0;
    }
    memcpy(path, directory, directory_size);
    if (slash)
    {
        path[directory_size++] = '/';
    }
    memcpy(path + directory_size, name, name_size + 1);
    return 1;
}

static void report_recovery_artifact(
    const char *directory,
    const char *name,
    int is_directory,
    DeficonsCheckRecoveryKind kind,
    DeficonsCheckFindingFn callback,
    void *context,
    DeficonsCheckSummary *summary)
{
    DeficonsCheckFinding finding;
    char path[DEFICONS_ICON_PATH_MAX];
    const char *detail;

    if (!append_recovery_path(
            path, sizeof(path), directory, name))
    {
        return;
    }
    memset(&finding, 0, sizeof(finding));
    finding.type_name = "(recovery)";
    finding.source_type = is_directory ? "Directory" : "File";
    finding.path = path;
    switch (kind)
    {
        case DEFICONS_CHECK_RECOVERY_RETAINED_FILE:
            finding.severity = DEFICONS_CHECK_WARNING;
            detail = "retained DefIconsCLI database recovery file; manual investigation is advisable";
            break;
        case DEFICONS_CHECK_RECOVERY_TEMPORARY_FILE:
            finding.severity = DEFICONS_CHECK_WARNING;
            detail = "possible incomplete DefIconsCLI database transaction";
            break;
        case DEFICONS_CHECK_RECOVERY_POSSIBLE_FILE:
            finding.severity = DEFICONS_CHECK_WARNING;
            detail = "possible held original from an incomplete database transaction";
            break;
        case DEFICONS_CHECK_RECOVERY_TRANSACTION_DIRECTORY:
        default:
            finding.severity = DEFICONS_CHECK_INFO;
            detail = "DefIconsCLI transaction directory; ownership or state is not inferred";
            break;
    }
    finding.detail = detail;
    summary->recovery_artifacts++;
    if (finding.severity == DEFICONS_CHECK_INFO)
    {
        summary->infos++;
    }
    else
    {
        summary->warnings++;
    }
    if (callback != NULL)
    {
        callback(&finding, context);
    }
}

static int scan_recovery_directory(
    const char *directory,
    DeficonsCheckFindingFn callback,
    void *context,
    DeficonsCheckSummary *summary)
{
    struct FileInfoBlock *info;
    BPTR lock;
    int result = 1;

    lock = Lock((STRPTR)directory, ACCESS_READ);
    if (lock == 0)
    {
        return 1;
    }
    info = (struct FileInfoBlock *)calloc(
        1, sizeof(struct FileInfoBlock));
    if (info == NULL)
    {
        UnLock(lock);
        return 0;
    }
    if (Examine(lock, info))
    {
        while (ExNext(lock, info))
        {
            int is_directory = info->fib_DirEntryType > 0;
            DeficonsCheckRecoveryKind kind =
                deficons_check_classify_recovery_artifact(
                    (const char *)info->fib_FileName, is_directory);

            if (kind != DEFICONS_CHECK_RECOVERY_NONE)
            {
                report_recovery_artifact(
                    directory, (const char *)info->fib_FileName,
                    is_directory, kind, callback, context, summary);
            }
        }
    }
    free(info);
    UnLock(lock);
    return result;
}

int deficons_check_probe_recovery_amiga(
    DeficonsCheckFindingFn finding_callback,
    void *finding_context,
    DeficonsCheckSummary *summary)
{
    static const char *pairs[2][2] = {
        { "ENV:", "ENVARC:" },
        { "ENV:Sys", "ENVARC:Sys" }
    };
    size_t pair_index;

    if (summary == NULL)
    {
        return 0;
    }
    for (pair_index = 0;
         pair_index < sizeof(pairs) / sizeof(pairs[0]);
         pair_index++)
    {
        BPTR active_lock = Lock((STRPTR)pairs[pair_index][0], ACCESS_READ);
        BPTR persistent_lock =
            Lock((STRPTR)pairs[pair_index][1], ACCESS_READ);
        int same = active_lock != 0 && persistent_lock != 0 &&
                   SameLock(active_lock, persistent_lock) == LOCK_SAME;

        if (active_lock != 0)
        {
            UnLock(active_lock);
        }
        if (persistent_lock != 0)
        {
            UnLock(persistent_lock);
        }
        if (!scan_recovery_directory(
                pairs[pair_index][0], finding_callback,
                finding_context, summary) ||
            (!same && !scan_recovery_directory(
                pairs[pair_index][1], finding_callback,
                finding_context, summary)))
        {
            return 0;
        }
    }
    return 1;
}
