#ifndef DEFICONS_CHECK_AMIGA_H
#define DEFICONS_CHECK_AMIGA_H

#include "deficons_check.h"

DeficonsCheckToolStatus deficons_check_probe_tool_amiga(
    const char *tool_path,
    long *error_code_out,
    void *context);

int deficons_check_probe_recovery_amiga(
    DeficonsCheckFindingFn finding_callback,
    void *finding_context,
    DeficonsCheckSummary *summary);

#endif
