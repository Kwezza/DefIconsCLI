#include "deficons_workbench.h"

#include <stdio.h>
#include <string.h>

static int read_stream(FILE *stream, char *buffer, size_t buffer_size)
{
    size_t length;

    if (fflush(stream) != 0 ||
        fseek(stream, 0, SEEK_SET) != 0)
    {
        return 0;
    }
    length = fread(buffer, 1, buffer_size - 1, stream);
    buffer[length] = '\0';
    return ferror(stream) == 0;
}

static int expect_decision(
    const char *label,
    const DeficonsWorkbenchVersions *versions,
    int unsafe_enabled,
    DeficonsWorkbenchDecision expected_decision,
    int expected_return_code)
{
    DeficonsWorkbenchDecision decision =
        deficons_workbench_decide(versions, unsafe_enabled);

    if (decision != expected_decision ||
        deficons_workbench_return_code(decision) != expected_return_code)
    {
        fprintf(stderr, "FAIL %s decision/return code\n", label);
        return 0;
    }
    printf("PASS %s\n", label);
    return 1;
}

static int expect_diagnostic(
    const DeficonsWorkbenchVersions *versions,
    DeficonsWorkbenchDecision decision,
    const char *required_text,
    const char *forbidden_text)
{
    FILE *stdout_stream =
        fopen("tests/test_workbench_stdout.tmp", "w+");
    FILE *stderr_stream =
        fopen("tests/test_workbench_stderr.tmp", "w+");
    char stdout_text[2048];
    char stderr_text[2048];
    int result;

    if (stdout_stream == NULL || stderr_stream == NULL)
    {
        fprintf(stderr, "FAIL cannot create diagnostic streams\n");
        if (stdout_stream != NULL)
        {
            fclose(stdout_stream);
        }
        if (stderr_stream != NULL)
        {
            fclose(stderr_stream);
        }
        remove("tests/test_workbench_stdout.tmp");
        remove("tests/test_workbench_stderr.tmp");
        return 0;
    }
    result = deficons_workbench_print_diagnostic(
        stderr_stream, versions, decision);
    result = result &&
        read_stream(stdout_stream, stdout_text, sizeof(stdout_text)) &&
        read_stream(stderr_stream, stderr_text, sizeof(stderr_text)) &&
        stdout_text[0] == '\0' &&
        strstr(stderr_text, required_text) != NULL &&
        (forbidden_text == NULL ||
         strstr(stderr_text, forbidden_text) == NULL);
    fclose(stdout_stream);
    fclose(stderr_stream);
    remove("tests/test_workbench_stdout.tmp");
    remove("tests/test_workbench_stderr.tmp");

    if (!result)
    {
        fprintf(stderr, "FAIL compatibility diagnostic stream separation\n");
        return 0;
    }
    printf("PASS compatibility diagnostic stream separation\n");
    return 1;
}

int main(void)
{
    static const unsigned int rejected_versions[] = { 40, 44, 45, 46 };
    static const char *const commands[] = {
        "EXPORT", "IMPORT", "DELETE", "LIST", "CHECK", "INFO",
        "CLONEICON", "SETICON", "SETTOOL", "BACKUPICON", "RESTOREICON"
    };
    DeficonsWorkbenchVersions versions;
    size_t index;
    int success = 1;

    memset(&versions, 0, sizeof(versions));
    versions.exec_version = 47;
    versions.exec_revision = 111;
    versions.dos_version = 47;
    versions.dos_revision = 5;

    success &= expect_decision(
        "missing workbench.library",
        &versions, 0, DEFICONS_WORKBENCH_REJECTED, 10);
    success &= expect_diagnostic(
        &versions, DEFICONS_WORKBENCH_REJECTED,
        "workbench.library is unavailable", "UNSAFE");

    versions.workbench_library_available = 1;
    versions.workbench_revision = 5;
    for (index = 0;
         index < sizeof(rejected_versions) /
                     sizeof(rejected_versions[0]);
         index++)
    {
        versions.workbench_version = rejected_versions[index];
        success &= expect_decision(
            "pre-V47 Workbench", &versions, 0,
            DEFICONS_WORKBENCH_REJECTED, 10);
    }
    success &= expect_diagnostic(
        &versions, DEFICONS_WORKBENCH_REJECTED,
        "V47 or later is required", NULL);

    versions.workbench_version = 47;
    success &= expect_decision(
        "Workbench V47", &versions, 0,
        DEFICONS_WORKBENCH_ACCEPTED, 0);
    versions.workbench_version = 48;
    success &= expect_decision(
        "simulated Workbench V48", &versions, 0,
        DEFICONS_WORKBENCH_ACCEPTED, 0);

    versions.workbench_version = 46;
    success &= expect_decision(
        "UNSAFE override enabled", &versions, 1,
        DEFICONS_WORKBENCH_UNSAFE_OVERRIDE, 0);
    success &= expect_diagnostic(
        &versions, DEFICONS_WORKBENCH_UNSAFE_OVERRIDE,
        "may crash or reset the Amiga", "no database or application");

    versions.workbench_library_available = 0;
    versions.workbench_version = 0;
    success &= expect_decision(
        "UNSAFE missing-library override", &versions, 1,
        DEFICONS_WORKBENCH_UNSAFE_OVERRIDE, 0);

    if (strstr(DEFICONS_READARGS_TEMPLATE, "UNSAFE/S") == NULL)
    {
        fprintf(stderr, "FAIL global ReadArgs template lacks UNSAFE/S\n");
        success = 0;
    }
    else
    {
        printf("PASS global ReadArgs template contains UNSAFE/S\n");
    }
    if (strstr(DEFICONS_READARGS_TEMPLATE, "SCOPE/K") == NULL)
    {
        fprintf(stderr, "FAIL global ReadArgs template lacks SCOPE/K\n");
        success = 0;
    }
    else
    {
        printf("PASS global ReadArgs template contains SCOPE/K\n");
    }
    for (index = 0;
         index < sizeof(commands) / sizeof(commands[0]);
         index++)
    {
        if (!deficons_command_accepts_unsafe(commands[index]))
        {
            fprintf(stderr, "FAIL %s does not accept UNSAFE\n",
                    commands[index]);
            success = 0;
        }
    }
    if (success)
    {
        printf("PASS all command families accept UNSAFE\n");
    }

    return success ? 0 : 1;
}
