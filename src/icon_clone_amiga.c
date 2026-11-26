#include "icon_clone_amiga.h"

#include <dos/dos.h>
#include <dos/dosextens.h>
#include <exec/libraries.h>
#include <proto/dos.h>
#include <proto/icon.h>
#include <stdio.h>
#include <string.h>
#include <workbench/icon.h>

#define CLONE_BUFFER_SIZE 512
#define CLONE_TEMP_ATTEMPTS 32

static void report_dos_error(const char *operation, const char *path,
                             long error_code)
{
    fprintf(stderr,
            "DefIconsCLI: DOS operation=%s path=%s error=%ld fallback-attempted=no\n",
            operation, path, error_code);
}

static int is_missing_error(long error_code)
{
    return error_code == ERROR_OBJECT_NOT_FOUND ||
           error_code == ERROR_DIR_NOT_FOUND;
}

static int name_from_lock(BPTR lock,
                          const char *logical_path,
                          char *path,
                          size_t path_size,
                          long *error_code_out)
{
    if (!NameFromLock(lock, (STRPTR)path, (LONG)path_size))
    {
        *error_code_out = (long)IoErr();
        report_dos_error("NameFromLock", logical_path, *error_code_out);
        return 0;
    }
    return 1;
}

static int split_path(const char *path,
                      char *parent,
                      size_t parent_size,
                      const char **name_out);
static int append_component(const char *parent,
                            const char *name,
                            char *path,
                            size_t path_size);
static int find_directory_entry(const char *path,
                                char *canonical_path,
                                size_t canonical_path_size,
                                long *error_code_out);

static IconClonePathStatus amiga_inspect(
    const char *path,
    char *canonical_path,
    size_t canonical_path_size,
    long *error_code_out,
    void * /*context*/)
{
    BPTR lock;
    int entry_status;

    *error_code_out = 0;
    canonical_path[0] = '\0';
    lock = Lock((STRPTR)path, ACCESS_READ);
    if (lock == 0)
    {
        *error_code_out = (long)IoErr();
        if (!is_missing_error(*error_code_out))
        {
            report_dos_error("Lock", path, *error_code_out);
            return *error_code_out == ERROR_NO_FREE_STORE
                ? ICON_CLONE_PATH_OUT_OF_MEMORY
                : ICON_CLONE_PATH_ERROR;
        }
        entry_status = find_directory_entry(
            path, canonical_path, canonical_path_size, error_code_out);
        if (entry_status > 0)
        {
            return ICON_CLONE_PATH_FOUND;
        }
        if (entry_status == 0)
        {
            return ICON_CLONE_PATH_MISSING;
        }
        return *error_code_out == ERROR_NO_FREE_STORE
            ? ICON_CLONE_PATH_OUT_OF_MEMORY
            : ICON_CLONE_PATH_ERROR;
    }
    if (!name_from_lock(lock, path, canonical_path, canonical_path_size,
                        error_code_out))
    {
        UnLock(lock);
        return *error_code_out == ERROR_NO_FREE_STORE
            ? ICON_CLONE_PATH_OUT_OF_MEMORY
            : ICON_CLONE_PATH_ERROR;
    }
    UnLock(lock);
    return ICON_CLONE_PATH_FOUND;
}

static char ascii_upper(char character)
{
    if (character >= 'a' && character <= 'z')
    {
        return (char)(character - 'a' + 'A');
    }
    return character;
}

static int names_equal(const char *left, const char *right)
{
    while (*left != '\0' && *right != '\0')
    {
        if (ascii_upper(*left++) != ascii_upper(*right++))
        {
            return 0;
        }
    }
    return *left == '\0' && *right == '\0';
}

static int split_path(const char *path,
                      char *parent,
                      size_t parent_size,
                      const char **name_out)
{
    const char *separator = strrchr(path, '/');
    size_t parent_length;

    if (separator == NULL || separator == path || separator[1] == '\0')
    {
        return 0;
    }
    parent_length = (size_t)(separator - path);
    if (parent_length >= parent_size)
    {
        return 0;
    }
    memcpy(parent, path, parent_length);
    parent[parent_length] = '\0';
    if (name_out != NULL)
    {
        *name_out = separator + 1;
    }
    return 1;
}

