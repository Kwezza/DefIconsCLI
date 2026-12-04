#include "icon_clone.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TEST_FILE_COUNT 12
#define TEST_FILE_BYTES 64

typedef struct FakeFile {
    char path[DEFICONS_ICON_PATH_MAX];
    unsigned char bytes[TEST_FILE_BYTES];
    size_t size;
    int present;
} FakeFile;

typedef struct FakeCloneFs {
    FakeFile files[TEST_FILE_COUNT];
    size_t file_count;
    int have_archive_icon;
    int have_lha_icon;
    int have_tool_fallback;
    int invalid_archive_icon;
    int fail_active_copy;
    int fail_persistent_copy;
    int active_copy_out_of_memory;
    int inspect_out_of_memory;
    int canonicalize_out_of_memory;
    int canonicalize_persistent_error;
    int active_error;
    int persistent_error;
    int alias_destinations;
    int identity_alias_destinations;
    int archive_alias;
    int classify_indeterminate;
    int alias_active_to_source;
    int lazy_materializes_active;
    int corrupt_lazy_active;
    unsigned int copy_calls;
} FakeCloneFs;

typedef struct TestFixture {
    DeficonType types[4];
    FakeCloneFs fs;
    IconResolver resolver;
} TestFixture;

static const char source_archive[] =
    "Workbench:Prefs/Env-Archive/Sys/def_archive.info";
static const char source_lha[] =
    "Workbench:Prefs/Env-Archive/Sys/def_lha.info";
static const char source_tool[] =
    "Workbench:Prefs/Env-Archive/Sys/def_tool.info";
static const unsigned char icon_bytes[] = {
    0x00, 0x03, 0xe9, 0x00, 0x00, 0x00, 0x04, 0x00,
    'D', 'E', 'F', 'A', 'U', 'L', 'T', ' ',
    'T', 'O', 'O', 'L', ':', 'V', 'o', 'o',
    'd', 'o', 'o', '-', 'X', 0,
    'T', 'O', 'O', 'L', 'T', 'Y', 'P', 'E',
    'S', ':', 'K', 'e', 'e', 'p', '=', 'E',
    'x', 'a', 'c', 't', 0
};

static char *copy_text(const char *text)
{
    size_t size;
    char *result;

    if (text == NULL)
    {
        return NULL;
    }
    size = strlen(text) + 1;
    result = (char *)malloc(size);
    if (result != NULL)
    {
        memcpy(result, text, size);
    }
    return result;
}

static FakeFile *find_file(FakeCloneFs *fs, const char *path)
{
    size_t index;

    for (index = 0; index < fs->file_count; index++)
    {
        if (fs->files[index].present &&
            strcmp(fs->files[index].path, path) == 0)
        {
            return &fs->files[index];
        }
    }
    return NULL;
}

static FakeFile *add_file(FakeCloneFs *fs,
                          const char *path,
                          const unsigned char *bytes,
                          size_t size)
{
    FakeFile *file;

    if (fs->file_count >= TEST_FILE_COUNT ||
        size > TEST_FILE_BYTES ||
        strlen(path) >= sizeof(fs->files[0].path))
    {
        return NULL;
    }
    file = &fs->files[fs->file_count++];
    memset(file, 0, sizeof(*file));
    strcpy(file->path, path);
    memcpy(file->bytes, bytes, size);
    file->size = size;
    file->present = 1;
    return file;
}

static void add_archive_source(FakeCloneFs *fs)
{
    fs->have_archive_icon = 1;
    (void)add_file(fs, source_archive, icon_bytes, sizeof(icon_bytes));
}

static void add_lha_source(FakeCloneFs *fs)
{
    fs->have_lha_icon = 1;
    (void)add_file(fs, source_lha, icon_bytes, sizeof(icon_bytes));
}

