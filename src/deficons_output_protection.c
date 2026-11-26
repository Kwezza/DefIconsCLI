#include "deficons_output_protection.h"

#include <proto/dos.h>
#include <string.h>

#define OUTPUT_PROTECTION_PATH_MAX 1024

#define DATABASE_ACTIVE_PATH "ENV:deficons.prefs"
#define DATABASE_PERSISTENT_PATH "ENVARC:deficons.prefs"
#define DATABASE_DEFAULT_PATH "SYS:Prefs/Env-Archive/deficons.prefs"

static int ascii_upper(char value)
{
    return value >= 'a' && value <= 'z'
        ? value - 'a' + 'A'
        : (int)(unsigned char)value;
}

static int name_equal(const char *left, const char *right)
{
    while (*left != '\0' && *right != '\0')
    {
        if (ascii_upper(*left) != ascii_upper(*right))
        {
            return 0;
        }
        left++;
        right++;
    }
    return *left == *right;
}

static int starts_with(const char *text, const char *prefix)
{
    while (*prefix != '\0')
    {
        if (ascii_upper(*text) != ascii_upper(*prefix))
        {
            return 0;
        }
        text++;
        prefix++;
    }
    return 1;
}

static int missing_error(LONG error)
{
    return error == ERROR_OBJECT_NOT_FOUND ||
           error == ERROR_DIR_NOT_FOUND;
}

static int split_path(const char *path,
                      char *parent,
                      size_t parent_size,
                      const char **name_out,
                      DeficonsOutputParentMode parent_mode)
{
    const char *separator = NULL;
    const char *position;
    size_t length;

    for (position = path; *position != '\0'; position++)
    {
        if (*position == ':' || *position == '/')
        {
            separator = position;
        }
    }
    if (separator == NULL)
    {
        if (parent_mode == DEFICONS_OUTPUT_PARENT_EXPLICIT ||
            parent_size < 2 || path[0] == '\0')
        {
            return 0;
        }
        parent[0] = '.';
        parent[1] = '\0';
        if (name_out != NULL)
        {
            *name_out = path;
        }
        return 1;
    }
    length = (size_t)(separator - path + 1);
    if (length >= parent_size || separator[1] == '\0')
    {
        return 0;
    }
    memcpy(parent, path, length);
    parent[length] = '\0';
    if (name_out != NULL)
    {
        *name_out = separator + 1;
    }
    return 1;
}

static void result_for(DeficonsOutputProtectionResult *result,
                       DeficonsOutputProtectionStatus status,
                       LONG dos_error,
                       const char *problem_path)
{
    result->status = status;
    result->dos_error = dos_error;
    result->problem_path = problem_path;
}

static int check_absent_alias(BPTR output_parent_lock,
                              const char *output_name,
                              const char *candidate,
                              DeficonsOutputParentMode parent_mode,
                              LONG *dos_error_out)
{
    char candidate_parent[OUTPUT_PROTECTION_PATH_MAX];
    const char *candidate_name;
    BPTR candidate_parent_lock;
    LONG relation;

    if (candidate == NULL ||
        !split_path(candidate, candidate_parent,
                    sizeof(candidate_parent), &candidate_name,
                    parent_mode))
    {
        return 0;
    }
    candidate_parent_lock = Lock((STRPTR)candidate_parent, ACCESS_READ);
    if (candidate_parent_lock == 0)
    {
        *dos_error_out = IoErr();
        return -1;
    }
    relation = SameLock(output_parent_lock, candidate_parent_lock);
    UnLock(candidate_parent_lock);
    if (relation != LOCK_SAME)
    {
        return 0;
    }
    return name_equal(output_name, candidate_name) ? 1 : 0;
}

