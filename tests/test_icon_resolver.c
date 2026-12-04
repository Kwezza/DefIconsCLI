#include "commands.h"
#include "icon_resolver.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct FakeIcon {
    const char *path;
    IconProbeStatus status;
    int icon_type;
    const char *default_tool;
    const char *resolved_path;
    long error_code;
    unsigned int calls;
} FakeIcon;

typedef struct FakeIcons {
    FakeIcon *icons;
    size_t count;
    int fallback_enabled;
    int force_persistent_fallback;
    unsigned int calls;
    unsigned int active_probe_calls;
} FakeIcons;

static char *copy_text(const char *text)
{
    size_t length;
    char *copy;

    if (text == NULL)
    {
        return NULL;
    }
    length = strlen(text) + 1;
    copy = (char *)malloc(length);
    if (copy != NULL)
    {
        memcpy(copy, text, length);
    }
    return copy;
}

static IconProbeStatus fake_probe(const char *path,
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
                                  void *context)
{
    FakeIcons *fake = (FakeIcons *)context;
    size_t index;

    fake->calls++;
    if (icon_resolver_path_matches_scope(path, ICON_SCOPE_ACTIVE) == 1)
    {
        fake->active_probe_calls++;
    }
    *icon_type_out = 0;
    *source_scope_out = fake->force_persistent_fallback &&
                        icon_resolver_path_matches_scope(
                            path, ICON_SCOPE_ACTIVE) == 1
        ? ICON_SCOPE_PERSISTENT
        : (icon_resolver_path_matches_scope(path, ICON_SCOPE_ACTIVE) == 1
               ? ICON_SCOPE_ACTIVE
               : ICON_SCOPE_PERSISTENT);
    *used_fallback_out = fake->force_persistent_fallback &&
                         icon_resolver_path_matches_scope(
                             path, ICON_SCOPE_ACTIVE) == 1;
    *resolved_path_out = NULL;
    *default_tool_out = NULL;
    *tooltypes_out = NULL;
    *tooltype_count_out = 0;
    *empty_tooltype_count_out = 0;
    *tooltypes_readable_out = 1;
    *error_code_out = 0;

    if (!fake->fallback_enabled &&
        (strstr(path, "def_project") != NULL ||
         strstr(path, "def_tool") != NULL))
    {
        return ICON_PROBE_MISSING;
    }

    for (index = 0; index < fake->count; index++)
    {
        FakeIcon *icon = &fake->icons[index];
        if (strcmp(path, icon->path) == 0)
        {
            icon->calls++;
            *icon_type_out = icon->icon_type;
            *error_code_out = icon->error_code;
            *resolved_path_out = copy_text(icon->resolved_path);
            if (icon->resolved_path != NULL && *resolved_path_out == NULL)
            {
                return ICON_PROBE_OUT_OF_MEMORY;
            }
            *default_tool_out = copy_text(icon->default_tool);
            if (icon->default_tool != NULL && *default_tool_out == NULL)
            {
                return ICON_PROBE_OUT_OF_MEMORY;
            }
            return icon->status;
        }
    }
    return ICON_PROBE_MISSING;
}

static int expect_status(const char *name,
                         IconResolver *resolver,
                         size_t type_index,
                         IconScope scope,
                         IconStatus expected,
                         const char *expected_source)
{
    IconResolution resolution;

    if (!icon_resolver_resolve(resolver, type_index, scope, &resolution))
    {
        fprintf(stderr, "FAIL %s: resolver allocation failed\n", name);
        return 0;
    }
    if (resolution.status != expected ||
        (expected_source != NULL &&
         strcmp(resolution.source_type, expected_source) != 0))
    {
        fprintf(stderr, "FAIL %s: got %s from %s\n", name,
                icon_status_name(resolution.status),
                resolution.source_type);
        return 0;
    }
    printf("PASS %s\n", name);
    return 1;
}

