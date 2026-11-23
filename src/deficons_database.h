#ifndef DEFICONS_DATABASE_H
#define DEFICONS_DATABASE_H

#include <stddef.h>

typedef int (*DeficonsDatabaseReadCandidateFn)(
    const char *path,
    void *context);

int deficons_database_search(
    const char *explicit_path,
    const char *const *fallback_paths,
    size_t fallback_count,
    DeficonsDatabaseReadCandidateFn read_candidate,
    void *context,
    const char **selected_path_out);

#endif
