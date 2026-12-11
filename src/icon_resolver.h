#ifndef DEFICONS_ICON_RESOLVER_H
#define DEFICONS_ICON_RESOLVER_H

#include <stddef.h>
#include "deficons_types.h"
#include "icon_tooltypes.h"

#define DEFICONS_ICON_PATH_MAX 512
#define DEFICONS_ICON_TOOLTYPE_ENTRY_MAX 512
#define DEFICONS_ICON_TOOLTYPE_TEXT_MAX 4096

typedef enum IconScope {
    ICON_SCOPE_ACTIVE = 0,
    ICON_SCOPE_PERSISTENT = 1
} IconScope;

typedef enum IconStatus {
    ICON_STATUS_OWN = 0,
    ICON_STATUS_INHERITED,
    ICON_STATUS_FALLBACK,
    ICON_STATUS_MISSING,
    ICON_STATUS_ERROR,
    ICON_STATUS_UNAVAILABLE
} IconStatus;

typedef enum IconProbeStatus {
    ICON_PROBE_FOUND = 0,
    ICON_PROBE_MISSING,
    ICON_PROBE_ERROR,
    ICON_PROBE_OUT_OF_MEMORY,
    ICON_PROBE_UNAVAILABLE
} IconProbeStatus;

typedef struct IconCandidate {
    int probed;
    IconProbeStatus status;
    int icon_type;
    IconScope source_scope;
    int used_fallback;
    long error_code;
    char *resolved_path;
    char *default_tool;
    char **tooltypes;
    size_t tooltype_count;
    size_t empty_tooltype_count;
    int tooltypes_readable;
} IconCandidate;

typedef IconProbeStatus (*IconProbeFn)(const char *icon_path_without_info,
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
                                      void *context);

typedef struct IconResolver {
    const DeficonType *types;
    size_t type_count;
    IconProbeFn probe;
    void *probe_context;
    IconCandidate *type_candidates;
    IconCandidate fallback_candidates[2][2];
} IconResolver;

typedef struct IconResolution {
    IconStatus status;
    IconProbeStatus direct_status;
    IconScope scope;
    IconScope source_scope;
    int used_fallback;
    char source_type[DEFICONS_MAX_TYPE_NAME];
    char logical_path[DEFICONS_ICON_PATH_MAX];
    char icon_path[DEFICONS_ICON_PATH_MAX];
    int icon_type;
    long error_code;
    const char *default_tool;
    char **tooltypes;
    size_t tooltype_count;
    size_t empty_tooltype_count;
    int tooltypes_readable;
} IconResolution;

int icon_resolver_init(IconResolver *resolver,
                       const DeficonType *types,
                       size_t type_count,
                       IconProbeFn probe,
                       void *probe_context);
void icon_resolver_dispose(IconResolver *resolver);

int icon_resolver_find_type(const DeficonType *types,
                            size_t type_count,
                            const char *name,
                            size_t *index_out);
int icon_resolver_name_equal(const char *left, const char *right);
int icon_resolver_path_matches_scope(const char *path, IconScope scope);
int icon_resolver_resolve(IconResolver *resolver,
                          size_t type_index,
                          IconScope scope,
                          IconResolution *resolution_out);
int icon_resolutions_equivalent(const IconResolution *left,
                                const IconResolution *right);
const char *icon_status_name(IconStatus status);
const char *icon_scope_name(IconScope scope);
const char *icon_scope_directory(IconScope scope);

#endif
