#include <dos/dos.h>
#include <dos/dosextens.h>
#include <exec/execbase.h>
#include <exec/libraries.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <stdio.h>

#define WB31PROBE_VERSION "1.2.0"
#define WB31PROBE_LOG_PATH "T:WB31Probe.log"
#define WB31PROBE_MAX_REPETITIONS 1000
#define WB31PROBE_LINE_SIZE 256

static int logger_failed;

/* The logger deliberately avoids C stdio while testing C stdio. */
static int probe_text_equal(const char *left, const char *right)
{
    while (*left != '\0' && *right != '\0')
    {
        if (*left != *right)
        {
            return 0;
        }
        left++;
        right++;
    }
    return *left == '\0' && *right == '\0';
}

static void append_text(char *line, size_t *length, const char *text)
{
    while (*text != '\0' && *length + 1 < WB31PROBE_LINE_SIZE)
    {
        line[(*length)++] = *text++;
    }
}

static void append_unsigned(char *line, size_t *length, unsigned long value)
{
    char digits[16];
    size_t count = 0;

    do
    {
        digits[count++] = (char)('0' + (value % 10UL));
        value /= 10UL;
    }
    while (value != 0UL && count < sizeof(digits));

    while (count > 0 && *length + 1 < WB31PROBE_LINE_SIZE)
    {
        line[(*length)++] = digits[--count];
    }
}

static int write_log_line(const char *line, size_t length)
{
    BPTR log_file;
    LONG written;
    LONG closed;

    if (logger_failed)
    {
        return 0;
    }

    /* Each checkpoint owns its log handle so a later crash cannot leave it open. */
    log_file = Open((STRPTR)WB31PROBE_LOG_PATH, MODE_READWRITE);
    if (log_file == 0)
    {
        log_file = Open((STRPTR)WB31PROBE_LOG_PATH, MODE_NEWFILE);
    }
    else if (Seek(log_file, 0, OFFSET_END) == -1)
    {
        Close(log_file);
        log_file = Open((STRPTR)WB31PROBE_LOG_PATH, MODE_READWRITE);
        if (log_file != 0)
        {
            Seek(log_file, 0, OFFSET_END);
        }
    }

    if (log_file == 0)
    {
        logger_failed = 1;
        return 0;
    }

    written = Write(log_file, (APTR)line, (LONG)length);
    closed = Close(log_file);
    if (written != (LONG)length || closed == DOSFALSE)
    {
        logger_failed = 1;
        return 0;
    }
    return 1;
}

static void log_message(const char *phase, int test_number,
                        const char *operation, long result)
{
    char line[WB31PROBE_LINE_SIZE];
    size_t length = 0;

    append_text(line, &length, "WB31Probe ");
    append_text(line, &length, phase);
    append_text(line, &length, " TEST=");
    append_unsigned(line, &length, (unsigned long)test_number);
    append_text(line, &length, " OP=");
    append_text(line, &length, operation);
    append_text(line, &length, " RESULT=");
    if (result < 0)
    {
        append_text(line, &length, "-");
        result = -result;
    }
    append_unsigned(line, &length, (unsigned long)result);
    append_text(line, &length, "\n");
    line[length] = '\0';
    write_log_line(line, length);
}

