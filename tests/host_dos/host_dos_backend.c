#include "host_dos_backend.h"

#include <dos/dos.h>
#include <proto/dos.h>

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#include <io.h>
#define HOST_MKDIR(path) _mkdir(path)
#define HOST_UNLINK(path) _unlink(path)
#else
#include <unistd.h>
#define HOST_MKDIR(path) mkdir(path, 0777)
#define HOST_UNLINK(path) unlink(path)
#endif

#define HOST_PATH_MAX 4096
#define HOST_FAULT_LIMIT 16
#define HOST_RENAME_LIMIT 64
#define HOST_ASSIGNMENT_LIMIT 16

typedef struct HostFile {
    FILE *stream;
    char path[HOST_PATH_MAX];
    int writing;
} HostFile;

typedef struct HostLock {
    char path[HOST_PATH_MAX];
    int counted;
} HostLock;

typedef struct HostFault {
    HostDosFaultOperation operation;
    HostDosFaultBehavior behavior;
    char source_match[HOST_PATH_MAX];
    char destination_match[HOST_PATH_MAX];
    int exact_match;
    size_t occurrence;
    size_t hits;
    int triggered;
} HostFault;

static char env_root[HOST_PATH_MAX];
static char envarc_root[HOST_PATH_MAX];
static char sys_root[HOST_PATH_MAX];
static char assignment_names[HOST_ASSIGNMENT_LIMIT][HOST_PATH_MAX];
static char assignment_roots[HOST_ASSIGNMENT_LIMIT][HOST_PATH_MAX];
static size_t assignment_count;
static HostFault faults[HOST_FAULT_LIMIT];
static size_t fault_count;
static char rename_destinations[HOST_RENAME_LIMIT][HOST_PATH_MAX];
static size_t rename_count;
static size_t create_dir_count;
static size_t live_lock_count;
static LONG last_error;

static void copy_text(char *destination, size_t destination_size,
                      const char *source)
{
    size_t length;

    if (destination_size == 0)
    {
        return;
    }
    if (source == NULL)
    {
        destination[0] = '\0';
        return;
    }
    length = strlen(source);
    if (length >= destination_size)
    {
        length = destination_size - 1;
    }
    memcpy(destination, source, length);
    destination[length] = '\0';
}

static void join_path(const char *root,
                      const char *tail,
                      char *result,
                      size_t result_size)
{
    size_t root_length = strlen(root);
    size_t tail_length = strlen(tail);
    int separator = 0;
    size_t index;

    if (tail_length != 0 &&
        root_length != 0 &&
        root[root_length - 1] != '\\' &&
        root[root_length - 1] != '/')
    {
        separator = 1;
    }
    while (tail_length != 0 &&
           (tail[0] == '/' || tail[0] == '\\'))
    {
        tail++;
        tail_length--;
    }
    if (root_length + (size_t)separator + tail_length + 1 > result_size)
    {
        result[0] = '\0';
        return;
    }
    memcpy(result, root, root_length);
    if (separator)
    {
        result[root_length++] = '\\';
    }
    memcpy(result + root_length, tail, tail_length + 1);
    for (index = 0; index < root_length + tail_length; index++)
    {
        if (result[index] == '/')
        {
            result[index] = '\\';
        }
    }
}

void host_dos_resolve_path(const char *path,
                           char *resolved,
                           size_t resolved_size)
{
    const char *root = NULL;
    const char *tail = path;
    size_t index;
    size_t prefix_length = 0;

#ifdef _WIN32
    if (_strnicmp(path, "ENVARC:", 7) == 0)
    {
        root = envarc_root;
        tail = path + 7;
    }
    else if (_strnicmp(path, "ENV:", 4) == 0)
    {
        root = env_root;
        tail = path + 4;
    }
    else if (_strnicmp(path, "SYS:", 4) == 0)
    {
        root = sys_root;
        tail = path + 4;
    }
#else
    if (strncasecmp(path, "ENVARC:", 7) == 0)
    {
        root = envarc_root;
        tail = path + 7;
    }
    else if (strncasecmp(path, "ENV:", 4) == 0)
    {
        root = env_root;
        tail = path + 4;
    }
    else if (strncasecmp(path, "SYS:", 4) == 0)
    {
        root = sys_root;
        tail = path + 4;
    }
#endif
    for (index = 0; index < assignment_count; index++)
    {
        size_t name_length = strlen(assignment_names[index]);
#ifdef _WIN32
        int matches = _strnicmp(path, assignment_names[index],
                                name_length) == 0;
#else
        int matches = strncasecmp(path, assignment_names[index],
                                  name_length) == 0;
#endif
        if (matches && path[name_length] == ':' &&
            name_length > prefix_length)
        {
            root = assignment_roots[index];
            tail = path + name_length + 1;
            prefix_length = name_length;
        }
    }
    if (root != NULL)
    {
        join_path(root, tail, resolved, resolved_size);
    }
    else
    {
        size_t resolved_length;

        copy_text(resolved, resolved_size, path);
        resolved_length = strlen(resolved);
        for (index = 0; index < resolved_length; index++)
        {
            if (resolved[index] == '/')
            {
                resolved[index] = '\\';
            }
        }
    }
}

