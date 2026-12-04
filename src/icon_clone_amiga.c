#include "icon_clone_amiga.h"

#include "deficons_diagnostics.h"
#include "icon_tooltypes.h"

#include <dos/dos.h>
#include <dos/dosextens.h>
#include <exec/libraries.h>
#include <proto/dos.h>
#include <proto/icon.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <workbench/icon.h>

#define CLONE_BUFFER_SIZE 512
#define CLONE_TEMP_ATTEMPTS 32
#define CLONE_ICON_FILE_MAX (2UL * 1024UL * 1024UL)

#ifdef DEFICONS_ICON_NATIVE_FAULT_TEST
static IconCloneAmigaFault native_test_fault;
static unsigned long native_test_fault_count;
static long native_test_fault_error;
static int native_test_fault_triggered;
static unsigned long native_test_fault_seen;

void icon_clone_amiga_test_set_fault(
    IconCloneAmigaFault fault,
    unsigned long count,
    long error_code)
{
    /* Compile-time-only fault controls exercise the production decisions. */
    native_test_fault = fault;
    native_test_fault_count = count == 0 ? 1 : count;
    native_test_fault_error = error_code;
    native_test_fault_triggered = 0;
    native_test_fault_seen = 0;
}

void icon_clone_amiga_test_clear_fault(void)
{
    native_test_fault = ICON_CLONE_AMIGA_FAULT_NONE;
    native_test_fault_count = 0;
    native_test_fault_error = 0;
    native_test_fault_triggered = 0;
    native_test_fault_seen = 0;
}

int icon_clone_amiga_test_fault_triggered(void)
{
    return native_test_fault_triggered;
}