int main(void)
{
    DeficonType types[7];
    FakeIcon fake_icons[] = {
        { "ENV:Sys/def_archive", ICON_PROBE_FOUND, 4,
          "Work:Archive/Unpack", "RAM Disk:ENV/Sys/def_archive.info",
          0, 0 },
        { "ENV:Sys/def_directchild", ICON_PROBE_FOUND, 3,
          "Work:Own/Viewer", "RAM Disk:ENV/Sys/def_directchild.info",
          0, 0 },
        { "ENV:Sys/def_project", ICON_PROBE_FOUND, 4,
          NULL, "RAM Disk:ENV/Sys/def_project.info", 0, 0 },
        { "ENV:Sys/def_broken", ICON_PROBE_ERROR, 0,
          NULL, NULL, 205, 0 },
        { "ENVARC:Sys/def_lharc", ICON_PROBE_FOUND, 4,
          "Work:Saved/Unpack",
          "Workbench:Prefs/Env-Archive/Sys/def_lharc.info", 0, 0 },
        { "ENVARC:Sys/def_archive", ICON_PROBE_FOUND, 4,
          "Work:Archive/Unpack",
          "Workbench:Prefs/Env-Archive/Sys/def_archive.info", 0, 0 },
        { "ENVARC:Sys/def_broken", ICON_PROBE_ERROR, 0, NULL, NULL, 205, 0 }
    };
    FakeIcons fake;
    IconResolver resolver;
    IconResolution active;
    IconResolution persistent;
    unsigned int archive_lookups;
    int failed = 0;

    memset(types, 0, sizeof(types));
    strcpy(types[0].type_name, "archive");
    types[0].parent_index = -1;
    types[0].generation = 1;
    strcpy(types[1].type_name, "lharc");
    types[1].parent_index = 0;
    types[1].generation = 2;
    strcpy(types[2].type_name, "deep");
    types[2].parent_index = 1;
    types[2].generation = 3;
    strcpy(types[3].type_name, "directchild");
    types[3].parent_index = 0;
    types[3].generation = 2;
    strcpy(types[4].type_name, "emptyroot");
    types[4].parent_index = -1;
    types[4].generation = 1;
    strcpy(types[5].type_name, "emptychild");
    types[5].parent_index = 4;
    types[5].generation = 2;
    strcpy(types[6].type_name, "broken");
    types[6].parent_index = -1;
    types[6].generation = 1;

    fake.icons = fake_icons;
    fake.count = sizeof(fake_icons) / sizeof(fake_icons[0]);
    fake.fallback_enabled = 1;
    fake.force_persistent_fallback = 0;
    fake.calls = 0;
    fake.active_probe_calls = 0;

    if (!icon_resolver_init(&resolver, types, 7, fake_probe, &fake))
    {
        fprintf(stderr, "FAIL resolver initialization\n");
        return 1;
    }

    failed += !expect_status("own icon", &resolver, 0, ICON_SCOPE_ACTIVE,
                             ICON_STATUS_OWN, "archive");
    if (!icon_resolver_resolve(&resolver, 0, ICON_SCOPE_ACTIVE, &active) ||
        strcmp(active.logical_path, "ENV:Sys/def_archive.info") != 0 ||
        strcmp(active.icon_path,
               "RAM Disk:ENV/Sys/def_archive.info") != 0)
    {
        fprintf(stderr, "FAIL logical and physical icon paths\n");
        failed++;
    }
    else
    {
        printf("PASS logical and physical icon paths\n");
    }
    failed += !expect_status("inherited icon", &resolver, 1,
                             ICON_SCOPE_ACTIVE, ICON_STATUS_INHERITED,
                             "archive");
    failed += !expect_status("deep nearest ancestor", &resolver, 2,
                             ICON_SCOPE_ACTIVE, ICON_STATUS_INHERITED,
                             "archive");
    failed += !expect_status("child's own icon", &resolver, 3,
                             ICON_SCOPE_ACTIVE, ICON_STATUS_OWN,
                             "directchild");
    failed += !expect_status("generic fallback", &resolver, 5,
                             ICON_SCOPE_ACTIVE, ICON_STATUS_FALLBACK,
                             "project");
    failed += !expect_status("malformed icon error", &resolver, 6,
                             ICON_SCOPE_ACTIVE, ICON_STATUS_ERROR,
                             "broken");

    if (!icon_resolver_resolve(&resolver, 1, ICON_SCOPE_ACTIVE, &active) ||
        !icon_resolver_resolve(&resolver, 1, ICON_SCOPE_PERSISTENT,
                               &persistent))
    {
        fprintf(stderr, "FAIL scope resolution\n");
        failed++;
    }
    else if (active.status != ICON_STATUS_INHERITED ||
             persistent.status != ICON_STATUS_OWN ||
             icon_resolutions_equivalent(&active, &persistent))
    {
        fprintf(stderr, "FAIL active/persistent difference\n");
        failed++;
    }
    else
    {
        printf("PASS active/persistent difference\n");
    }

    if (!icon_resolver_resolve(&resolver, 0, ICON_SCOPE_ACTIVE, &active) ||
        !icon_resolver_resolve(&resolver, 0, ICON_SCOPE_PERSISTENT,
                               &persistent))
    {
        fprintf(stderr, "FAIL same association resolution\n");
        failed++;
    }
    else if (active.source_scope == persistent.source_scope ||
             strcmp(active.icon_path, persistent.icon_path) == 0 ||
             icon_resolutions_equivalent(&active, &persistent) != 1)
    {
        fprintf(stderr,
                "FAIL equivalent association across different physical paths\n");
        failed++;
    }
    else
    {
        printf("PASS equivalent association across different physical paths\n");
        persistent.default_tool = "Work:Other/Unpack";
        if (icon_resolutions_equivalent(&active, &persistent) != 0)
        {
            fprintf(stderr, "FAIL genuine metadata difference\n");
            failed++;
        }
        else
        {
            printf("PASS genuine metadata difference\n");
        }
    }

    archive_lookups = fake_icons[0].calls;
    if (archive_lookups != 1)
    {
        fprintf(stderr, "FAIL shared ancestor was probed %u times\n",
                archive_lookups);
        failed++;
    }
    else
    {
        printf("PASS candidate cache\n");
    }

    {
        size_t found_index = 0;
        if (icon_resolver_find_type(types, 7, "LhArC", &found_index) != 1 ||
            found_index != 1)
        {
            fprintf(stderr, "FAIL case-insensitive type lookup\n");
            failed++;
        }
        else
        {
            printf("PASS case-insensitive type lookup\n");
        }
    }

    if (icon_resolver_path_matches_scope(
            "RAM:Env/Sys/def_mod.info", ICON_SCOPE_ACTIVE) != 1 ||
        icon_resolver_path_matches_scope(
            "RAM Disk:ENV/Sys/def_mod.info", ICON_SCOPE_ACTIVE) != 1 ||
        icon_resolver_path_matches_scope(
            "Workbench:Prefs/Env-Archive/Sys/def_mod.info",
            ICON_SCOPE_ACTIVE) != 0 ||
        icon_resolver_path_matches_scope(
            "ENVARC:Sys/def_mod.info", ICON_SCOPE_PERSISTENT) != 1 ||
        icon_resolver_path_matches_scope(
            "RAM:Env/Sys/def_mod.info", ICON_SCOPE_PERSISTENT) != 0 ||
        icon_resolver_path_matches_scope(
            "RAM Disk:ENV/Sys/def_mod.info", ICON_SCOPE_PERSISTENT) != 0 ||
        icon_resolver_path_matches_scope(
            "Work:Unknown/def_mod.info", ICON_SCOPE_ACTIVE) != -1)
    {
        fprintf(stderr, "FAIL physical path scope validation\n");
        failed++;
    }
    else
    {
        printf("PASS physical path scope validation\n");
    }

    icon_resolver_dispose(&resolver);

    fake.fallback_enabled = 0;
    fake.force_persistent_fallback = 1;
    if (!icon_resolver_init(&resolver, types, 7, fake_probe, &fake))
    {
        fprintf(stderr, "FAIL persistent-fallback resolver initialization\n");
        return 1;
    }
    if (!icon_resolver_resolve(&resolver, 0, ICON_SCOPE_ACTIVE, &active) ||
        active.status != ICON_STATUS_OWN ||
        active.source_scope != ICON_SCOPE_PERSISTENT ||
        active.direct_status != ICON_PROBE_MISSING)
    {
        fprintf(stderr, "FAIL persistent fallback scope labeling\n");
        failed++;
    }
    else
    {
        printf("PASS persistent fallback scope labeling\n");
    }
    if (!icon_resolver_resolve(&resolver, 0, ICON_SCOPE_PERSISTENT,
                               &persistent) ||
        icon_resolutions_equivalent(&active, &persistent) != -1)
    {
        fprintf(stderr,
                "FAIL persistent fallback compared as active association\n");
        failed++;
    }
    else
    {
        printf("PASS persistent fallback is not compared as active\n");
    }
    icon_resolver_dispose(&resolver);

    fake.force_persistent_fallback = 0;
    if (!icon_resolver_init(&resolver, types, 7, fake_probe, &fake))
    {
        fprintf(stderr, "FAIL second resolver initialization\n");
        return 1;
    }
    failed += !expect_status("missing icon", &resolver, 5,
                             ICON_SCOPE_ACTIVE, ICON_STATUS_MISSING, NULL);
    if (!icon_resolver_resolve(&resolver, 5, ICON_SCOPE_ACTIVE, &active) ||
        !icon_resolver_resolve(&resolver, 5, ICON_SCOPE_ACTIVE,
                               &persistent))
    {
        fprintf(stderr, "FAIL missing association comparison\n");
        failed++;
    }
    else if (icon_resolutions_equivalent(&active, &persistent) != -1)
    {
        fprintf(stderr, "FAIL missing icons reported as comparable\n");
        failed++;
    }
    else
    {
        printf("PASS missing icons are not compared as associations\n");
    }

    types[4].parent_index = 5;
    types[5].parent_index = 4;
    icon_resolver_dispose(&resolver);
    if (!icon_resolver_init(&resolver, types, 7, fake_probe, &fake))
    {
        fprintf(stderr, "FAIL cycle resolver initialization\n");
        return 1;
    }
    failed += !expect_status("parent cycle guard", &resolver, 5,
                             ICON_SCOPE_ACTIVE, ICON_STATUS_ERROR, NULL);
    icon_resolver_dispose(&resolver);

    types[4].parent_index = -1;
    types[5].parent_index = 4;
    if (!icon_resolver_init(&resolver, types, 7, fake_probe, &fake))
    {
        fprintf(stderr, "FAIL archive-first resolver initialization\n");
        return 1;
    }
    fake.active_probe_calls = 0;
    if (command_list_icons(&resolver, types, 7, "ENV:deficons.prefs") !=
            COMMAND_RESOLUTION_ERROR ||
        fake.active_probe_calls != 0)
    {
        fprintf(stderr, "FAIL LIST ICONS probed active ENV paths\n");
        failed++;
    }
    else
    {
        printf("PASS LIST ICONS avoids active probes and surfaces saved errors\n");
    }
    fake.active_probe_calls = 0;
    if (command_list_inherited(&resolver, types, 7,
                               "ENV:deficons.prefs") !=
            COMMAND_RESOLUTION_ERROR ||
        fake.active_probe_calls != 0)
    {
        fprintf(stderr,
                "FAIL LIST INHERITED did not report persistent ownership/errors\n");
        failed++;
    }
    else
    {
        printf("PASS LIST INHERITED uses persistent ownership\n");
    }
    icon_resolver_dispose(&resolver);

    if (failed != 0)
    {
        fprintf(stderr, "%d icon resolver test(s) failed\n", failed);
        return 1;
    }
    printf("All icon resolver tests passed\n");
    return 0;
}
