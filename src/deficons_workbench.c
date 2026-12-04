#include "deficons_workbench.h"

#include <stdio.h>
#include <string.h>

static int ascii_upper(int character)
{
    if (character >= 'a' && character <= 'z')
    {
        return character - 'a' + 'A';
    }
    return character;
}

static int command_equal(const char *left, const char *right)
{
    while (*left != '\0' && *right != '\0')
    {
        if (ascii_upper((unsigned char)*left) !=
            ascii_upper((unsigned char)*right))
        {
            return 0;
        }
        left++;
        right++;
    }
    return *left == '\0' && *right == '\0';
}

DeficonsWorkbenchDecision deficons_workbench_decide(
    const DeficonsWorkbenchVersions *versions,
    int unsafe_enabled)
{
    if (versions == NULL ||
        !versions->workbench_library_available ||
        versions->workbench_version <
            DEFICONS_MIN_WORKBENCH_VERSION)
    {
        return unsafe_enabled
            ? DEFICONS_WORKBENCH_UNSAFE_OVERRIDE
            : DEFICONS_WORKBENCH_REJECTED;
    }
    return DEFICONS_WORKBENCH_ACCEPTED;
}

static int print_detected_versions(
    FILE *stream,
    const DeficonsWorkbenchVersions *versions)
{
    if (versions->workbench_library_available)
    {
        if (fprintf(stream,
                    "workbench.library V%u.%u; Exec V%u.%u; DOS V%u.%u\n",
                    versions->workbench_version,
                    versions->workbench_revision,
                    versions->exec_version,
                    versions->exec_revision,
                    versions->dos_version,
                    versions->dos_revision) < 0)
        {
            return 0;
        }
    }
    else if (fprintf(stream,
                     "workbench.library is unavailable; Exec V%u.%u; "
                     "DOS V%u.%u\n",
                     versions->exec_version,
                     versions->exec_revision,
                     versions->dos_version,
                     versions->dos_revision) < 0)
    {
        return 0;
    }
    return 1;
}

int deficons_workbench_print_diagnostic(
    FILE *stderr_stream,
    const DeficonsWorkbenchVersions *versions,
    DeficonsWorkbenchDecision decision)
{
    if (decision == DEFICONS_WORKBENCH_ACCEPTED)
    {
        return 1;
    }
    if (stderr_stream == NULL || versions == NULL)
    {
        return 0;
    }

    if (decision == DEFICONS_WORKBENCH_REJECTED)
    {
        if (fprintf(
                stderr_stream,
                "DefIconsCLI: Error: Unsupported installed Workbench; "
                "V%lu or later is required.\n",
                DEFICONS_MIN_WORKBENCH_VERSION) < 0 ||
            !print_detected_versions(stderr_stream, versions) ||
            fprintf(stderr_stream,
                    "DefIconsCLI: Info: No database or application operation "
                    "was attempted.\n") < 0)
        {
            return 0;
        }
        return ferror(stderr_stream) == 0;
    }

    if (fprintf(
            stderr_stream,
            "DefIconsCLI: Warning: UNSAFE compatibility override enabled.\n"
            "DefIconsCLI: Warning: The installed Workbench is below the "
            "supported V%lu minimum.\n",
            DEFICONS_MIN_WORKBENCH_VERSION) < 0 ||
        !print_detected_versions(stderr_stream, versions) ||
        fprintf(stderr_stream,
                "DefIconsCLI: Warning: Continuing may crash or reset "
                "the Amiga. This override applies only to this "
                "invocation.\n") < 0)
    {
        return 0;
    }
    return ferror(stderr_stream) == 0;
}

int deficons_workbench_return_code(
    DeficonsWorkbenchDecision decision)
{
    return decision == DEFICONS_WORKBENCH_REJECTED ? 10 : 0;
}

int deficons_command_accepts_unsafe(const char *command)
{
    static const char *const commands[] = {
        "EXPORT",
        "IMPORT",
        "DELETE",
        "MOVE",
        "RENAME",
        "BACKUP",
        "RESTORE",
        "LIST",
        "CHECK",
        "INFO",
        "CLONEICON",
        "SETICON",
        "SETTOOL",
        "SETTOOLTYPE",
        "DELETETOOLTYPE",
        "DELETEICON",
        "BACKUPICON",
        "RESTOREICON"
    };
    size_t index;

    if (command == NULL)
    {
        return 0;
    }
    for (index = 0; index < sizeof(commands) / sizeof(commands[0]); index++)
    {
        if (command_equal(command, commands[index]))
        {
            return 1;
        }
    }
    return 0;
}
