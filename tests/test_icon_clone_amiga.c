#include "icon_clone_amiga.h"
#include "icon_mutation.h"
#include "icon_resolver_amiga.h"

#include <dos/dos.h>
#include <dos/dosextens.h>
#include <exec/libraries.h>
#include <proto/dos.h>
#include <proto/icon.h>
#include <stdio.h>
#include <string.h>
#include <workbench/icon.h>

#define TEST_ROOT "RAM:DefIconsCLI-v040-20261118/CloneRoots"
#define ACTIVE_ROOT TEST_ROOT "/Active/Sys"
#define PERSISTENT_ROOT TEST_ROOT "/Persistent/Sys"
#define ACTIVE_CLONE ACTIVE_ROOT "/def_cloneprobe.info"
#define ACTIVE_SAVE ACTIVE_ROOT "/def_saveprobe.info"
#define ACTIVE_SETTOOL ACTIVE_ROOT "/def_settoolprobe.info"
#define ACTIVE_ICONLIBRARY ACTIVE_ROOT "/def_iconlibraryprobe.info"
#define ACTIVE_SETTOOL_SNAPSHOT ACTIVE_ROOT "/settool-before.info"
#define ACTIVE_SOURCE_SNAPSHOT ACTIVE_ROOT "/source-before.info"
#define PERSISTENT_SAVE PERSISTENT_ROOT "/def_saveprobe.info"
#define PERSISTENT_SETTOOL PERSISTENT_ROOT "/def_settoolprobe.info"
#define TEST_SOURCE "ENVARC:Sys/def_archive.info"
#define TEST_TOOL "Work:Test Player With Space/Player"
#define TEST_TOOL_SAVE "Work:Saved Player With Space/Player"

static const IconCloneRoots test_roots = {
    ACTIVE_ROOT,
    PERSISTENT_ROOT
};

static const IconMutationRoots test_mutation_roots = {
    ACTIVE_ROOT,
    PERSISTENT_ROOT
};

static int same_optional_string(const char *left, const char *right)
{
    if (left == NULL || right == NULL)
    {
        return left == right;
    }
    return strcmp(left, right) == 0;
}

static int same_tool_types(STRPTR *left, STRPTR *right)
{
    if (left == NULL || right == NULL)
    {
        return left == right;
    }
    while (*left != NULL && *right != NULL)
    {
        if (strcmp(*left++, *right++) != 0)
        {
            return 0;
        }
    }
    return *left == NULL && *right == NULL;
}

static struct DiskObject *get_disk_object_for_info(const char *info_path)
{
    char icon_path[DEFICONS_ICON_PATH_MAX];
    size_t path_size = strlen(info_path);

    if (path_size <= 5 || path_size >= sizeof(icon_path) ||
        strcmp(info_path + path_size - 5, ".info") != 0)
    {
        return NULL;
    }
    memcpy(icon_path, info_path, path_size + 1);
    icon_path[path_size - 5] = '\0';
    return GetDiskObject((STRPTR)icon_path);
}

static int icon_metadata_equal(const char *left_path,
                               const char *right_path)
{
    struct DiskObject *left = get_disk_object_for_info(left_path);
    struct DiskObject *right = get_disk_object_for_info(right_path);
    int equal;

    if (left == NULL || right == NULL)
    {
        if (left != NULL)
        {
            FreeDiskObject(left);
        }
        if (right != NULL)
        {
            FreeDiskObject(right);
        }
        return 0;
    }

    equal = same_optional_string(left->do_DefaultTool,
                                 right->do_DefaultTool) &&
            same_tool_types(left->do_ToolTypes, right->do_ToolTypes);
    FreeDiskObject(left);
    FreeDiskObject(right);
    return equal;
}

