#include "icon_mutation.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct FakeMutationFs {
    int source_present;
    int active_present;
    int persistent_present;
    int active_error;
    int persistent_error;
    int alias_destinations;
    int identity_alias_destinations;
    int archive_alias;
    int classify_indeterminate;
    int alias_source_to_active;
    int active_reflects_persistent;
    int fail_active_install;
    int fail_persistent_install;
    IconMutationTransactionState active_transaction_state;
    IconMutationTransactionState persistent_transaction_state;
    long install_primary_error;
    long install_cleanup_error;
    long install_rollback_error;
    int program_exists;
    unsigned int install_calls;
    char active_tool[DEFICONS_ICON_PATH_MAX];
    char persistent_tool[DEFICONS_ICON_PATH_MAX];
    char installed_source[DEFICONS_ICON_PATH_MAX];
    char installed_active_tool[DEFICONS_ICON_PATH_MAX];
    char installed_persistent_tool[DEFICONS_ICON_PATH_MAX];
} FakeMutationFs;

typedef struct Fixture {
    DeficonType types[3];
    FakeMutationFs fs;
    IconResolver resolver;
} Fixture;

static const char active_target[] = "ENV:Sys/def_mod.info";
static const char persistent_target[] = "ENVARC:Sys/def_mod.info";
static const char source_icon[] = "Work:Icons/ZIP.info";
static const char music_active[] = "ENV:Sys/def_music.info";
static const char music_persistent[] = "ENVARC:Sys/def_music.info";
static const char source_tool[] = "Work:Tools/Source Player";
static const char music_tool[] = "Work:Tools/Music Player";
static const char active_tool[] = "Work:Tools/Active Player";
static const char persistent_tool[] = "Work:Tools/Saved Player";

static char *duplicate_text(const char *text)
{
    size_t size;
    char *copy;

    if (text == NULL)
    {
        return NULL;
    }
    size = strlen(text) + 1;
    copy = (char *)malloc(size);
    if (copy != NULL)
    {
        memcpy(copy, text, size);
    }
    return copy;
}

static IconProbeStatus fake_probe(const char *path,
                                 int *icon_type_out,
                                 IconScope *source_scope_out,
                                 int *used_fallback_out,
                                 char **resolved_path_out,
                                 char **default_tool_out,
                                 size_t *tooltype_count_out,
                                 size_t *empty_tooltype_count_out,
                                 int *tooltypes_readable_out,
                                 long *error_code_out,
                                 void *context)
{
    FakeMutationFs *fs = (FakeMutationFs *)context;
    const char *resolved = NULL;
    const char *tool = NULL;

    *icon_type_out = 4;
    *source_scope_out = strncmp(path, "ENV:", 4) == 0
        ? ICON_SCOPE_ACTIVE : ICON_SCOPE_PERSISTENT;
    *used_fallback_out = 0;
    *resolved_path_out = NULL;
    *default_tool_out = NULL;
    *tooltype_count_out = 0;
    *empty_tooltype_count_out = 0;
    *tooltypes_readable_out = 1;
    *error_code_out = 0;

    if (strstr(path, "def_music") != NULL)
    {
        resolved = *source_scope_out == ICON_SCOPE_ACTIVE
            ? "RAM Disk:ENV/Sys/def_music.info"
            : "Workbench:Prefs/Env-Archive/Sys/def_music.info";
        tool = music_tool;
    }
    else if (strstr(path, "def_mod") != NULL)
    {
        if (*source_scope_out == ICON_SCOPE_ACTIVE && fs->active_present)
        {
            resolved = "RAM Disk:ENV/Sys/def_mod.info";
            tool = fs->active_tool;
        }
        else if (*source_scope_out == ICON_SCOPE_PERSISTENT &&
                 fs->persistent_present)
        {
            resolved = "Workbench:Prefs/Env-Archive/Sys/def_mod.info";
            tool = fs->persistent_tool;
        }
    }
    if (resolved == NULL)
    {
        return ICON_PROBE_MISSING;
    }
    *resolved_path_out = duplicate_text(resolved);
    *default_tool_out = duplicate_text(tool);
    if (*resolved_path_out == NULL || (tool != NULL && *default_tool_out == NULL))
    {
        free(*resolved_path_out);
        free(*default_tool_out);
        *resolved_path_out = NULL;
        *default_tool_out = NULL;
        return ICON_PROBE_OUT_OF_MEMORY;
    }
    return ICON_PROBE_FOUND;
}

