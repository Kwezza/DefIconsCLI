#include "icon_resolver.h"

#include <stdlib.h>
#include <string.h>

int icon_resolver_name_equal(const char *left, const char *right)
{
    if (left == NULL || right == NULL)
    {
        return 0;
    }

    while (*left != '\0' && *right != '\0')
    {
        char a = *left++;
        char b = *right++;

        if (a >= 'a' && a <= 'z')
        {
            a = (char)(a - 'a' + 'A');
        }
        if (b >= 'a' && b <= 'z')
        {
            b = (char)(b - 'a' + 'A');
        }
        if (a != b)
        {
            return 0;
        }
    }

    return *left == '\0' && *right == '\0';
}

static int ascii_starts_with(const char *text, const char *prefix)
{
    if (text == NULL || prefix == NULL)
    {
        return 0;
    }

    while (*prefix != '\0')
    {
        if (*text == '\0')
        {
            return 0;
        }
        char text_char = *text++;
        char prefix_char = *prefix++;
        if (text_char >= 'a' && text_char <= 'z')
        {
            text_char = (char)(text_char - 'a' + 'A');
        }
        if (prefix_char >= 'a' && prefix_char <= 'z')
        {
            prefix_char = (char)(prefix_char - 'a' + 'A');
        }
        if (text_char != prefix_char)
        {
            return 0;
        }
    }
    return 1;
}

int icon_resolver_path_matches_scope(const char *path, IconScope scope)
{
    int is_active = ascii_starts_with(path, "ENV:Sys/") ||
                    ascii_starts_with(path, "RAM:Env/Sys/") ||
                    ascii_starts_with(path, "RAM Disk:ENV/Sys/");
    int is_persistent = ascii_starts_with(path, "ENVARC:Sys/") ||
                        ascii_starts_with(
                            path, "SYS:Prefs/Env-Archive/Sys/");

    if (scope == ICON_SCOPE_ACTIVE)
    {
        return is_active ? 1 : (is_persistent ? 0 : -1);
    }
    if (scope == ICON_SCOPE_PERSISTENT)
    {
        return is_persistent ? 1 : (is_active ? 0 : -1);
    }
    return -1;
}

static int build_icon_path(IconScope scope,
                           const char *type_name,
                           int include_info,
                           char *path,
                           size_t path_size)
{
    const char *prefix = scope == ICON_SCOPE_ACTIVE
        ? "ENV:Sys/def_"
        : "ENVARC:Sys/def_";
    const char *suffix = include_info ? ".info" : "";
    size_t prefix_size = strlen(prefix);
    size_t name_size = strlen(type_name);
    size_t suffix_size = strlen(suffix);

    if (prefix_size + name_size + suffix_size + 1 > path_size)
    {
        return 0;
    }

    memcpy(path, prefix, prefix_size);
    memcpy(path + prefix_size, type_name, name_size);
    memcpy(path + prefix_size + name_size, suffix, suffix_size + 1);
    return 1;
}

static void release_candidate(IconCandidate *candidate)
{
    size_t index = 0;

    free(candidate->resolved_path);
    candidate->resolved_path = NULL;
    free(candidate->default_tool);
    candidate->default_tool = NULL;
    while (candidate->tooltypes != NULL &&
           candidate->tooltypes[index] != NULL)
    {
        free(candidate->tooltypes[index++]);
    }
    free(candidate->tooltypes);
    candidate->tooltypes = NULL;
}

static void release_candidates(IconCandidate *candidates, size_t count)
{
    size_t index;

    for (index = 0; index < count; index++)
    {
        release_candidate(&candidates[index]);
    }
}

static int probe_candidate(IconResolver *resolver,
                           IconCandidate *candidate,
                           IconScope scope,
                           const char *type_name)
{
    char path[DEFICONS_ICON_PATH_MAX];
    int icon_type = 0;
    IconScope source_scope = scope;
    int used_fallback = 0;
    long error_code = 0;
    char *resolved_path = NULL;
    char *default_tool = NULL;
    char **tooltypes = NULL;
    size_t tooltype_count = 0;
    size_t empty_tooltype_count = 0;
    int tooltypes_readable = 0;

    if (!candidate->probed)
    {
        candidate->probed = 1;
        if (!build_icon_path(scope, type_name, 0, path, sizeof(path)))
        {
            candidate->status = ICON_PROBE_ERROR;
            candidate->error_code = 0;
        }
        else
        {
            candidate->status = resolver->probe(
                path, &icon_type, &source_scope, &used_fallback,
                &resolved_path,
                &default_tool, &tooltypes, &tooltype_count,
                &empty_tooltype_count, &tooltypes_readable,
                &error_code, resolver->probe_context);
            candidate->icon_type = icon_type;
            candidate->source_scope = source_scope;
            candidate->used_fallback = used_fallback;
            candidate->error_code = error_code;
            candidate->resolved_path = resolved_path;
            candidate->default_tool = default_tool;
            candidate->tooltypes = tooltypes;
            candidate->tooltype_count = tooltype_count;
            candidate->empty_tooltype_count = empty_tooltype_count;
            candidate->tooltypes_readable = tooltypes_readable;
        }
    }

    return candidate->status != ICON_PROBE_OUT_OF_MEMORY;
}