void host_dos_configure(const char *env_assignment,
                        const char *envarc_assignment,
                        const char *sys_assignment)
{
    copy_text(env_root, sizeof(env_root), env_assignment);
    copy_text(envarc_root, sizeof(envarc_root), envarc_assignment);
    copy_text(sys_root, sizeof(sys_root), sys_assignment);
    memset(assignment_names, 0, sizeof(assignment_names));
    memset(assignment_roots, 0, sizeof(assignment_roots));
    assignment_count = 0;
}

int host_dos_add_assignment(const char *name, const char *root)
{
    if (name == NULL || root == NULL || name[0] == '\0' ||
        strchr(name, ':') != NULL ||
        assignment_count >= HOST_ASSIGNMENT_LIMIT)
    {
        return 0;
    }
    copy_text(assignment_names[assignment_count],
              sizeof(assignment_names[assignment_count]), name);
    copy_text(assignment_roots[assignment_count],
              sizeof(assignment_roots[assignment_count]), root);
    assignment_count++;
    return 1;
}

void host_dos_reset_faults(void)
{
    memset(faults, 0, sizeof(faults));
    fault_count = 0;
}

void host_dos_reset_activity(void)
{
    memset(rename_destinations, 0, sizeof(rename_destinations));
    rename_count = 0;
    create_dir_count = 0;
    live_lock_count = 0;
}

int host_dos_add_fault(HostDosFaultOperation operation,
                       const char *source_match,
                       const char *destination_match,
                       int exact_match,
                       size_t occurrence,
                       HostDosFaultBehavior behavior)
{
    HostFault *fault;
    int result;

    if (fault_count >= HOST_FAULT_LIMIT)
    {
        return -1;
    }
    fault = &faults[fault_count];
    fault->operation = operation;
    fault->behavior = behavior;
    copy_text(fault->source_match, sizeof(fault->source_match),
              source_match);
    copy_text(fault->destination_match,
              sizeof(fault->destination_match), destination_match);
    fault->exact_match = exact_match;
    fault->occurrence = occurrence == 0 ? 1 : occurrence;
    result = (int)fault_count;
    fault_count++;
    return result;
}

int host_dos_fault_was_triggered(int fault_id)
{
    if (fault_id < 0 || (size_t)fault_id >= fault_count)
    {
        return 0;
    }
    return faults[fault_id].triggered;
}

int host_dos_rename_rank(const char *destination)
{
    size_t index;

    for (index = 0; index < rename_count; index++)
    {
        if (strcmp(rename_destinations[index], destination) == 0)
        {
            return (int)index + 1;
        }
    }
    return -1;
}

size_t host_dos_create_dir_count(void)
{
    return create_dir_count;
}

size_t host_dos_live_lock_count(void)
{
    return live_lock_count;
}

static int text_matches(const char *path,
                        const char *match,
                        int exact_match)
{
    if (match == NULL || match[0] == '\0')
    {
        return 1;
    }
    if (exact_match)
    {
#ifdef _WIN32
        return _stricmp(path, match) == 0;
#else
        return strcmp(path, match) == 0;
#endif
    }
#ifdef _WIN32
    return strstr(path, match) != NULL;
#else
    return strstr(path, match) != NULL;
#endif
}

static HostFault *take_fault(HostDosFaultOperation operation,
                             const char *source,
                             const char *destination)
{
    size_t index;

    for (index = 0; index < fault_count; index++)
    {
        HostFault *fault = &faults[index];
        if (fault->triggered ||
            fault->operation != operation ||
            !text_matches(source, fault->source_match,
                          fault->exact_match) ||
            !text_matches(destination == NULL ? "" : destination,
                          fault->destination_match,
                          fault->exact_match))
        {
            continue;
        }
        fault->hits++;
        if (fault->hits == fault->occurrence)
        {
            fault->triggered = 1;
            return fault;
        }
    }
    return NULL;
}