static int copy_path(char *destination,
                     size_t destination_size,
                     const char *path)
{
    int length = snprintf(destination, destination_size, "%s", path);
    return length >= 0 && (size_t)length < destination_size;
}

static IconClonePathStatus fake_inspect(const char *path,
                                        char *canonical_path,
                                        size_t canonical_path_size,
                                        long *error_code_out,
                                        void *context)
{
    FakeMutationFs *fs = (FakeMutationFs *)context;
    int present = 0;
    const char *canonical = path;

    *error_code_out = 0;
    canonical_path[0] = '\0';
    if (strcmp(path, active_target) == 0)
    {
        if (fs->active_error)
        {
            *error_code_out = 224;
            return ICON_CLONE_PATH_ERROR;
        }
        present = fs->active_present;
        canonical = "RAM Disk:ENV/Sys/def_mod.info";
    }
    else if (strcmp(path, persistent_target) == 0)
    {
        if (fs->persistent_error)
        {
            *error_code_out = 224;
            return ICON_CLONE_PATH_ERROR;
        }
        present = fs->persistent_present;
        canonical = "Workbench:Prefs/Env-Archive/Sys/def_mod.info";
    }
    else if (strcmp(path, source_icon) == 0)
    {
        present = fs->source_present;
        canonical = "Work:Icons/ZIP.info";
    }
    if (!present)
    {
        return ICON_CLONE_PATH_MISSING;
    }
    if (!copy_path(canonical_path, canonical_path_size, canonical))
    {
        *error_code_out = 120;
        return ICON_CLONE_PATH_ERROR;
    }
    return ICON_CLONE_PATH_FOUND;
}

static IconCloneOperationStatus fake_canonicalize(
    const char *path,
    char *canonical_path,
    size_t canonical_path_size,
    long *error_code_out,
    void *context)
{
    FakeMutationFs *fs = (FakeMutationFs *)context;
    const char *canonical = path;

    *error_code_out = 0;
    if (fs->alias_destinations &&
        (strcmp(path, active_target) == 0 ||
         strcmp(path, persistent_target) == 0))
    {
        canonical = "Workbench:Shared/Sys/def_mod.info";
    }
    else if (fs->alias_source_to_active && strcmp(path, active_target) == 0)
    {
        canonical = "Work:Icons/ZIP.info";
    }
    else if (strcmp(path, active_target) == 0)
    {
        canonical = "RAM Disk:ENV/Sys/def_mod.info";
    }
    else if (strcmp(path, persistent_target) == 0)
    {
        canonical = "Workbench:Prefs/Env-Archive/Sys/def_mod.info";
    }
    else if (strcmp(path, source_icon) == 0)
    {
        canonical = "Work:Icons/ZIP.info";
    }
    if (!copy_path(canonical_path, canonical_path_size, canonical))
    {
        *error_code_out = 120;
        return ICON_CLONE_OPERATION_ERROR;
    }
    return ICON_CLONE_OPERATION_SUCCESS;
}

static IconMutationIconStatus fake_inspect_icon(
    const char *path,
    char *default_tool,
    size_t default_tool_size,
    long *error_code_out,
    void *context)
{
    FakeMutationFs *fs = (FakeMutationFs *)context;
    const char *tool = NULL;

    *error_code_out = 0;
    if (strcmp(path, source_icon) == 0 && fs->source_present)
    {
        tool = source_tool;
    }
    else if (strcmp(path, active_target) == 0 && fs->active_present)
    {
        tool = fs->active_tool;
    }
    else if (strcmp(path, "RAM Disk:ENV/Sys/def_mod.info") == 0 &&
             fs->active_present)
    {
        tool = fs->active_tool;
    }
    else if (strcmp(path,
                    "Workbench:Prefs/Env-Archive/Sys/def_mod.info") == 0 &&
             fs->persistent_present)
    {
        tool = fs->persistent_tool;
    }
    else if (strcmp(path, persistent_target) == 0 && fs->persistent_present)
    {
        tool = fs->persistent_tool;
    }
    else if (strcmp(path, music_active) == 0 ||
             strcmp(path, music_persistent) == 0 ||
              strcmp(path,
                  "RAM Disk:ENV/Sys/def_music.info") == 0 ||
             strcmp(path,
                    "Workbench:Prefs/Env-Archive/Sys/def_music.info") == 0)
    {
        tool = music_tool;
    }
    else
    {
        *error_code_out = 205;
        return ICON_MUTATION_ICON_INVALID;
    }
    if (tool == NULL || !copy_path(default_tool, default_tool_size, tool))
    {
        *error_code_out = 120;
        return ICON_MUTATION_ICON_INVALID;
    }
    return ICON_MUTATION_ICON_VALID;
}