static int set_resolution(IconResolution *resolution,
                          IconStatus status,
                          IconScope scope,
                          const char *source_type,
                          const IconCandidate *candidate,
                          long error_code)
{
    resolution->status = status;
    resolution->direct_status = ICON_PROBE_MISSING;
    resolution->scope = scope;
    resolution->source_scope = scope;
    resolution->used_fallback = 0;
    resolution->source_type[0] = '\0';
    resolution->logical_path[0] = '\0';
    resolution->icon_path[0] = '\0';
    resolution->icon_type = 0;
    resolution->error_code = error_code;
    resolution->default_tool = NULL;
    resolution->tooltypes = NULL;
    resolution->tooltype_count = 0;
    resolution->empty_tooltype_count = 0;
    resolution->tooltypes_readable = 0;

    if (source_type != NULL)
    {
        size_t source_size = strlen(source_type);
        if (source_size >= sizeof(resolution->source_type))
        {
            return 0;
        }
        memcpy(resolution->source_type, source_type, source_size + 1);
        if (!build_icon_path(scope, source_type, 1,
                             resolution->logical_path,
                             sizeof(resolution->logical_path)))
        {
            return 0;
        }
    }

    if (candidate != NULL)
    {
        resolution->source_scope = candidate->source_scope;
        resolution->used_fallback = candidate->used_fallback;
        resolution->icon_type = candidate->icon_type;
        resolution->default_tool = candidate->default_tool;
        resolution->tooltypes = candidate->tooltypes;
        resolution->tooltype_count = candidate->tooltype_count;
        resolution->empty_tooltype_count =
            candidate->empty_tooltype_count;
        resolution->tooltypes_readable =
            candidate->tooltypes_readable;
        if (candidate->resolved_path != NULL)
        {
            size_t path_size = strlen(candidate->resolved_path);
            if (path_size >= sizeof(resolution->icon_path))
            {
                return 0;
            }
            memcpy(resolution->icon_path, candidate->resolved_path,
                   path_size + 1);
        }
    }

    return 1;
}

int icon_resolver_init(IconResolver *resolver,
                       const DeficonType *types,
                       size_t type_count,
                       IconProbeFn probe,
                       void *probe_context)
{
    if (resolver == NULL || (type_count != 0 && types == NULL) ||
        probe == NULL)
    {
        return 0;
    }

    memset(resolver, 0, sizeof(*resolver));
    resolver->types = types;
    resolver->type_count = type_count;
    resolver->probe = probe;
    resolver->probe_context = probe_context;

    if (type_count != 0)
    {
        resolver->type_candidates = (IconCandidate *)calloc(
            type_count * 2, sizeof(IconCandidate));
        if (resolver->type_candidates == NULL)
        {
            memset(resolver, 0, sizeof(*resolver));
            return 0;
        }
    }
    return 1;
}

void icon_resolver_dispose(IconResolver *resolver)
{
    size_t index;

    if (resolver == NULL)
    {
        return;
    }

    if (resolver->type_candidates != NULL)
    {
        release_candidates(resolver->type_candidates,
                           resolver->type_count * 2);
        free(resolver->type_candidates);
    }
    for (index = 0; index < 4; index++)
    {
        release_candidate(&resolver->fallback_candidates[index / 2]
                                                   [index % 2]);
    }
    memset(resolver, 0, sizeof(*resolver));
}

int icon_resolver_find_type(const DeficonType *types,
                            size_t type_count,
                            const char *name,
                            size_t *index_out)
{
    size_t index;
    size_t found = 0;

    if (types == NULL || name == NULL || index_out == NULL)
    {
        return -1;
    }

    for (index = 0; index < type_count; index++)
    {
        if (icon_resolver_name_equal(types[index].type_name, name))
        {
            *index_out = index;
            found++;
        }
    }

    if (found > 1)
    {
        return -1;
    }
    return found == 1;
}

