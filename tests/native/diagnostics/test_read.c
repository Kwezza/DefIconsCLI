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
    char input_path[DIAG_PATH_MAX];
    char log_path[DIAG_PATH_MAX];
    unsigned char expected[2752];

    if (argc != 3 || !diagnostic_iterations(argv[2], &iterations) ||
        !diagnostic_ensure_directory(argv[1]))
    {
        fprintf(stderr, "Usage: %s ROOT ITERATIONS\n", argv[0]);
        return 10;
    }
    diagnostic_join_path(argv[1], "read-input.bin", input_path,
                         sizeof(input_path));
    diagnostic_join_path(argv[1], "test-read.progress", log_path,
                         sizeof(log_path));
    if (!diagnostic_progress_open(log_path))
    {
        return 10;
    }
    for (case_index = 0; case_index < 7; case_index++)
    {
        size_t size = sizes[case_index];
        diagnostic_fill(expected, size, (unsigned long)case_index + 1);
        if (!diagnostic_write_file(input_path, expected, size))
        {
            diagnostic_progress("SIZE %lu PREPARE FAIL", (unsigned long)size);
            return 20;
        }
        for (iteration = 1; iteration <= iterations; iteration++)
        {
            unsigned char guarded[DIAG_GUARD_SIZE + DIAG_BLOCK_SIZE +
                                  DIAG_GUARD_SIZE];
            unsigned char *buffer = guarded + DIAG_GUARD_SIZE;
            BPTR file;
            size_t offset = 0;
            LONG count;

            diagnostic_progress(
                "SIZE %lu ITERATION %lu OPEN BEGIN",
                (unsigned long)size, iteration);
            file = Open((STRPTR)input_path, MODE_OLDFILE);
            if (file == 0)
            {
                return 20;
            }
            diagnostic_guard_buffer(guarded, DIAG_BLOCK_SIZE);
            do
            {
                size_t remaining = size - offset;
                LONG request = remaining > DIAG_BLOCK_SIZE
                    ? (LONG)DIAG_BLOCK_SIZE : (LONG)remaining;
                count = Read(file, buffer, request);
                if (count < 0 || count > request ||
                    !diagnostic_guards_ok(guarded))
                {
                    diagnostic_progress(
                        "SIZE %lu ITERATION %lu READ FAIL",
                        (unsigned long)size, iteration);
                    return 20;
                }
                if (count > 0 &&
                    memcmp(buffer, expected + offset,
                           (size_t)count) != 0)
                {
                    return 20;
                }
                offset += (size_t)count;
            }
            while (count > 0);
            if (!Close(file) || offset != size)
            {
                return 20;
            }
            diagnostic_progress(
                "SIZE %lu ITERATION %lu COMPLETE",
                (unsigned long)size, iteration);
        }
    }
    diagnostic_remove_file(input_path);
    diagnostic_progress_close();
    return 0;
}