static IconClonePathRelation fake_classify_paths(
    const char *left,
    const char *right,
    long *error_code_out,
    void *context)
{
    FakeMutationFs *fs = (FakeMutationFs *)context;
    int archive_pair = strstr(left, "SYS:Prefs/Env-Archive/Sys/") != NULL ||
        strstr(right, "SYS:Prefs/Env-Archive/Sys/") != NULL;

    *error_code_out = 0;
    if (fs->classify_indeterminate)
    {
        *error_code_out = 224;
        return ICON_CLONE_PATH_INDETERMINATE;
    }
    if ((fs->identity_alias_destinations &&
         strcmp(left, active_target) == 0 &&
         strcmp(right, persistent_target) == 0) ||
        (fs->archive_alias && archive_pair) ||
        fs->alias_destinations ||
        (fs->alias_source_to_active &&
         ((strcmp(left, source_icon) == 0 &&
           strcmp(right, active_target) == 0) ||
          (strcmp(right, source_icon) == 0 &&
           strcmp(left, active_target) == 0))))
    {
        return ICON_CLONE_PATH_ALIAS;
    }
    return ICON_CLONE_PATH_DISTINCT;
}

static int fake_program_exists(const char *path,
                               long *error_code_out,
                               void *context)
{
    FakeMutationFs *fs = (FakeMutationFs *)context;
    (void)path;
    *error_code_out = 0;
    return fs->program_exists;
}

static IconMutationInstallStatus fake_install(
    const char *source_path,
    const char *destination_path,
    int override_default_tool,
    const char *default_tool,
    int replace,
    char *backup_path,
    size_t backup_path_size,
    long *error_code_out,
    void *context)
{
    FakeMutationFs *fs = (FakeMutationFs *)context;
    int *present;
    char *tool;
    int fail;

    fs->install_calls++;
    *error_code_out = 0;
    if (!copy_path(fs->installed_source, sizeof(fs->installed_source),
                   source_path))
    {
        *error_code_out = 120;
        return ICON_MUTATION_INSTALL_FAILED;
    }
    if (strcmp(destination_path, active_target) == 0)
    {
        present = &fs->active_present;
        tool = fs->installed_active_tool;
        fail = fs->fail_active_install;
    }
    else
    {
        present = &fs->persistent_present;
        tool = fs->installed_persistent_tool;
        fail = fs->fail_persistent_install;
    }
    if (fail || (*present && !replace))
    {
        *error_code_out = 221;
        return ICON_MUTATION_INSTALL_FAILED;
    }
    if (*present &&
        !copy_path(backup_path, backup_path_size,
                   "RAM:DefIconsCLI-test-backup/original.info"))
    {
        *error_code_out = 120;
        return ICON_MUTATION_INSTALL_FAILED;
    }
    if (!copy_path(tool, DEFICONS_ICON_PATH_MAX,
                   override_default_tool ? default_tool : source_tool))
    {
        *error_code_out = 120;
        return ICON_MUTATION_INSTALL_FAILED;
    }
    *present = 1;
    return ICON_MUTATION_INSTALL_SUCCESS;
}