int icon_resolver_resolve(IconResolver *resolver,
                          size_t type_index,
                          IconScope scope,
                          IconResolution *resolution_out)
{
    int current;
    size_t visited = 0;
    IconCandidate *direct_candidate;
    IconProbeStatus direct_status;
    const char *fallback_names[2] = { "project", "tool" };
    size_t fallback_index;

    if (resolver == NULL || resolution_out == NULL ||
        type_index >= resolver->type_count ||
        (scope != ICON_SCOPE_ACTIVE && scope != ICON_SCOPE_PERSISTENT))
    {
        return 0;
    }

    current = (int)type_index;
    direct_candidate = &resolver->type_candidates[
        type_index * 2 + (size_t)scope];

    if (!probe_candidate(resolver, direct_candidate, scope,
                         resolver->types[type_index].type_name))
    {
        return 0;
    }
    direct_status = direct_candidate->status;

    if (direct_status == ICON_PROBE_ERROR ||
        direct_status == ICON_PROBE_UNAVAILABLE)
    {
        IconStatus resolution_status =
            direct_status == ICON_PROBE_UNAVAILABLE
                ? ICON_STATUS_UNAVAILABLE : ICON_STATUS_ERROR;

        if (!set_resolution(resolution_out, resolution_status,
                            scope,
                            resolver->types[type_index].type_name,
                            direct_candidate,
                            direct_candidate->error_code))
        {
            return 0;
        }
        resolution_out->direct_status =
            direct_candidate->source_scope == scope
                ? direct_status
                : ICON_PROBE_MISSING;
        return 1;
    }
    if (direct_status == ICON_PROBE_FOUND)
    {
        if (!set_resolution(resolution_out, ICON_STATUS_OWN,
                            scope,
                            resolver->types[type_index].type_name,
                            direct_candidate, 0))
        {
            return 0;
        }
        resolution_out->direct_status =
            direct_candidate->source_scope == scope
                ? direct_status
                : ICON_PROBE_MISSING;
        return 1;
    }

    while (current >= 0)
    {
        IconCandidate *candidate;
        IconProbeStatus status;

        if ((size_t)current >= resolver->type_count ||
            visited >= resolver->type_count)
        {
            if (!set_resolution(resolution_out, ICON_STATUS_ERROR,
                                scope,
                                resolver->types[type_index].type_name,
                                NULL, 0))
            {
                return 0;
            }
            resolution_out->direct_status =
                direct_candidate->source_scope == scope
                    ? direct_status
                    : ICON_PROBE_MISSING;
            return 1;
        }
        visited++;

        current = resolver->types[current].parent_index;
        if (current < -1)
        {
            if (!set_resolution(resolution_out, ICON_STATUS_ERROR,
                                scope,
                                resolver->types[type_index].type_name,
                                NULL, 0))
            {
                return 0;
            }
            resolution_out->direct_status =
                direct_candidate->source_scope == scope
                    ? direct_status
                    : ICON_PROBE_MISSING;
            return 1;
        }
        if (current == -1)
        {
            break;
        }

        candidate = &resolver->type_candidates[
            (size_t)current * 2 + (size_t)scope];
        if (!probe_candidate(resolver, candidate, scope,
                             resolver->types[current].type_name))
        {
            return 0;
        }
        status = candidate->status;
        if (status == ICON_PROBE_ERROR ||
            status == ICON_PROBE_UNAVAILABLE)
        {
            IconStatus resolution_status =
                status == ICON_PROBE_UNAVAILABLE
                    ? ICON_STATUS_UNAVAILABLE : ICON_STATUS_ERROR;

            if (!set_resolution(resolution_out, resolution_status,
                                scope,
                                resolver->types[current].type_name,
                                candidate, candidate->error_code))
            {
                return 0;
            }
            resolution_out->direct_status =
                direct_candidate->source_scope == scope
                    ? direct_status
                    : ICON_PROBE_MISSING;
            return 1;
        }
        if (status == ICON_PROBE_FOUND)
        {
            if (!set_resolution(resolution_out, ICON_STATUS_INHERITED,
                                scope,
                                resolver->types[current].type_name,
                                candidate, 0))
            {
                return 0;
            }
            resolution_out->direct_status =
                direct_candidate->source_scope == scope
                    ? direct_status
                    : ICON_PROBE_MISSING;
            return 1;
        }
    }

    for (fallback_index = 0; fallback_index < 2; fallback_index++)
    {
        size_t fallback_type_index = 0;
        const char *fallback_name = fallback_names[fallback_index];
        IconCandidate *candidate;
        IconProbeStatus status;
        int fallback_type_found = icon_resolver_find_type(
            resolver->types, resolver->type_count, fallback_name,
            &fallback_type_index);

        if (fallback_type_found < 0)
        {
            if (!set_resolution(resolution_out, ICON_STATUS_ERROR,
                                scope, fallback_name, NULL, 0))
            {
                return 0;
            }
            resolution_out->direct_status =
                direct_candidate->source_scope == scope
                    ? direct_status
                    : ICON_PROBE_MISSING;
            return 1;
        }
        if (fallback_type_found == 1)
        {
            fallback_name = resolver->types[fallback_type_index].type_name;
            candidate = &resolver->type_candidates[
                fallback_type_index * 2 + (size_t)scope];
        }
        else
        {
            candidate = &resolver->fallback_candidates[
                (size_t)scope][fallback_index];
        }

        if (!probe_candidate(resolver, candidate, scope, fallback_name))
        {
            return 0;
        }
        status = candidate->status;
        if (status == ICON_PROBE_ERROR ||
            status == ICON_PROBE_UNAVAILABLE)
        {
            IconStatus resolution_status =
                status == ICON_PROBE_UNAVAILABLE
                    ? ICON_STATUS_UNAVAILABLE : ICON_STATUS_ERROR;

            if (!set_resolution(resolution_out, resolution_status,
                                scope, fallback_name,
                                candidate, candidate->error_code))
            {
                return 0;
            }
            resolution_out->direct_status =
                direct_candidate->source_scope == scope
                    ? direct_status
                    : ICON_PROBE_MISSING;
            return 1;
        }
        if (status == ICON_PROBE_FOUND)
        {
            if (!set_resolution(resolution_out, ICON_STATUS_FALLBACK,
                                scope, fallback_name,
                                candidate, 0))
            {
                return 0;
            }
            resolution_out->direct_status =
                direct_candidate->source_scope == scope
                    ? direct_status
                    : ICON_PROBE_MISSING;
            return 1;
        }
    }

    if (!set_resolution(resolution_out, ICON_STATUS_MISSING,
                        scope, NULL, NULL, 0))
    {
        return 0;
    }
    resolution_out->direct_status =
        direct_candidate->source_scope == scope
            ? direct_status
            : ICON_PROBE_MISSING;
    return 1;
}

