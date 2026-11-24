#include "deficons_check_amiga.h"

#include <dos/dos.h>
#include <proto/dos.h>
#include <string.h>

DeficonsCheckToolStatus deficons_check_probe_tool_amiga(
    const char *tool_path,
    long *error_code_out,
    void *context)
{
    BPTR file;

    *error_code_out = 0;
    if (tool_path == NULL || tool_path[0] == '\0')
    {
        return DEFICONS_CHECK_TOOL_UNVERIFIED;
    }
    if (strchr(tool_path, ':') == NULL &&
        strchr(tool_path, '/') == NULL)
    {
        return DEFICONS_CHECK_TOOL_UNVERIFIED;
    }
    file = Open((STRPTR)tool_path, MODE_OLDFILE);
    if (file != 0)
    {
        Close(file);
        return DEFICONS_CHECK_TOOL_FOUND;
    }
    *error_code_out = (long)IoErr();
    if (*error_code_out == ERROR_OBJECT_NOT_FOUND ||
        *error_code_out == ERROR_DIR_NOT_FOUND)
    {
        return DEFICONS_CHECK_TOOL_MISSING;
    }
    return DEFICONS_CHECK_TOOL_ERROR;
}
