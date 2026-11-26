#include "deficons_test.h"

#include <stdio.h>
#include <stdlib.h>

static int failures = 0;

static void expect_match(const char *left, const char *right, int expected)
{
    int actual = deficons_test_expected_matches(left, right);

    if (actual != expected)
    {
        fprintf(stderr, "unexpected EXPECT comparison for '%s' and '%s'\n",
                left != NULL ? left : "(null)",
                right != NULL ? right : "(null)");
        failures++;
    }
}

int main(void)
{
    DeficonsTestReport report;

    expect_match("lharc", "lharc", 1);
    expect_match("LHA", "lha", 1);
    expect_match("project", "lharc", 0);
    expect_match(NULL, "lha", 0);
    expect_match("lha", NULL, 0);

    deficons_test_report_init(&report);
    report.file_icon.tooltypes = (char **)calloc(1, sizeof(char *));
    report.file_icon.tooltypes[0] = (char *)malloc(1);
    if (report.file_icon.tooltypes == NULL ||
        report.file_icon.tooltypes[0] == NULL)
    {
        fprintf(stderr, "allocation failed\n");
        return 1;
    }
    report.file_icon.tooltypes[0][0] = '\0';
    report.file_icon.tooltype_count = 1;
    deficons_test_report_dispose(&report);
    if (report.file_icon.tooltype_count != 0 ||
        report.file_icon.tooltypes != NULL)
    {
        fprintf(stderr, "report disposal left stale fields\n");
        failures++;
    }

    return failures == 0 ? 0 : 1;
}
