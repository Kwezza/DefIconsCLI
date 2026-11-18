#include "icon_clone_amiga.h"
#include "icon_resolver_amiga.h"

#include <dos/dos.h>
#include <dos/dosextens.h>
#include <exec/libraries.h>
#include <proto/dos.h>
#include <proto/icon.h>
#include <stdio.h>
#include <string.h>
#include <workbench/icon.h>

#define TEST_ROOT "RAM:DefIconsCLITest/CloneRoots"
#define ACTIVE_ROOT TEST_ROOT "/Active/Sys"
#define PERSISTENT_ROOT TEST_ROOT "/Persistent/Sys"
#define ACTIVE_CLONE ACTIVE_ROOT "/def_cloneprobe.info"
#define ACTIVE_SAVE ACTIVE_ROOT "/def_saveprobe.info"
#define PERSISTENT_SAVE PERSISTENT_ROOT "/def_saveprobe.info"
#define TEST_SOURCE "ENVARC:Sys/def_archive.info"

static const IconCloneRoots test_roots = {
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

int main(void)
{
    const IconCloneFileOps *file_ops = icon_clone_amiga_file_ops();
    DeficonType types[3];
    IconResolver resolver;
    IconCloneReport dryrun_report;
    IconCloneReport apply_report;
    IconCloneReport repeated_apply_report;
    IconCloneReport save_report;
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
    set_type(&types[0], "archive", -1, 1);
    set_type(&types[1], "cloneprobe", 0, 2);
    set_type(&types[2], "saveprobe", 0, 2);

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
    if (!icon_resolver_init(&resolver, types, 3,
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
                                 ICON_CLONE_TARGET_CREATED))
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