static void add_tool_source(FakeCloneFs *fs)
{
    fs->have_tool_fallback = 1;
    (void)add_file(fs, source_tool, icon_bytes, sizeof(icon_bytes));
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
    FakeCloneFs *fs = (FakeCloneFs *)context;
    const char *physical_path = NULL;

    *icon_type_out = 4;
    *source_scope_out =
        icon_resolver_path_matches_scope(path, ICON_SCOPE_ACTIVE) == 1
            ? ICON_SCOPE_ACTIVE : ICON_SCOPE_PERSISTENT;
    *used_fallback_out = 0;
    *resolved_path_out = NULL;
    *default_tool_out = NULL;
    *tooltypes_out = NULL;
    *tooltype_count_out = 0;
    *empty_tooltype_count_out = 0;
    *tooltypes_readable_out = 1;
    *error_code_out = 0;

    if (strstr(path, "def_archive") != NULL)
    {
        if (fs->invalid_archive_icon)
        {
            *error_code_out = 205;
            return ICON_PROBE_ERROR;
        }
        if (fs->have_archive_icon)
        {
            physical_path = source_archive;
        }
    }
    else if (strstr(path, "def_lha") != NULL && fs->have_lha_icon)
    {
        physical_path = source_lha;
    }
    else if (strstr(path, "def_tool") != NULL && fs->have_tool_fallback)
    {
        physical_path = source_tool;
    }
    else if (strstr(path, "def_project") != NULL)
    {
        return ICON_PROBE_MISSING;
    }

    if (physical_path == NULL)
    {
        return ICON_PROBE_MISSING;
    }
    *resolved_path_out = copy_text(physical_path);
    *default_tool_out = copy_text("SYS:Programs/Voodoo-X/Voodoo-X");
    if (*resolved_path_out == NULL || *default_tool_out == NULL)
    {
        free(*resolved_path_out);
        free(*default_tool_out);
        *resolved_path_out = NULL;
        *default_tool_out = NULL;
        return ICON_PROBE_OUT_OF_MEMORY;
    }
    return ICON_PROBE_FOUND;
}

static IconClonePathStatus fake_inspect(const char *path,
                                        char *canonical_path,
                                        size_t canonical_path_size,
                                        long *error_code_out,
                                        void *context)
{
    FakeCloneFs *fs = (FakeCloneFs *)context;
    FakeFile *file;

    *error_code_out = 0;
    canonical_path[0] = '\0';
    if (fs->inspect_out_of_memory &&
        strncmp(path, "ENV:", 4) == 0)
    {
        *error_code_out = 103;
        return ICON_CLONE_PATH_OUT_OF_MEMORY;
    }
    if ((fs->active_error &&
         strncmp(path, "ENV:", 4) == 0) ||
        (fs->persistent_error &&
         strncmp(path, "ENVARC:", 7) == 0))
    {
        *error_code_out = 224;
        return ICON_CLONE_PATH_ERROR;
    }
    file = find_file(fs, path);
    if (file == NULL)
    {
        return ICON_CLONE_PATH_MISSING;
    }
    if (strlen(file->path) >= canonical_path_size)
    {
        *error_code_out = 120;
        return ICON_CLONE_PATH_ERROR;
    }
    strcpy(canonical_path, file->path);
    return ICON_CLONE_PATH_FOUND;
}

static IconCloneOperationStatus fake_canonicalize_target(
    const char *path,
    char *canonical_path,
    size_t canonical_path_size,
    long *error_code_out,
    void *context)
{
    FakeCloneFs *fs = (FakeCloneFs *)context;
    const char *physical_root;
    const char *name = strrchr(path, '/');
    int length;

    *error_code_out = 0;
    if (fs->canonicalize_out_of_memory)
    {
        *error_code_out = 103;
        return ICON_CLONE_OPERATION_OUT_OF_MEMORY;
    }
    if (fs->canonicalize_persistent_error &&
        strncmp(path, "ENVARC:", 7) == 0)
    {
        *error_code_out = 218;
        return ICON_CLONE_OPERATION_ERROR;
    }
    if (name == NULL)
    {
        *error_code_out = 210;
        return ICON_CLONE_OPERATION_ERROR;
    }
    name++;
    if (fs->alias_active_to_source &&
        strncmp(path, "ENV:", 4) == 0)
    {
        physical_root = "Workbench:Prefs/Env-Archive/Sys";
        length = sprintf(canonical_path, "%s/def_archive.info",
                         physical_root);
    }
    else if (fs->alias_destinations)
    {
        physical_root = "Workbench:Prefs/Env-Archive/Sys";
        length = sprintf(canonical_path, "%s/%s", physical_root, name);
    }
    else if (strncmp(path, "ENV:", 4) == 0)
    {
        physical_root = "RAM Disk:ENV/Sys";
        length = sprintf(canonical_path, "%s/%s", physical_root, name);
    }
    else
    {
        physical_root = "Workbench:Prefs/Env-Archive/Sys";
        length = sprintf(canonical_path, "%s/%s", physical_root, name);
    }
    (void)physical_root;
    if (length < 0 || (size_t)length >= canonical_path_size)
    {
        *error_code_out = 120;
        return ICON_CLONE_OPERATION_ERROR;
    }
    return ICON_CLONE_OPERATION_SUCCESS;
}