static IconMutationInstallStatus fake_install_detailed(
    const char *source_path,
    const char *destination_path,
    int override_default_tool,
    const char *default_tool,
    int replace,
    char *backup_path,
    size_t backup_path_size,
    IconMutationTransaction *transaction_out,
    void *context)
{
    FakeMutationFs *fs = (FakeMutationFs *)context;
    long ignored_error = 0;
    IconMutationInstallStatus status = fake_install(
        source_path, destination_path, override_default_tool, default_tool,
        replace, backup_path, backup_path_size, &ignored_error, context);
    IconMutationTransactionState requested_state =
        strcmp(destination_path, active_target) == 0
            ? fs->active_transaction_state
            : fs->persistent_transaction_state;

    memset(transaction_out, 0, sizeof(*transaction_out));
    copy_path(transaction_out->source_path,
              sizeof(transaction_out->source_path), source_path);
    copy_path(transaction_out->destination_path,
              sizeof(transaction_out->destination_path), destination_path);
    copy_path(transaction_out->phase, sizeof(transaction_out->phase),
              "replacement");
    copy_path(transaction_out->operation,
              sizeof(transaction_out->operation), "Rename staged icon");
    transaction_out->state = requested_state !=
            ICON_MUTATION_TRANSACTION_UNKNOWN
        ? requested_state
        : (status == ICON_MUTATION_INSTALL_SUCCESS
            ? ICON_MUTATION_TRANSACTION_SUCCESS
            : ICON_MUTATION_TRANSACTION_FAILED_WITHOUT_CHANGE);
    transaction_out->primary_error = fs->install_primary_error != 0
        ? fs->install_primary_error : ignored_error;
    transaction_out->cleanup_error = fs->install_cleanup_error;
    transaction_out->rollback_error = fs->install_rollback_error;
    transaction_out->destination_verified =
        transaction_out->state == ICON_MUTATION_TRANSACTION_SUCCESS ||
        transaction_out->state ==
            ICON_MUTATION_TRANSACTION_COMMITTED_WITH_CLEANUP_ERROR;
    return status;
}

static IconMutationIconStatus fake_verify_icon(
    const char *source_path,
    const char *destination_path,
    int override_default_tool,
    const char *default_tool,
    long *error_code_out,
    void *context)
{
    FakeMutationFs *fs = (FakeMutationFs *)context;
    const char *expected = override_default_tool
        ? default_tool : source_tool;

    (void)source_path;
    *error_code_out = 0;
    if (fs->active_reflects_persistent &&
        strcmp(destination_path, active_target) == 0 &&
        strcmp(expected, fs->installed_persistent_tool) == 0)
    {
        return ICON_MUTATION_ICON_VALID;
    }
    *error_code_out = 206;
    return ICON_MUTATION_ICON_INVALID;
}

static const IconMutationFileOps fake_file_ops = {
    fake_inspect,
    fake_canonicalize,
    fake_classify_paths,
    fake_inspect_icon,
    fake_program_exists,
    fake_install,
    fake_install_detailed,
    fake_install_detailed,
    fake_verify_icon
};

static void initialize_fixture(Fixture *fixture)
{
    memset(fixture, 0, sizeof(*fixture));
    strcpy(fixture->types[0].type_name, "music");
    fixture->types[0].parent_index = -1;
    fixture->types[0].generation = 1;
    strcpy(fixture->types[1].type_name, "mod");
    fixture->types[1].parent_index = 0;
    fixture->types[1].generation = 2;
    strcpy(fixture->types[2].type_name, "wav");
    fixture->types[2].parent_index = 0;
    fixture->types[2].generation = 2;
    fixture->fs.source_present = 1;
    fixture->fs.program_exists = 1;
    strcpy(fixture->fs.active_tool, active_tool);
    strcpy(fixture->fs.persistent_tool, persistent_tool);
    if (!icon_resolver_init(&fixture->resolver, fixture->types, 3,
                            fake_probe, &fixture->fs))
    {
        fprintf(stderr, "FAIL mutation fixture resolver initialization\n");
        exit(2);
    }
}

static void dispose_fixture(Fixture *fixture)
{
    icon_resolver_dispose(&fixture->resolver);
}

static int expect(int condition, const char *name)
{
    if (!condition)
    {
        fprintf(stderr, "FAIL %s\n", name);
        return 0;
    }
    printf("PASS %s\n", name);
    return 1;
}