static int find_directory_entry(const char *path,
                                char *canonical_path,
                                size_t canonical_path_size,
                                long *error_code_out)
{
    char parent[DEFICONS_ICON_PATH_MAX];
    char physical_parent[DEFICONS_ICON_PATH_MAX];
    const char *name;
    BPTR lock;
    struct FileInfoBlock *file_info;
    int found = 0;

    *error_code_out = 0;
    if (!split_path(path, parent, sizeof(parent), &name))
    {
        *error_code_out = ERROR_INVALID_COMPONENT_NAME;
        return -1;
    }
    lock = Lock((STRPTR)parent, ACCESS_READ);
    if (lock == 0)
    {
        *error_code_out = (long)IoErr();
        report_dos_error("Lock", parent, *error_code_out);
        return -1;
    }
    file_info = (struct FileInfoBlock *)AllocDosObject(DOS_FIB, NULL);
    if (file_info == NULL)
    {
        *error_code_out = (long)IoErr();
        report_dos_error("AllocDosObject", parent, *error_code_out);
        UnLock(lock);
        return -1;
    }
    if (!Examine(lock, file_info))
    {
        *error_code_out = (long)IoErr();
        report_dos_error("Examine", parent, *error_code_out);
        FreeDosObject(DOS_FIB, file_info);
        UnLock(lock);
        return -1;
    }
    while (ExNext(lock, file_info))
    {
        if (names_equal(file_info->fib_FileName, name))
        {
            found = 1;
            break;
        }
    }
    if (!found && IoErr() != ERROR_NO_MORE_ENTRIES)
    {
        *error_code_out = (long)IoErr();
        report_dos_error("ExNext", parent, *error_code_out);
        FreeDosObject(DOS_FIB, file_info);
        UnLock(lock);
        return -1;
    }
    if (found)
    {
        if (!name_from_lock(lock, parent, physical_parent, sizeof(physical_parent),
                            error_code_out) ||
            !append_component(physical_parent, name, canonical_path,
                              canonical_path_size))
        {
            if (*error_code_out == 0)
            {
                *error_code_out = ERROR_LINE_TOO_LONG;
            }
            FreeDosObject(DOS_FIB, file_info);
            UnLock(lock);
            return -1;
        }
        *error_code_out = 0;
    }
    FreeDosObject(DOS_FIB, file_info);
    UnLock(lock);
    return found;
}

static int append_component(const char *parent,
                            const char *name,
                            char *path,
                            size_t path_size)
{
    size_t parent_size = strlen(parent);
    size_t name_size = strlen(name);
    int needs_separator = parent_size != 0 &&
        parent[parent_size - 1] != '/' &&
        parent[parent_size - 1] != ':';

    if (parent_size + (size_t)needs_separator + name_size + 1 >
        path_size)
    {
        return 0;
    }
    memcpy(path, parent, parent_size);
    if (needs_separator)
    {
        path[parent_size++] = '/';
    }
    memcpy(path + parent_size, name, name_size + 1);
    return 1;
}

static IconCloneOperationStatus canonicalize_target(
    const char *path,
    char *canonical_path,
    size_t canonical_path_size,
    long *error_code_out,
    void * /*context*/)
{
    char parent[DEFICONS_ICON_PATH_MAX];
    char physical_parent[DEFICONS_ICON_PATH_MAX];
    const char *name;
    BPTR lock;
    int result;

    *error_code_out = 0;
    if (!split_path(path, parent, sizeof(parent), &name))
    {
        *error_code_out = ERROR_INVALID_COMPONENT_NAME;
        return ICON_CLONE_OPERATION_ERROR;
    }

    lock = Lock((STRPTR)parent, ACCESS_READ);
    if (lock == 0)
    {
        *error_code_out = (long)IoErr();
        report_dos_error("Lock", parent, *error_code_out);
        return *error_code_out == ERROR_NO_FREE_STORE
            ? ICON_CLONE_OPERATION_OUT_OF_MEMORY
            : ICON_CLONE_OPERATION_ERROR;
    }
    result = name_from_lock(lock, parent, physical_parent,
                            sizeof(physical_parent), error_code_out);
    UnLock(lock);
    if (!result)
    {
        return *error_code_out == ERROR_NO_FREE_STORE
            ? ICON_CLONE_OPERATION_OUT_OF_MEMORY
            : ICON_CLONE_OPERATION_ERROR;
    }
    if (!append_component(physical_parent, name, canonical_path,
                          canonical_path_size))
    {
        *error_code_out = ERROR_LINE_TOO_LONG;
        return ICON_CLONE_OPERATION_ERROR;
    }
    return ICON_CLONE_OPERATION_SUCCESS;
}

static int path_is_archive_fallback(const char *path)
{
    static const char prefix[] = "SYS:Prefs/Env-Archive/Sys/";
    const char *position = prefix;

    while (*position != '\0')
    {
        if (ascii_upper(*path) != ascii_upper(*position))
        {
            return 0;
        }
        path++;
        position++;
    }
    return 1;
}

typedef struct IconPathIdentity {
    BPTR object_lock;
    BPTR parent_lock;
    char parent[DEFICONS_ICON_PATH_MAX];
    const char *name;
    int object_present;
    int parent_missing;
} IconPathIdentity;

