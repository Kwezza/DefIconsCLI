#include "diagnostic_common.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    static const size_t sizes[] = {
        16, 128, 512, 1024, 4096, 16384, 65536
    };
    unsigned long iterations;
    unsigned long iteration;
    size_t index;
    char log_path[DIAG_PATH_MAX];

    if (argc != 3 || !diagnostic_iterations(argv[2], &iterations) ||
        !diagnostic_ensure_directory(argv[1]))
    {
        fprintf(stderr, "Usage: %s ROOT ITERATIONS\n", argv[0]);
        return 10;
    }
    diagnostic_join_path(argv[1], "test-alloc.progress", log_path,
                         sizeof(log_path));
    if (!diagnostic_progress_open(log_path))
    {
        return 10;
    }
    for (iteration = 1; iteration <= iterations; iteration++)
    {
        void *blocks[7];

        diagnostic_progress("ITERATION %lu ALLOC BEGIN", iteration);
        memset(blocks, 0, sizeof(blocks));
        for (index = 0; index < 7; index++)
        {
            unsigned char *data =
                (unsigned char *)malloc(sizes[index] + 32);
            if (data == NULL)
            {
                diagnostic_progress("ITERATION %lu ALLOC FAIL size=%lu",
                                    iteration, (unsigned long)sizes[index]);
                diagnostic_progress_close();
                return 20;
            }
            memset(data, 0xa5, 16);
            diagnostic_fill(data + 16, sizes[index],
                            (unsigned long)(iteration + index));
            memset(data + 16 + sizes[index], 0x5a, 16);
            blocks[index] = data;
        }
        for (index = 7; index != 0; index--)
        {
            size_t slot = index - 1;
            unsigned char *data = (unsigned char *)blocks[slot];
            size_t byte;

            for (byte = 0; byte < 16; byte++)
            {
                if (data[byte] != 0xa5 ||
                    data[16 + sizes[slot] + byte] != 0x5a)
                {
                    diagnostic_progress(
                        "ITERATION %lu GUARD FAIL size=%lu",
                        iteration, (unsigned long)sizes[slot]);
                    return 20;
                }
            }
            free(data);
        }
        diagnostic_progress("ITERATION %lu COMPLETE", iteration);
    }
    diagnostic_progress_close();
    return 0;
}