DeficonsOutputProtectionStatus deficons_validate_create_only_output(
    const char *output,
    const char *source,
    const char *secondary,
    DeficonsOutputParentMode parent_mode,
    DeficonsOutputProtectionResult *result)
{
    static const char *protected_paths[] = {
        DATABASE_ACTIVE_PATH,
        DATABASE_PERSISTENT_PATH,
        DATABASE_DEFAULT_PATH
    };
    char output_parent[OUTPUT_PROTECTION_PATH_MAX];
    char protected_parent[OUTPUT_PROTECTION_PATH_MAX];
    const char *output_name;
    const char *protected_name;
    BPTR output_lock = 0;
    BPTR output_parent_lock = 0;
    int output_exists = 0;
    LONG dos_error = 0;
    size_t index;

    result_for(result, DEFICONS_OUTPUT_PROTECTION_OK, 0, NULL);
    if (starts_with(output, "ENV:") ||
        starts_with(output, "ENVARC:") ||
        name_equal(output, DATABASE_DEFAULT_PATH))
    {
        result_for(result, DEFICONS_OUTPUT_PROTECTION_PROTECTED,
                   0, output);
        return result->status;
    }
    if (output[0] == '\0' ||
        !split_path(output, output_parent, sizeof(output_parent),
                    &output_name, parent_mode))
    {
        result_for(result, DEFICONS_OUTPUT_PROTECTION_INVALID,
                   0, output);
        return result->status;
    }

    output_lock = Lock((STRPTR)output, ACCESS_READ);
    if (output_lock != 0)
    {
        output_exists = 1;
    }
    else
    {
        dos_error = IoErr();
        if (!missing_error(dos_error))
        {
            result_for(
                result,
                DEFICONS_OUTPUT_PROTECTION_DESTINATION_INSPECTION_FAILED,
                dos_error, output);
            return result->status;
        }
    }

    output_parent_lock = Lock((STRPTR)output_parent, ACCESS_READ);
    if (output_parent_lock == 0)
    {
        dos_error = IoErr();
        if (output_lock != 0)
        {
            UnLock(output_lock);
        }
        result_for(result,
                   DEFICONS_OUTPUT_PROTECTION_PARENT_INSPECTION_FAILED,
                   dos_error, output);
        return result->status;
    }

    for (index = 0;
         index < sizeof(protected_paths) / sizeof(protected_paths[0]);
         index++)
    {
        BPTR protected_parent_lock;
        LONG relation;

        if (!split_path(protected_paths[index], protected_parent,
                        sizeof(protected_parent), &protected_name,
                        DEFICONS_OUTPUT_PARENT_EXPLICIT))
        {
            continue;
        }
        protected_parent_lock =
            Lock((STRPTR)protected_parent, ACCESS_READ);
        if (protected_parent_lock == 0)
        {
            dos_error = IoErr();
            /* A missing root permits an unrelated output; other errors
               leave its physical relationship unknown. */
            if (missing_error(dos_error))
            {
                continue;
            }
            if (output_lock != 0)
            {
                UnLock(output_lock);
            }
            UnLock(output_parent_lock);
            result_for(
                result,
                DEFICONS_OUTPUT_PROTECTION_PROTECTED_PARENT_INSPECTION_FAILED,
                dos_error, protected_paths[index]);
            return result->status;
        }
        relation = SameLock(output_parent_lock, protected_parent_lock);
        UnLock(protected_parent_lock);
        /* Same volume is not sufficient; only LOCK_SAME protects here. */
        if (relation == LOCK_SAME &&
            (index < 2 || name_equal(output_name, protected_name)))
        {
            if (output_lock != 0)
            {
                UnLock(output_lock);
            }
            UnLock(output_parent_lock);
            result_for(result, DEFICONS_OUTPUT_PROTECTION_PROTECTED,
                       0, output);
            return result->status;
        }
    }

    if (output_exists)
    {
        BPTR source_lock = source != NULL
            ? Lock((STRPTR)source, ACCESS_READ) : 0;
        BPTR secondary_lock = secondary != NULL
            ? Lock((STRPTR)secondary, ACCESS_READ) : 0;
        int source_alias = source_lock != 0 &&
            SameLock(output_lock, source_lock) == LOCK_SAME;
        int secondary_alias = secondary_lock != 0 &&
            SameLock(output_lock, secondary_lock) == LOCK_SAME;

        if (secondary_lock != 0)
        {
            UnLock(secondary_lock);
        }
        if (source_lock != 0)
        {
            UnLock(source_lock);
        }
        UnLock(output_lock);
        UnLock(output_parent_lock);
        if (source_alias)
        {
            result_for(result,
                       DEFICONS_OUTPUT_PROTECTION_SOURCE_ALIAS,
                       0, source);
        }
        else if (secondary_alias)
        {
            result_for(result,
                       DEFICONS_OUTPUT_PROTECTION_SECONDARY_ALIAS,
                       0, secondary);
        }
        else
        {
            result_for(result, DEFICONS_OUTPUT_PROTECTION_EXISTS,
                       ERROR_OBJECT_EXISTS, output);
        }
        return result->status;
    }

    {
        int alias = check_absent_alias(
            output_parent_lock, output_name, source,
            parent_mode, &dos_error);
        if (alias != 0)
        {
            UnLock(output_parent_lock);
            if (alias > 0)
            {
                result_for(result,
                           DEFICONS_OUTPUT_PROTECTION_SOURCE_ALIAS,
                           0, source);
            }
            else
            {
                result_for(
                    result,
                    DEFICONS_OUTPUT_PROTECTION_ALIAS_INSPECTION_FAILED,
                    dos_error, source);
            }
            return result->status;
        }
    }
    if (secondary != NULL)
    {
        int alias = check_absent_alias(
            output_parent_lock, output_name, secondary,
            parent_mode, &dos_error);
        if (alias != 0)
        {
            UnLock(output_parent_lock);
            if (alias > 0)
            {
                result_for(result,
                           DEFICONS_OUTPUT_PROTECTION_SECONDARY_ALIAS,
                           0, secondary);
            }
            else
            {
                result_for(
                    result,
                    DEFICONS_OUTPUT_PROTECTION_ALIAS_INSPECTION_FAILED,
                    dos_error, secondary);
            }
            return result->status;
        }
    }

    UnLock(output_parent_lock);
    return result->status;
}