static void release_path_identity(IconPathIdentity *identity)
{
    if (identity->object_lock != 0)
    {
        UnLock(identity->object_lock);
        identity->object_lock = 0;
    }
    if (identity->parent_lock != 0)
    {
        UnLock(identity->parent_lock);
        identity->parent_lock = 0;
    }
}

static IconClonePathRelation inspect_path_identity(
    const char *path,
    IconPathIdentity *identity,
    int allow_missing_parent,
    long *error_code_out)
{
    long error_code;

    memset(identity, 0, sizeof(*identity));
    if (!split_path(path, identity->parent, sizeof(identity->parent),
                    &identity->name))
    {
        *error_code_out = ERROR_INVALID_COMPONENT_NAME;
        return ICON_CLONE_PATH_INDETERMINATE;
    }

    identity->object_lock = Lock((STRPTR)path, ACCESS_READ);
    if (identity->object_lock != 0)
    {
        identity->object_present = 1;
    }
    else
    {
        error_code = (long)IoErr();
        if (!is_missing_error(error_code))
        {
            *error_code_out = error_code;
            report_dos_error("Lock", path, error_code);
            return error_code == ERROR_NO_FREE_STORE
                ? ICON_CLONE_PATH_RELATION_OUT_OF_MEMORY
                : ICON_CLONE_PATH_INDETERMINATE;
        }
    }

    identity->parent_lock = Lock((STRPTR)identity->parent, ACCESS_READ);
    if (identity->parent_lock == 0)
    {
        error_code = (long)IoErr();
        if (allow_missing_parent && is_missing_error(error_code))
        {
            identity->parent_missing = 1;
            *error_code_out = 0;
            return ICON_CLONE_PATH_DISTINCT;
        }
        *error_code_out = error_code;
        report_dos_error("Lock", identity->parent, error_code);
        release_path_identity(identity);
        return error_code == ERROR_NO_FREE_STORE
            ? ICON_CLONE_PATH_RELATION_OUT_OF_MEMORY
            : ICON_CLONE_PATH_INDETERMINATE;
    }
    return ICON_CLONE_PATH_DISTINCT;
}

static IconClonePathRelation classify_paths(
    const char *left,
    const char *right,
    long *error_code_out,
    void * /*context*/)
{
    IconPathIdentity left_identity;
    IconPathIdentity right_identity;
    IconClonePathRelation left_status;
    IconClonePathRelation right_status;
    IconClonePathRelation result = ICON_CLONE_PATH_DISTINCT;

    *error_code_out = 0;
    left_status = inspect_path_identity(
        left, &left_identity, path_is_archive_fallback(left),
        error_code_out);
    if (left_status != ICON_CLONE_PATH_DISTINCT)
    {
        return left_status;
    }
    right_status = inspect_path_identity(
        right, &right_identity, path_is_archive_fallback(right),
        error_code_out);
    if (right_status != ICON_CLONE_PATH_DISTINCT)
    {
        release_path_identity(&left_identity);
        return right_status;
    }

    if (left_identity.parent_missing || right_identity.parent_missing)
    {
        goto cleanup;
    }
    if (left_identity.object_present && right_identity.object_present &&
        SameLock(left_identity.object_lock,
                 right_identity.object_lock) == LOCK_SAME)
    {
        result = ICON_CLONE_PATH_ALIAS;
        goto cleanup;
    }
    if (SameLock(left_identity.parent_lock,
                 right_identity.parent_lock) == LOCK_SAME &&
        names_equal(left_identity.name, right_identity.name))
    {
        result = ICON_CLONE_PATH_ALIAS;
    }

cleanup:
    release_path_identity(&right_identity);
    release_path_identity(&left_identity);
    return result;
}

static int close_checked(BPTR file, const char *path, long *error_code_out)
{
    LONG close_result = Close(file);

    if (DOSBase != NULL && DOSBase->dl_lib.lib_Version >= 36 &&
        close_result == 0)
    {
        long close_error = (long)IoErr();
        if (close_error == 0)
        {
            close_error = ERROR_DISK_FULL;
        }
        report_dos_error("Close", path, close_error);
        if (*error_code_out == 0)
            *error_code_out = close_error;
        return 0;
    }
    return 1;
}

static int read_chunk(BPTR file,
                      const char *path,
                      unsigned char *buffer,
                      LONG buffer_size,
                      LONG *bytes_read_out,
                      long *error_code_out)
{
    LONG total = 0;

    while (total < buffer_size)
    {
        LONG bytes_read = Read(file, buffer + total,
                               buffer_size - total);
        if (bytes_read < 0)
        {
            *error_code_out = (long)IoErr();
            report_dos_error("Read", path, *error_code_out);
            return 0;
        }
        if (bytes_read == 0)
        {
            break;
        }
        total += bytes_read;
    }
    *bytes_read_out = total;
    return 1;
}