static IconMutationStatus run_mutation(Fixture *fixture,
                                       const IconMutationRequest *request,
                                       IconMutationReport *report)
{
    static const IconMutationRoots roots = {
        "ENV:Sys",
        "ENVARC:Sys"
    };

    return icon_mutation_run(&fixture->resolver, fixture->types, 3, 1,
                             request, &roots, &fake_file_ops,
                             &fixture->fs, report);
}

int main(void)
{
    Fixture fixture;
    IconMutationRequest request;
    IconMutationReport report;
    int failed = 0;

    failed += !expect(
        !icon_mutation_library_version_supported(43) &&
        icon_mutation_library_version_supported(44) &&
        icon_mutation_library_version_supported(47),
        "icon.library v44 API guard remains mandatory");

    initialize_fixture(&fixture);
    memset(&request, 0, sizeof(request));
    request.kind = ICON_MUTATION_SETICON;
    request.mode = ICON_MUTATION_DRYRUN;
    request.policy = ICON_MUTATION_PRESERVE_TOOL;
    request.type_name = "mod";
    request.icon_path = source_icon;
    failed += !expect(run_mutation(&fixture, &request, &report) ==
                          ICON_MUTATION_SUCCESS &&
                      strcmp(report.resulting_default_tool, music_tool) == 0 &&
                 strcmp(report.persistent_default_tool, music_tool) == 0 &&
                      report.active_state == ICON_CLONE_TARGET_NOT_PRESENT &&
                      fixture.fs.install_calls == 0,
                      "SETICON DRYRUN preserves inherited tool without writes");
    dispose_fixture(&fixture);

        initialize_fixture(&fixture);
        fixture.fs.active_present = 1;
        fixture.fs.persistent_present = 1;
        request.mode = ICON_MUTATION_SAVE;
        request.replace = 1;
        failed += !expect(run_mutation(&fixture, &request, &report) ==
                     ICON_MUTATION_SUCCESS &&
                 strcmp(fixture.fs.installed_active_tool,
                     active_tool) == 0 &&
                 strcmp(fixture.fs.installed_persistent_tool,
                     persistent_tool) == 0 &&
                 strcmp(report.resulting_default_tool,
                     active_tool) == 0 &&
                 strcmp(report.persistent_default_tool,
                     persistent_tool) == 0,
                 "SETICON SAVE preserves each scope's direct tool");
        dispose_fixture(&fixture);

        initialize_fixture(&fixture);
        fixture.fs.persistent_present = 1;
        request.mode = ICON_MUTATION_APPLY;
        request.replace = 1;
        failed += !expect(run_mutation(&fixture, &request, &report) ==
                     ICON_MUTATION_SUCCESS &&
                 strcmp(fixture.fs.installed_active_tool,
                     music_tool) == 0 &&
                 fixture.fs.install_calls == 1,
                 "SETICON APPLY preserves active-scope tool");
        dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    fixture.fs.active_present = 1;
    request.mode = ICON_MUTATION_APPLY;
    request.replace = 0;
    failed += !expect(run_mutation(&fixture, &request, &report) ==
                          ICON_MUTATION_REFUSED &&
                      fixture.fs.install_calls == 0,
                      "Existing destination requires explicit REPLACE");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    fixture.fs.active_present = 1;
    request.mode = ICON_MUTATION_APPLY;
    request.replace = 1;
    failed += !expect(run_mutation(&fixture, &request, &report) ==
                          ICON_MUTATION_SUCCESS &&
                      strcmp(fixture.fs.installed_active_tool,
                             active_tool) == 0 &&
                      report.active_backup[0] != '\0' &&
                      fixture.fs.install_calls == 1,
                      "SETICON REPLACE backs up and preserves active tool");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    request.mode = ICON_MUTATION_SAVE;
    request.replace = 0;
    request.policy = ICON_MUTATION_USE_SOURCE;
    failed += !expect(run_mutation(&fixture, &request, &report) ==
                          ICON_MUTATION_SUCCESS &&
                      strcmp(fixture.fs.installed_active_tool,
                             source_tool) == 0 &&
                      strcmp(fixture.fs.installed_persistent_tool,
                             source_tool) == 0 &&
                      fixture.fs.install_calls == 2,
                      "USESOURCE SAVE uses source metadata in both scopes");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    memset(&request, 0, sizeof(request));
    request.kind = ICON_MUTATION_SETTOOL;
    request.mode = ICON_MUTATION_DRYRUN;
    request.type_name = "mod";
    request.tool_path = "Work:Programs/Player With Space/Player";
    fixture.fs.program_exists = 0;
    failed += !expect(run_mutation(&fixture, &request, &report) ==
                          ICON_MUTATION_SUCCESS &&
                      strcmp(report.effective_source_type, "music") == 0 &&
                      report.program_missing &&
                     strcmp(report.source_path,
                         "Workbench:Prefs/Env-Archive/Sys/def_music.info") == 0 &&
                      strcmp(report.resulting_default_tool,
                             request.tool_path) == 0 &&
                      fixture.fs.install_calls == 0,
                      "SETTOOL DRYRUN resolves inheritance and warns on missing path");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    memset(&request, 0, sizeof(request));
    request.kind = ICON_MUTATION_SETTOOL;
    request.mode = ICON_MUTATION_APPLY;
    request.type_name = "mod";
    request.tool_path = "Work:Programs/Player/Player";
    failed += !expect(
        run_mutation(&fixture, &request, &report) == ICON_MUTATION_SUCCESS &&
        strcmp(report.resulting_default_tool, request.tool_path) == 0 &&
        report.persistent_default_tool[0] == '\0' &&
        !fixture.fs.persistent_present &&
        fixture.fs.install_calls == 1,
        "SETTOOL APPLY reports the persistent Default Tool as unchanged");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    memset(&request, 0, sizeof(request));
    request.kind = ICON_MUTATION_SETTOOL;
    request.mode = ICON_MUTATION_SAVE;
    request.type_name = "mod";
    request.tool_path = "Work:Programs/Player/Player";
    fixture.fs.fail_active_install = 1;
    failed += !expect(run_mutation(&fixture, &request, &report) ==
                          ICON_MUTATION_PARTIAL &&
                      report.persistent_state == ICON_CLONE_TARGET_CREATED &&
                      report.active_state == ICON_CLONE_TARGET_ERROR &&
                      fixture.fs.persistent_present &&
                      !fixture.fs.active_present &&
                      fixture.fs.install_calls == 2,
                      "SETTOOL SAVE reports archive success and active failure");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    fixture.fs.alias_destinations = 1;
    request.kind = ICON_MUTATION_SETICON;
    request.mode = ICON_MUTATION_APPLY;
    request.policy = ICON_MUTATION_USE_SOURCE;
    request.type_name = "mod";
    request.icon_path = source_icon;
    failed += !expect(run_mutation(&fixture, &request, &report) ==
                          ICON_MUTATION_REFUSED &&
                      fixture.fs.install_calls == 0,
                      "Aliased ENV and ENVARC targets are refused");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    fixture.fs.identity_alias_destinations = 1;
    fixture.fs.active_present = 1;
    fixture.fs.persistent_present = 1;
    request.kind = ICON_MUTATION_SETICON;
    request.mode = ICON_MUTATION_APPLY;
    request.policy = ICON_MUTATION_USE_SOURCE;
    request.replace = 1;
    request.type_name = "mod";
    request.icon_path = source_icon;
    failed += !expect(run_mutation(&fixture, &request, &report) ==
                          ICON_MUTATION_REFUSED &&
                      fixture.fs.install_calls == 0,
                      "Existing distinct destination paths with one identity are refused");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    fixture.fs.archive_alias = 1;
    failed += !expect(run_mutation(&fixture, &request, &report) ==
                          ICON_MUTATION_REFUSED &&
                      fixture.fs.install_calls == 0,
                      "APPLY target aliasing physical archive is refused");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    fixture.fs.classify_indeterminate = 1;
    failed += !expect(run_mutation(&fixture, &request, &report) ==
                          ICON_MUTATION_ERROR &&
                      fixture.fs.install_calls == 0,
                      "Indeterminate destination identity blocks APPLY");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    memset(&request, 0, sizeof(request));
    request.kind = ICON_MUTATION_SETTOOL;
    request.mode = ICON_MUTATION_APPLY;
    request.type_name = "mod";
    request.tool_path = "Work:Programs/Player/Player";
    fixture.fs.identity_alias_destinations = 1;
    failed += !expect(run_mutation(&fixture, &request, &report) ==
                          ICON_MUTATION_REFUSED &&
                      report.reason == ICON_CLONE_REASON_ALIAS &&
                      fixture.fs.install_calls == 0,
                      "SETTOOL refuses identity-aliased targets");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    memset(&request, 0, sizeof(request));
    request.kind = ICON_MUTATION_SETICON;
    request.policy = ICON_MUTATION_USE_SOURCE;
    request.type_name = "mod";
    request.icon_path = source_icon;
    fixture.fs.alias_source_to_active = 1;
    request.mode = ICON_MUTATION_APPLY;
    failed += !expect(run_mutation(&fixture, &request, &report) ==
                          ICON_MUTATION_REFUSED &&
                      fixture.fs.install_calls == 0,
                      "SETICON source and target aliases are refused");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    memset(&request, 0, sizeof(request));
    request.kind = ICON_MUTATION_SETTOOL;
    request.mode = ICON_MUTATION_DRYRUN;
    request.type_name = "mod";
    request.tool_path = "Work:Invalid/*/Player";
    failed += !expect(run_mutation(&fixture, &request, &report) ==
                          ICON_MUTATION_ERROR &&
                      fixture.fs.install_calls == 0,
                      "SETTOOL rejects wildcard path syntax");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    memset(&request, 0, sizeof(request));
    request.kind = ICON_MUTATION_SETTOOL;
    request.mode = ICON_MUTATION_SAVE;
    request.type_name = "mod";
    request.tool_path = "Work:Programs/Player";
    fixture.fs.persistent_transaction_state =
        ICON_MUTATION_TRANSACTION_COMMITTED_WITH_CLEANUP_ERROR;
    fixture.fs.install_cleanup_error = 222;
    failed += !expect(
        run_mutation(&fixture, &request, &report) == ICON_MUTATION_SUCCESS &&
        report.persistent_transaction.state ==
            ICON_MUTATION_TRANSACTION_COMMITTED_WITH_CLEANUP_ERROR &&
        report.persistent_transaction.cleanup_error == 222 &&
        report.persistent_transaction.destination_verified &&
        fixture.fs.install_calls == 2,
        "SAVE retains committed-with-cleanup-warning state");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    memset(&request, 0, sizeof(request));
    request.kind = ICON_MUTATION_SETTOOL;
    request.mode = ICON_MUTATION_APPLY;
    request.type_name = "mod";
    request.tool_path = "Work:Programs/Player";
    request.replace = 1;
    fixture.fs.active_present = 1;
    fixture.fs.fail_active_install = 1;
    fixture.fs.active_transaction_state =
        ICON_MUTATION_TRANSACTION_FAILED_ROLLED_BACK;
    fixture.fs.install_primary_error = 203;
    failed += !expect(
        run_mutation(&fixture, &request, &report) == ICON_MUTATION_ERROR &&
        report.active_transaction.state ==
            ICON_MUTATION_TRANSACTION_FAILED_ROLLED_BACK &&
        report.active_transaction.primary_error == 203,
        "APPLY reports a verified rollback as failed");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    request.replace = 1;
    fixture.fs.active_present = 1;
    fixture.fs.fail_active_install = 1;
    fixture.fs.active_transaction_state =
        ICON_MUTATION_TRANSACTION_FAILED_ROLLBACK;
    fixture.fs.install_primary_error = 203;
    fixture.fs.install_rollback_error = 222;
    failed += !expect(
        run_mutation(&fixture, &request, &report) == ICON_MUTATION_ERROR &&
        report.active_transaction.state ==
            ICON_MUTATION_TRANSACTION_FAILED_ROLLBACK &&
        report.active_transaction.primary_error == 203 &&
        report.active_transaction.rollback_error == 222,
        "Rollback failure preserves primary and rollback DOS errors");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    fixture.fs.fail_active_install = 1;
    request.replace = 0;
    fixture.fs.active_transaction_state =
        ICON_MUTATION_TRANSACTION_DESTINATION_UNVERIFIED;
    fixture.fs.install_primary_error = 211;
    failed += !expect(
        run_mutation(&fixture, &request, &report) == ICON_MUTATION_ERROR &&
        report.active_transaction.state ==
            ICON_MUTATION_TRANSACTION_DESTINATION_UNVERIFIED &&
        !report.active_transaction.destination_verified,
        "Unverified destination is never reported as committed success");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    memset(&request, 0, sizeof(request));
    request.kind = ICON_MUTATION_SETTOOL;
    request.mode = ICON_MUTATION_SAVE;
    request.type_name = "mod";
    request.tool_path = "Work:Programs/Player";
    fixture.fs.active_reflects_persistent = 1;
    failed += !expect(
        run_mutation(&fixture, &request, &report) == ICON_MUTATION_SUCCESS &&
        fixture.fs.install_calls == 1 &&
        report.active_transaction.state ==
            ICON_MUTATION_TRANSACTION_SUCCESS &&
        report.active_transaction.destination_verified &&
        strcmp(report.active_transaction.operation,
               "Compare complete icon semantics") == 0,
        "SAVE avoids redundant active replace after semantic verification");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    memset(&request, 0, sizeof(request));
    request.kind = ICON_MUTATION_SETTOOL;
    request.mode = ICON_MUTATION_DRYRUN;
    request.type_name = "mod";
    request.clear_default_tool = 1;
    failed += !expect(
        run_mutation(&fixture, &request, &report) == ICON_MUTATION_SUCCESS &&
        report.clear_default_tool &&
        report.resulting_default_tool[0] == '\0' &&
        fixture.fs.install_calls == 0,
        "SETTOOL CLEAR DRYRUN explicitly unsets the Default Tool");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    memset(&request, 0, sizeof(request));
    request.kind = ICON_MUTATION_SETTOOL;
    request.mode = ICON_MUTATION_APPLY;
    request.type_name = "mod";
    request.clear_default_tool = 1;
    request.replace = 1;
    failed += !expect(
        run_mutation(&fixture, &request, &report) == ICON_MUTATION_SUCCESS &&
        fixture.fs.installed_active_tool[0] == '\0' &&
        !fixture.fs.persistent_present &&
        fixture.fs.install_calls == 1,
        "SETTOOL CLEAR APPLY leaves the archive unchanged");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    memset(&request, 0, sizeof(request));
    request.kind = ICON_MUTATION_SETTOOL;
    request.mode = ICON_MUTATION_SAVE;
    request.type_name = "mod";
    request.clear_default_tool = 1;
    failed += !expect(
        run_mutation(&fixture, &request, &report) == ICON_MUTATION_SUCCESS &&
        fixture.fs.installed_active_tool[0] == '\0' &&
        fixture.fs.installed_persistent_tool[0] == '\0' &&
        fixture.fs.install_calls == 2,
        "SETTOOL CLEAR SAVE unsets both configurations");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    memset(&request, 0, sizeof(request));
    request.kind = ICON_MUTATION_SETTOOL;
    request.mode = ICON_MUTATION_SAVE;
    request.type_name = "mod";
    request.tool_path = "C:List";
    request.clear_default_tool = 1;
    failed += !expect(
        run_mutation(&fixture, &request, &report) == ICON_MUTATION_ERROR &&
        report.kind == ICON_MUTATION_SETTOOL &&
        report.clear_default_tool &&
        strcmp(report.type_name, "mod") == 0 &&
        report.mode == ICON_MUTATION_SAVE &&
        fixture.fs.install_calls == 0,
        "Invalid CLEAR and TOOL request retains accurate report identity");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    memset(&request, 0, sizeof(request));
    request.kind = ICON_MUTATION_SETTOOL;
    request.mode = ICON_MUTATION_DRYRUN;
    request.type_name = "mod";
    request.tool_path = "";
    failed += !expect(
        run_mutation(&fixture, &request, &report) == ICON_MUTATION_ERROR &&
        report.kind == ICON_MUTATION_SETTOOL &&
        !report.clear_default_tool &&
        strcmp(report.type_name, "mod") == 0,
        "Empty TOOL is invalid and is not misreported as CLEAR");
    dispose_fixture(&fixture);

    if (failed != 0)
    {
        fprintf(stderr, "%d icon mutation test(s) failed\n", failed);
        return 1;
    }
    printf("All icon mutation tests passed\n");
    return 0;
}