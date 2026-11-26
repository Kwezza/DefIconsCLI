#include "diagnostic_common.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    unsigned long iterations;
    unsigned long iteration;
    unsigned char left[DIAG_BLOCK_SIZE + 32];
    unsigned char right[DIAG_BLOCK_SIZE + 32];
    unsigned char *stack_left = left + 16;
    unsigned char *stack_right = right + 16;
    char log_path[DIAG_PATH_MAX];

    if (argc != 3 || !diagnostic_iterations(argv[2], &iterations) ||
        !diagnostic_ensure_directory(argv[1]))
    {
        fprintf(stderr, "Usage: %s ROOT ITERATIONS\n", argv[0]);
        return 10;
    }
    diagnostic_join_path(argv[1], "test-compare.progress", log_path,
                         sizeof(log_path));
    if (!diagnostic_progress_open(log_path))
    {
        return 10;
    }
    for (iteration = 1; iteration <= iterations; iteration++)
    {
        size_t length;
        size_t difference;
        unsigned char *heap_left;
        unsigned char *heap_right;

        diagnostic_fill(stack_left, DIAG_BLOCK_SIZE, iteration);
        memcpy(stack_right, stack_left, DIAG_BLOCK_SIZE);
        heap_left = (unsigned char *)malloc(DIAG_BLOCK_SIZE + 2);
        heap_right = (unsigned char *)malloc(DIAG_BLOCK_SIZE + 2);
        if (heap_left == NULL || heap_right == NULL)
        {
            free(heap_left);
            free(heap_right);
            return 20;
        }
        memcpy(heap_left + 1, stack_left, DIAG_BLOCK_SIZE);
        memcpy(heap_right + 1, stack_right, DIAG_BLOCK_SIZE);
        for (length = 0; length <= DIAG_BLOCK_SIZE; length++)
        {
            if (memcmp(stack_left, stack_right, length) != 0 ||
                memcmp(heap_left + 1, heap_right + 1, length) != 0)
            {
                return 20;
            }
        }
        for (difference = 0; difference < DIAG_BLOCK_SIZE;
             difference += 73)
        {
            stack_right[difference] ^= 0x01;
            if (memcmp(stack_left, stack_right, DIAG_BLOCK_SIZE) == 0)
            {
                return 20;
            }
            stack_right[difference] ^= 0x01;
        }
        free(heap_right);
        free(heap_left);
        diagnostic_progress("ITERATION %lu COMPLETE", iteration);
    }
    diagnostic_progress_close();
    return 0;
}