static int image_equal(const struct Image *left, const struct Image *right)
{
    size_t row_bytes;
    size_t image_bytes;

    if (left == NULL || right == NULL)
    {
        return left == right;
    }
    if (left->LeftEdge != right->LeftEdge ||
        left->TopEdge != right->TopEdge ||
        left->Width != right->Width ||
        left->Height != right->Height ||
        left->Depth != right->Depth ||
        left->PlanePick != right->PlanePick ||
        left->PlaneOnOff != right->PlaneOnOff)
    {
        return 0;
    }
    if (left->ImageData == NULL || right->ImageData == NULL)
    {
        return left->ImageData == right->ImageData;
    }
    row_bytes = (((size_t)left->Width + 15U) >> 4) << 1;
    image_bytes = row_bytes * (size_t)left->Height * (size_t)left->Depth;
    return memcmp(left->ImageData, right->ImageData, image_bytes) == 0;
}

static int icon_semantics_equal(const struct DiskObject *left,
                                const struct DiskObject *right,
                                int compare_default_tool)
{
    return left != NULL && right != NULL &&
           left->do_Type == right->do_Type &&
           left->do_StackSize == right->do_StackSize &&
           (!compare_default_tool ||
            same_optional_string(left->do_DefaultTool,
                                 right->do_DefaultTool)) &&
           same_tool_types(left->do_ToolTypes, right->do_ToolTypes) &&
           image_equal((const struct Image *)left->do_Gadget.GadgetRender,
                       (const struct Image *)right->do_Gadget.GadgetRender) &&
           image_equal((const struct Image *)left->do_Gadget.SelectRender,
                       (const struct Image *)right->do_Gadget.SelectRender);
}

static int icon_semantics_equal_paths(const char *left_path,
                                      const char *right_path,
                                      int compare_default_tool)
{
    struct DiskObject *left = get_disk_object_for_info(left_path);
    struct DiskObject *right = get_disk_object_for_info(right_path);
    int equal;

    if (left == NULL || right == NULL)
    {
        if (left != NULL)
        {
            FreeDiskObject(left);
        }
        if (right != NULL)
        {
            FreeDiskObject(right);
        }
        return 0;
    }
    equal = icon_semantics_equal(left, right, compare_default_tool);
    FreeDiskObject(left);
    FreeDiskObject(right);
    return equal;
}

static int icon_default_tool_is(const char *path, const char *expected_tool)
{
    struct DiskObject *disk_object = get_disk_object_for_info(path);
    int matches;

    if (disk_object == NULL)
    {
        return 0;
    }
    matches = disk_object->do_DefaultTool != NULL &&
              strcmp(disk_object->do_DefaultTool, expected_tool) == 0;
    FreeDiskObject(disk_object);
    return matches;
}

static int settool_roundtrip_preserves_icon(const char *source_path,
                                            const char *target_path,
                                            int *target_created_out)
{
    static const char replacement_tool[] = "Work:Player With Space/Player";
    struct TagItem put_tags[] = {
        { ICONPUTA_PreserveOldIconImages, TRUE },
        { TAG_DONE, 0 }
    };
    struct DiskObject *source;
    struct DiskObject *result;
    STRPTR original_tool;
    char source_base[DEFICONS_ICON_PATH_MAX];
    char target_base[DEFICONS_ICON_PATH_MAX];
    size_t source_size = strlen(source_path);
    size_t target_size = strlen(target_path);
    int success = 0;

    *target_created_out = 0;
    if (source_size <= 5 || source_size >= sizeof(source_base) ||
        target_size <= 5 || target_size >= sizeof(target_base) ||
        strcmp(source_path + source_size - 5, ".info") != 0 ||
        strcmp(target_path + target_size - 5, ".info") != 0)
    {
        return 0;
    }
    memcpy(source_base, source_path, source_size + 1);
    source_base[source_size - 5] = '\0';
    memcpy(target_base, target_path, target_size + 1);
    target_base[target_size - 5] = '\0';

    source = GetDiskObject((STRPTR)source_base);
    if (source == NULL)
    {
        return 0;
    }
    original_tool = source->do_DefaultTool;
    source->do_DefaultTool = (STRPTR)replacement_tool;
    if (PutIconTagList((STRPTR)target_base, source, put_tags))
    {
        success = 1;
        *target_created_out = 1;
    }
    source->do_DefaultTool = original_tool;
    FreeDiskObject(source);
    if (!success)
    {
        return 0;
    }

    result = GetDiskObject((STRPTR)target_base);
    if (result == NULL)
    {
        return 0;
    }
    source = GetDiskObject((STRPTR)source_base);
    if (source == NULL)
    {
        FreeDiskObject(result);
        return 0;
    }
    success = result->do_DefaultTool != NULL &&
              strcmp(result->do_DefaultTool, replacement_tool) == 0 &&
              icon_semantics_equal(source, result, 0);
    FreeDiskObject(source);
    FreeDiskObject(result);
    return success;
}

