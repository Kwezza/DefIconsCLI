#include "diagnostic_common.h"

#include <proto/dos.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    static const size_t sizes[] = { 0, 1, 511, 512, 513, 1024, 2752 };
    unsigned long iterations;
    unsigned long iteration;
    size_t case_index;
    char output_path[DIAG_PATH_MAX];
    char log_path[DIAG_PATH_MAX];

    if (argc != 3 || !diagnostic_iterations(argv[2], &iterations) ||
        !diagnostic_ensure_directory(argv[1]))
    {
        fprintf(stderr, "Usage: %s ROOT ITERATIONS\n", argv[0]);
        return 10;
    }
    diagnostic_join_path(argv[1], "write-output.bin", output_path,
                         sizeof(output_path));
    diagnostic_join_path(argv[1], "test-write.progress", log_path,
                         sizeof(log_path));
    if (!diagnostic_progress_open(log_path))
    {
        return 10;
    }
    for (case_index = 0; case_index < 7; case_index++)
    {
        unsigned char guarded[16 + 2752 + 16];
        unsigned char *data = guarded + 16;
        size_t size = sizes[case_index];
        size_t guard_index;

        memset(guarded, 0xa5, 16);
        memset(guarded + 16 + 2752, 0x5a, 16);
        diagnostic_fill(data, size, (unsigned long)case_index + 3);
        for (iteration = 1; iteration <= iterations; iteration++)
        {
            BPTR file = Open((STRPTR)output_path, MODE_NEWFILE);
            size_t offset = 0;

            diagnostic_progress(
                "SIZE %lu ITERATION %lu WRITE BEGIN",
                (unsigned long)size, iteration);
            if (file == 0)
            {
                return 20;
            }
            while (offset < size)
            {
                size_t remaining = size - offset;
                LONG request = remaining > DIAG_BLOCK_SIZE
                    ? (LONG)DIAG_BLOCK_SIZE : (LONG)remaining;
                if (Write(file, data + offset, request) != request)
                {
                    return 20;
                }
                offset += (size_t)request;
            }
            if (!Flush(file) || !Close(file) ||
                !diagnostic_file_equals(output_path, data, size))
            {
                diagnostic_progress(
                    "SIZE %lu ITERATION %lu VERIFY FAIL",
                    (unsigned long)size, iteration);
                return 20;
            }
            for (guard_index = 0; guard_index < 16; guard_index++)
            {
                if (guarded[guard_index] != 0xa5 ||
                    guarded[16 + 2752 + guard_index] != 0x5a)
                {
                    diagnostic_progress(
                        "SIZE %lu ITERATION %lu SOURCE GUARD FAIL",
                        (unsigned long)size, iteration);
                    return 20;
                }
            }
            diagnostic_progress(
                "SIZE %lu ITERATION %lu COMPLETE",
                (unsigned long)size, iteration);
        }
    }
    diagnostic_remove_file(output_path);
    diagnostic_progress_close();
    return 0;
}