static IconClonePathRelation fake_classify_paths(
    const char *left,
    const char *right,
    long *error_code_out,
    void *context)
{
    FakeCloneFs *fs = (FakeCloneFs *)context;
    int archive_pair = strstr(left, "SYS:Prefs/Env-Archive/Sys/") != NULL ||
        strstr(right, "SYS:Prefs/Env-Archive/Sys/") != NULL;

    *error_code_out = 0;
    if (fs->classify_indeterminate)
    {
        *error_code_out = 224;
        return ICON_CLONE_PATH_INDETERMINATE;
    }
    if ((fs->identity_alias_destinations &&
         strncmp(left, "ENV:", 4) == 0 &&
         strncmp(right, "ENVARC:", 7) == 0) ||
        (fs->archive_alias && archive_pair) ||
        fs->alias_destinations ||
        (fs->alias_active_to_source &&
         ((strncmp(left, "ENV:", 4) == 0 &&
           strstr(right, "Env-Archive") != NULL) ||
          (strncmp(right, "ENV:", 4) == 0 &&
           strstr(left, "Env-Archive") != NULL))))
    {
        return ICON_CLONE_PATH_ALIAS;
    }
    return ICON_CLONE_PATH_DISTINCT;
}

static IconCloneCopyStatus fake_copy_verified(
    const char *source_path,
    const char *destination_path,
    int *destination_created_out,
    long *error_code_out,
    void *context)
{
    FakeCloneFs *fs = (FakeCloneFs *)context;
    FakeFile *source = find_file(fs, source_path);
    int fail;

    fs->copy_calls++;
    *error_code_out = 0;
    *destination_created_out = 0;
    if (source == NULL)
    {
        *error_code_out = 205;
        return ICON_CLONE_COPY_FAILED;
    }
    fail = (fs->fail_active_copy &&
            strncmp(destination_path, "ENV:", 4) == 0) ||
           (fs->fail_persistent_copy &&
            strncmp(destination_path, "ENVARC:", 7) == 0);
    if (fail)
    {
        *error_code_out = fs->active_copy_out_of_memory &&
                          strncmp(destination_path, "ENV:", 4) == 0
            ? 103 : 221;
        return *error_code_out == 103
            ? ICON_CLONE_COPY_OUT_OF_MEMORY : ICON_CLONE_COPY_FAILED;
    }
    if (add_file(fs, destination_path, source->bytes, source->size) == NULL)
    {
        *error_code_out = 103;
        return ICON_CLONE_COPY_FAILED;
    }
    if (fs->lazy_materializes_active &&
        strncmp(destination_path, "ENVARC:", 7) == 0)
    {
        unsigned char lazy_bytes[TEST_FILE_BYTES];
        memcpy(lazy_bytes, source->bytes, source->size);
        if (fs->corrupt_lazy_active)
        {
            lazy_bytes[0] ^= 0xff;
        }
        if (find_file(fs, "ENV:Sys/def_lha.info") == NULL &&
            add_file(fs, "ENV:Sys/def_lha.info",
                     lazy_bytes, source->size) == NULL)
        {
            *error_code_out = 103;
            return ICON_CLONE_COPY_FAILED;
        }
    }
    *destination_created_out = 1;
    return ICON_CLONE_COPY_SUCCESS;
}

