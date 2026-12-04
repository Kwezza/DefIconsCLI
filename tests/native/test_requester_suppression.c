#include "deficons_requester.h"

#include <dos/dos.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <stdio.h>

static int expect(int condition, const char *message)
{
    if (!condition)
    {
        fprintf(stderr, "FAIL %s\n", message);
        return 0;
    }
    printf("PASS %s\n", message);
    return 1;
}

int main(void)
{
    DeficonsRequesterState outer;
    DeficonsRequesterState nested;
    struct Process *process;
    APTR original_window_ptr;
    BPTR file;
    LONG error_code;
    int passed = 1;

    process = (struct Process *)FindTask(NULL);
    original_window_ptr = process->pr_WindowPtr;

    deficons_requester_suppress(&outer);
    passed &= expect(
        outer.active && process->pr_WindowPtr == (APTR)-1,
        "requesters are suppressed for this process");

    deficons_requester_suppress(&nested);
    passed &= expect(
        nested.active && nested.previous_window_ptr == (APTR)-1,
        "nested suppression records the current state");

    file = Open(
        (STRPTR)"DefIconsCLIMissingVolume:RequesterTest",
        MODE_OLDFILE);
    error_code = IoErr();
    passed &= expect(
        file == 0 && error_code == ERROR_DEVICE_NOT_MOUNTED,
        "unavailable volume returns DOS 218 without interaction");

    deficons_requester_restore(&nested);
    passed &= expect(
        process->pr_WindowPtr == (APTR)-1,
        "nested restoration retains outer suppression");

    deficons_requester_restore(&outer);
    passed &= expect(
        process->pr_WindowPtr == original_window_ptr,
        "outer restoration recovers the original process state");
    return passed ? RETURN_OK : RETURN_ERROR;
}