static LONG default_error(HostDosFaultOperation operation)
{
    switch (operation)
    {
        case HOST_DOS_FAULT_LOCK:
            return ERROR_OBJECT_NOT_FOUND;
        case HOST_DOS_FAULT_READ:
            return ERROR_OBJECT_WRONG_TYPE;
        case HOST_DOS_FAULT_WRITE:
        case HOST_DOS_FAULT_FLUSH:
            return ERROR_DISK_FULL;
        case HOST_DOS_FAULT_DELETE:
            return ERROR_OBJECT_IN_USE;
        case HOST_DOS_FAULT_RENAME:
        case HOST_DOS_FAULT_OPEN:
        case HOST_DOS_FAULT_CREATE_DIR:
        case HOST_DOS_FAULT_CLOSE:
        default:
            return ERROR_WRITE_PROTECTED;
    }
}

LONG IoErr(void)
{
    return last_error;
}

static void set_last_error(LONG error)
{
    last_error = error;
}

static LONG errno_error(void)
{
    if (errno == ENOENT)
    {
        return ERROR_OBJECT_NOT_FOUND;
    }
    if (errno == EACCES)
    {
        return ERROR_WRITE_PROTECTED;
    }
    if (errno == ENOSPC)
    {
        return ERROR_DISK_FULL;
    }
    if (errno == EEXIST)
    {
        return ERROR_OBJECT_EXISTS;
    }
    return ERROR_OBJECT_WRONG_TYPE;
}

BPTR Open(STRPTR path, LONG mode)
{
    HostFault *fault;
    HostFile *file;
    char resolved[HOST_PATH_MAX];

    fault = take_fault(HOST_DOS_FAULT_OPEN, path, NULL);
    if (fault != NULL)
    {
        set_last_error(default_error(HOST_DOS_FAULT_OPEN));
        return 0;
    }
    host_dos_resolve_path(path, resolved, sizeof(resolved));
    file = (HostFile *)calloc(1, sizeof(*file));
    if (file == NULL)
    {
        set_last_error(ERROR_NO_FREE_STORE);
        return 0;
    }
    file->stream = fopen(resolved, mode == MODE_NEWFILE ? "wb" : "rb");
    file->writing = mode == MODE_NEWFILE;
    if (file->stream == NULL)
    {
        free(file);
        set_last_error(errno_error());
        return 0;
    }
    copy_text(file->path, sizeof(file->path), path);
    set_last_error(0);
    return file;
}

LONG Close(BPTR handle)
{
    HostFile *file = (HostFile *)handle;
    HostFault *fault;

    fault = take_fault(HOST_DOS_FAULT_CLOSE, file->path, NULL);
    if (fault != NULL)
    {
        fclose(file->stream);
        free(file);
        set_last_error(ERROR_WRITE_PROTECTED);
        return 0;
    }
    if (fclose(file->stream) != 0)
    {
        free(file);
        set_last_error(errno_error());
        return 0;
    }
    free(file);
    set_last_error(0);
    return 1;
}

LONG Read(BPTR handle, APTR buffer, LONG length)
{
    HostFile *file = (HostFile *)handle;
    HostFault *fault;
    size_t count;

    fault = take_fault(HOST_DOS_FAULT_READ, file->path, NULL);
    if (fault != NULL)
    {
        set_last_error(ERROR_OBJECT_WRONG_TYPE);
        return -1;
    }
    count = fread(buffer, 1, (size_t)length, file->stream);
    if (count == 0 && ferror(file->stream))
    {
        set_last_error(errno_error());
        return -1;
    }
    set_last_error(0);
    return (LONG)count;
}

LONG Write(BPTR handle, APTR buffer, LONG length)
{
    HostFile *file = (HostFile *)handle;
    HostFault *fault;
    size_t count;

    fault = take_fault(HOST_DOS_FAULT_WRITE, file->path, NULL);
    if (fault != NULL)
    {
        if (fault->behavior == HOST_DOS_FAULT_PARTIAL && length > 1)
        {
            (void)fwrite(buffer, 1, 1, file->stream);
            set_last_error(ERROR_DISK_FULL);
            return 1;
        }
        set_last_error(ERROR_DISK_FULL);
        return 0;
    }
    count = fwrite(buffer, 1, (size_t)length, file->stream);
    if ((LONG)count != length)
    {
        set_last_error(ERROR_DISK_FULL);
    }
    else
    {
        set_last_error(0);
    }
    return (LONG)count;
}

LONG Flush(BPTR handle)
{
    HostFile *file = (HostFile *)handle;
    HostFault *fault =
        take_fault(HOST_DOS_FAULT_FLUSH, file->path, NULL);

    if (fault != NULL || fflush(file->stream) != 0)
    {
        set_last_error(ERROR_DISK_FULL);
        return 0;
    }
    set_last_error(0);
    return 1;
}