int icon_resolutions_equivalent(const IconResolution *left,
                                const IconResolution *right)
{
    size_t index;

    if (left == NULL || right == NULL)
    {
        return -1;
    }
    if (left->status == ICON_STATUS_ERROR ||
        right->status == ICON_STATUS_ERROR ||
        left->status == ICON_STATUS_UNAVAILABLE ||
        right->status == ICON_STATUS_UNAVAILABLE ||
        left->used_fallback || right->used_fallback ||
        (left->status == ICON_STATUS_MISSING &&
         right->status == ICON_STATUS_MISSING))
    {
        return -1;
    }
    if (left->status != right->status)
    {
        return 0;
    }

    if (strcmp(left->source_type, right->source_type) != 0 ||
        left->icon_type != right->icon_type)
    {
        return 0;
    }
    if (left->default_tool == NULL || right->default_tool == NULL)
    {
        if (left->default_tool != right->default_tool)
        {
            return 0;
        }
    }
    else if (strcmp(left->default_tool, right->default_tool) != 0)
    {
        return 0;
    }
    if (left->tooltype_count != right->tooltype_count ||
        left->empty_tooltype_count != right->empty_tooltype_count ||
        left->tooltypes_readable != right->tooltypes_readable)
    {
        return 0;
    }
    for (index = 0; index < left->tooltype_count; index++)
    {
        if (left->tooltypes[index] == NULL ||
            right->tooltypes[index] == NULL ||
            strcmp(left->tooltypes[index], right->tooltypes[index]) != 0)
        {
            return 0;
        }
    }
    return 1;
}

const char *icon_status_name(IconStatus status)
{
    switch (status)
    {
        case ICON_STATUS_OWN:
            return "Own";
        case ICON_STATUS_INHERITED:
            return "Inherited";
        case ICON_STATUS_FALLBACK:
            return "Fallback";
        case ICON_STATUS_MISSING:
            return "Missing";
        case ICON_STATUS_UNAVAILABLE:
            return "Unavailable";
        case ICON_STATUS_ERROR:
        default:
            return "Error";
    }
}

const char *icon_scope_name(IconScope scope)
{
    return scope == ICON_SCOPE_ACTIVE ? "Active" : "Persistent";
}

const char *icon_scope_directory(IconScope scope)
{
    return scope == ICON_SCOPE_ACTIVE ? "ENV:Sys" : "ENVARC:Sys";
}
