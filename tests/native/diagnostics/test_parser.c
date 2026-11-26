#include "diagnostic_common.h"
#include "deficons_parser.h"

#include <proto/dos.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv)
{
    unsigned long iterations;
    unsigned long iteration;
    char log_path[DIAG_PATH_MAX];
    BPTR file;
    LONG length;
    unsigned char *data;

    if (argc != 4 || !diagnostic_iterations(argv[3], &iterations) ||
        !diagnostic_ensure_directory(argv[2]))
    {
        fprintf(stderr, "Usage: %s DATABASE ROOT ITERATIONS\n", argv[0]);
        return 10;
    }
    diagnostic_join_path(argv[2], "test-parser.progress", log_path,
                         sizeof(log_path));
    if (!diagnostic_progress_open(log_path))
    {
        return 10;
    }
    file = Open((STRPTR)argv[1], MODE_OLDFILE);
    if (file == 0)
    {
        return 10;
    }
    if (Seek(file, 0, OFFSET_END) < 0)
    {
        Close(file);
        return 10;
    }
    length = Seek(file, 0, OFFSET_CURRENT);
    if (length < 0 || Seek(file, 0, OFFSET_BEGINNING) < 0)
    {
        Close(file);
        return 10;
    }
    data = (unsigned char *)malloc((size_t)length);
    if (data == NULL || Read(file, data, length) != length || !Close(file))
    {
        free(data);
        return 20;
    }
    for (iteration = 1; iteration <= iterations; iteration++)
    {
        DeficonType *types = NULL;
        size_t type_count = 0;
        DeficonsParseError parse_error;

        diagnostic_progress("ITERATION %lu PARSE BEGIN", iteration);
        if (deficons_parse(data, (size_t)length, &types, &type_count,
                           &parse_error) != DEFICONS_PARSE_OK)
        {
            diagnostic_progress("ITERATION %lu PARSE FAIL OFFSET=%lu",
                                iteration,
                                (unsigned long)parse_error.offset);
            free(data);
            return 20;
        }
        diagnostic_progress("ITERATION %lu TYPES=%lu",
                            iteration, (unsigned long)type_count);
        deficons_free_types(types);
        diagnostic_progress("ITERATION %lu COMPLETE", iteration);
    }
    free(data);
    diagnostic_progress_close();
    return 0;
}