static int files_equal(const char *left_path,
                       const char *right_path,
                       long *error_code_out)
{
    unsigned char left_buffer[512];
    unsigned char right_buffer[512];
    BPTR left;
    BPTR right;
    int equal = 0;

    left = Open((STRPTR)left_path, MODE_OLDFILE);
    if (left == 0)
    {
        *error_code_out = (long)IoErr();
        return 0;
    }
    right = Open((STRPTR)right_path, MODE_OLDFILE);
    if (right == 0)
    {
        *error_code_out = (long)IoErr();
        Close(left);
        return 0;
    }

    for (;;)
    {
        LONG left_size = 0;
        LONG right_size = 0;

        while (left_size < (LONG)sizeof(left_buffer))
        {
            LONG bytes_read = Read(left, left_buffer + left_size,
                                   (LONG)sizeof(left_buffer) - left_size);
            if (bytes_read < 0)
            {
                *error_code_out = (long)IoErr();
                goto cleanup;
            }
            if (bytes_read == 0)
            {
                break;
            }
            left_size += bytes_read;
        }
        while (right_size < (LONG)sizeof(right_buffer))
        {
            LONG bytes_read = Read(right, right_buffer + right_size,
                                   (LONG)sizeof(right_buffer) - right_size);
            if (bytes_read < 0)
            {
                *error_code_out = (long)IoErr();
                goto cleanup;
            }
            if (bytes_read == 0)
            {
                break;
            }
            right_size += bytes_read;
        }

        if (left_size != right_size ||
            (left_size > 0 &&
             memcmp(left_buffer, right_buffer, (size_t)left_size) != 0))
        {
            *error_code_out = ERROR_OBJECT_WRONG_TYPE;
            goto cleanup;
        }
        if (left_size == 0)
        {
            equal = 1;
            break;
        }
    }

cleanup:
    if (DOSBase != NULL && DOSBase->dl_lib.lib_Version >= 36)
    {
        LONG left_closed = Close(left);
        LONG right_closed = Close(right);

        if (!left_closed || !right_closed)
        {
            *error_code_out = (long)IoErr();
            equal = 0;
        }
    }
    else
    {
        Close(left);
        Close(right);
    }
    return equal;
}

static int create_directory(const char *path)
{
    BPTR lock = Lock((STRPTR)path, ACCESS_READ);

    if (lock != 0)
    {
        UnLock(lock);
        fprintf(stderr, "Test path already exists; refusing to reuse it: %s\n",
                path);
        return 0;
    }
    if (IoErr() != ERROR_OBJECT_NOT_FOUND &&
        IoErr() != ERROR_DIR_NOT_FOUND)
    {
        fprintf(stderr, "Cannot inspect test path %s (DOS error %ld)\n",
                path, (long)IoErr());
        return 0;
    }

    lock = CreateDir((STRPTR)path);
    if (lock == 0)
    {
        fprintf(stderr, "Cannot create test path %s (DOS error %ld)\n",
                path, (long)IoErr());
        return 0;
    }
    UnLock(lock);
    return 1;
}

static void set_type(DeficonType *type,
                     const char *name,
                     int parent_index,
                     unsigned int generation)
{
    memset(type, 0, sizeof(*type));
    strcpy(type->type_name, name);
    type->parent_index = parent_index;
    type->generation = generation;
}