static void log_environment(void)
{
    char line[WB31PROBE_LINE_SIZE];
    size_t length = 0;
    unsigned long exec_version = 0;
    unsigned long exec_revision = 0;
    unsigned long dos_version = 0;
    unsigned long dos_revision = 0;
    unsigned long attn_flags = 0;
    unsigned long soft_version = 0;

    if (SysBase != NULL)
    {
        exec_version = (unsigned long)SysBase->LibNode.lib_Version;
        exec_revision = (unsigned long)SysBase->LibNode.lib_Revision;
        attn_flags = (unsigned long)SysBase->AttnFlags;
        soft_version = (unsigned long)SysBase->SoftVer;
    }
    if (DOSBase != NULL)
    {
        dos_version = (unsigned long)DOSBase->dl_lib.lib_Version;
        dos_revision = (unsigned long)DOSBase->dl_lib.lib_Revision;
    }

    append_text(line, &length, "WB31Probe VERSION=");
    append_text(line, &length, WB31PROBE_VERSION);
    append_text(line, &length, " CPU_TARGET=68000");
    append_text(line, &length, " EXEC=");
    append_unsigned(line, &length, exec_version);
    append_text(line, &length, ".");
    append_unsigned(line, &length, exec_revision);
    append_text(line, &length, " DOS=");
    append_unsigned(line, &length, dos_version);
    append_text(line, &length, ".");
    append_unsigned(line, &length, dos_revision);
    append_text(line, &length, " SOFTVER=");
    append_unsigned(line, &length, soft_version);
    append_text(line, &length, " ATTNFLAGS=");
    append_unsigned(line, &length, attn_flags);
    append_text(line, &length, "\n");
    line[length] = '\0';
    write_log_line(line, length);
}

static int parse_unsigned(const char *text, unsigned long *value_out)
{
    unsigned long value = 0;

    if (text == NULL || *text == '\0')
    {
        return 0;
    }
    while (*text != '\0')
    {
        unsigned int digit;

        if (*text < '0' || *text > '9')
        {
            return 0;
        }
        digit = (unsigned int)(*text - '0');
        if (value > (0xffffffffUL - digit) / 10UL)
        {
            return 0;
        }
        value = value * 10UL + digit;
        text++;
    }
    *value_out = value;
    return 1;
}

static void stdio_stdout(int test_number)
{
    int result;

    log_message("BEFORE", test_number, "printf_stdout", 0);
    result = printf("WB31Probe TEST %d stdout printf completed\n",
                    test_number);
    log_message("AFTER", test_number, "printf_stdout", result);
}

static void stdio_stderr(int test_number)
{
    int result;

    log_message("BEFORE", test_number, "fprintf_stderr", 0);
    result = fprintf(stderr, "WB31Probe TEST %d stderr fprintf completed\n",
                     test_number);
    log_message("AFTER", test_number, "fprintf_stderr", result);
}

static void stdio_ferror(int test_number)
{
    int result;

    log_message("BEFORE", test_number, "ferror_stderr", 0);
    result = ferror(stderr);
    log_message("AFTER", test_number, "ferror_stderr", result);
}

static void native_dos_error_output_handle(int test_number)
{
    BPTR error_output;

    log_message("BEFORE", test_number, "ErrorOutput_handle", 0);
    error_output = ErrorOutput();
    log_message("AFTER", test_number, "ErrorOutput_handle",
                error_output != 0 ? 1 : 0);
}

static void native_dos_output_handle(int test_number)
{
    BPTR output;

    log_message("BEFORE", test_number, "Output_handle", 0);
    output = Output();
    log_message("AFTER", test_number, "Output_handle",
                output != 0 ? 1 : 0);
}

static void native_dos_fprintf_valid_output(int test_number)
{
    BPTR output;
    LONG result;

    log_message("BEFORE", test_number, "Output_handle_for_FPrintf", 0);
    output = Output();
    log_message("AFTER", test_number, "Output_handle_for_FPrintf",
                output != 0 ? 1 : 0);
    if (output == 0)
    {
        log_message("SKIP", test_number, "FPrintf_valid_output", 0);
        return;
    }
    log_message("BEFORE", test_number, "FPrintf_valid_output", 0);
    result = FPrintf(output,
                     "WB31Probe TEST %ld DOS Output completed\n",
                     (LONG)test_number);
    log_message("AFTER", test_number, "FPrintf_valid_output", result);
}

static void native_dos_guarded_error_output(int test_number)
{
    BPTR error_output;

    if (DOSBase == NULL ||
        DOSBase->dl_lib.lib_Version < 47)
    {
        log_message("SKIP", test_number, "guarded_ErrorOutput_handle",
                    DOSBase != NULL
                        ? (long)DOSBase->dl_lib.lib_Version
                        : -1);
        return;
    }
    log_message("BEFORE", test_number, "guarded_ErrorOutput_handle", 0);
    error_output = ErrorOutput();
    log_message("AFTER", test_number, "guarded_ErrorOutput_handle",
                error_output != 0 ? 1 : 0);
}

