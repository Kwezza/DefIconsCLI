#ifndef DEFICONS_SAVE_TRACE_H
#define DEFICONS_SAVE_TRACE_H

#include <proto/dos.h>
#include <proto/icon.h>
#include <stdio.h>

static unsigned long save_trace_sequence = 0;
static const char *save_trace_phase = "INITIAL";

void icon_clone_amiga_trace_phase(const char *phase)
{
    save_trace_phase = phase != NULL ? phase : "UNKNOWN";
}

static long save_trace_record(const char *operation,
                              const char *function_name,
                              unsigned long line_number,
                              const char *subject,
                              long return_value,
                              long io_error)
{
    const char *outcome = return_value != 0 ? "SUCCESS" : "FAIL";

    save_trace_sequence++;
    printf("[TRACE %03lu] PHASE=%s API=%s RC=%ld IOERR=%ld OUTCOME=%s LINE=%lu",
           save_trace_sequence, save_trace_phase, operation, return_value,
           io_error, outcome, line_number);
    if (function_name != NULL)
    {
        printf(" FUNCTION=%s", function_name);
    }
    if (subject != NULL)
    {
        printf(" PATH=%s", subject);
    }
    printf("\n");
    fflush(stdout);

    /* Logging uses DOS and must not overwrite the operation's original error. */
    SetIoErr(io_error);
    return return_value;
}

static BPTR save_trace_lock(const char *function_name, unsigned long line_number,
                            STRPTR path, LONG mode)
{
    BPTR result = Lock(path, mode);
    long io_error = (long)IoErr();

    save_trace_record("Lock", function_name, line_number, (const char *)path,
                      (long)result, io_error);
    return result;
}

static BPTR save_trace_create_dir(const char *function_name,
                                  unsigned long line_number, STRPTR path)
{
    BPTR result = CreateDir(path);
    long io_error = (long)IoErr();

    save_trace_record("CreateDir", function_name, line_number,
                      (const char *)path, (long)result, io_error);
    return result;
}

static BPTR save_trace_open(const char *function_name, unsigned long line_number,
                            STRPTR path, LONG mode)
{
    BPTR result = Open(path, mode);
    long io_error = (long)IoErr();

    save_trace_record("Open", function_name, line_number, (const char *)path,
                      (long)result, io_error);
    return result;
}

static LONG save_trace_read(const char *function_name, unsigned long line_number,
                            BPTR file, APTR buffer, LONG length)
{
    LONG result = Read(file, buffer, length);
    long io_error = (long)IoErr();

    save_trace_record("Read", function_name, line_number, "<handle>",
                      (long)result, io_error);
    return result;
}

static LONG save_trace_write(const char *function_name, unsigned long line_number,
                             BPTR file, APTR buffer, LONG length)
{
    LONG result = Write(file, buffer, length);
    long io_error = (long)IoErr();

    save_trace_record("Write", function_name, line_number, "<handle>",
                      (long)result, io_error);
    return result;
}

static LONG save_trace_close(const char *function_name, unsigned long line_number,
                             BPTR file)
{
    LONG result = Close(file);
    long io_error = (long)IoErr();

    save_trace_record("Close", function_name, line_number, "<handle>",
                      (long)result, io_error);
    return result;
}

static LONG save_trace_rename(const char *function_name,
                              unsigned long line_number, STRPTR old_name,
                              STRPTR new_name)
{
    char subject[768];
    LONG result;
    long io_error;

    sprintf(subject, "%s -> %s", (const char *)old_name,
            (const char *)new_name);
    result = Rename(old_name, new_name);
    io_error = (long)IoErr();
    save_trace_record("Rename", function_name, line_number, subject,
                      (long)result, io_error);
    return result;
}

static LONG save_trace_delete_file(const char *function_name,
                                   unsigned long line_number, STRPTR path)
{
    LONG result = DeleteFile(path);
    long io_error = (long)IoErr();

    save_trace_record("DeleteFile", function_name, line_number,
                      (const char *)path, (long)result, io_error);
    return result;
}

static LONG save_trace_same_lock(const char *function_name,
                                 unsigned long line_number,
                                 BPTR first, BPTR second)
{
    LONG result = SameLock(first, second);
    long io_error = (long)IoErr();

    save_trace_record("SameLock", function_name, line_number, "<locks>",
                      (long)result, io_error);
    return result;
}

static struct DiskObject *save_trace_get_disk_object(
    const char *function_name, unsigned long line_number, STRPTR path)
{
    struct DiskObject *result = GetDiskObject(path);
    long io_error = (long)IoErr();

    save_trace_record("GetDiskObject", function_name, line_number,
                      (const char *)path, result != NULL ? 1 : 0, io_error);
    return result;
}

static BOOL save_trace_put_icon(const char *function_name,
                                unsigned long line_number, STRPTR path,
                                struct DiskObject *disk_object,
                                const struct TagItem *tags)
{
    BOOL result = PutIconTagList(path, disk_object, tags);
    long io_error = (long)IoErr();

    save_trace_record("PutIconTagList", function_name, line_number,
                      (const char *)path, (long)result, io_error);
    return result;
}

#undef Lock
#undef CreateDir
#undef Open
#undef Read
#undef Write
#undef Close
#undef Rename
#undef DeleteFile
#undef SameLock
#undef GetDiskObject
#undef PutIconTagList

#define Lock(path, mode) \
    save_trace_lock(__func__, (unsigned long)__LINE__, (path), (mode))
#define CreateDir(path) \
    save_trace_create_dir(__func__, (unsigned long)__LINE__, (path))
#define Open(path, mode) \
    save_trace_open(__func__, (unsigned long)__LINE__, (path), (mode))
#define Read(file, buffer, length) \
    save_trace_read(__func__, (unsigned long)__LINE__, (file), (buffer), (length))
#define Write(file, buffer, length) \
    save_trace_write(__func__, (unsigned long)__LINE__, (file), (buffer), (length))
#define Close(file) \
    save_trace_close(__func__, (unsigned long)__LINE__, (file))
#define Rename(old_name, new_name) \
    save_trace_rename(__func__, (unsigned long)__LINE__, (old_name), (new_name))
#define DeleteFile(path) \
    save_trace_delete_file(__func__, (unsigned long)__LINE__, (path))
#define SameLock(first, second) \
    save_trace_same_lock(__func__, (unsigned long)__LINE__, (first), (second))
#define GetDiskObject(path) \
    save_trace_get_disk_object(__func__, (unsigned long)__LINE__, (path))
#define PutIconTagList(path, disk_object, tags) \
    save_trace_put_icon(__func__, (unsigned long)__LINE__, (path), \
                        (disk_object), (tags))

#endif
