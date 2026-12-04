#include "deficons_requester.h"

#include <exec/nodes.h>
#include <exec/tasks.h>
#include <proto/exec.h>

void deficons_requester_suppress(DeficonsRequesterState *state)
{
    struct Task *task;

    state->process = NULL;
    state->previous_window_ptr = NULL;
    state->active = 0;
    task = FindTask(NULL);
    if (task == NULL || task->tc_Node.ln_Type != NT_PROCESS)
    {
        return;
    }

    state->process = (struct Process *)task;
    state->previous_window_ptr = state->process->pr_WindowPtr;
    /* DOS treats -1 as a process-local request to return errors. */
    state->process->pr_WindowPtr = (APTR)-1;
    state->active = 1;
}

void deficons_requester_restore(DeficonsRequesterState *state)
{
    if (!state->active)
    {
        return;
    }
    state->process->pr_WindowPtr = state->previous_window_ptr;
    state->process = NULL;
    state->previous_window_ptr = NULL;
    state->active = 0;
}