static IconCloneVerifyStatus fake_verify_icon(
    const char *source_path,
    const char *destination_path,
    long *error_code_out,
    void *context)
{
    FakeCloneFs *fs = (FakeCloneFs *)context;
    FakeFile *source = find_file(fs, source_path);
    FakeFile *destination = find_file(fs, destination_path);
    size_t index;

    *error_code_out = 0;
    if (source == NULL || destination == NULL)
    {
        *error_code_out = 205;
        return ICON_CLONE_VERIFY_INVALID;
    }
    if (source->size != destination->size)
    {
        *error_code_out = 217;
        return ICON_CLONE_VERIFY_INVALID;
    }
    for (index = 0; index < source->size; index++)
    {
        if (source->bytes[index] != destination->bytes[index])
        {
            *error_code_out = 217;
            return ICON_CLONE_VERIFY_INVALID;
        }
    }
    return ICON_CLONE_VERIFY_VALID;
}

static const IconCloneFileOps fake_file_ops = {
    fake_inspect,
    fake_canonicalize_target,
    fake_classify_paths,
    fake_copy_verified,
    fake_verify_icon
};

static void initialize_fixture(TestFixture *fixture)
{
    memset(fixture, 0, sizeof(*fixture));
    strcpy(fixture->types[0].type_name, "project");
    fixture->types[0].parent_index = -1;
    fixture->types[0].generation = 1;
    strcpy(fixture->types[1].type_name, "archive");
    fixture->types[1].parent_index = 0;
    fixture->types[1].generation = 2;
    strcpy(fixture->types[2].type_name, "lha");
    fixture->types[2].parent_index = 1;
    fixture->types[2].generation = 3;
    strcpy(fixture->types[3].type_name, "deep");
    fixture->types[3].parent_index = 2;
    fixture->types[3].generation = 4;
    if (!icon_resolver_init(&fixture->resolver, fixture->types, 4,
                            fake_probe, &fixture->fs))
    {
        fprintf(stderr, "FAIL clone fixture resolver initialization\n");
        exit(2);
    }
}

static void dispose_fixture(TestFixture *fixture)
{
    icon_resolver_dispose(&fixture->resolver);
}