BPTR Lock(STRPTR path, LONG mode)
{
    HostLock *lock;
    HostFault *fault;
    char resolved[HOST_PATH_MAX];
    struct stat status;

    (void)mode;
    fault = take_fault(HOST_DOS_FAULT_LOCK, path, NULL);
    if (fault != NULL)
    {
        set_last_error(ERROR_READ_PROTECTED);
        return 0;
    }
    host_dos_resolve_path(path, resolved, sizeof(resolved));
    {
        size_t length = strlen(resolved);
        while (length > 0 &&
               (resolved[length - 1] == '/' ||
                resolved[length - 1] == '\\'))
        {
            resolved[--length] = '\0';
        }
    }
    if (stat(resolved, &status) != 0)
    {
        set_last_error(errno_error());
        return 0;
    }
    lock = (HostLock *)calloc(1, sizeof(*lock));
    if (lock == NULL)
    {
        set_last_error(ERROR_NO_FREE_STORE);
        return 0;
    }
    copy_text(lock->path, sizeof(lock->path), resolved);
    lock->counted = 1;
    live_lock_count++;
    set_last_error(0);
    return lock;
}

void UnLock(BPTR handle)
{
    HostLock *lock = (HostLock *)handle;
    if (lock != NULL && lock->counted && live_lock_count != 0)
    {
        live_lock_count--;
    }
    free(handle);
    set_last_error(0);
}

LONG SameLock(BPTR left_handle, BPTR right_handle)
{
    HostLock *left = (HostLock *)left_handle;
    HostLock *right = (HostLock *)right_handle;
#ifdef _WIN32
    return _stricmp(left->path, right->path) == 0
        ? LOCK_SAME : LOCK_DIFFERENT;
#else
    return strcmp(left->path, right->path) == 0
        ? LOCK_SAME : LOCK_DIFFERENT;
#endif
}

BPTR CreateDir(STRPTR path)
{
    HostFault *fault;
    char resolved[HOST_PATH_MAX];

    fault = take_fault(HOST_DOS_FAULT_CREATE_DIR, path, NULL);
    if (fault != NULL)
    {
        set_last_error(ERROR_WRITE_PROTECTED);
        return 0;
    }
    create_dir_count++;
    host_dos_resolve_path(path, resolved, sizeof(resolved));
    if (HOST_MKDIR(resolved) != 0)
    {
        set_last_error(errno_error());
        return 0;
    }
    return calloc(1, sizeof(HostLock));
}

static int remove_path(const char *path)
{
    struct stat status;

    if (stat(path, &status) != 0)
    {
        return -1;
    }
    if ((status.st_mode & S_IFDIR) != 0)
    {
#ifdef _WIN32
        return _rmdir(path);
#else
        return rmdir(path);
#endif
    }
    return HOST_UNLINK(path);
}

LONG DeleteFile(STRPTR path)
{
    char resolved[HOST_PATH_MAX];
    HostFault *fault = take_fault(HOST_DOS_FAULT_DELETE, path, NULL);

    if (fault != NULL)
    {
        set_last_error(ERROR_OBJECT_IN_USE);
        return 0;
    }
    host_dos_resolve_path(path, resolved, sizeof(resolved));
    if (remove_path(resolved) != 0)
    {
        set_last_error(errno_error());
        return 0;
    }
    set_last_error(0);
    return 1;
}

LONG Rename(STRPTR source, STRPTR destination)
{
    char resolved_source[HOST_PATH_MAX];
    char resolved_destination[HOST_PATH_MAX];
    HostFault *fault =
        take_fault(HOST_DOS_FAULT_RENAME, source, destination);

    if (fault != NULL)
    {
        set_last_error(ERROR_OBJECT_IN_USE);
        return 0;
    }
    host_dos_resolve_path(source, resolved_source,
                          sizeof(resolved_source));
    host_dos_resolve_path(destination, resolved_destination,
                          sizeof(resolved_destination));
    if (rename(resolved_source, resolved_destination) != 0)
    {
        set_last_error(errno_error());
        return 0;
    }
    if (rename_count < HOST_RENAME_LIMIT)
    {
        copy_text(rename_destinations[rename_count],
                  sizeof(rename_destinations[rename_count]),
                  destination);
        rename_count++;
    }
    set_last_error(0);
    return 1;
}

void DateStamp(struct DateStamp *stamp)
{
    static LONG tick;

    stamp->ds_Days = 20000;
    stamp->ds_Minute = 0;
    stamp->ds_Tick = tick++;
}
