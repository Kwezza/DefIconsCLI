#ifndef DEFICONS_REQUESTER_H
#define DEFICONS_REQUESTER_H

#include <dos/dosextens.h>
#include <exec/types.h>

typedef struct DeficonsRequesterState {
    struct Process *process;
    APTR previous_window_ptr;
    int active;
} DeficonsRequesterState;

void deficons_requester_suppress(DeficonsRequesterState *state);
void deficons_requester_restore(DeficonsRequesterState *state);

#endif
