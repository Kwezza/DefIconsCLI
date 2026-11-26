#include "diagnostic_common.h"
#include "production_wrappers.h"

#include <stdio.h>

int main(int argc, char **argv)
{
    unsigned long iterations;
    unsigned long iteration;
    char source_path[DIAG_PATH_MAX];
    char destination_path[DIAG_PATH_MAX];
    char log_path[DIAG_PATH_MAX];
    unsigned char expected[2752];

    if (argc != 3 || !diagnostic_iterations(argv[2], &iterations) ||
        !diagnostic_ensure_directory(argv[1]))
    {
        fprintf(stderr, "Usage: %s ROOT ITERATIONS\n", argv[0]);
        return 10;
    }
    diagnostic_join_path(argv[1], "copy-source.bin", source_path,
                         sizeof(source_path));
    diagnostic_join_path(argv[1], "copy-destination.bin",
                         destination_path, sizeof(destination_path));
    diagnostic_join_path(argv[1], "test-copy.progress", log_path,
                         sizeof(log_path));
    diagnostic_fill(expected, sizeof(expected), 41);
    if (!diagnostic_write_file(source_path, expected, sizeof(expected)) ||
        !diagnostic_progress_open(log_path))
    {
        return 10;
    }
    for (iteration = 1; iteration <= iterations; iteration++)
    {
        LONG dos_error = 0;

        diagnostic_progress("ITERATION %lu COPY BEGIN", iteration);
        diagnostic_remove_file(destination_path);
        if (!deficons_diagnostic_copy_file(
                source_path, destination_path, &dos_error) ||
            !deficons_diagnostic_output_bytes_equal(
                destination_path, expected, sizeof(expected), &dos_error))
        {
            diagnostic_progress("ITERATION %lu COPY FAIL DOS=%ld",
                                iteration, (long)dos_error);
            return 20;
        }
        diagnostic_progress("ITERATION %lu COMPLETE", iteration);
    }
    diagnostic_remove_file(destination_path);
    diagnostic_remove_file(source_path);
    diagnostic_progress_close();
    return 0;
}