static int copy_file_bytes(const char *source_path,
                           const char *destination_path,
                           int *destination_created_out,
                           long *error_code_out)
{
    unsigned char buffer[CLONE_BUFFER_SIZE];
    BPTR source = 0;
    BPTR destination = 0;
    int success = 0;

    source = Open((STRPTR)source_path, MODE_OLDFILE);
    if (source == 0)
    {
        *error_code_out = (long)IoErr();
        report_dos_error("Open", source_path, *error_code_out);
        return 0;
    }
    destination = Open((STRPTR)destination_path, MODE_NEWFILE);
    if (destination == 0)
    {
        *error_code_out = (long)IoErr();
        report_dos_error("Open", destination_path, *error_code_out);
        close_checked(source, source_path, error_code_out);
        return 0;
    }
    *destination_created_out = 1;

    for (;;)
    {
        LONG bytes_read = Read(source, buffer, CLONE_BUFFER_SIZE);
        if (bytes_read < 0)
        {
            *error_code_out = (long)IoErr();
            report_dos_error("Read", source_path, *error_code_out);
            goto cleanup;
        }
        if (bytes_read == 0)
        {
            break;
        }
        if (Write(destination, buffer, bytes_read) != bytes_read)
        {
            *error_code_out = (long)IoErr();
            if (*error_code_out == 0)
            {
                *error_code_out = ERROR_DISK_FULL;
            }
            report_dos_error("Write", destination_path, *error_code_out);
            goto cleanup;
        }
    }

    if (!Flush(destination))
    {
        *error_code_out = (long)IoErr();
        if (*error_code_out == 0)
        {
            *error_code_out = ERROR_DISK_FULL;
        }
        report_dos_error("Flush", destination_path, *error_code_out);
        goto cleanup;
    }
    success = 1;

cleanup:
    if (destination != 0)
    {
        if (!close_checked(destination, destination_path, error_code_out))
        {
            success = 0;
        }
    }
    if (source != 0 && !close_checked(source, source_path, error_code_out))
    {
        success = 0;
    }
    return success;
}