static void native_dos_error_output_and_fprintf(int test_number)
{
    BPTR error_output;
    LONG result;

    log_message("BEFORE", test_number, "ErrorOutput_handle", 0);
    error_output = ErrorOutput();
    log_message("AFTER", test_number, "ErrorOutput_handle",
                error_output != 0 ? 1 : 0);
    if (error_output == 0)
    {
        log_message("SKIP", test_number, "FPrintf_ErrorOutput", 0);
        return;
    }
    log_message("BEFORE", test_number, "FPrintf_ErrorOutput", 0);
    result = FPrintf(error_output,
                     "WB31Probe TEST %ld DOS ErrorOutput completed\n",
                     (LONG)test_number);
    log_message("AFTER", test_number, "FPrintf_ErrorOutput", result);
}

static void native_dos_io(int test_number)
{
    native_dos_error_output_and_fprintf(test_number);
    native_dos_fprintf_valid_output(test_number);
}

static void print_iteration(int iteration, int repetitions)
{
    int result;

    log_message("BEFORE", 9, "printf_iteration", iteration);
    result = printf("WB31Probe TEST 9 iteration %d of %d\n",
                    iteration, repetitions);
    log_message("AFTER", 9, "printf_iteration", result);
}

static struct Library *open_workbench(int test_number)
{
    struct Library *library;

    log_message("BEFORE", test_number, "OpenLibrary_workbench_v0", 0);
    library = OpenLibrary((STRPTR)"workbench.library", 0);
    log_message("AFTER", test_number, "OpenLibrary_workbench_v0",
                library != NULL ? 1 : 0);
    if (library != NULL)
    {
        log_message("INFO", test_number, "workbench_version",
                    (long)library->lib_Version);
        log_message("INFO", test_number, "workbench_revision",
                    (long)library->lib_Revision);
    }
    return library;
}

static void close_workbench(int test_number, struct Library *library)
{
    log_message("BEFORE", test_number, "CloseLibrary_workbench", 0);
    CloseLibrary(library);
    log_message("AFTER", test_number, "CloseLibrary_workbench", 1);
}

static int run_test(int test_number)
{
    struct Library *library;

    switch (test_number)
    {
        case 1:
            stdio_stdout(test_number);
            break;
        case 2:
            stdio_stderr(test_number);
            break;
        case 3:
            stdio_stderr(test_number);
            stdio_stdout(test_number);
            break;
        case 4:
            stdio_stderr(test_number);
            stdio_ferror(test_number);
            stdio_stdout(test_number);
            break;
        case 5:
            native_dos_io(test_number);
            break;
        case 6:
            library = open_workbench(test_number);
            if (library != NULL)
            {
                close_workbench(test_number, library);
            }
            break;
        case 7:
            library = open_workbench(test_number);
            if (library != NULL)
            {
                close_workbench(test_number, library);
            }
            stdio_stderr(test_number);
            stdio_stdout(test_number);
            break;
        case 8:
            library = open_workbench(test_number);
            stdio_stderr(test_number);
            stdio_stdout(test_number);
            if (library != NULL)
            {
                close_workbench(test_number, library);
            }
            break;
        default:
            return 0;
    }
    return 1;
}

static int run_repeated_test(int repetitions)
{
    int iteration;

    for (iteration = 1; iteration <= repetitions; iteration++)
    {
        struct Library *library;

        log_message("BEFORE", 9, "iteration", iteration);
        print_iteration(iteration, repetitions);
        library = open_workbench(9);
        if (library != NULL)
        {
            close_workbench(9, library);
        }
        stdio_stderr(9);
        stdio_ferror(9);
        stdio_stdout(9);
        log_message("AFTER", 9, "iteration", iteration);
    }
    return 1;
}

