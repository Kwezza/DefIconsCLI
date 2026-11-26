#include "deficons_test.h"

#include <stdlib.h>
#include <string.h>

void deficons_test_icon_dispose(DeficonsTestIcon *icon)
{
    size_t index;

    if (icon == NULL)
    {
        return;
    }
    for (index = 0; index < icon->tooltype_count; index++)
    {
        free(icon->tooltypes[index]);
    }
    free(icon->tooltypes);
    free(icon->default_tool);
    memset(icon, 0, sizeof(*icon));
}

void deficons_test_report_init(DeficonsTestReport *report)
{
    if (report != NULL)
    {
        memset(report, 0, sizeof(*report));
    }
}

void deficons_test_report_dispose(DeficonsTestReport *report)
{
    if (report == NULL)
    {
        return;
    }
    deficons_test_icon_dispose(&report->file_icon);
    deficons_test_icon_dispose(&report->template_icon);
    memset(report, 0, sizeof(*report));
}

int deficons_test_expected_matches(const char *identified_type,
                                   const char *expected_type)
{
    if (identified_type == NULL || expected_type == NULL)
    {
        return 0;
    }

    while (*identified_type != '\0' && *expected_type != '\0')
    {
        char identified = *identified_type++;
        char expected = *expected_type++;

        if (identified >= 'a' && identified <= 'z')
        {
            identified = (char)(identified - 'a' + 'A');
        }
        if (expected >= 'a' && expected <= 'z')
        {
            expected = (char)(expected - 'a' + 'A');
        }
        if (identified != expected)
        {
            return 0;
        }
    }
    return *identified_type == '\0' && *expected_type == '\0';
}