static int files_equal(const char *left_path,
                       const char *right_path,
                       long *error_code_out)
{
    unsigned char left_buffer[CLONE_BUFFER_SIZE];
    unsigned char right_buffer[CLONE_BUFFER_SIZE];
    BPTR left = 0;
    BPTR right = 0;
    int equal = 0;

    left = Open((STRPTR)left_path, MODE_OLDFILE);
    if (left == 0)
    {
        *error_code_out = (long)IoErr();
        report_dos_error("Open", left_path, *error_code_out);
        return 0;
    }
    right = Open((STRPTR)right_path, MODE_OLDFILE);
    if (right == 0)
    {
        *error_code_out = (long)IoErr();
        report_dos_error("Open", right_path, *error_code_out);
        close_checked(left, left_path, error_code_out);
        return 0;
    }

    for (;;)
    {
        LONG left_size;
        LONG right_size;

        if (!read_chunk(left, left_path, left_buffer, CLONE_BUFFER_SIZE,
                        &left_size, error_code_out) ||
            !read_chunk(right, right_path, right_buffer, CLONE_BUFFER_SIZE,
                        &right_size, error_code_out))
        {
            goto cleanup;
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
    if (!close_checked(left, left_path, error_code_out))
    {
        equal = 0;
    }
    if (!close_checked(right, right_path, error_code_out))
    {
        equal = 0;
    }
    return equal;
}

static void report_cleanup_error(const char *path, long error_code)
{
    report_dos_error("DeleteFile", path, error_code);
}

static int create_temp_directory(const char *parent,
                                 char *temp_directory,
                                 size_t temp_directory_size,
                                 long *error_code_out)
{
    struct DateStamp stamp;
    unsigned long attempt;

    DateStamp(&stamp);
    for (attempt = 0; attempt < CLONE_TEMP_ATTEMPTS; attempt++)
    {
        char component[32];
        BPTR lock;
        int length = sprintf(component, "DIC%04lx%06lx%04lx%02lx",
                             (unsigned long)stamp.ds_Days,
                             (unsigned long)stamp.ds_Minute,
                             (unsigned long)stamp.ds_Tick,
                             attempt);

        if (length < 0 || (size_t)length >= sizeof(component) ||
            !append_component(parent, component, temp_directory,
                              temp_directory_size))
        {
            *error_code_out = ERROR_LINE_TOO_LONG;
            return 0;
        }

        lock = CreateDir((STRPTR)temp_directory);
        if (lock != 0)
        {
            UnLock(lock);
            return 1;
        }

        *error_code_out = (long)IoErr();
        lock = Lock((STRPTR)temp_directory, ACCESS_READ);
        if (lock == 0)
        {
            report_dos_error("CreateDir", temp_directory, *error_code_out);
            return 0;
        }
        UnLock(lock);
    }

    *error_code_out = ERROR_OBJECT_EXISTS;
    return 0;
}

static IconCloneCopyStatus copy_verified(
    const char *source_path,
    const char *destination_path,
    int *destination_created_out,
    long *error_code_out,
    void * /*context*/)
{
    char canonical_destination[DEFICONS_ICON_PATH_MAX];
    char destination_parent[DEFICONS_ICON_PATH_MAX];
    char temp_directory[DEFICONS_ICON_PATH_MAX];
    char temp_file[DEFICONS_ICON_PATH_MAX];
    long error_code = 0;
    int temp_directory_created = 0;
    int temp_file_created = 0;
    int destination_committed = 0;
    int result = 0;
    IconCloneOperationStatus operation_status;
    BPTR temp_lock;

    *error_code_out = 0;
    *destination_created_out = 0;
    operation_status = canonicalize_target(
        destination_path, canonical_destination,
        sizeof(canonical_destination), &error_code, NULL);
    if (operation_status != ICON_CLONE_OPERATION_SUCCESS)
    {
        *error_code_out = error_code;
        return operation_status == ICON_CLONE_OPERATION_OUT_OF_MEMORY
            ? ICON_CLONE_COPY_OUT_OF_MEMORY : ICON_CLONE_COPY_FAILED;
    }
    if (!split_path(canonical_destination, destination_parent,
                    sizeof(destination_parent), NULL))
    {
        *error_code_out = error_code != 0
            ? error_code
            : ERROR_INVALID_COMPONENT_NAME;
        return 0;
    }

    if (!create_temp_directory(destination_parent, temp_directory,
                               sizeof(temp_directory), &error_code))
    {
        *error_code_out = error_code;
        return 0;
    }
    temp_directory_created = 1;
    if (!append_component(temp_directory, "copy.info", temp_file,
                          sizeof(temp_file)))
    {
        error_code = ERROR_LINE_TOO_LONG;
        goto cleanup;
    }
    temp_lock = Lock((STRPTR)temp_file, ACCESS_READ);
    if (temp_lock != 0)
    {
        UnLock(temp_lock);
        error_code = ERROR_OBJECT_EXISTS;
        goto cleanup;
    }
    error_code = (long)IoErr();
    if (!is_missing_error(error_code))
    {
        report_dos_error("Lock", temp_file, error_code);
        goto cleanup;
    }
    error_code = 0;

    if (!copy_file_bytes(source_path, temp_file, &temp_file_created,
                         &error_code))
    {
        goto cleanup;
    }
    if (!files_equal(source_path, temp_file, &error_code))
    {
        goto cleanup;
    }

    if (!Rename((STRPTR)temp_file, (STRPTR)destination_path))
    {
        error_code = (long)IoErr();
        report_dos_error("Rename", destination_path, error_code);
        goto cleanup;
    }
    temp_file_created = 0;
    destination_committed = 1;

    if (!files_equal(source_path, destination_path, &error_code))
    {
        if (DeleteFile((STRPTR)destination_path))
        {
            destination_committed = 0;
        }
        else
        {
            *destination_created_out = 1;
            error_code = (long)IoErr();
            report_cleanup_error(destination_path, error_code);
        }
        goto cleanup;
    }
    result = 1;
    *destination_created_out = 1;

cleanup:
    if (temp_file_created)
    {
        if (!DeleteFile((STRPTR)temp_file))
        {
            long cleanup_error = (long)IoErr();
            report_cleanup_error(temp_file, cleanup_error);
            if (error_code == 0)
            {
                error_code = cleanup_error;
            }
        }
    }
    if (temp_directory_created)
    {
        if (!DeleteFile((STRPTR)temp_directory))
        {
            long cleanup_error = (long)IoErr();
            report_cleanup_error(temp_directory, cleanup_error);
            if (error_code == 0)
            {
                error_code = cleanup_error;
            }
            result = 0;
        }
    }
    if (destination_committed && !result &&
        *destination_created_out == 0)
    {
        if (!DeleteFile((STRPTR)destination_path))
        {
            *destination_created_out = 1;
            error_code = (long)IoErr();
            report_cleanup_error(destination_path, error_code);
        }
    }
    *error_code_out = error_code;
    if (result)
    {
        return ICON_CLONE_COPY_SUCCESS;
    }
    return error_code == ERROR_NO_FREE_STORE &&
            *destination_created_out == 0
        ? ICON_CLONE_COPY_OUT_OF_MEMORY : ICON_CLONE_COPY_FAILED;
}

static int copy_string(char *destination,
                       size_t destination_size,
                       const char *source)
{
    size_t length;

    if (destination == NULL || destination_size == 0 || source == NULL)
    {
        return 0;
    }
    length = strlen(source);
    if (length >= destination_size)
    {
        return 0;
    }
    memcpy(destination, source, length + 1);
    return 1;
}

static int make_icon_base_path(const char *path,
                               char *base_path,
                               size_t base_path_size)
{
    size_t length = strlen(path);

    if (length <= 5 || length >= base_path_size ||
        !icon_resolver_name_equal(path + length - 5, ".info"))
    {
        return 0;
    }
    memcpy(base_path, path, length + 1);
    base_path[length - 5] = '\0';
    return 1;
}

IconMutationIconStatus icon_clone_amiga_inspect_icon(
    const char *path,
    char *default_tool,
    size_t default_tool_size,
    long *error_code_out,
    void * /*context*/)
{
    char icon_base_path[DEFICONS_ICON_PATH_MAX];
    struct DiskObject *disk_object;

    *error_code_out = 0;
    if (default_tool != NULL && default_tool_size != 0)
    {
        default_tool[0] = '\0';
    }
    if (IconBase == NULL ||
        !make_icon_base_path(path, icon_base_path,
                             sizeof(icon_base_path)))
    {
        *error_code_out = ERROR_INVALID_COMPONENT_NAME;
        return ICON_MUTATION_ICON_INVALID;
    }

    disk_object = GetDiskObject((STRPTR)icon_base_path);
    if (disk_object == NULL)
    {
        *error_code_out = (long)IoErr();
        return *error_code_out == ERROR_NO_FREE_STORE
            ? ICON_MUTATION_ICON_OUT_OF_MEMORY
            : ICON_MUTATION_ICON_INVALID;
    }
    if (disk_object->do_DefaultTool != NULL &&
        disk_object->do_DefaultTool[0] != '\0')
    {
        if (default_tool == NULL || default_tool_size == 0 ||
            !copy_string(default_tool, default_tool_size,
                         disk_object->do_DefaultTool))
        {
            FreeDiskObject(disk_object);
            *error_code_out = ERROR_LINE_TOO_LONG;
            return ICON_MUTATION_ICON_INVALID;
        }
    }
    FreeDiskObject(disk_object);
    return ICON_MUTATION_ICON_VALID;
}

int icon_clone_amiga_program_exists(const char *path,
                                    long *error_code_out,
                                    void * /*context*/)
{
    BPTR lock;
    struct FileInfoBlock *file_info;
    int exists;

    *error_code_out = 0;
    lock = Lock((STRPTR)path, ACCESS_READ);
    if (lock == 0)
    {
        *error_code_out = (long)IoErr();
        return is_missing_error(*error_code_out) ? 0 : -1;
    }
    file_info = (struct FileInfoBlock *)AllocDosObject(DOS_FIB, NULL);
    if (file_info == NULL)
    {
        *error_code_out = (long)IoErr();
        UnLock(lock);
        return -1;
    }
    if (!Examine(lock, file_info))
    {
        *error_code_out = (long)IoErr();
        exists = -1;
    }
    else
    {
        exists = file_info->fib_DirEntryType < 0 ? 1 : 0;
    }
    FreeDosObject(DOS_FIB, file_info);
    UnLock(lock);
    return exists;
}

static int verify_default_tool(const char *path,
                               const char *expected_tool,
                               long *error_code_out)
{
    char icon_base_path[DEFICONS_ICON_PATH_MAX];
    struct DiskObject *disk_object;
    const char *actual_tool;
    int matches;

    if (!make_icon_base_path(path, icon_base_path,
                             sizeof(icon_base_path)))
    {
        *error_code_out = ERROR_INVALID_COMPONENT_NAME;
        return 0;
    }
    disk_object = GetDiskObject((STRPTR)icon_base_path);
    if (disk_object == NULL)
    {
        *error_code_out = (long)IoErr();
        return 0;
    }
    actual_tool = disk_object->do_DefaultTool;
    matches = (expected_tool == NULL || expected_tool[0] == '\0')
        ? actual_tool == NULL || actual_tool[0] == '\0'
        : actual_tool != NULL && strcmp(actual_tool, expected_tool) == 0;
    FreeDiskObject(disk_object);
    if (!matches)
    {
        *error_code_out = ERROR_OBJECT_WRONG_TYPE;
    }
    return matches;
}

static int create_backup(const char *destination_path,
                         const char *destination_parent,
                         char *backup_path,
                         size_t backup_path_size,
                         long *error_code_out)
{
    char backup_directory[DEFICONS_ICON_PATH_MAX];
    char backup_file[DEFICONS_ICON_PATH_MAX];
    int created = 0;
    IconCloneCopyStatus status;

    if (!create_temp_directory(destination_parent, backup_directory,
                               sizeof(backup_directory), error_code_out) ||
        !append_component(backup_directory, "original.info", backup_file,
                          sizeof(backup_file)) ||
        !copy_string(backup_path, backup_path_size, backup_file))
    {
        if (*error_code_out == 0)
        {
            *error_code_out = ERROR_LINE_TOO_LONG;
        }
        return 0;
    }
    status = copy_verified(destination_path, backup_file, &created,
                           error_code_out, NULL);
    if (status != ICON_CLONE_COPY_SUCCESS ||
        !files_equal(destination_path, backup_file, error_code_out))
    {
        return 0;
    }
    return 1;
}

IconMutationInstallStatus icon_clone_amiga_install_icon(
    const char *source_path,
    const char *destination_path,
    int override_default_tool,
    const char *default_tool,
    int replace,
    char *backup_path,
    size_t backup_path_size,
    long *error_code_out,
    void * /*context*/)
{
    char source_base[DEFICONS_ICON_PATH_MAX];
    char destination_parent[DEFICONS_ICON_PATH_MAX];
    char stage_directory[DEFICONS_ICON_PATH_MAX];
    char stage_base[DEFICONS_ICON_PATH_MAX];
    char stage_file[DEFICONS_ICON_PATH_MAX];
    char held_original[DEFICONS_ICON_PATH_MAX];
    char canonical_destination[DEFICONS_ICON_PATH_MAX];
    char source_default_tool[DEFICONS_ICON_PATH_MAX];
    char staged_default_tool[DEFICONS_ICON_PATH_MAX];
    const char *expected_tool;
    struct DiskObject *disk_object = NULL;
    STRPTR original_default_tool = NULL;
    struct TagItem put_tags[] = {
        { ICONPUTA_PreserveOldIconImages, TRUE },
        { TAG_DONE, 0 }
    };
    char *temporary_tool = NULL;
    IconMutationInstallStatus result = ICON_MUTATION_INSTALL_FAILED;
    IconClonePathStatus path_status;
    long error_code = 0;
    int stage_directory_created = 0;
    int destination_held = 0;
    int destination_committed = 0;
    int target_exists;
    const char *source_tool;

    *error_code_out = 0;
    stage_file[0] = '\0';
    if (backup_path != NULL && backup_path_size != 0)
    {
        backup_path[0] = '\0';
    }
    if (!make_icon_base_path(source_path, source_base, sizeof(source_base)) ||
        !split_path(destination_path, destination_parent,
                    sizeof(destination_parent), NULL))
    {
        *error_code_out = ERROR_INVALID_COMPONENT_NAME;
        return result;
    }

    path_status = amiga_inspect(destination_path, canonical_destination,
                                sizeof(canonical_destination), &error_code,
                                NULL);
    if (path_status == ICON_CLONE_PATH_FOUND)
    {
        target_exists = 1;
    }
    else if (path_status == ICON_CLONE_PATH_MISSING)
    {
        target_exists = 0;
    }
    else
    {
        *error_code_out = error_code;
        return result;
    }
    if (target_exists && !replace)
    {
        *error_code_out = ERROR_OBJECT_EXISTS;
        return result;
    }

    if (icon_clone_amiga_inspect_icon(source_path, source_default_tool,
                                      sizeof(source_default_tool),
                                      &error_code, NULL) !=
        ICON_MUTATION_ICON_VALID)
    {
        *error_code_out = error_code;
        return result;
    }
    source_tool = source_default_tool[0] != '\0'
        ? source_default_tool : NULL;
    expected_tool = override_default_tool
        ? (default_tool != NULL && default_tool[0] != '\0'
               ? default_tool : NULL)
        : source_tool;

    if (!create_temp_directory(destination_parent, stage_directory,
                               sizeof(stage_directory), &error_code))
    {
        *error_code_out = error_code;
        return error_code == ERROR_NO_FREE_STORE
            ? ICON_MUTATION_INSTALL_OUT_OF_MEMORY : result;
    }
    stage_directory_created = 1;
    if (!append_component(stage_directory, "new", stage_base,
                          sizeof(stage_base)) ||
        !append_component(stage_directory, "new.info", stage_file,
                          sizeof(stage_file)) ||
        !append_component(stage_directory, "original.info", held_original,
                          sizeof(held_original)))
    {
        error_code = ERROR_LINE_TOO_LONG;
        goto cleanup;
    }

    disk_object = GetDiskObject((STRPTR)source_base);
    if (disk_object == NULL)
    {
        error_code = (long)IoErr();
        goto cleanup;
    }
    original_default_tool = disk_object->do_DefaultTool;
    if (override_default_tool)
    {
        if (default_tool != NULL && default_tool[0] != '\0')
        {
            temporary_tool = (char *)default_tool;
        }
        disk_object->do_DefaultTool = temporary_tool;
    }
    if (!PutIconTagList((STRPTR)stage_base, disk_object, put_tags))
    {
        error_code = (long)IoErr();
        if (error_code == 0)
        {
            error_code = ERROR_DISK_FULL;
        }
        if (override_default_tool)
        {
            disk_object->do_DefaultTool = original_default_tool;
        }
        FreeDiskObject(disk_object);
        disk_object = NULL;
        goto cleanup;
    }
    if (override_default_tool)
    {
        disk_object->do_DefaultTool = original_default_tool;
    }
    FreeDiskObject(disk_object);
    disk_object = NULL;

    if (icon_clone_amiga_inspect_icon(stage_file, staged_default_tool,
                                      sizeof(staged_default_tool),
                                      &error_code, NULL) !=
            ICON_MUTATION_ICON_VALID ||
        !verify_default_tool(stage_file, expected_tool, &error_code))
    {
        goto cleanup;
    }

    if (target_exists)
    {
        if (backup_path == NULL || backup_path_size == 0 ||
            !create_backup(destination_path, destination_parent,
                           backup_path, backup_path_size, &error_code))
        {
            goto cleanup;
        }
        if (!Rename((STRPTR)destination_path, (STRPTR)held_original))
        {
            error_code = (long)IoErr();
            report_dos_error("Rename", destination_path, error_code);
            goto cleanup;
        }
        destination_held = 1;
    }

    if (!Rename((STRPTR)stage_file, (STRPTR)destination_path))
    {
        error_code = (long)IoErr();
        report_dos_error("Rename", destination_path, error_code);
        goto rollback;
    }
    destination_committed = 1;
    if (!verify_default_tool(destination_path, expected_tool, &error_code))
    {
        goto rollback;
    }

    if (destination_held)
    {
        if (!DeleteFile((STRPTR)held_original))
        {
            error_code = (long)IoErr();
            report_cleanup_error(held_original, error_code);
            goto cleanup;
        }
        destination_held = 0;
    }
    result = ICON_MUTATION_INSTALL_SUCCESS;
    goto cleanup;

rollback:
    if (destination_committed)
    {
        if (!DeleteFile((STRPTR)destination_path))
        {
            error_code = (long)IoErr();
            report_cleanup_error(destination_path, error_code);
        }
        else
        {
            destination_committed = 0;
        }
    }
    if (destination_held && !destination_committed)
    {
        if (!Rename((STRPTR)held_original, (STRPTR)destination_path))
        {
            long rollback_error = (long)IoErr();
            report_dos_error("rollback Rename", destination_path,
                             rollback_error);
            error_code = rollback_error;
        }
        else
        {
            destination_held = 0;
        }
    }

cleanup:
    if (disk_object != NULL)
    {
        FreeDiskObject(disk_object);
    }
    if (stage_directory_created)
    {
        BPTR staged_file_lock = Lock((STRPTR)stage_file, ACCESS_READ);
        if (staged_file_lock != 0)
        {
            UnLock(staged_file_lock);
            if (!DeleteFile((STRPTR)stage_file))
            {
                long cleanup_error = (long)IoErr();
                report_cleanup_error(stage_file, cleanup_error);
                if (error_code == 0)
                {
                    error_code = cleanup_error;
                }
                result = ICON_MUTATION_INSTALL_FAILED;
            }
        }
    }
    if (stage_directory_created && !destination_held &&
        !DeleteFile((STRPTR)stage_directory))
    {
        long cleanup_error = (long)IoErr();
        report_cleanup_error(stage_directory, cleanup_error);
        if (error_code == 0)
        {
            error_code = cleanup_error;
        }
        result = ICON_MUTATION_INSTALL_FAILED;
    }
    *error_code_out = error_code;
    if (error_code == ERROR_NO_FREE_STORE &&
        result == ICON_MUTATION_INSTALL_FAILED)
    {
        return ICON_MUTATION_INSTALL_OUT_OF_MEMORY;
    }
    return result;
}

static int mutation_program_exists(const char *path,
                                   long *error_code_out,
                                   void *context)
{
    return icon_clone_amiga_program_exists(path, error_code_out, context);
}

static const IconMutationFileOps mutation_file_ops = {
    amiga_inspect,
    canonicalize_target,
    classify_paths,
    icon_clone_amiga_inspect_icon,
    mutation_program_exists,
    icon_clone_amiga_install_icon
};

const IconMutationFileOps *icon_clone_amiga_mutation_file_ops(void)
{
    return &mutation_file_ops;
}

const IconCloneFileOps *icon_clone_amiga_file_ops(void)
{
    static const IconCloneFileOps file_ops = {
        amiga_inspect,
        canonicalize_target,
        classify_paths,
        copy_verified
    };
    return &file_ops;
}