static int native_test_take_fault(IconCloneAmigaFault fault)
{
    if (native_test_fault != fault)
    {
        return 0;
    }
    native_test_fault_seen++;
    if (native_test_fault_seen != native_test_fault_count)
    {
        return 0;
    }
    native_test_fault_triggered = 1;
    return 1;
}
#endif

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
        return -1;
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
        return 0;
    }
    destination = Open((STRPTR)destination_path, MODE_NEWFILE);
    if (destination == 0)
    {
        *error_code_out = (long)IoErr();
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

static int overwrite_file_bytes(const char *source_path,
                                const char *destination_path,
                                long *error_code_out)
{
    unsigned char buffer[CLONE_BUFFER_SIZE];
    BPTR source = 0;
    BPTR destination = 0;
    LONG bytes_written = 0;
    int success = 0;

    source = Open((STRPTR)source_path, MODE_OLDFILE);
    if (source == 0)
    {
        *error_code_out = (long)IoErr();
        return 0;
    }
    destination = Open((STRPTR)destination_path, MODE_READWRITE);
    if (destination == 0)
    {
        *error_code_out = (long)IoErr();
        Close(source);
        return 0;
    }
    if (Seek(destination, 0, OFFSET_BEGINNING) < 0)
    {
        *error_code_out = (long)IoErr();
        goto cleanup;
    }
    for (;;)
    {
        LONG bytes_read = Read(source, buffer, CLONE_BUFFER_SIZE);
        if (bytes_read < 0)
        {
            *error_code_out = (long)IoErr();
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
            goto cleanup;
        }
        bytes_written += bytes_read;
    }
    if (SetFileSize(destination, bytes_written, OFFSET_BEGINNING) !=
            bytes_written ||
        !Flush(destination))
    {
        *error_code_out = (long)IoErr();
        if (*error_code_out == 0)
        {
            *error_code_out = ERROR_DISK_FULL;
        }
        goto cleanup;
    }
    success = 1;

cleanup:
    if (destination != 0 &&
        !close_checked(destination, destination_path, error_code_out))
    {
        success = 0;
    }
    if (source != 0 &&
        !close_checked(source, source_path, error_code_out))
    {
        success = 0;
    }
    return success;
}

static int read_icon_bytes(const char *path,
                           unsigned char **bytes_out,
                           size_t *size_out,
                           long *error_code_out)
{
    BPTR file;
    LONG size;
    LONG bytes_read = 0;
    unsigned char *bytes;

    *bytes_out = NULL;
    *size_out = 0;
    file = Open((STRPTR)path, MODE_OLDFILE);
    if (file == 0)
    {
        *error_code_out = (long)IoErr();
        return 0;
    }
    if (Seek(file, 0, OFFSET_END) < 0)
    {
        *error_code_out = (long)IoErr();
        Close(file);
        return 0;
    }
    size = Seek(file, 0, OFFSET_BEGINNING);
    if (size < 0 || (unsigned long)size > CLONE_ICON_FILE_MAX)
    {
        *error_code_out = size < 0
            ? (long)IoErr() : ERROR_OBJECT_WRONG_TYPE;
        Close(file);
        return 0;
    }
    bytes = (unsigned char *)malloc((size_t)size);
    if (bytes == NULL && size != 0)
    {
        *error_code_out = ERROR_NO_FREE_STORE;
        Close(file);
        return 0;
    }
    while (bytes_read < size)
    {
        LONG count = Read(file, bytes + bytes_read, size - bytes_read);
        if (count <= 0)
        {
            *error_code_out = count < 0
                ? (long)IoErr() : ERROR_OBJECT_WRONG_TYPE;
            free(bytes);
            Close(file);
            return 0;
        }
        bytes_read += count;
    }
    if (!close_checked(file, path, error_code_out))
    {
        free(bytes);
        return 0;
    }
    *bytes_out = bytes;
    *size_out = (size_t)size;
    return 1;
}

static size_t find_icon_iff_payload(const unsigned char *bytes, size_t size)
{
    size_t offset;

    for (offset = 0; offset + 12 <= size; offset++)
    {
        unsigned long form_size;

        if (memcmp(bytes + offset, "FORM", 4) != 0 ||
            memcmp(bytes + offset + 8, "ICON", 4) != 0)
        {
            continue;
        }
        form_size = ((unsigned long)bytes[offset + 4] << 24) |
                    ((unsigned long)bytes[offset + 5] << 16) |
                    ((unsigned long)bytes[offset + 6] << 8) |
                    (unsigned long)bytes[offset + 7];
        if ((size_t)form_size + (size_t)(form_size & 1UL) ==
            size - offset - 8)
        {
            return offset;
        }
    }
    return size;
}

static int preserve_icon_iff_payload(const char *source_path,
                                     const char *staged_path,
                                     long *error_code_out)
{
    unsigned char *source = NULL;
    unsigned char *staged = NULL;
    size_t source_size = 0;
    size_t staged_size = 0;
    size_t source_payload;
    size_t staged_payload;
    BPTR output = 0;
    int success = 0;

    if (!read_icon_bytes(source_path, &source, &source_size,
                         error_code_out))
    {
        return 0;
    }
    source_payload = find_icon_iff_payload(source, source_size);
    if (source_payload == source_size)
    {
        free(source);
        return 1;
    }
    if (!read_icon_bytes(staged_path, &staged, &staged_size,
                         error_code_out))
    {
        free(source);
        return 0;
    }
    staged_payload = find_icon_iff_payload(staged, staged_size);
    if (staged_payload == staged_size)
    {
        *error_code_out = ERROR_OBJECT_WRONG_TYPE;
        goto cleanup;
    }

    /* icon.library can requantize Colour/Icon-IFF chunks. Restore the source
       artwork tail after it has serialized the requested DiskObject metadata. */
    output = Open((STRPTR)staged_path, MODE_NEWFILE);
    if (output == 0)
    {
        *error_code_out = (long)IoErr();
        goto cleanup;
    }
    if (Write(output, staged, (LONG)staged_payload) !=
            (LONG)staged_payload ||
        Write(output, source + source_payload,
              (LONG)(source_size - source_payload)) !=
            (LONG)(source_size - source_payload) ||
        !Flush(output))
    {
        *error_code_out = (long)IoErr();
        if (*error_code_out == 0)
        {
            *error_code_out = ERROR_DISK_FULL;
        }
        goto cleanup;
    }
    success = 1;

cleanup:
    if (output != 0 && !close_checked(
            output, staged_path, error_code_out))
    {
        success = 0;
    }
    free(staged);
    free(source);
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
        return 0;
    }
    right = Open((STRPTR)right_path, MODE_OLDFILE);
    if (right == 0)
    {
        *error_code_out = (long)IoErr();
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
    deficons_diagnostic_printf(
        "DefIconsCLI: Warning: Cannot complete icon transaction cleanup.\n"
        "  Path: %s\n",
        path);
    deficons_diagnostic_dos_error(error_code);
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
#ifdef DEFICONS_ICON_NATIVE_FAULT_TEST
        if (native_test_fault ==
                ICON_CLONE_AMIGA_FAULT_TEMP_TERMINAL &&
            native_test_fault_seen >= 1)
        {
            if (lock != 0)
            {
                UnLock(lock);
                DeleteFile((STRPTR)temp_directory);
            }
            native_test_fault_triggered = 1;
            *error_code_out = native_test_fault_error;
            return 0;
        }
        if (native_test_fault ==
                ICON_CLONE_AMIGA_FAULT_TEMP_TERMINAL)
        {
            if (lock != 0)
            {
                UnLock(lock);
                DeleteFile((STRPTR)temp_directory);
            }
            native_test_fault_seen++;
            *error_code_out = ERROR_OBJECT_EXISTS;
            continue;
        }
        if (native_test_fault == ICON_CLONE_AMIGA_FAULT_TEMP_COLLISIONS &&
            native_test_fault_seen < native_test_fault_count)
        {
            if (lock != 0)
            {
                DeleteFile((STRPTR)temp_directory);
                UnLock(lock);
                lock = 0;
            }
            native_test_fault_seen++;
            *error_code_out = native_test_fault_error;
            if (native_test_fault_seen == native_test_fault_count)
            {
                native_test_fault_triggered = 1;
            }
            continue;
        }
#endif
        if (lock != 0)
        {
            UnLock(lock);
            *error_code_out = 0;
            return 1;
        }

        *error_code_out = (long)IoErr();
        lock = Lock((STRPTR)temp_directory, ACCESS_READ);
        if (lock == 0)
        {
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

static int disk_objects_equal(const struct DiskObject *expected,
                              const struct DiskObject *actual,
                              int compare_default_tool)
{
    int stack_applicable;

    if (expected == NULL || actual == NULL)
    {
        return 0;
    }
    stack_applicable = expected->do_Type != 1 && expected->do_Type != 2;
    return expected->do_Type == actual->do_Type &&
           (!stack_applicable ||
            expected->do_StackSize == actual->do_StackSize) &&
           expected->do_Gadget.Flags == actual->do_Gadget.Flags &&
           expected->do_Gadget.Activation ==
               actual->do_Gadget.Activation &&
           expected->do_Gadget.GadgetType ==
               actual->do_Gadget.GadgetType &&
           expected->do_Gadget.LeftEdge == actual->do_Gadget.LeftEdge &&
           expected->do_Gadget.TopEdge == actual->do_Gadget.TopEdge &&
           expected->do_Gadget.Width == actual->do_Gadget.Width &&
           expected->do_Gadget.Height == actual->do_Gadget.Height &&
           (!compare_default_tool ||
            same_optional_string(expected->do_DefaultTool,
                                 actual->do_DefaultTool)) &&
           same_tool_types(expected->do_ToolTypes, actual->do_ToolTypes) &&
           image_equal((const struct Image *)expected->do_Gadget.GadgetRender,
                       (const struct Image *)actual->do_Gadget.GadgetRender) &&
           image_equal((const struct Image *)expected->do_Gadget.SelectRender,
                       (const struct Image *)actual->do_Gadget.SelectRender);
}

static int verify_icon_semantics(const char *source_path,
                                 const char *destination_path,
                                 const char *expected_tool,
                                 int override_default_tool,
                                 long *error_code_out)
{
    char source_base[DEFICONS_ICON_PATH_MAX];
    char destination_base[DEFICONS_ICON_PATH_MAX];
    struct DiskObject *source;
    struct DiskObject *destination;
    const char *actual_tool;
    int matches;

    if (!make_icon_base_path(source_path, source_base, sizeof(source_base)) ||
        !make_icon_base_path(destination_path, destination_base,
                             sizeof(destination_base)))
    {
        *error_code_out = ERROR_INVALID_COMPONENT_NAME;
        return 0;
    }
    source = GetDiskObject((STRPTR)source_base);
    if (source == NULL)
    {
        *error_code_out = (long)IoErr();
        return 0;
    }
    destination = GetDiskObject((STRPTR)destination_base);
    if (destination == NULL)
    {
        *error_code_out = (long)IoErr();
        FreeDiskObject(source);
        return 0;
    }
    actual_tool = destination->do_DefaultTool;
    matches = disk_objects_equal(source, destination, 0) &&
              ((override_default_tool &&
                ((expected_tool == NULL || expected_tool[0] == '\0')
                    ? actual_tool == NULL || actual_tool[0] == '\0'
                    : actual_tool != NULL &&
                      strcmp(actual_tool, expected_tool) == 0)) ||
               (!override_default_tool &&
                same_optional_string(source->do_DefaultTool, actual_tool)));
    FreeDiskObject(destination);
    FreeDiskObject(source);
    if (!matches)
    {
        *error_code_out = ERROR_OBJECT_WRONG_TYPE;
    }
    return matches;
}

static IconMutationIconStatus mutation_verify_icon(
    const char *source_path,
    const char *destination_path,
    int override_default_tool,
    const char *default_tool,
    long *error_code_out,
    void * /*context*/)
{
    return verify_icon_semantics(
        source_path, destination_path, default_tool,
        override_default_tool, error_code_out)
        ? ICON_MUTATION_ICON_VALID : ICON_MUTATION_ICON_INVALID;
}

static IconCloneVerifyStatus clone_verify_icon(
    const char *source_path,
    const char *destination_path,
    long *error_code_out,
    void *context)
{
    IconMutationIconStatus status =
        mutation_verify_icon(source_path, destination_path, 0, "",
                             error_code_out, context);
    if (status == ICON_MUTATION_ICON_OUT_OF_MEMORY)
    {
        return ICON_CLONE_VERIFY_OUT_OF_MEMORY;
    }
    return status == ICON_MUTATION_ICON_VALID
        ? ICON_CLONE_VERIFY_VALID : ICON_CLONE_VERIFY_INVALID;
}

static int verify_seticon_merge(
    const char *metadata_source_path,
    const char *source_path,
    const char *destination_path,
    const char *expected_tool,
    int override_default_tool,
    long *error_code_out)
{
    char metadata_base[DEFICONS_ICON_PATH_MAX];
    char source_base[DEFICONS_ICON_PATH_MAX];
    char destination_base[DEFICONS_ICON_PATH_MAX];
    struct DiskObject *metadata = NULL;
    struct DiskObject *source = NULL;
    struct DiskObject *destination = NULL;
    char **expected_tooltypes = NULL;
    int matches = 0;

    if (!make_icon_base_path(
            metadata_source_path, metadata_base, sizeof(metadata_base)) ||
        !make_icon_base_path(source_path, source_base, sizeof(source_base)) ||
        !make_icon_base_path(
            destination_path, destination_base, sizeof(destination_base)))
    {
        *error_code_out = ERROR_INVALID_COMPONENT_NAME;
        return 0;
    }
    metadata = GetDiskObject((STRPTR)metadata_base);
    source = GetDiskObject((STRPTR)source_base);
    destination = GetDiskObject((STRPTR)destination_base);
    if (metadata == NULL || source == NULL || destination == NULL)
    {
        *error_code_out = (long)IoErr();
        goto cleanup;
    }
    if (icon_tooltype_merge_seticon(
            (char **)metadata->do_ToolTypes,
            (char **)source->do_ToolTypes,
            &expected_tooltypes) != ICON_TOOLTYPE_OK)
    {
        *error_code_out = ERROR_BAD_NUMBER;
        goto cleanup;
    }
    matches = destination->do_Type == source->do_Type &&
        same_tool_types(
            (STRPTR *)expected_tooltypes, destination->do_ToolTypes) &&
        image_equal(
            (const struct Image *)source->do_Gadget.GadgetRender,
            (const struct Image *)destination->do_Gadget.GadgetRender) &&
        image_equal(
            (const struct Image *)source->do_Gadget.SelectRender,
            (const struct Image *)destination->do_Gadget.SelectRender) &&
        (!override_default_tool ||
         ((expected_tool == NULL || expected_tool[0] == '\0')
              ? destination->do_DefaultTool == NULL ||
                destination->do_DefaultTool[0] == '\0'
              : destination->do_DefaultTool != NULL &&
                strcmp(destination->do_DefaultTool, expected_tool) == 0));
cleanup:
    icon_tooltype_free(expected_tooltypes);
    if (destination != NULL) FreeDiskObject(destination);
    if (source != NULL) FreeDiskObject(source);
    if (metadata != NULL) FreeDiskObject(metadata);
    if (!matches)
    {
        *error_code_out = ERROR_OBJECT_WRONG_TYPE;
    }
    return matches;
}

static IconToolTypeStatus mutation_inspect_tooltype_change(
    const char *path,
    const IconToolTypeChange *change,
    long *error_code_out,
    void * /*context*/)
{
    char icon_base[DEFICONS_ICON_PATH_MAX];
    struct DiskObject *disk_object;
    char **replacement = NULL;
    IconToolTypeStatus status;

    *error_code_out = 0;
    if (!make_icon_base_path(path, icon_base, sizeof(icon_base)))
    {
        *error_code_out = ERROR_INVALID_COMPONENT_NAME;
        return ICON_TOOLTYPE_MALFORMED;
    }
    disk_object = GetDiskObject((STRPTR)icon_base);
    if (disk_object == NULL)
    {
        *error_code_out = (long)IoErr();
        return *error_code_out == ERROR_NO_FREE_STORE
            ? ICON_TOOLTYPE_OUT_OF_MEMORY : ICON_TOOLTYPE_MALFORMED;
    }
    status = icon_tooltype_transform(
        (char **)disk_object->do_ToolTypes, change, &replacement);
    icon_tooltype_free(replacement);
    FreeDiskObject(disk_object);
    return status;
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

static void transaction_set_operation(
    IconMutationTransaction *transaction,
    const char *phase,
    const char *operation)
{
    if (transaction == NULL)
    {
        return;
    }
    copy_string(transaction->phase, sizeof(transaction->phase), phase);
    copy_string(transaction->operation, sizeof(transaction->operation),
                operation);
}

static int write_disk_object(const char *source_path,
                             const char *destination_path,
                             long *error_code_out)
{
    char source_base[DEFICONS_ICON_PATH_MAX];
    char destination_base[DEFICONS_ICON_PATH_MAX];
    struct DiskObject *disk_object;
    struct TagItem put_tags[] = { { TAG_DONE, 0 } };
    int success;

    if (!make_icon_base_path(source_path, source_base, sizeof(source_base)) ||
        !make_icon_base_path(destination_path, destination_base,
                             sizeof(destination_base)))
    {
        *error_code_out = ERROR_INVALID_COMPONENT_NAME;
        return 0;
    }
    disk_object = GetDiskObject((STRPTR)source_base);
    if (disk_object == NULL)
    {
        *error_code_out = (long)IoErr();
        return 0;
    }
#ifdef DEFICONS_ICON_NATIVE_FAULT_TEST
    if (strstr(source_path, "original.info") != NULL &&
        native_test_fault == ICON_CLONE_AMIGA_FAULT_RESTORE_WRITE &&
        native_test_fault_triggered)
    {
        *error_code_out = native_test_fault_error;
        FreeDiskObject(disk_object);
        return 0;
    }
#endif
    success = PutIconTagList((STRPTR)destination_base, disk_object, put_tags);
#ifdef DEFICONS_ICON_NATIVE_FAULT_TEST
    if (native_test_fault == ICON_CLONE_AMIGA_FAULT_ACTIVE_AFTER_WRITE &&
        !native_test_fault_triggered &&
        success)
    {
        native_test_fault_triggered = 1;
        success = 0;
        *error_code_out = native_test_fault_error;
    }
    else if (native_test_fault ==
                 ICON_CLONE_AMIGA_FAULT_ACTIVE_CORRUPT_WRITE &&
             !native_test_fault_triggered &&
             success)
    {
        BPTR corrupt = Open((STRPTR)destination_path, MODE_NEWFILE);

        native_test_fault_triggered = 1;
        if (corrupt != 0)
        {
            Write(corrupt, "CORRUPT", 7);
            Close(corrupt);
        }
        success = 0;
        *error_code_out = native_test_fault_error;
    }
#endif
    if (!success)
    {
        *error_code_out = (long)IoErr();
    }
    FreeDiskObject(disk_object);
    return success;
}

static int restore_direct_replacement(
    const char *backup_path,
    const char *destination_path,
    int target_existed,
    IconMutationTransaction *transaction,
    long *error_code_out)
{
    int restored;

    if (target_existed)
    {
        restored = write_disk_object(
            backup_path, destination_path, &transaction->rollback_error);
        if (restored)
        {
            restored = verify_icon_semantics(
                backup_path, destination_path, NULL, 0,
                &transaction->rollback_error);
        }
    }
    else
    {
#ifdef DEFICONS_ICON_NATIVE_FAULT_TEST
        if (native_test_fault ==
                ICON_CLONE_AMIGA_FAULT_RESTORE_LOCK)
        {
            native_test_fault_triggered = 1;
            restored = 0;
            transaction->rollback_error = native_test_fault_error;
            goto restore_done;
        }
#endif
        BPTR destination_lock = Lock((STRPTR)destination_path, ACCESS_READ);

        if (destination_lock != 0)
        {
            UnLock(destination_lock);
#ifdef DEFICONS_ICON_NATIVE_FAULT_TEST
            if (native_test_fault ==
                    ICON_CLONE_AMIGA_FAULT_RESTORE_DELETE)
            {
                native_test_fault_triggered = 1;
                restored = 0;
                transaction->rollback_error = native_test_fault_error;
                goto restore_done;
            }
#endif
            restored = DeleteFile((STRPTR)destination_path);
        }
        else if (is_missing_error((long)IoErr()))
        {
            /* A write that created nothing already matches the prior absence. */
            restored = 1;
            transaction->rollback_error = 0;
        }
        else
        {
            restored = 0;
        }
        if (!restored && transaction->rollback_error == 0)
        {
            transaction->rollback_error = (long)IoErr();
        }
    }
#ifdef DEFICONS_ICON_NATIVE_FAULT_TEST
restore_done:
#endif
    *error_code_out = transaction->rollback_error;
    if (restored)
    {
        transaction->state =
            ICON_MUTATION_TRANSACTION_FAILED_ROLLED_BACK;
        return 1;
    }
    transaction->state = ICON_MUTATION_TRANSACTION_FAILED_ROLLBACK;
    return 0;
}

static IconMutationInstallStatus install_icon_detailed(
    const char *source_path,
    const char *destination_path,
    int override_default_tool,
    const char *default_tool,
    int replace,
    char *backup_path,
    size_t backup_path_size,
    IconMutationTransaction *transaction_out,
    int active_direct,
    const IconToolTypeChange *tooltype_change,
    const char *metadata_source_path,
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
    STRPTR *original_tooltypes = NULL;
    char **replacement_tooltypes = NULL;
    struct DiskObject *metadata_object = NULL;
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

    if (transaction_out == NULL)
    {
        return ICON_MUTATION_INSTALL_FAILED;
    }
    memset(transaction_out, 0, sizeof(*transaction_out));
    transaction_out->state = ICON_MUTATION_TRANSACTION_FAILED_WITHOUT_CHANGE;
    copy_string(transaction_out->source_path,
                sizeof(transaction_out->source_path), source_path);
    copy_string(transaction_out->destination_path,
                sizeof(transaction_out->destination_path), destination_path);
    stage_file[0] = '\0';
    if (backup_path != NULL && backup_path_size != 0)
    {
        backup_path[0] = '\0';
    }
    if (!make_icon_base_path(source_path, source_base, sizeof(source_base)) ||
        !split_path(destination_path, destination_parent,
                    sizeof(destination_parent), NULL))
    {
        transaction_out->primary_error = ERROR_INVALID_COMPONENT_NAME;
        transaction_set_operation(transaction_out, "inspection", "validate paths");
        return result;
    }

    transaction_set_operation(transaction_out, "inspection", "Lock destination");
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
        transaction_out->primary_error = error_code;
        return result;
    }
    if (target_exists && !replace)
    {
        transaction_out->primary_error = ERROR_OBJECT_EXISTS;
        return result;
    }

    transaction_set_operation(transaction_out, "staging", "Inspect source icon");
    if (icon_clone_amiga_inspect_icon(source_path, source_default_tool,
                                      sizeof(source_default_tool),
                                      &error_code, NULL) !=
        ICON_MUTATION_ICON_VALID)
    {
        transaction_out->primary_error = error_code;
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
        transaction_out->primary_error = error_code;
        transaction_set_operation(transaction_out, "staging",
                                  "CreateDir stage directory");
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
        transaction_set_operation(transaction_out, "staging",
                                  "GetDiskObject source");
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
    if (metadata_source_path != NULL)
    {
        char metadata_base[DEFICONS_ICON_PATH_MAX];
        if (!make_icon_base_path(
                metadata_source_path, metadata_base,
                sizeof(metadata_base)))
        {
            transaction_out->primary_error = ERROR_INVALID_COMPONENT_NAME;
            transaction_set_operation(
                transaction_out, "staging", "Validate metadata icon");
            FreeDiskObject(disk_object);
            return ICON_MUTATION_INSTALL_FAILED;
        }
        metadata_object = GetDiskObject((STRPTR)metadata_base);
        if (metadata_object == NULL)
        {
            transaction_out->primary_error = (long)IoErr();
            transaction_set_operation(
                transaction_out, "staging", "GetDiskObject metadata icon");
            FreeDiskObject(disk_object);
            return ICON_MUTATION_INSTALL_FAILED;
        }
        {
            IconToolTypeStatus tooltype_status =
                icon_tooltype_merge_seticon(
                    (char **)metadata_object->do_ToolTypes,
                    (char **)disk_object->do_ToolTypes,
                    &replacement_tooltypes);
            if (tooltype_status != ICON_TOOLTYPE_OK)
            {
                transaction_out->primary_error =
                    tooltype_status == ICON_TOOLTYPE_OUT_OF_MEMORY
                        ? ERROR_NO_FREE_STORE : ERROR_BAD_NUMBER;
                transaction_set_operation(
                    transaction_out, "staging",
                    "Merge SETICON ToolTypes");
                FreeDiskObject(metadata_object);
                FreeDiskObject(disk_object);
                return tooltype_status == ICON_TOOLTYPE_OUT_OF_MEMORY
                    ? ICON_MUTATION_INSTALL_OUT_OF_MEMORY
                    : ICON_MUTATION_INSTALL_FAILED;
            }
        }
        original_tooltypes = disk_object->do_ToolTypes;
        disk_object->do_ToolTypes = (STRPTR *)replacement_tooltypes;
    }
    if (tooltype_change != NULL)
    {
        IconToolTypeStatus tooltype_status = icon_tooltype_transform(
            (char **)disk_object->do_ToolTypes, tooltype_change,
            &replacement_tooltypes);
        if (tooltype_status != ICON_TOOLTYPE_OK &&
            tooltype_status != ICON_TOOLTYPE_NO_CHANGE)
        {
            transaction_out->primary_error = ERROR_BAD_NUMBER;
            transaction_set_operation(
                transaction_out, "staging", "Transform ToolTypes");
            FreeDiskObject(disk_object);
            return tooltype_status == ICON_TOOLTYPE_OUT_OF_MEMORY
                ? ICON_MUTATION_INSTALL_OUT_OF_MEMORY
                : ICON_MUTATION_INSTALL_FAILED;
        }
        if (tooltype_status == ICON_TOOLTYPE_OK)
        {
            original_tooltypes = disk_object->do_ToolTypes;
            disk_object->do_ToolTypes = (STRPTR *)replacement_tooltypes;
        }
    }
    if (!PutIconTagList((STRPTR)stage_base, disk_object, put_tags))
    {
        error_code = (long)IoErr();
        if (error_code == 0)
        {
            error_code = ERROR_DISK_FULL;
        }
        transaction_set_operation(transaction_out, "staging",
                                  "PutIconTagList staged icon");
        if (override_default_tool)
        {
            disk_object->do_DefaultTool = original_default_tool;
        }
        if (original_tooltypes != NULL)
        {
            disk_object->do_ToolTypes = original_tooltypes;
        }
        icon_tooltype_free(replacement_tooltypes);
        FreeDiskObject(disk_object);
        if (metadata_object != NULL)
        {
            FreeDiskObject(metadata_object);
        }
        disk_object = NULL;
        goto cleanup;
    }
    if (override_default_tool)
    {
        disk_object->do_DefaultTool = original_default_tool;
    }
    if (original_tooltypes != NULL)
    {
        disk_object->do_ToolTypes = original_tooltypes;
    }
    icon_tooltype_free(replacement_tooltypes);
    FreeDiskObject(disk_object);
    if (metadata_object != NULL)
    {
        FreeDiskObject(metadata_object);
        metadata_object = NULL;
    }
    disk_object = NULL;

    if (!preserve_icon_iff_payload(
            source_path, stage_file, &error_code))
    {
        transaction_set_operation(
            transaction_out, "staging", "Preserve Colour icon payload");
        goto cleanup;
    }
    if (icon_clone_amiga_inspect_icon(stage_file, staged_default_tool,
                                      sizeof(staged_default_tool),
                                      &error_code, NULL) !=
            ICON_MUTATION_ICON_VALID)
    {
        transaction_set_operation(transaction_out, "staging",
                                  "GetDiskObject staged icon");
        goto cleanup;
    }
    if ((tooltype_change != NULL &&
         mutation_inspect_tooltype_change(
             stage_file, tooltype_change, &error_code, NULL) !=
             ICON_TOOLTYPE_NO_CHANGE) ||
        (tooltype_change == NULL && metadata_source_path == NULL &&
         !verify_icon_semantics(source_path, stage_file, expected_tool,
                                override_default_tool, &error_code)))
    {
        transaction_set_operation(transaction_out, "staging",
                                  "Verify staged icon");
        goto cleanup;
    }

    if (active_direct)
    {
        transaction_set_operation(transaction_out, "replacement",
                                  "PutIconTagList active shadow");
        if (target_exists)
        {
            transaction_set_operation(transaction_out, "backup",
                                      "Copy original icon");
        }
        if (target_exists &&
            (backup_path == NULL || backup_path_size == 0 ||
             !create_backup(destination_path, destination_parent,
                            backup_path, backup_path_size, &error_code)))
        {
            goto cleanup;
        }
        if (target_exists)
        {
            copy_string(transaction_out->recovery_path,
                        sizeof(transaction_out->recovery_path), backup_path);
        }
        transaction_set_operation(transaction_out, "replacement",
                                  "PutIconTagList active shadow");
#ifdef DEFICONS_ICON_NATIVE_FAULT_TEST
        if (native_test_take_fault(
                ICON_CLONE_AMIGA_FAULT_ACTIVE_BEFORE_WRITE))
        {
            transaction_out->primary_error = native_test_fault_error;
            goto cleanup;
        }
#endif
        if (!write_disk_object(stage_file, destination_path, &error_code))
        {
            long unchanged_error = 0;

            transaction_out->primary_error = error_code;
            if (target_exists &&
                verify_icon_semantics(
                    backup_path, destination_path, NULL, 0,
                    &unchanged_error))
            {
                transaction_out->state =
                    ICON_MUTATION_TRANSACTION_FAILED_WITHOUT_CHANGE;
                goto cleanup;
            }
            restore_direct_replacement(
                backup_path, destination_path, target_exists,
                transaction_out, &transaction_out->rollback_error);
            goto cleanup;
        }
        if (!preserve_icon_iff_payload(
                stage_file, destination_path, &error_code))
        {
            transaction_out->primary_error = error_code;
            transaction_out->state =
                ICON_MUTATION_TRANSACTION_DESTINATION_UNVERIFIED;
            restore_direct_replacement(
                backup_path, destination_path, target_exists,
                transaction_out, &transaction_out->rollback_error);
            goto cleanup;
        }
        if (
#ifdef DEFICONS_ICON_NATIVE_FAULT_TEST
            native_test_take_fault(
                ICON_CLONE_AMIGA_FAULT_ACTIVE_VERIFY) ||
            native_test_take_fault(
                ICON_CLONE_AMIGA_FAULT_RESTORE_WRITE) ||
            native_test_take_fault(
                ICON_CLONE_AMIGA_FAULT_RESTORE_DELETE) ||
            native_test_take_fault(
                ICON_CLONE_AMIGA_FAULT_RESTORE_LOCK) ||
            native_test_take_fault(
                ICON_CLONE_AMIGA_FAULT_RECOVERY_CLEANUP) ||
#endif
            (metadata_source_path != NULL
                 ? !verify_seticon_merge(
                       metadata_source_path, source_path, destination_path,
                       expected_tool, override_default_tool, &error_code)
                 : !verify_icon_semantics(
                       stage_file, destination_path, NULL, 0, &error_code)))
        {
#ifdef DEFICONS_ICON_NATIVE_FAULT_TEST
            if (error_code == 0)
            {
                error_code = native_test_fault_error;
            }
#endif
            transaction_out->primary_error = error_code;
            transaction_out->state =
                ICON_MUTATION_TRANSACTION_DESTINATION_UNVERIFIED;
            restore_direct_replacement(
                backup_path, destination_path, target_exists,
                transaction_out, &transaction_out->rollback_error);
            goto cleanup;
        }
        destination_committed = 1;
        transaction_out->destination_verified = 1;
        transaction_out->state = ICON_MUTATION_TRANSACTION_SUCCESS;
        transaction_out->primary_error = 0;
        result = ICON_MUTATION_INSTALL_SUCCESS;
        goto cleanup;
    }

    if (target_exists)
    {
        transaction_set_operation(transaction_out, "backup",
                                  "Copy original icon");
        if (backup_path == NULL || backup_path_size == 0 ||
            !create_backup(destination_path, destination_parent,
                           backup_path, backup_path_size, &error_code))
        {
            goto cleanup;
        }
        copy_string(transaction_out->recovery_path,
                    sizeof(transaction_out->recovery_path), backup_path);
        if (!Rename((STRPTR)destination_path, (STRPTR)held_original))
        {
            error_code = (long)IoErr();
            transaction_set_operation(transaction_out, "replacement",
                                      "Rename destination to held original");
            goto cleanup;
        }
        destination_held = 1;
        copy_string(transaction_out->held_original_path,
                    sizeof(transaction_out->held_original_path),
                    held_original);
    }

    if (!Rename((STRPTR)stage_file, (STRPTR)destination_path))
    {
        error_code = (long)IoErr();
        transaction_set_operation(transaction_out, "replacement",
                                  "Rename staged icon to destination");
        goto rollback;
    }
    destination_committed = 1;
    if ((tooltype_change != NULL &&
         mutation_inspect_tooltype_change(
             destination_path, tooltype_change, &error_code, NULL) !=
             ICON_TOOLTYPE_NO_CHANGE) ||
        (tooltype_change == NULL && metadata_source_path == NULL &&
         !verify_icon_semantics(source_path, destination_path, expected_tool,
                                override_default_tool, &error_code)) ||
        (metadata_source_path != NULL &&
         !verify_seticon_merge(
             metadata_source_path, source_path, destination_path,
             expected_tool, override_default_tool, &error_code)))
    {
        transaction_set_operation(transaction_out, "verification",
                                  "Verify destination icon");
        transaction_out->state =
            ICON_MUTATION_TRANSACTION_DESTINATION_UNVERIFIED;
        goto rollback;
    }
    transaction_out->destination_verified = 1;

    if (destination_held)
    {
        if (!DeleteFile((STRPTR)held_original))
        {
            error_code = (long)IoErr();
            transaction_out->cleanup_error = error_code;
            transaction_set_operation(transaction_out, "cleanup",
                                      "DeleteFile held original");
            report_cleanup_error(held_original, error_code);
            transaction_out->state =
                ICON_MUTATION_TRANSACTION_COMMITTED_WITH_CLEANUP_ERROR;
            goto cleanup;
        }
        destination_held = 0;
    }
    result = ICON_MUTATION_INSTALL_SUCCESS;
    transaction_out->state = ICON_MUTATION_TRANSACTION_SUCCESS;
    transaction_out->primary_error = 0;
    goto cleanup;

rollback:
    if (transaction_out->primary_error == 0)
    {
        transaction_out->primary_error = error_code;
    }
    if (destination_committed)
    {
        if (!DeleteFile((STRPTR)destination_path))
        {
            error_code = (long)IoErr();
            transaction_out->rollback_error = error_code;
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
            transaction_out->rollback_error = rollback_error;
            report_cleanup_error(destination_path, rollback_error);
            error_code = rollback_error;
            transaction_out->state =
                ICON_MUTATION_TRANSACTION_FAILED_ROLLBACK;
        }
        else
        {
            destination_held = 0;
            transaction_out->state =
                ICON_MUTATION_TRANSACTION_FAILED_ROLLED_BACK;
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
                if (transaction_out->cleanup_error == 0)
                {
                    transaction_out->cleanup_error = cleanup_error;
                }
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
        if (transaction_out->cleanup_error == 0)
        {
            transaction_out->cleanup_error = cleanup_error;
        }
        report_cleanup_error(stage_directory, cleanup_error);
        if (error_code == 0)
        {
            error_code = cleanup_error;
        }
        result = ICON_MUTATION_INSTALL_FAILED;
        if (transaction_out->destination_verified &&
            destination_committed)
        {
            transaction_out->state =
                ICON_MUTATION_TRANSACTION_COMMITTED_WITH_CLEANUP_ERROR;
        }
    }
#ifdef DEFICONS_ICON_NATIVE_FAULT_TEST
    if (stage_directory_created && !destination_held &&
        native_test_fault == ICON_CLONE_AMIGA_FAULT_RECOVERY_CLEANUP &&
        native_test_fault_triggered)
    {
        native_test_fault_triggered = 1;
        transaction_out->cleanup_error = native_test_fault_error;
        transaction_set_operation(transaction_out, "cleanup",
                                  "DeleteFile stage directory");
        result = ICON_MUTATION_INSTALL_FAILED;
    }
#endif
    if (transaction_out->primary_error == 0)
    {
        transaction_out->primary_error = error_code;
    }
    if (transaction_out->state ==
            ICON_MUTATION_TRANSACTION_COMMITTED_WITH_CLEANUP_ERROR)
    {
        result = ICON_MUTATION_INSTALL_SUCCESS;
    }
    if (error_code == ERROR_NO_FREE_STORE &&
        result == ICON_MUTATION_INSTALL_FAILED)
    {
        return ICON_MUTATION_INSTALL_OUT_OF_MEMORY;
    }
    return result;
}

IconMutationInstallStatus icon_clone_amiga_install_icon_detailed(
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
    return install_icon_detailed(
        source_path, destination_path, override_default_tool, default_tool,
        replace, backup_path, backup_path_size, transaction_out, 0, NULL,
        NULL, context);
}

IconMutationInstallStatus icon_clone_amiga_install_active_icon_detailed(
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
    return install_icon_detailed(
        source_path, destination_path, override_default_tool, default_tool,
        replace, backup_path, backup_path_size, transaction_out, 1, NULL,
        NULL, context);
}

static IconMutationInstallStatus install_seticon_detailed(
    const char *source_path,
    const char *metadata_source_path,
    const char *destination_path,
    int override_default_tool,
    const char *default_tool,
    int replace,
    char *backup_path,
    size_t backup_path_size,
    IconMutationTransaction *transaction_out,
    int active_destination,
    void *context)
{
    return install_icon_detailed(
        source_path, destination_path, override_default_tool, default_tool,
        replace, backup_path, backup_path_size, transaction_out,
        active_destination, NULL,
        metadata_source_path, context);
}

static IconMutationInstallStatus install_tooltype_detailed(
    const char *source_path,
    const char *destination_path,
    const IconToolTypeChange *change,
    int replace,
    char *backup_path,
    size_t backup_path_size,
    IconMutationTransaction *transaction_out,
    int active_destination,
    void *context)
{
    return install_icon_detailed(
        source_path, destination_path, 0, NULL, replace,
        backup_path, backup_path_size, transaction_out,
        active_destination, change, NULL, context);
}

static IconMutationInstallStatus install_exact_icon_detailed(
    const char *source_path,
    const char *destination_path,
    int replace,
    char *backup_path,
    size_t backup_path_size,
    IconMutationTransaction *transaction_out,
    void * /*context*/)
{
    char destination_parent[DEFICONS_ICON_PATH_MAX];
    char canonical_source[DEFICONS_ICON_PATH_MAX];
    char canonical_destination[DEFICONS_ICON_PATH_MAX];
    long error_code = 0;
    long rollback_error = 0;
    IconClonePathStatus source_status;
    IconClonePathStatus destination_status;
    IconCloneCopyStatus copy_status;
    int destination_created = 0;
    int target_exists = 0;
    unsigned char *source_bytes = NULL;
    size_t source_size = 0;

    if (transaction_out == NULL)
    {
        return ICON_MUTATION_INSTALL_FAILED;
    }

    memset(transaction_out, 0, sizeof(*transaction_out));
    transaction_out->state =
        ICON_MUTATION_TRANSACTION_FAILED_WITHOUT_CHANGE;
    copy_string(transaction_out->source_path,
                sizeof(transaction_out->source_path), source_path);
    copy_string(transaction_out->destination_path,
                sizeof(transaction_out->destination_path), destination_path);
    if (backup_path != NULL && backup_path_size != 0)
    {
        backup_path[0] = '\0';
    }

    if (!split_path(destination_path, destination_parent,
                    sizeof(destination_parent), NULL))
    {
        transaction_out->primary_error = ERROR_INVALID_COMPONENT_NAME;
        transaction_set_operation(transaction_out, "inspection", "validate paths");
        return ICON_MUTATION_INSTALL_FAILED;
    }

    transaction_set_operation(transaction_out, "inspection", "Inspect source icon");
    source_status = amiga_inspect(
        source_path, canonical_source, sizeof(canonical_source),
        &error_code, NULL);
    if (source_status != ICON_CLONE_PATH_FOUND)
    {
        transaction_out->primary_error = error_code;
        return source_status == ICON_CLONE_PATH_OUT_OF_MEMORY
            ? ICON_MUTATION_INSTALL_OUT_OF_MEMORY
            : ICON_MUTATION_INSTALL_FAILED;
    }
    if (!read_icon_bytes(
            source_path, &source_bytes, &source_size, &error_code) ||
        source_size < 78 || source_bytes[0] != 0xe3 ||
        source_bytes[1] != 0x10)
    {
        if (source_bytes != NULL)
        {
            free(source_bytes);
            source_bytes = NULL;
        }
        if (error_code == 0)
        {
            error_code = ERROR_OBJECT_WRONG_TYPE;
        }
        transaction_out->primary_error = error_code;
        return error_code == ERROR_NO_FREE_STORE
            ? ICON_MUTATION_INSTALL_OUT_OF_MEMORY
            : ICON_MUTATION_INSTALL_FAILED;
    }
    free(source_bytes);

    transaction_set_operation(transaction_out, "inspection", "Lock destination");
    destination_status = amiga_inspect(
        destination_path, canonical_destination,
        sizeof(canonical_destination), &error_code, NULL);
    if (destination_status == ICON_CLONE_PATH_FOUND)
    {
        target_exists = 1;
    }
    else if (destination_status != ICON_CLONE_PATH_MISSING)
    {
        transaction_out->primary_error = error_code;
        return destination_status == ICON_CLONE_PATH_OUT_OF_MEMORY
            ? ICON_MUTATION_INSTALL_OUT_OF_MEMORY
            : ICON_MUTATION_INSTALL_FAILED;
    }

    if (target_exists && !replace)
    {
        transaction_out->primary_error = ERROR_OBJECT_EXISTS;
        return ICON_MUTATION_INSTALL_FAILED;
    }

    if (target_exists)
    {
        transaction_set_operation(transaction_out, "backup", "Copy original icon");
        if (backup_path == NULL || backup_path_size == 0 ||
            !create_backup(destination_path, destination_parent,
                           backup_path, backup_path_size, &error_code))
        {
            transaction_out->primary_error = error_code;
            return error_code == ERROR_NO_FREE_STORE
                ? ICON_MUTATION_INSTALL_OUT_OF_MEMORY
                : ICON_MUTATION_INSTALL_FAILED;
        }
        copy_string(transaction_out->recovery_path,
                    sizeof(transaction_out->recovery_path), backup_path);
    }

    transaction_set_operation(transaction_out, "replacement", "Copy icon bytes");
    if (target_exists)
    {
        /* Replacing an ENV shadow through Rename can collide with lazy
           materialisation of the ENVARC icon. Overwrite and truncate the
           existing object while the verified recovery copy is retained. */
        copy_status = overwrite_file_bytes(
            source_path, destination_path, &error_code)
            ? ICON_CLONE_COPY_SUCCESS : ICON_CLONE_COPY_FAILED;
    }
    else
    {
        copy_status = copy_verified(source_path, destination_path,
                                    &destination_created, &error_code, NULL);
    }
    if (copy_status != ICON_CLONE_COPY_SUCCESS ||
        !files_equal(source_path, destination_path, &error_code))
    {
        transaction_out->primary_error = error_code;
        if (target_exists)
        {
            int restored = overwrite_file_bytes(
                backup_path, destination_path, &rollback_error) &&
                files_equal(backup_path, destination_path, &rollback_error);

            transaction_out->rollback_error = rollback_error;
            transaction_out->state = restored
                ? ICON_MUTATION_TRANSACTION_FAILED_ROLLED_BACK
                : ICON_MUTATION_TRANSACTION_FAILED_ROLLBACK;
            if (copy_status == ICON_CLONE_COPY_OUT_OF_MEMORY &&
                !destination_created)
            {
                return ICON_MUTATION_INSTALL_OUT_OF_MEMORY;
            }
            return ICON_MUTATION_INSTALL_FAILED;
        }

        if (destination_created)
        {
            if (DeleteFile((STRPTR)destination_path))
            {
                transaction_out->state =
                    ICON_MUTATION_TRANSACTION_FAILED_ROLLED_BACK;
            }
            else
            {
                transaction_out->rollback_error = (long)IoErr();
                transaction_out->state =
                    ICON_MUTATION_TRANSACTION_FAILED_ROLLBACK;
            }
            if (transaction_out->rollback_error != 0 &&
                error_code == 0)
            {
                transaction_out->primary_error =
                    transaction_out->rollback_error;
            }
        }
        if (copy_status == ICON_CLONE_COPY_OUT_OF_MEMORY &&
            !destination_created)
        {
            return ICON_MUTATION_INSTALL_OUT_OF_MEMORY;
        }
        return ICON_MUTATION_INSTALL_FAILED;
    }

    transaction_out->destination_verified = 1;
    transaction_out->state = ICON_MUTATION_TRANSACTION_SUCCESS;
    transaction_out->primary_error = 0;
    return ICON_MUTATION_INSTALL_SUCCESS;
}

static IconMutationInstallStatus delete_icon_detailed(
    const char *destination_path,
    char *backup_path,
    size_t backup_path_size,
    IconMutationTransaction *transaction_out,
    void * /*context*/)
{
    char destination_parent[DEFICONS_ICON_PATH_MAX];
    char transaction_directory[DEFICONS_ICON_PATH_MAX];
    char held_original[DEFICONS_ICON_PATH_MAX];
    char canonical[DEFICONS_ICON_PATH_MAX];
    long error_code = 0;
    IconClonePathStatus path_status;
    int directory_created = 0;
    int held = 0;
    IconMutationInstallStatus result = ICON_MUTATION_INSTALL_FAILED;

    memset(transaction_out, 0, sizeof(*transaction_out));
    transaction_out->state =
        ICON_MUTATION_TRANSACTION_FAILED_WITHOUT_CHANGE;
    copy_string(transaction_out->destination_path,
                sizeof(transaction_out->destination_path),
                destination_path);
    if (!split_path(destination_path, destination_parent,
                    sizeof(destination_parent), NULL))
    {
        transaction_out->primary_error = ERROR_INVALID_COMPONENT_NAME;
        return result;
    }

    path_status = amiga_inspect(
        destination_path, canonical, sizeof(canonical), &error_code, NULL);
    if (path_status == ICON_CLONE_PATH_MISSING)
    {
        transaction_out->state = ICON_MUTATION_TRANSACTION_SUCCESS;
        transaction_out->destination_verified = 1;
        return ICON_MUTATION_INSTALL_SUCCESS;
    }
    if (path_status != ICON_CLONE_PATH_FOUND)
    {
        transaction_out->primary_error = error_code;
        return result;
    }
    if (!create_temp_directory(
            destination_parent, transaction_directory,
            sizeof(transaction_directory), &error_code) ||
        !append_component(
            transaction_directory, "original.info", held_original,
            sizeof(held_original)))
    {
        transaction_out->primary_error = error_code != 0
            ? error_code : ERROR_LINE_TOO_LONG;
        return result;
    }
    directory_created = 1;
    transaction_set_operation(
        transaction_out, "backup", "Copy icon before deletion");
#ifdef DEFICONS_ICON_NATIVE_FAULT_TEST
    if (native_test_take_fault(ICON_CLONE_AMIGA_FAULT_DELETE_BACKUP))
    {
        transaction_out->primary_error = native_test_fault_error;
        goto cleanup;
    }
#endif
    if (!create_backup(
            destination_path, destination_parent, backup_path,
            backup_path_size, &error_code))
    {
        transaction_out->primary_error = error_code;
        goto cleanup;
    }
    copy_string(transaction_out->recovery_path,
                sizeof(transaction_out->recovery_path), backup_path);
    transaction_set_operation(
        transaction_out, "deletion", "Rename icon to held original");
#ifdef DEFICONS_ICON_NATIVE_FAULT_TEST
    if (native_test_take_fault(ICON_CLONE_AMIGA_FAULT_DELETE_RENAME))
    {
        transaction_out->primary_error = native_test_fault_error;
        goto cleanup;
    }
#endif
    if (!Rename((STRPTR)destination_path, (STRPTR)held_original))
    {
        transaction_out->primary_error = (long)IoErr();
        goto cleanup;
    }
    held = 1;
    copy_string(transaction_out->held_original_path,
                sizeof(transaction_out->held_original_path), held_original);
#ifdef DEFICONS_ICON_NATIVE_FAULT_TEST
    if (native_test_fault == ICON_CLONE_AMIGA_FAULT_DELETE_ROLLBACK)
    {
        transaction_out->primary_error = ERROR_OBJECT_EXISTS;
        goto rollback;
    }
    if (native_test_take_fault(ICON_CLONE_AMIGA_FAULT_DELETE_VERIFY))
    {
        transaction_out->primary_error = native_test_fault_error;
        goto rollback;
    }
#endif
    path_status = amiga_inspect(
        destination_path, canonical, sizeof(canonical), &error_code, NULL);
    if (path_status != ICON_CLONE_PATH_MISSING)
    {
        transaction_out->primary_error = error_code != 0
            ? error_code : ERROR_OBJECT_EXISTS;
        goto rollback;
    }
    transaction_out->destination_verified = 1;
#ifdef DEFICONS_ICON_NATIVE_FAULT_TEST
    if (native_test_take_fault(ICON_CLONE_AMIGA_FAULT_DELETE_HELD_CLEANUP))
    {
        transaction_out->cleanup_error = native_test_fault_error;
        transaction_out->state =
            ICON_MUTATION_TRANSACTION_COMMITTED_WITH_CLEANUP_ERROR;
        transaction_set_operation(
            transaction_out, "cleanup", "DeleteFile held original");
        return ICON_MUTATION_INSTALL_SUCCESS;
    }
#endif
    if (!DeleteFile((STRPTR)held_original))
    {
        transaction_out->cleanup_error = (long)IoErr();
        transaction_out->state =
            ICON_MUTATION_TRANSACTION_COMMITTED_WITH_CLEANUP_ERROR;
        transaction_set_operation(
            transaction_out, "cleanup", "DeleteFile held original");
        return ICON_MUTATION_INSTALL_SUCCESS;
    }
    held = 0;
    transaction_out->state = ICON_MUTATION_TRANSACTION_SUCCESS;
    result = ICON_MUTATION_INSTALL_SUCCESS;
    goto cleanup;

rollback:
#ifdef DEFICONS_ICON_NATIVE_FAULT_TEST
    if (native_test_take_fault(ICON_CLONE_AMIGA_FAULT_DELETE_ROLLBACK))
    {
        transaction_out->rollback_error = native_test_fault_error;
        transaction_out->state =
            ICON_MUTATION_TRANSACTION_FAILED_ROLLBACK;
        goto cleanup;
    }
#endif
    if (!Rename((STRPTR)held_original, (STRPTR)destination_path))
    {
        transaction_out->rollback_error = (long)IoErr();
        transaction_out->state =
            ICON_MUTATION_TRANSACTION_FAILED_ROLLBACK;
        goto cleanup;
    }
    held = 0;
    transaction_out->state =
        ICON_MUTATION_TRANSACTION_FAILED_ROLLED_BACK;

cleanup:
    if (held)
    {
#ifdef DEFICONS_ICON_NATIVE_FAULT_TEST
        if (native_test_fault ==
                ICON_CLONE_AMIGA_FAULT_DELETE_ROLLBACK &&
            native_test_fault_triggered)
        {
            goto skip_rollback_rename;
        }
#endif
        if (!Rename((STRPTR)held_original, (STRPTR)destination_path))
        {
            transaction_out->rollback_error = (long)IoErr();
            transaction_out->state =
                ICON_MUTATION_TRANSACTION_FAILED_ROLLBACK;
        }
    }
#ifdef DEFICONS_ICON_NATIVE_FAULT_TEST
skip_rollback_rename:
#endif
    ;
#ifdef DEFICONS_ICON_NATIVE_FAULT_TEST
    if (directory_created &&
        native_test_take_fault(ICON_CLONE_AMIGA_FAULT_DELETE_DIRECTORY_CLEANUP))
    {
        if (transaction_out->cleanup_error == 0)
        {
            transaction_out->cleanup_error = native_test_fault_error;
        }
        if (result == ICON_MUTATION_INSTALL_SUCCESS)
        {
            transaction_out->state =
                ICON_MUTATION_TRANSACTION_COMMITTED_WITH_CLEANUP_ERROR;
        }
        return result;
    }
#endif
    if (directory_created &&
        !DeleteFile((STRPTR)transaction_directory))
    {
        if (transaction_out->cleanup_error == 0)
        {
            transaction_out->cleanup_error = (long)IoErr();
        }
        if (result == ICON_MUTATION_INSTALL_SUCCESS)
        {
            transaction_out->state =
                ICON_MUTATION_TRANSACTION_COMMITTED_WITH_CLEANUP_ERROR;
        }
    }
    return result;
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
    void *context)
{
    IconMutationTransaction transaction;
    IconMutationInstallStatus status;

    status = icon_clone_amiga_install_icon_detailed(
        source_path, destination_path, override_default_tool, default_tool,
        replace, backup_path, backup_path_size, &transaction, context);
    *error_code_out = transaction.primary_error != 0
        ? transaction.primary_error : transaction.cleanup_error;
    return status;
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
    mutation_inspect_tooltype_change,
    mutation_program_exists,
    icon_clone_amiga_install_icon,
    icon_clone_amiga_install_icon_detailed,
    install_seticon_detailed,
    icon_clone_amiga_install_active_icon_detailed,
    install_tooltype_detailed,
    delete_icon_detailed,
    install_exact_icon_detailed,
    mutation_verify_icon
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
        copy_verified,
        clone_verify_icon
    };
    return &file_ops;
}
