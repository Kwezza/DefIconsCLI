#ifndef DEFICONS_WORKBENCH_H
#define DEFICONS_WORKBENCH_H

#include <stdio.h>

#define DEFICONS_MIN_WORKBENCH_VERSION 47UL

#define DEFICONS_READARGS_TEMPLATE \
    "COMMAND/A,MODE,TYPE/K,ICON/K,TOOL/K,DRYRUN/S,APPLY/S,SAVE/S," \
    "REPLACE/S,USESOURCE/S,DATABASE/K,FILE/K,OUTPUT/K," \
    "FIRST/S,LAST/S,BEFORE/K,AFTER/K,EXPECT/K,UNSAFE/S,CLEAR/S," \
    "PARENT/K,NEWNAME/K,RECURSIVE/S,KEY/K,VALUE/K,FLAG/S,ENABLE/S,DISABLE/S,SCOPE/K," \
    "VERBOSE/S,QUIET/S"

typedef struct DeficonsWorkbenchVersions {
    unsigned int workbench_version;
    unsigned int workbench_revision;
    unsigned int exec_version;
    unsigned int exec_revision;
    unsigned int dos_version;
    unsigned int dos_revision;
    int workbench_library_available;
} DeficonsWorkbenchVersions;

typedef enum DeficonsWorkbenchDecision {
    DEFICONS_WORKBENCH_ACCEPTED = 0,
    DEFICONS_WORKBENCH_REJECTED,
    DEFICONS_WORKBENCH_UNSAFE_OVERRIDE
} DeficonsWorkbenchDecision;

void deficons_workbench_probe_amiga(
    DeficonsWorkbenchVersions *versions_out);

DeficonsWorkbenchDecision deficons_workbench_decide(
    const DeficonsWorkbenchVersions *versions,
    int unsafe_enabled);

int deficons_workbench_print_diagnostic(
    FILE *stderr_stream,
    const DeficonsWorkbenchVersions *versions,
    DeficonsWorkbenchDecision decision);

int deficons_workbench_return_code(
    DeficonsWorkbenchDecision decision);

int deficons_command_accepts_unsafe(const char *command);

#endif
