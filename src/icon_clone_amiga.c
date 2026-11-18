#include "icon_clone_amiga.h"

#include <dos/dos.h>
#include <dos/dosextens.h>
#include <exec/libraries.h>
#include <proto/dos.h>
#include <stdio.h>
#include <string.h>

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

const IconCloneFileOps *icon_clone_amiga_file_ops(void)
{
    static const IconCloneFileOps file_ops = {
        amiga_inspect,
        canonicalize_target,
        copy_verified
    };
    return &file_ops;
}