static int run_stream_test(const char *stream)
{
    int stdout_result = 0;
    int stderr_result = 0;
    int operation_succeeded;

    if (probe_text_equal(stream, "STDOUT"))
    {
        stdout_result = printf(
            "WB31PROBE_STREAM C_STDOUT stdout-only\n");
        log_message("FINAL", 10, "C_STDOUT",
                    stdout_result >= 0 ? 0 : -1);
    }
    else if (probe_text_equal(stream, "STDERR"))
    {
        stderr_result = fprintf(
            stderr, "WB31PROBE_STREAM C_STDERR stderr-only\n");
        log_message("FINAL", 11, "C_STDERR",
                    stderr_result >= 0 ? 0 : -1);
    }
    else if (probe_text_equal(stream, "BOTH"))
    {
        stdout_result = printf(
            "WB31PROBE_STREAM C_BOTH stdout-first\n");
        stderr_result = fprintf(
            stderr, "WB31PROBE_STREAM C_BOTH stderr-second\n");
        log_message("FINAL", 12, "C_BOTH",
                    stdout_result >= 0 && stderr_result >= 0 ? 0 : -1);
    }
    else if (probe_text_equal(stream, "DOSOUTPUT"))
    {
        BPTR output = Output();
        LONG result = 0;

        if (output != 0)
        {
            result = FPrintf(
                output, "WB31PROBE_STREAM DOS_OUTPUT native-output\n");
        }
        log_message("FINAL", 13, "DOS_OUTPUT",
                    output != 0 && result >= 0 ? 0 : -1);
        operation_succeeded = output != 0 && result >= 0;
    }
    else
    {
        return 0;
    }

    if (!probe_text_equal(stream, "DOSOUTPUT"))
    {
        operation_succeeded = stdout_result >= 0 && stderr_result >= 0;
    }
    return operation_succeeded;
}

static int run_return_test(const char *return_text)
{
    unsigned long return_value;

    if (!parse_unsigned(return_text, &return_value) ||
        return_value > 255UL)
    {
        return -1;
    }
    printf("WB31PROBE_RETURN requested=%lu\n", return_value);
    log_message("FINAL", 14, "requested_return", (long)return_value);
    return (int)return_value;
}

static void print_usage(void)
{
    printf("Usage: WB31Probe TEST 1-8\n"
           "       WB31Probe TEST 5 ERRORHANDLE|OUTPUTHANDLE\n"
           "       WB31Probe TEST 5 FPRINTF|STDERR|GUARDEDERROR\n"
           "       WB31Probe TEST 5 ERROR|OUTPUT\n"
           "       WB31Probe TEST 9 [1-%d]\n"
           "       WB31Probe STREAM STDOUT|STDERR|BOTH|DOSOUTPUT\n"
           "       WB31Probe RETURN 0-255\n"
           "       WB31Probe LOOP 1-%d\n",
           WB31PROBE_MAX_REPETITIONS, WB31PROBE_MAX_REPETITIONS);
}

