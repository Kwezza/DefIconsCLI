#include "diagnostic_common.h"

#include <proto/dos.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static BPTR progress_file;

int diagnostic_iterations(const char *text, unsigned long *value)
{
    char *end;
    unsigned long parsed;

    if (text == NULL || text[0] == '\0' || text[0] == '-')
    {
        return 0;
    }
    parsed = strtoul(text, &end, 10);
    if (*end != '\0' || parsed == 0 || parsed > 1000000UL)
    {
        return 0;
    }
    *value = parsed;
    return 1;
}

void diagnostic_join_path(const char *parent, const char *name,
                          char *path, size_t path_size)
{
    size_t parent_length = strlen(parent);
    int separator = parent_length != 0 &&
        parent[parent_length - 1] != ':' &&
        parent[parent_length - 1] != '/';

    (void)snprintf(path, path_size, "%s%s%s",
                   parent, separator ? "/" : "", name);
}

int diagnostic_ensure_directory(const char *path)
{
    BPTR lock = Lock((STRPTR)path, ACCESS_READ);

    if (lock != 0)
    {
        UnLock(lock);
        return 1;
    }
    lock = CreateDir((STRPTR)path);
    if (lock == 0)
    {
        return 0;
    }
    UnLock(lock);
    return 1;
}

int diagnostic_remove_file(const char *path)
{
    BPTR lock = Lock((STRPTR)path, ACCESS_READ);

    if (lock == 0)
    {
        return 1;
    }
    UnLock(lock);
    return DeleteFile((STRPTR)path) != DOSFALSE;
}

void diagnostic_fill(unsigned char *data, size_t size,
                     unsigned long salt)
{
    size_t index;

    for (index = 0; index < size; index++)
    {
        data[index] = (unsigned char)((salt * 131UL + index * 17UL) & 255UL);
    }
}

int diagnostic_guards_ok(const unsigned char *buffer)
{
    size_t index;

    for (index = 0; index < DIAG_GUARD_SIZE; index++)
    {
        if (buffer[index] != 0xa5 ||
            buffer[DIAG_GUARD_SIZE + DIAG_BLOCK_SIZE + index] != 0x5a)
        {
            return 0;
        }
    }
    return 1;
}

void diagnostic_guard_buffer(unsigned char *buffer, size_t payload_size)
{
    memset(buffer, 0xa5, DIAG_GUARD_SIZE);
    memset(buffer + DIAG_GUARD_SIZE, 0, payload_size);
    memset(buffer + DIAG_GUARD_SIZE + DIAG_BLOCK_SIZE,
           0x5a, DIAG_GUARD_SIZE);
}

int diagnostic_write_file(const char *path, const unsigned char *data,
                          size_t size)
{
    BPTR file = Open((STRPTR)path, MODE_NEWFILE);
    size_t written = 0;

    if (file == 0)
    {
        return 0;
    }
    while (written < size)
    {
        size_t remaining = size - written;
        LONG request = remaining > DIAG_BLOCK_SIZE
            ? (LONG)DIAG_BLOCK_SIZE : (LONG)remaining;
        LONG count = Write(file, (APTR)(data + written), request);
        if (count != request)
        {
            Close(file);
            return 0;
        }
        written += (size_t)count;
    }
    if (!Flush(file) || !Close(file))
    {
        return 0;
    }
    return 1;
}

int diagnostic_file_equals(const char *path, const unsigned char *data,
                           size_t size)
{
    unsigned char buffer[DIAG_BLOCK_SIZE];
    BPTR file = Open((STRPTR)path, MODE_OLDFILE);
    size_t offset = 0;
    LONG count;

    if (file == 0)
    {
        return 0;
    }
    while (offset < size)
    {
        size_t remaining = size - offset;
        LONG request = remaining > sizeof(buffer)
            ? (LONG)sizeof(buffer) : (LONG)remaining;
        count = Read(file, buffer, request);
        if (count <= 0 || count > request ||
            memcmp(buffer, data + offset, (size_t)count) != 0)
        {
            Close(file);
            return 0;
        }
        offset += (size_t)count;
    }
    count = Read(file, buffer, 1);
    if (count != 0 || !Close(file))
    {
        return 0;
    }
    return 1;
}

int diagnostic_create_pattern_file(const char *path, size_t size,
                                   unsigned long salt)
{
    unsigned char data[2752];
    size_t remaining = size;
    BPTR file;

    if (size > sizeof(data))
    {
        return 0;
    }
    diagnostic_fill(data, size, salt);
    file = Open((STRPTR)path, MODE_NEWFILE);
    if (file == 0)
    {
        return 0;
    }
    while (remaining != 0)
    {
        LONG request = remaining > DIAG_BLOCK_SIZE
            ? (LONG)DIAG_BLOCK_SIZE : (LONG)remaining;
        size_t offset = size - remaining;
        if (Write(file, data + offset, request) != request)
        {
            Close(file);
            return 0;
        }
        remaining -= (size_t)request;
    }
    return Flush(file) && Close(file);
}

int diagnostic_progress_open(const char *path)
{
    progress_file = Open((STRPTR)path, MODE_NEWFILE);
    return progress_file != 0;
}

int diagnostic_progress(const char *format, ...)
{
    char line[256];
    va_list arguments;
    int length;

    if (progress_file == 0)
    {
        return 0;
    }
    va_start(arguments, format);
    length = vsnprintf(line, sizeof(line), format, arguments);
    va_end(arguments);
    if (length < 0)
    {
        return 0;
    }
    if ((size_t)length >= sizeof(line))
    {
        length = (int)sizeof(line) - 1;
    }
    if (Write(progress_file, line, length) != length ||
        Write(progress_file, "\n", 1) != 1 ||
        !Flush(progress_file))
    {
        return 0;
    }
    return 1;
}

void diagnostic_progress_close(void)
{
    if (progress_file != 0)
    {
        Close(progress_file);
        progress_file = 0;
    }
}
