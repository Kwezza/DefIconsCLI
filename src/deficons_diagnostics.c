#include "deficons_diagnostics.h"

#include <stdarg.h>
#include <stdio.h>

int deficons_diagnostic_printf(const char *format, ...)
{
    va_list arguments;
    int result;

    if (format == NULL)
    {
        return -1;
    }

    va_start(arguments, format);
    result = vfprintf(stderr, format, arguments);
    va_end(arguments);
    return result >= 0 && ferror(stderr) == 0 ? result : -1;
}
