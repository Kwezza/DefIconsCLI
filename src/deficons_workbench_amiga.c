#include "deficons_workbench.h"

#include <dos/dosextens.h>
#include <exec/execbase.h>
#include <exec/libraries.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <string.h>

void deficons_workbench_probe_amiga(
    DeficonsWorkbenchVersions *versions_out)
{
    struct Library *workbench_library;

    if (versions_out == NULL)
    {
        return;
    }
    memset(versions_out, 0, sizeof(*versions_out));

    /* Version zero requests any installed workbench.library safely. */
    workbench_library = OpenLibrary((STRPTR)"workbench.library", 0);
    if (workbench_library != NULL)
    {
        versions_out->workbench_library_available = 1;
        versions_out->workbench_version =
            (unsigned int)workbench_library->lib_Version;
        versions_out->workbench_revision =
            (unsigned int)workbench_library->lib_Revision;
        CloseLibrary(workbench_library);
    }

    if (SysBase != NULL)
    {
        versions_out->exec_version =
            (unsigned int)SysBase->LibNode.lib_Version;
        versions_out->exec_revision =
            (unsigned int)SysBase->LibNode.lib_Revision;
    }
    if (DOSBase != NULL)
    {
        versions_out->dos_version =
            (unsigned int)DOSBase->dl_lib.lib_Version;
        versions_out->dos_revision =
            (unsigned int)DOSBase->dl_lib.lib_Revision;
    }
}
