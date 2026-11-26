#include "diagnostic_common.h"
#include "production_wrappers.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv)
{
    static const size_t sizes[] = { 0, 1, 511, 512, 513, 1024, 2752 };
    unsigned long iterations;
    unsigned long iteration;
    size_t case_index;
    char path[DIAG_PATH_MAX];
    char log_path[DIAG_PATH_MAX];

    if (argc != 3 || !diagnostic_iterations(argv[2], &iterations) ||
        !diagnostic_ensure_directory(argv[1]))
    {
        fprintf(stderr, "Usage: %s ROOT ITERATIONS\n", argv[0]);
        return 10;
    }
    diagnostic_join_path(argv[1], "verify-input.bin", path, sizeof(path));
    diagnostic_join_path(argv[1], "test-verify.progress", log_path,
                         sizeof(log_path));
    if (!diagnostic_progress_open(log_path))
    {
        return 10;
    }
    for (case_index = 0; case_index < 7; case_index++)
    {
        unsigned char expected[2752];
        size_t size = sizes[case_index];
        LONG dos_error = 0;

        diagnostic_fill(expected, size, (unsigned long)case_index + 9);
        if (!diagnostic_write_file(path, expected, size))
        {
            return 20;
        }
        for (iteration = 1; iteration <= iterations; iteration++)
        {
            diagnostic_progress(
                "SIZE %lu ITERATION %lu VERIFY BEGIN",
                (unsigned long)size, iteration);
            if (!deficons_diagnostic_output_bytes_equal(
                    path, expected, size, &dos_error))
            {
                diagnostic_progress(
                    "SIZE %lu ITERATION %lu VERIFY FAIL DOS=%ld",
                    (unsigned long)size, iteration, (long)dos_error);
                return 20;
            }
            diagnostic_progress(
                "SIZE %lu ITERATION %lu COMPLETE",
                (unsigned long)size, iteration);
        }
        if (size != 0)
        {
            size_t offsets[] = { 0, size / 2, size - 1 };
            size_t offset_index;

            for (offset_index = 0; offset_index < 3; offset_index++)
            {
                unsigned char changed[2752];
                size_t offset = offsets[offset_index];

                memcpy(changed, expected, size);
                changed[offset] ^= 0x01;
                if (!diagnostic_write_file(path, changed, size) ||
                    deficons_diagnostic_output_bytes_equal(
                        path, expected, size, &dos_error))
                {
                    diagnostic_progress(
                        "SIZE %lu MISMATCH FAIL OFFSET=%lu",
                        (unsigned long)size, (unsigned long)offset);
                    return 20;
                }
            }
            diagnostic_write_file(path, expected, size - 1);
            if (deficons_diagnostic_output_bytes_equal(
                    path, expected, size, &dos_error))
            {
                diagnostic_progress("SIZE %lu TRUNCATED ACCEPTED",
                                    (unsigned long)size);
                return 20;
            }
        }
        if (size < sizeof(expected))
        {
            unsigned char oversized[2752];

            memcpy(oversized, expected, size);
            oversized[size] = 0x7f;
            if (!diagnostic_write_file(path, oversized, size + 1) ||
                deficons_diagnostic_output_bytes_equal(
                    path, expected, size, &dos_error))
            {
                diagnostic_progress("SIZE %lu OVERSIZED ACCEPTED",
                                    (unsigned long)size);
                return 20;
            }
        }
        diagnostic_progress("SIZE %lu NEGATIVE CASES COMPLETE",
                            (unsigned long)size);
    }
    diagnostic_remove_file(path);
    diagnostic_progress_close();
    return 0;
}
