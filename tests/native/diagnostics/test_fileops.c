#include "diagnostic_common.h"

#include <dos/dos.h>
#include <proto/dos.h>
#include <stdio.h>

int main(int argc, char **argv)
{
    unsigned long iterations;
    unsigned long iteration;
    char directory[DIAG_PATH_MAX];
    char source[DIAG_PATH_MAX];
    char renamed[DIAG_PATH_MAX];
    char log_path[DIAG_PATH_MAX];
    unsigned char data[128];

    if (argc != 3 || !diagnostic_iterations(argv[2], &iterations) ||
        !diagnostic_ensure_directory(argv[1]))
    {
        fprintf(stderr, "Usage: %s ROOT ITERATIONS\n", argv[0]);
        return 10;
    }
    diagnostic_join_path(argv[1], "fileops", directory, sizeof(directory));
    diagnostic_join_path(directory, "source.bin", source, sizeof(source));
    diagnostic_join_path(directory, "renamed.bin", renamed,
                         sizeof(renamed));
    diagnostic_join_path(argv[1], "test-fileops.progress", log_path,
                         sizeof(log_path));
    if (!diagnostic_progress_open(log_path))
    {
        return 10;
    }
    diagnostic_fill(data, sizeof(data), 73);
    for (iteration = 1; iteration <= iterations; iteration++)
    {
        BPTR first_lock;
        BPTR second_lock;

        diagnostic_progress("ITERATION %lu BEGIN", iteration);
        diagnostic_remove_file(renamed);
        diagnostic_remove_file(source);
        if (!diagnostic_ensure_directory(directory) ||
            !diagnostic_write_file(source, data, sizeof(data)))
        {
            return 20;
        }
        first_lock = Lock((STRPTR)source, ACCESS_READ);
        second_lock = Lock((STRPTR)source, ACCESS_READ);
        if (first_lock == 0 || second_lock == 0)
        {
            if (first_lock != 0)
            {
                UnLock(first_lock);
            }
            if (second_lock != 0)
            {
                UnLock(second_lock);
            }
            return 20;
        }
        if (SameLock(first_lock, second_lock) != LOCK_SAME)
        {
            UnLock(second_lock);
            UnLock(first_lock);
            return 20;
        }
        UnLock(second_lock);
        UnLock(first_lock);
        if (!Rename((STRPTR)source, (STRPTR)renamed) ||
            !diagnostic_file_equals(renamed, data, sizeof(data)) ||
            !diagnostic_remove_file(renamed) ||
            !DeleteFile((STRPTR)directory))
        {
            diagnostic_progress("ITERATION %lu FILEOPS FAIL", iteration);
            return 20;
        }
        diagnostic_progress("ITERATION %lu COMPLETE", iteration);
    }
    diagnostic_progress_close();
    return 0;
}