int main(int argc, char **argv)
{
    unsigned long test_value = 0;
    unsigned long repetitions = 1;
    int result;

    if (argc == 1)
    {
        log_environment();
        log_message("FINAL", 0, "usage", 10);
        print_usage();
        return 10;
    }

    log_environment();

    if (probe_text_equal(argv[1], "STREAM") && argc == 3)
    {
        result = run_stream_test(argv[2]);
        if (!result)
        {
            log_message("FINAL", 0, "invalid_stream", 10);
            print_usage();
            return 10;
        }
        return logger_failed ? 20 : 0;
    }
    else if (probe_text_equal(argv[1], "RETURN") && argc == 3)
    {
        result = run_return_test(argv[2]);
        if (result < 0)
        {
            log_message("FINAL", 0, "invalid_return", 10);
            print_usage();
            return 10;
        }
        return logger_failed ? 20 : result;
    }
    else if (probe_text_equal(argv[1], "TEST") && argc >= 3 &&
        parse_unsigned(argv[2], &test_value) &&
        test_value >= 1UL && test_value <= 9UL)
    {
        if (argc == 4)
        {
            if (test_value == 5UL &&
                probe_text_equal(argv[3], "ERROR"))
            {
                native_dos_error_output_handle(5);
                log_message("FINAL", 5,
                            logger_failed ? "failure_log_error" : "success",
                            logger_failed ? 20 : 0);
                return logger_failed ? 20 : 0;
            }
            if (test_value == 5UL &&
                probe_text_equal(argv[3], "ERRORHANDLE"))
            {
                native_dos_error_output_handle(5);
                log_message("FINAL", 5,
                            logger_failed ? "failure_log_error" : "success",
                            logger_failed ? 20 : 0);
                return logger_failed ? 20 : 0;
            }
            if (test_value == 5UL &&
                probe_text_equal(argv[3], "OUTPUT"))
            {
                native_dos_fprintf_valid_output(5);
                log_message("FINAL", 5,
                            logger_failed ? "failure_log_error" : "success",
                            logger_failed ? 20 : 0);
                return logger_failed ? 20 : 0;
            }
            if (test_value == 5UL &&
                probe_text_equal(argv[3], "OUTPUTHANDLE"))
            {
                native_dos_output_handle(5);
                log_message("FINAL", 5,
                            logger_failed ? "failure_log_error" : "success",
                            logger_failed ? 20 : 0);
                return logger_failed ? 20 : 0;
            }
            if (test_value == 5UL &&
                probe_text_equal(argv[3], "FPRINTF"))
            {
                native_dos_fprintf_valid_output(5);
                log_message("FINAL", 5,
                            logger_failed ? "failure_log_error" : "success",
                            logger_failed ? 20 : 0);
                return logger_failed ? 20 : 0;
            }
            if (test_value == 5UL &&
                probe_text_equal(argv[3], "STDERR"))
            {
                stdio_stderr(5);
                log_message("FINAL", 5,
                            logger_failed ? "failure_log_error" : "success",
                            logger_failed ? 20 : 0);
                return logger_failed ? 20 : 0;
            }
            if (test_value == 5UL &&
                probe_text_equal(argv[3], "GUARDEDERROR"))
            {
                native_dos_guarded_error_output(5);
                log_message("FINAL", 5,
                            logger_failed ? "failure_log_error" : "success",
                            logger_failed ? 20 : 0);
                return logger_failed ? 20 : 0;
            }
            if (!parse_unsigned(argv[3], &repetitions) ||
                repetitions == 0UL ||
                repetitions > WB31PROBE_MAX_REPETITIONS)
            {
                log_message("FINAL", (int)test_value, "invalid_repetitions",
                            10);
                print_usage();
                return 10;
            }
        }
        else if (argc != 3)
        {
            log_message("FINAL", (int)test_value, "invalid_arguments", 10);
            print_usage();
            return 10;
        }

        if (test_value == 9UL)
        {
            result = run_repeated_test((int)repetitions);
        }
        else if (repetitions == 1UL)
        {
            result = run_test((int)test_value);
        }
        else
        {
            int iteration;
            result = 1;
            for (iteration = 1;
                 iteration <= (int)repetitions && result;
                 iteration++)
            {
                log_message("BEFORE", (int)test_value, "repetition",
                            iteration);
                result = run_test((int)test_value);
                log_message("AFTER", (int)test_value, "repetition",
                            iteration);
            }
        }
    }
    else if (probe_text_equal(argv[1], "LOOP") && argc == 3 &&
             parse_unsigned(argv[2], &repetitions) &&
             repetitions > 0UL &&
             repetitions <= WB31PROBE_MAX_REPETITIONS)
    {
        test_value = 9;
        result = run_repeated_test((int)repetitions);
    }
    else
    {
        log_message("FINAL", 0, "invalid_arguments", 10);
        print_usage();
        return 10;
    }

    log_message("FINAL", (int)test_value,
                logger_failed ? "failure_log_error" : "success",
                logger_failed ? 20 : 0);
    return result && !logger_failed ? 0 : 20;
}
