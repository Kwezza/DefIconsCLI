#include "deficons_database.h"

int deficons_database_search(
    const char *explicit_path,
    const char *const *fallback_paths,
    size_t fallback_count,
    DeficonsDatabaseReadCandidateFn read_candidate,
    void *context,
    const char **selected_path_out)
{
    size_t index;
    int result;

    if (read_candidate == NULL || selected_path_out == NULL)
    {
        return -1;
    }
    *selected_path_out = NULL;

    if (explicit_path != NULL)
    {
        *selected_path_out = explicit_path;
        return read_candidate(explicit_path, context);
    }
    if (fallback_count != 0 && fallback_paths == NULL)
    {
        return -1;
    }

    for (index = 0; index < fallback_count; index++)
    {
        *selected_path_out = fallback_paths[index];
        result = read_candidate(fallback_paths[index], context);
        if (result != 0)
        {
            return result;
        }
    }
    return 0;
}