static int run_clone(TestFixture *fixture,
                     size_t type_index,
                     IconCloneMode mode,
                     IconCloneReport *report)
{
    return icon_clone_run(&fixture->resolver, fixture->types, 4,
                          type_index, mode, &fake_file_ops,
                          &fixture->fs, report);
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

static int destinations_equal(const FakeCloneFs *fs,
                              const char *first,
                              const char *second)
{
    size_t index;
    const FakeFile *left = NULL;
    const FakeFile *right = NULL;

    for (index = 0; index < fs->file_count; index++)
    {
        if (!fs->files[index].present)
        {
            continue;
        }
        if (strcmp(fs->files[index].path, first) == 0)
        {
            left = &fs->files[index];
        }
        if (strcmp(fs->files[index].path, second) == 0)
        {
            right = &fs->files[index];
        }
    }
    return left != NULL && right != NULL &&
           left->size == right->size &&
           memcmp(left->bytes, right->bytes, left->size) == 0;
}

int main(void)
{
    TestFixture fixture;
    IconCloneReport report;
    int failed = 0;
    FakeFile *file;

    initialize_fixture(&fixture);
    add_archive_source(&fixture.fs);
    failed += !expect(run_clone(&fixture, 2, ICON_CLONE_DRYRUN, &report) ==
                          ICON_CLONE_SUCCESS &&
                      report.source_validated &&
                      strcmp(report.source_type, "archive") == 0 &&
                      report.active_state ==
                          ICON_CLONE_TARGET_NOT_PRESENT &&
                      report.persistent_state ==
                          ICON_CLONE_TARGET_NOT_PRESENT &&
                      fixture.fs.copy_calls == 0 &&
                      find_file(&fixture.fs,
                                "ENV:Sys/def_lha.info") == NULL,
                      "dry-run selects nearest ancestor without writes");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    add_archive_source(&fixture.fs);
    failed += !expect(run_clone(&fixture, 2, ICON_CLONE_APPLY, &report) ==
                          ICON_CLONE_SUCCESS &&
                      report.active_state == ICON_CLONE_TARGET_CREATED &&
                      find_file(&fixture.fs,
                                "ENVARC:Sys/def_lha.info") == NULL &&
                      destinations_equal(
                          &fixture.fs, source_archive,
                          "ENV:Sys/def_lha.info"),
                      "APPLY copies exact bytes to active scope only");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    add_archive_source(&fixture.fs);
    failed += !expect(run_clone(&fixture, 2, ICON_CLONE_SAVE, &report) ==
                          ICON_CLONE_SUCCESS &&
                      report.active_state == ICON_CLONE_TARGET_CREATED &&
                      report.persistent_state ==
                          ICON_CLONE_TARGET_CREATED &&
                      destinations_equal(
                          &fixture.fs, source_archive,
                          "ENV:Sys/def_lha.info") &&
                      destinations_equal(
                          &fixture.fs, source_archive,
                          "ENVARC:Sys/def_lha.info"),
                      "SAVE preserves all source bytes in both scopes");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    add_archive_source(&fixture.fs);
    fixture.fs.lazy_materializes_active = 1;
    failed += !expect(run_clone(&fixture, 2, ICON_CLONE_SAVE, &report) ==
                          ICON_CLONE_SUCCESS &&
                      report.active_state == ICON_CLONE_TARGET_PRESENT &&
                      report.persistent_state ==
                          ICON_CLONE_TARGET_CREATED &&
                      fixture.fs.copy_calls == 1 &&
                      destinations_equal(
                          &fixture.fs, source_archive,
                          "ENV:Sys/def_lha.info") &&
                      destinations_equal(
                          &fixture.fs, source_archive,
                          "ENVARC:Sys/def_lha.info"),
                      "SAVE accepts verified lazy-ENV materialisation");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    add_archive_source(&fixture.fs);
    fixture.fs.lazy_materializes_active = 1;
    fixture.fs.corrupt_lazy_active = 1;
    fixture.fs.fail_active_copy = 1;
    failed += !expect(run_clone(&fixture, 2, ICON_CLONE_SAVE, &report) ==
                          ICON_CLONE_PARTIAL &&
                      report.active_state == ICON_CLONE_TARGET_ERROR &&
                      report.persistent_state ==
                          ICON_CLONE_TARGET_CREATED &&
                      fixture.fs.copy_calls == 2,
                      "SAVE rejects corrupt lazy-ENV materialisation");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    add_archive_source(&fixture.fs);
    add_lha_source(&fixture.fs);
    failed += !expect(run_clone(&fixture, 3, ICON_CLONE_DRYRUN, &report) ==
                          ICON_CLONE_SUCCESS &&
                      strcmp(report.source_type, "lha") == 0,
                      "deep type uses nearest ancestor icon");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    add_tool_source(&fixture.fs);
    failed += !expect(run_clone(&fixture, 2, ICON_CLONE_DRYRUN, &report) ==
                          ICON_CLONE_SUCCESS &&
                      report.status == ICON_CLONE_SUCCESS &&
                      strcmp(report.source_type, "tool") == 0 &&
                      report.source_is_generic_fallback,
                      "generic fallback is reported as the source");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    add_archive_source(&fixture.fs);
    file = add_file(&fixture.fs, "ENVARC:Sys/def_lha.info",
                    icon_bytes, sizeof(icon_bytes));
    failed += !expect(file != NULL &&
                      run_clone(&fixture, 2, ICON_CLONE_SAVE, &report) ==
                          ICON_CLONE_REFUSED &&
                      report.reason == ICON_CLONE_REASON_EXISTING_ICON &&
                      fixture.fs.copy_calls == 0,
                      "existing persistent destination is never overwritten");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    add_archive_source(&fixture.fs);
    file = add_file(&fixture.fs, "ENV:Sys/def_lha.info",
                    icon_bytes, sizeof(icon_bytes));
    failed += !expect(file != NULL &&
                      run_clone(&fixture, 2, ICON_CLONE_SAVE, &report) ==
                          ICON_CLONE_REFUSED &&
                      report.reason == ICON_CLONE_REASON_EXISTING_ICON &&
                      report.active_state == ICON_CLONE_TARGET_PRESENT &&
                      fixture.fs.copy_calls == 0,
                      "active-only destination blocks SAVE without overwrite");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    add_archive_source(&fixture.fs);
    fixture.fs.active_error = 1;
    failed += !expect(run_clone(&fixture, 2, ICON_CLONE_APPLY, &report) ==
                          ICON_CLONE_ERROR &&
                      report.active_state == ICON_CLONE_TARGET_ERROR &&
                      fixture.fs.copy_calls == 0,
                      "inaccessible active destination is not treated as absent");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    add_archive_source(&fixture.fs);
    fixture.fs.persistent_error = 1;
    failed += !expect(run_clone(&fixture, 2, ICON_CLONE_APPLY, &report) ==
                          ICON_CLONE_ERROR &&
                      report.persistent_state == ICON_CLONE_TARGET_ERROR &&
                      fixture.fs.copy_calls == 0,
                      "APPLY refuses an inaccessible persistent destination");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    add_archive_source(&fixture.fs);
    fixture.fs.persistent_error = 1;
    failed += !expect(run_clone(&fixture, 2, ICON_CLONE_SAVE, &report) ==
                          ICON_CLONE_ERROR &&
                      report.persistent_state == ICON_CLONE_TARGET_ERROR &&
                      fixture.fs.copy_calls == 0,
                      "SAVE refuses an inaccessible persistent destination");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    add_archive_source(&fixture.fs);
    fixture.fs.inspect_out_of_memory = 1;
    failed += !expect(run_clone(&fixture, 2, ICON_CLONE_APPLY, &report) ==
                          ICON_CLONE_OUT_OF_MEMORY &&
                      report.active_state == ICON_CLONE_TARGET_ERROR &&
                      fixture.fs.copy_calls == 0,
                      "inspection allocation failure reports out of memory");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    add_archive_source(&fixture.fs);
    fixture.fs.fail_active_copy = 1;
    fixture.fs.active_copy_out_of_memory = 1;
    failed += !expect(run_clone(&fixture, 2, ICON_CLONE_APPLY, &report) ==
                          ICON_CLONE_OUT_OF_MEMORY &&
                      report.active_state == ICON_CLONE_TARGET_ERROR,
                      "copy allocation failure reports out of memory");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    add_archive_source(&fixture.fs);
    fixture.fs.canonicalize_out_of_memory = 1;
    failed += !expect(run_clone(&fixture, 2, ICON_CLONE_APPLY, &report) ==
                          ICON_CLONE_OUT_OF_MEMORY &&
                      fixture.fs.copy_calls == 0,
                      "path allocation failure reports out of memory");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    failed += !expect(run_clone(&fixture, 2, ICON_CLONE_DRYRUN, &report) ==
                          ICON_CLONE_ERROR &&
                      report.reason == ICON_CLONE_REASON_SOURCE_MISSING,
                      "missing ancestor and fallback are rejected");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    fixture.fs.invalid_archive_icon = 1;
    failed += !expect(run_clone(&fixture, 2, ICON_CLONE_DRYRUN, &report) ==
                          ICON_CLONE_ERROR &&
                      report.reason == ICON_CLONE_REASON_SOURCE_ERROR,
                      "unreadable ancestor icon is rejected");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    add_archive_source(&fixture.fs);
    fixture.fs.fail_active_copy = 1;
    failed += !expect(run_clone(&fixture, 2, ICON_CLONE_SAVE, &report) ==
                          ICON_CLONE_PARTIAL &&
                      report.persistent_state ==
                          ICON_CLONE_TARGET_CREATED &&
                      report.active_state == ICON_CLONE_TARGET_ERROR &&
                      find_file(&fixture.fs,
                                "ENVARC:Sys/def_lha.info") != NULL &&
                      find_file(&fixture.fs,
                                "ENV:Sys/def_lha.info") == NULL,
                      "second SAVE stage failure reports partial success");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    add_archive_source(&fixture.fs);
    fixture.fs.alias_destinations = 1;
    failed += !expect(run_clone(&fixture, 2, ICON_CLONE_APPLY, &report) ==
                          ICON_CLONE_REFUSED &&
                      report.reason == ICON_CLONE_REASON_ALIAS &&
                      fixture.fs.copy_calls == 0,
                      "APPLY refuses aliased destinations without writes");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    add_archive_source(&fixture.fs);
    fixture.fs.identity_alias_destinations = 1;
    failed += !expect(run_clone(&fixture, 2, ICON_CLONE_APPLY, &report) ==
                          ICON_CLONE_REFUSED &&
                      report.reason == ICON_CLONE_REASON_ALIAS &&
                      fixture.fs.copy_calls == 0,
                      "APPLY refuses equal parent identity behind distinct paths");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    add_archive_source(&fixture.fs);
    fixture.fs.archive_alias = 1;
    failed += !expect(run_clone(&fixture, 2, ICON_CLONE_APPLY, &report) ==
                          ICON_CLONE_REFUSED &&
                      report.reason == ICON_CLONE_REASON_ALIAS &&
                      fixture.fs.copy_calls == 0,
                      "APPLY refuses active alias of physical archive fallback");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    add_archive_source(&fixture.fs);
    fixture.fs.classify_indeterminate = 1;
    failed += !expect(run_clone(&fixture, 2, ICON_CLONE_APPLY, &report) ==
                          ICON_CLONE_ERROR &&
                      report.reason == ICON_CLONE_REASON_PATH_ERROR &&
                      fixture.fs.copy_calls == 0,
                      "APPLY refuses indeterminate destination identity");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    add_archive_source(&fixture.fs);
    fixture.fs.canonicalize_persistent_error = 1;
    failed += !expect(run_clone(&fixture, 2, ICON_CLONE_APPLY, &report) ==
                          ICON_CLONE_ERROR &&
                      report.reason == ICON_CLONE_REASON_PATH_ERROR &&
                      fixture.fs.copy_calls == 0,
                      "APPLY refuses an unresolved persistent target");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    add_archive_source(&fixture.fs);
    fixture.fs.canonicalize_persistent_error = 1;
    failed += !expect(run_clone(&fixture, 2, ICON_CLONE_SAVE, &report) ==
                          ICON_CLONE_ERROR &&
                      report.reason == ICON_CLONE_REASON_PATH_ERROR &&
                      fixture.fs.copy_calls == 0,
                      "SAVE refuses an unresolved persistent target");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    add_archive_source(&fixture.fs);
    fixture.fs.alias_destinations = 1;
    failed += !expect(run_clone(&fixture, 2, ICON_CLONE_SAVE, &report) ==
                          ICON_CLONE_REFUSED &&
                      report.reason == ICON_CLONE_REASON_ALIAS &&
                      fixture.fs.copy_calls == 0,
                      "aliased active and persistent destinations are refused");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    add_archive_source(&fixture.fs);
    fixture.fs.alias_active_to_source = 1;
    failed += !expect(run_clone(&fixture, 2, ICON_CLONE_APPLY, &report) ==
                          ICON_CLONE_REFUSED &&
                      report.reason == ICON_CLONE_REASON_ALIAS,
                      "destination aliasing the source is refused");
    dispose_fixture(&fixture);

    initialize_fixture(&fixture);
    add_archive_source(&fixture.fs);
    strcpy(fixture.types[2].type_name, "lha/other");
    failed += !expect(run_clone(&fixture, 2, ICON_CLONE_DRYRUN, &report) ==
                          ICON_CLONE_ERROR &&
                      report.reason == ICON_CLONE_REASON_PATH_ERROR &&
                      fixture.fs.copy_calls == 0,
                      "type names cannot escape the default icon directory");
    dispose_fixture(&fixture);

    if (failed != 0)
    {
        fprintf(stderr, "%d icon clone test(s) failed\n", failed);
        return 1;
    }
    printf("All icon clone tests passed\n");
    return 0;
}
