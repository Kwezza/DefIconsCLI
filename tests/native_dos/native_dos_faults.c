#include "native_dos_faults.h"

#undef Open
#undef Read
#undef Write
#undef Flush
#undef Close
#undef Lock
#undef UnLock
#undef SameLock
#undef CreateDir
#undef DeleteFile
#undef Rename

#include <exec/types.h>
#include <proto/dos.h>
#include <string.h>

#define NATIVE_FAULT_MAX 16
#define NATIVE_HANDLE_MAX 128

typedef struct NativeFault {
    NativeDosFaultOperation operation;
    const char *source_match;
    const char *destination_match;
    size_t occurrence;
    size_t matches;
    int triggered;
} NativeFault;

typedef struct NativeHandle {
    BPTR handle;
    const char *path;
} NativeHandle;

static NativeFault faults[NATIVE_FAULT_MAX];
static NativeHandle handles[NATIVE_HANDLE_MAX];
static int fault_count;

void native_dos_fault_reset(void)
{
    memset(faults, 0, sizeof(faults));
    memset(handles, 0, sizeof(handles));
    fault_count = 0;
}

int native_dos_fault_add(NativeDosFaultOperation operation,
                         const char *source_match,
                         const char *destination_match,
                         size_t occurrence)
{
    NativeFault *fault;

    if (fault_count >= NATIVE_FAULT_MAX)
    {
        return -1;
    }
    fault = &faults[fault_count];
    fault->operation = operation;
    fault->source_match = source_match;
    fault->destination_match = destination_match;
    fault->occurrence = occurrence == 0 ? 1 : occurrence;
    return fault_count++;
}

int native_dos_fault_triggered(int fault)
{
    return fault >= 0 && fault < fault_count &&
           faults[fault].triggered;
}

static int contains_text(const char *text, const char *needle)
{
    if (needle == NULL || needle[0] == '\0')
    {
        return 1;
    }
    if (text == NULL)
    {
        return 0;
    }
    return strstr(text, needle) != NULL;
}

static int should_fail(NativeDosFaultOperation operation,
                       const char *source, const char *destination)
{
    int index;

    for (index = 0; index < fault_count; index++)
    {
        NativeFault *fault = &faults[index];
        if (fault->operation != operation || fault->triggered ||
            !contains_text(source, fault->source_match) ||
            !contains_text(destination, fault->destination_match))
        {
            continue;
        }
        fault->matches++;
        if (fault->matches == fault->occurrence)
        {
            fault->triggered = 1;
            SetIoErr(ERROR_WRITE_PROTECTED);
            return 1;
        }
    }
    return 0;
}

static void remember_handle(BPTR handle, CONST_STRPTR name)
{
    int index;

    if (handle == 0)
    {
        return;
    }
    for (index = 0; index < NATIVE_HANDLE_MAX; index++)
    {
        if (handles[index].handle == 0)
        {
            handles[index].handle = handle;
            handles[index].path = (const char *)name;
            return;
        }
    }
}

static const char *find_handle(BPTR handle)
{
    int index;

    for (index = 0; index < NATIVE_HANDLE_MAX; index++)
    {
        if (handles[index].handle == handle)
        {
            return handles[index].path;
        }
    }
    return "";
}

static void forget_handle(BPTR handle)
{
    int index;

    for (index = 0; index < NATIVE_HANDLE_MAX; index++)
    {
        if (handles[index].handle == handle)
        {
            memset(&handles[index], 0, sizeof(handles[index]));
            return;
        }
    }
}

BPTR native_dos_open(CONST_STRPTR name, LONG mode)
{
    BPTR file;

    if (should_fail(NATIVE_DOS_FAULT_OPEN, (const char *)name, NULL))
    {
        return 0;
    }
    file = Open(name, mode);
    remember_handle(file, name);
    return file;
}

LONG native_dos_read(BPTR file, APTR buffer, LONG length)
{
    if (should_fail(NATIVE_DOS_FAULT_READ, find_handle(file), NULL))
    {
        return -1;
    }
    return Read(file, buffer, length);
}

LONG native_dos_write(BPTR file, CONST_APTR buffer, LONG length)
{
    if (should_fail(NATIVE_DOS_FAULT_WRITE, find_handle(file), NULL))
    {
        return Write(file, buffer, length / 2);
    }
    return Write(file, buffer, length);
}

LONG native_dos_flush(BPTR file)
{
    if (should_fail(NATIVE_DOS_FAULT_FLUSH, find_handle(file), NULL))
    {
        return DOSFALSE;
    }
    return Flush(file);
}

LONG native_dos_close(BPTR file)
{
    LONG result = Close(file);
    int fail = should_fail(NATIVE_DOS_FAULT_CLOSE, find_handle(file),
                           NULL);
    forget_handle(file);
    return fail ? DOSFALSE : result;
}

BPTR native_dos_lock(CONST_STRPTR name, LONG mode)
{
    if (should_fail(NATIVE_DOS_FAULT_LOCK, (const char *)name, NULL))
    {
        return 0;
    }
    return Lock(name, mode);
}

void native_dos_unlock(BPTR lock)
{
    UnLock(lock);
}

LONG native_dos_same_lock(BPTR left, BPTR right)
{
    return SameLock(left, right);
}

BPTR native_dos_create_dir(CONST_STRPTR name)
{
    if (should_fail(NATIVE_DOS_FAULT_CREATE_DIR, (const char *)name,
                    NULL))
    {
        return 0;
    }
    return CreateDir(name);
}

LONG native_dos_delete_file(CONST_STRPTR name)
{
    if (should_fail(NATIVE_DOS_FAULT_DELETE, (const char *)name, NULL))
    {
        return DOSFALSE;
    }
    return DeleteFile(name);
}

LONG native_dos_rename(CONST_STRPTR old_name, CONST_STRPTR new_name)
{
    if (should_fail(NATIVE_DOS_FAULT_RENAME, (const char *)old_name,
                    (const char *)new_name))
    {
        return DOSFALSE;
    }
    return Rename(old_name, new_name);
}
