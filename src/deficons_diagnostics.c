#include "deficons_diagnostics.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#ifdef __VBCC__
#include <dos/dosextens.h>
#include <proto/dos.h>
#endif

#define DIAGNOSTIC_BUFFER_SIZE 8192UL

int deficons_dos_error_text(long error_code, char *buffer,
                            unsigned long buffer_size)
{
    if (buffer == NULL || buffer_size < 2)
    {
        return 0;
    }
    buffer[0] = '\0';
#ifdef __VBCC__
    if (error_code != 0 &&
        Fault(error_code, NULL, (STRPTR)buffer, (LONG)buffer_size))
    {
        size_t length = strlen(buffer);
        while (length != 0 &&
               (buffer[length - 1] == '\n' ||
                buffer[length - 1] == '\r'))
        {
            buffer[--length] = '\0';
        }
        return buffer[0] != '\0';
    }
#else
    (void)error_code;
#endif
    return 0;
}

int deficons_diagnostic_dos_error(long error_code)
{
    char description[96];

    if (deficons_dos_error_text(error_code, description,
                                (unsigned long)sizeof(description)))
    {
        return deficons_diagnostic_printf(
            "  DOS error: %ld (%s).\n",
            error_code, description);
    }
    return deficons_diagnostic_printf(
        "  DOS error: %ld.\n", error_code);
}

int deficons_diagnostic_printf(const char *format, ...)
{
#ifdef __VBCC__
    static char buffer[DIAGNOSTIC_BUFFER_SIZE];
#endif
    va_list arguments;
    int result;

    if (format == NULL)
    {
        return -1;
    }

    va_start(arguments, format);
#ifdef __VBCC__
    result = vsnprintf(buffer, (size_t)sizeof(buffer), format, arguments);
    if (result < 0 || (unsigned long)result >=
            (unsigned long)sizeof(buffer))
    {
        va_end(arguments);
        return -1;
    }
    va_end(arguments);

    /* Enter the V47-only vector only after checking the loaded DOS version. */
    if (DOSBase != NULL && DOSBase->dl_lib.lib_Version >= 47)
    {
        BPTR error_output = ErrorOutput();
        size_t written = 0;
        size_t size = (size_t)result;

        if (error_output != 0)
        {
            while (written < size)
            {
                size_t remaining = size - written;
                LONG requested = remaining > 0x7fffffffUL
                    ? 0x7fffffffL
                    : (LONG)remaining;
                LONG count = Write(error_output,
                                   (APTR)(buffer + written), requested);

                if (count <= 0)
                {
                    return -1;
                }
                written += (size_t)count;
            }
            return Flush(error_output) ? result : -1;
        }
    }

    va_start(arguments, format);
    result = vfprintf(stderr, format, arguments);
    va_end(arguments);
    return result >= 0 &&
           fflush(stderr) == 0 &&
           ferror(stderr) == 0 ? result : -1;
#else
    result = vfprintf(stderr, format, arguments);
    va_end(arguments);
    return result >= 0 &&
           fflush(stderr) == 0 &&
           ferror(stderr) == 0 ? result : -1;
#endif
}