static int run_clone(IconResolver *resolver,
                     const DeficonType *types,
                     size_t type_index,
                     IconCloneMode mode,
                     IconCloneReport *report)
{
    return icon_clone_run_with_roots(
        resolver, types, 3, type_index, mode, &test_roots,
        icon_clone_amiga_file_ops(), NULL, report) == ICON_CLONE_SUCCESS;
}

static IconMutationStatus run_mutation(
    IconResolver *resolver,
    const DeficonType *types,
    size_t type_index,
    const IconMutationRequest *request,
    IconMutationReport *report)
{
    return icon_mutation_run(
        resolver, types, 4, type_index, request, &test_mutation_roots,
        icon_clone_amiga_mutation_file_ops(), NULL, report);
}

static int expect(int condition, const char *message)
{
    if (!condition)
    {
        fprintf(stderr, "FAIL %s\n", message);
        return 0;
    }
    printf("PASS %s\n", message);
    return 1;
}

static int remove_created_file(const char *path, int created)
{
    if (!created)
    {
        return 1;
    }
    if (DeleteFile((STRPTR)path))
    {
        return 1;
    }
    fprintf(stderr, "Cannot remove test file %s (DOS error %ld)\n",
            path, (long)IoErr());
    return 0;
}

static int remove_backup(const char *path)
{
    char directory[DEFICONS_ICON_PATH_MAX];
    const char *separator;
    size_t directory_size;

    if (path == NULL || path[0] == '\0')
    {
        return 1;
    }
    separator = strrchr(path, '/');
    if (separator == NULL)
    {
        return 0;
    }
    directory_size = (size_t)(separator - path);
    if (directory_size >= sizeof(directory))
    {
        return 0;
    }
    memcpy(directory, path, directory_size);
    directory[directory_size] = '\0';
    return DeleteFile((STRPTR)path) && DeleteFile((STRPTR)directory);
}

int main(void)
{
    const IconCloneFileOps *file_ops = icon_clone_amiga_file_ops();
    DeficonType types[4];
    IconResolver resolver;
    IconCloneReport dryrun_report;
    IconCloneReport apply_report;
    IconCloneReport repeated_apply_report;
    IconCloneReport save_report;
    static IconMutationRequest mutation_request;
    static IconMutationReport settool_apply_report;
    static IconMutationReport seticon_refused_report;
    static IconMutationReport seticon_replace_report;
    static IconMutationReport seticon_source_report;
    static IconMutationReport seticon_save_report;
    static IconMutationReport settool_save_report;
    int source_snapshot_created = 0;
    int settool_snapshot_created = 0;
    long error_code = 0;
    int resolver_initialized = 0;
    int root_created = 0;
    int active_created = 0;
    int active_sys_created = 0;
    int persistent_created = 0;
    int persistent_sys_created = 0;
    int result = RETURN_FAIL;
    int checks_passed = 1;

    memset(&resolver, 0, sizeof(resolver));
    memset(&dryrun_report, 0, sizeof(dryrun_report));
    memset(&apply_report, 0, sizeof(apply_report));
    memset(&repeated_apply_report, 0, sizeof(repeated_apply_report));
    memset(&save_report, 0, sizeof(save_report));
    memset(&mutation_request, 0, sizeof(mutation_request));
    memset(&settool_apply_report, 0, sizeof(settool_apply_report));
    memset(&seticon_refused_report, 0, sizeof(seticon_refused_report));
    memset(&seticon_replace_report, 0, sizeof(seticon_replace_report));
    memset(&seticon_source_report, 0, sizeof(seticon_source_report));
    memset(&seticon_save_report, 0, sizeof(seticon_save_report));
    memset(&settool_save_report, 0, sizeof(settool_save_report));
    set_type(&types[0], "archive", -1, 1);
    set_type(&types[1], "cloneprobe", 0, 2);
    set_type(&types[2], "saveprobe", 0, 2);
    set_type(&types[3], "settoolprobe", 0, 2);

    if (!create_directory(TEST_ROOT))
    {
        goto cleanup;
    }
    root_created = 1;
    if (!create_directory(TEST_ROOT "/Active"))
    {
        goto cleanup;
    }
    active_created = 1;
    if (!create_directory(ACTIVE_ROOT))
    {
        goto cleanup;
    }
    active_sys_created = 1;
    if (!create_directory(TEST_ROOT "/Persistent"))
    {
        goto cleanup;
    }
    persistent_created = 1;
    if (!create_directory(PERSISTENT_ROOT))
    {
        goto cleanup;
    }
    persistent_sys_created = 1;

    if (!icon_resolver_open_library())
    {
        fprintf(stderr, "Cannot open icon.library\n");
        goto cleanup;
    }
    if (!icon_resolver_init(&resolver, types, 4,
                            icon_resolver_probe_amiga,
                            icon_resolver_library_context()))
    {
        fprintf(stderr, "Cannot initialize icon resolver\n");
        goto cleanup;
    }
    resolver_initialized = 1;

    checks_passed &= expect(
        run_clone(&resolver, types, 1, ICON_CLONE_DRYRUN, &dryrun_report) &&
            dryrun_report.active_state == ICON_CLONE_TARGET_NOT_PRESENT &&
            dryrun_report.persistent_state ==
                ICON_CLONE_TARGET_NOT_PRESENT,
        "DRYRUN plans both disposable roots without writing");

    checks_passed &= expect(
        run_clone(&resolver, types, 1, ICON_CLONE_APPLY, &apply_report) &&
            apply_report.active_state == ICON_CLONE_TARGET_CREATED &&
            apply_report.persistent_state ==
                ICON_CLONE_TARGET_NOT_PRESENT,
        "APPLY creates only the disposable active icon");

    checks_passed &= expect(
        files_equal(apply_report.source_path, ACTIVE_CLONE, &error_code),
        "APPLY destination matches source bytes");
    checks_passed &= expect(
        icon_metadata_equal(apply_report.source_path, ACTIVE_CLONE),
        "APPLY preserves Default Tool and ToolTypes");

    checks_passed &= expect(
        icon_clone_run_with_roots(
            &resolver, types, 3, 1, ICON_CLONE_APPLY, &test_roots,
            file_ops, NULL, &repeated_apply_report) == ICON_CLONE_REFUSED &&
            files_equal(apply_report.source_path, ACTIVE_CLONE, &error_code),
        "Existing disposable destination is refused and unchanged");

    checks_passed &= expect(
        run_clone(&resolver, types, 2, ICON_CLONE_SAVE, &save_report) &&
            save_report.active_state == ICON_CLONE_TARGET_CREATED &&
            save_report.persistent_state == ICON_CLONE_TARGET_CREATED,
        "SAVE creates both disposable persistent and active icons");

    checks_passed &= expect(
        files_equal(save_report.source_path, ACTIVE_SAVE, &error_code) &&
            files_equal(save_report.source_path, PERSISTENT_SAVE,
                        &error_code),
        "SAVE destination files match source bytes");
    checks_passed &= expect(
        icon_metadata_equal(save_report.source_path, ACTIVE_SAVE) &&
            icon_metadata_equal(save_report.source_path, PERSISTENT_SAVE),
        "SAVE preserves Default Tool and ToolTypes in both roots");

    checks_passed &= expect(
        file_ops->copy_verified(TEST_SOURCE, ACTIVE_SOURCE_SNAPSHOT,
                                &source_snapshot_created, &error_code,
                                NULL) == ICON_CLONE_COPY_SUCCESS,
        "Create a private source snapshot before mutation tests");

    mutation_request.kind = ICON_MUTATION_SETTOOL;
    mutation_request.mode = ICON_MUTATION_APPLY;
    mutation_request.policy = ICON_MUTATION_PRESERVE_TOOL;
    mutation_request.type_name = types[3].type_name;
    mutation_request.tool_path = TEST_TOOL;
    checks_passed &= expect(
        run_mutation(&resolver, types, 3, &mutation_request,
                     &settool_apply_report) == ICON_MUTATION_SUCCESS &&
            strcmp(settool_apply_report.effective_source_type, "archive") == 0 &&
            settool_apply_report.active_state == ICON_CLONE_TARGET_CREATED &&
            settool_apply_report.persistent_state ==
                ICON_CLONE_TARGET_NOT_PRESENT,
        "SETTOOL APPLY clones an inherited icon into the disposable child");
    checks_passed &= expect(
        icon_default_tool_is(ACTIVE_SETTOOL, TEST_TOOL) &&
            icon_semantics_equal_paths(TEST_SOURCE, ACTIVE_SETTOOL, 0),
        "SETTOOL changes only Default Tool and preserves icon semantics");
    checks_passed &= expect(
        file_ops->copy_verified(ACTIVE_SETTOOL,
                                ACTIVE_SETTOOL_SNAPSHOT,
                                &settool_snapshot_created, &error_code,
                                NULL) == ICON_CLONE_COPY_SUCCESS,
        "Snapshot the disposable target before SETICON replacement");

    mutation_request.kind = ICON_MUTATION_SETICON;
    mutation_request.mode = ICON_MUTATION_APPLY;
    mutation_request.policy = ICON_MUTATION_PRESERVE_TOOL;
    mutation_request.type_name = types[3].type_name;
    mutation_request.icon_path = TEST_SOURCE;
    mutation_request.tool_path = NULL;
    mutation_request.replace = 0;
    checks_passed &= expect(
        run_mutation(&resolver, types, 3, &mutation_request,
                     &seticon_refused_report) == ICON_MUTATION_REFUSED &&
            files_equal(ACTIVE_SETTOOL, ACTIVE_SETTOOL_SNAPSHOT,
                        &error_code),
        "SETICON refuses a dedicated destination without REPLACE");

    mutation_request.replace = 1;
    checks_passed &= expect(
        run_mutation(&resolver, types, 3, &mutation_request,
                     &seticon_replace_report) == ICON_MUTATION_SUCCESS &&
            seticon_replace_report.active_backup[0] != '\0' &&
            icon_default_tool_is(ACTIVE_SETTOOL, TEST_TOOL) &&
            files_equal(seticon_replace_report.active_backup,
                        ACTIVE_SETTOOL_SNAPSHOT, &error_code),
        "SETICON replacement verifies backup and preserves Default Tool");

    mutation_request.type_name = types[1].type_name;
    mutation_request.policy = ICON_MUTATION_USE_SOURCE;
    mutation_request.mode = ICON_MUTATION_APPLY;
    mutation_request.replace = 1;
    checks_passed &= expect(
        run_mutation(&resolver, types, 1, &mutation_request,
                     &seticon_source_report) == ICON_MUTATION_SUCCESS &&
            icon_semantics_equal_paths(TEST_SOURCE, ACTIVE_CLONE, 1),
        "USESOURCE installs the supplied icon's Default Tool and metadata");

    mutation_request.type_name = types[2].type_name;
    mutation_request.policy = ICON_MUTATION_PRESERVE_TOOL;
    mutation_request.mode = ICON_MUTATION_SAVE;
    mutation_request.replace = 1;
    checks_passed &= expect(
        run_mutation(&resolver, types, 2, &mutation_request,
                     &seticon_save_report) == ICON_MUTATION_SUCCESS &&
            seticon_save_report.active_backup[0] != '\0' &&
            seticon_save_report.persistent_backup[0] != '\0' &&
            icon_semantics_equal_paths(TEST_SOURCE, ACTIVE_SAVE, 1) &&
            icon_semantics_equal_paths(TEST_SOURCE, PERSISTENT_SAVE, 1),
        "SETICON SAVE replaces and verifies both disposable scopes");

    mutation_request.kind = ICON_MUTATION_SETTOOL;
    mutation_request.type_name = types[3].type_name;
    mutation_request.mode = ICON_MUTATION_SAVE;
    mutation_request.tool_path = TEST_TOOL_SAVE;
    mutation_request.icon_path = NULL;
    mutation_request.replace = 1;
    checks_passed &= expect(
        run_mutation(&resolver, types, 3, &mutation_request,
                     &settool_save_report) == ICON_MUTATION_SUCCESS &&
            icon_default_tool_is(ACTIVE_SETTOOL, TEST_TOOL_SAVE) &&
            icon_default_tool_is(PERSISTENT_ROOT "/def_settoolprobe.info",
                                 TEST_TOOL_SAVE) &&
            icon_semantics_equal_paths(TEST_SOURCE, ACTIVE_SETTOOL, 0) &&
            icon_semantics_equal_paths(
                TEST_SOURCE, PERSISTENT_ROOT "/def_settoolprobe.info", 0),
        "SETTOOL SAVE updates only the dedicated child in both scopes");

    checks_passed &= expect(
        files_equal(TEST_SOURCE, ACTIVE_SOURCE_SNAPSHOT, &error_code),
        "Supplied source icon remains byte-for-byte unchanged");

    {
        int settool_created = 0;
        checks_passed &= expect(
            settool_roundtrip_preserves_icon(TEST_SOURCE, ACTIVE_ICONLIBRARY,
                                             &settool_created),
            "icon.library Default Tool roundtrip preserves ToolTypes and artwork");
        if (settool_created &&
            !remove_created_file(ACTIVE_ICONLIBRARY, settool_created))
        {
            checks_passed = 0;
        }
    }

    if (!checks_passed)
    {
        goto cleanup;
    }
    result = RETURN_OK;

cleanup:
    if (resolver_initialized)
    {
        icon_resolver_dispose(&resolver);
    }
    icon_resolver_close_library();
    if (!remove_created_file(ACTIVE_CLONE,
                             apply_report.active_state ==
                                 ICON_CLONE_TARGET_CREATED) ||
        !remove_created_file(ACTIVE_SAVE,
                             save_report.active_state ==
                                 ICON_CLONE_TARGET_CREATED) ||
        !remove_created_file(PERSISTENT_SAVE,
                             save_report.persistent_state ==
                                 ICON_CLONE_TARGET_CREATED) ||
        !remove_created_file(PERSISTENT_SETTOOL,
                             settool_save_report.persistent_state ==
                                 ICON_CLONE_TARGET_CREATED) ||
        !remove_created_file(ACTIVE_SETTOOL,
                             settool_apply_report.active_state ==
                                 ICON_CLONE_TARGET_CREATED) ||
        !remove_created_file(ACTIVE_SOURCE_SNAPSHOT,
                             source_snapshot_created) ||
        !remove_created_file(ACTIVE_SETTOOL_SNAPSHOT,
                             settool_snapshot_created))
    {
        result = RETURN_FAIL;
    }
    if (!remove_backup(seticon_replace_report.active_backup) ||
        !remove_backup(seticon_source_report.active_backup) ||
        !remove_backup(seticon_save_report.active_backup) ||
        !remove_backup(seticon_save_report.persistent_backup) ||
        !remove_backup(settool_save_report.active_backup))
    {
        result = RETURN_FAIL;
    }
    if (persistent_sys_created && !DeleteFile((STRPTR)PERSISTENT_ROOT))
    {
        result = RETURN_FAIL;
    }
    if (persistent_created && !DeleteFile((STRPTR)(TEST_ROOT "/Persistent")))
    {
        result = RETURN_FAIL;
    }
    if (active_sys_created && !DeleteFile((STRPTR)ACTIVE_ROOT))
    {
        result = RETURN_FAIL;
    }
    if (active_created && !DeleteFile((STRPTR)(TEST_ROOT "/Active")))
    {
        result = RETURN_FAIL;
    }
    if (root_created && !DeleteFile((STRPTR)TEST_ROOT))
    {
        result = RETURN_FAIL;
    }
    return result;
}
