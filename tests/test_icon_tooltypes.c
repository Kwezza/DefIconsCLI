#include "icon_tooltypes.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int expect(int condition, const char *name)
{
    if (!condition)
    {
        fprintf(stderr, "FAIL %s\n", name);
        return 0;
    }
    printf("PASS %s\n", name);
    return 1;
}

static char **fixture(void)
{
    static char *entries[] = {
        "BUFFER=2048",
        "VERBOSE",
        "(LEGACY=yes)",
        "IM1=large-graphical-payload",
        NULL
    };
    return entries;
}

int main(void)
{
    IconToolTypeChange change;
    char **output = NULL;
    char **input = fixture();
    int success = 1;

    memset(&change, 0, sizeof(change));
    change.action = ICON_TOOLTYPE_VALUE;
    change.key = "buffer";
    change.value = "4096";
    success &= expect(
        icon_tooltype_transform(input, &change, &output) == ICON_TOOLTYPE_OK &&
        strcmp(output[0], "BUFFER=4096") == 0 &&
        strcmp(output[1], "VERBOSE") == 0,
        "modify one exact key case-insensitively");
    icon_tooltype_free(output);

    change.action = ICON_TOOLTYPE_FLAG;
    change.key = "VERBOSE";
    change.value = NULL;
    success &= expect(
        icon_tooltype_transform(input, &change, &output) ==
            ICON_TOOLTYPE_NO_CHANGE &&
        output == NULL,
        "identical flag is a no-op");

    change.action = ICON_TOOLTYPE_DISABLE;
    change.key = "LEGACY";
    success &= expect(
        icon_tooltype_transform(input, &change, &output) ==
            ICON_TOOLTYPE_NO_CHANGE,
        "disabled ToolType repeated disable is a no-op");

    change.action = ICON_TOOLTYPE_ENABLE;
    change.key = "LEGACY";
    success &= expect(
        icon_tooltype_transform(input, &change, &output) ==
            ICON_TOOLTYPE_OK &&
        strcmp(output[2], "LEGACY=yes") == 0,
        "enable preserves spelling and value");
    icon_tooltype_free(output);

    change.action = ICON_TOOLTYPE_DISABLE;
    change.key = "BUFFER";
    success &= expect(
        icon_tooltype_transform(input, &change, &output) ==
            ICON_TOOLTYPE_OK &&
        strcmp(output[0], "(BUFFER=2048)") == 0,
        "disable preserves original entry");
    icon_tooltype_free(output);

    change.action = ICON_TOOLTYPE_DELETE;
    change.key = "VERBOSE";
    success &= expect(
        icon_tooltype_transform(input, &change, &output) ==
            ICON_TOOLTYPE_OK &&
        strcmp(output[0], "BUFFER=2048") == 0 &&
        strcmp(output[1], "(LEGACY=yes)") == 0 &&
        output[3] == NULL,
        "delete preserves ordering");
    icon_tooltype_free(output);

    change.action = ICON_TOOLTYPE_DELETE;
    change.key = "IM1";
    success &= expect(
        icon_tooltype_transform(input, &change, &output) ==
            ICON_TOOLTYPE_PROTECTED,
        "graphical ToolType is protected");

    change.action = ICON_TOOLTYPE_ENABLE;
    change.key = "MISSING";
    success &= expect(
        icon_tooltype_transform(input, &change, &output) ==
            ICON_TOOLTYPE_NOT_FOUND,
        "enable requires existing ToolType");

    change.action = ICON_TOOLTYPE_DELETE;
    change.key = "";
    success &= expect(
        icon_tooltype_transform(input, &change, &output) ==
            ICON_TOOLTYPE_INVALID_KEY,
        "empty key is rejected");

    {
        static char *target[] = {
            "BUFFER=4096", "(DISABLED=yes)", "IM1=old", NULL
        };
        static char *source[] = {
            "SOURCEAPP=discard", "IM1=new", "IM2=new-selected", NULL
        };
        success &= expect(
            icon_tooltype_merge_seticon(
                target, source, &output) == ICON_TOOLTYPE_OK &&
            strcmp(output[0], "BUFFER=4096") == 0 &&
            strcmp(output[1], "(DISABLED=yes)") == 0 &&
            strcmp(output[2], "IM1=new") == 0 &&
            strcmp(output[3], "IM2=new-selected") == 0 &&
            output[4] == NULL,
            "SETICON keeps target application and source graphical ToolTypes");
        icon_tooltype_free(output);
    }
    {
        static char *target[] = {
            "BUFFER=old", "IM1=old-image", NULL
        };
        static char *source[] = {
            " ", "*** DON'T EDIT THE FOLLOWING LINES!! ***",
            "IM1=new-image", NULL
        };
        success &= expect(
            icon_tooltype_merge_seticon(
                target, source, &output) == ICON_TOOLTYPE_OK &&
            strcmp(output[0], "BUFFER=old") == 0 &&
            strcmp(output[1], " ") == 0 &&
            strstr(output[2], "DON'T EDIT") != NULL &&
            strcmp(output[3], "IM1=new-image") == 0 &&
            output[4] == NULL,
            "SETICON retains NewIcons marker entries");
        icon_tooltype_free(output);
    }
    {
        static char *diagnostic[] = {
            "MODE=FAST", "mode=SLOW", "(MODE=SAFE)",
            "(DEBUG=YES)", "QUIET", "IM1=payload",
            " Icon by Martin Huttenloher",
            "\xBB\xBB\xBB\xBB Icon by Martin Huttenloher \xAB\xAB\xAB\xAB",
            "*** DON'T EDIT THE FOLLOWING LINES!! ***",
            "(broken", NULL
        };
        IconToolTypeSummary summary;
        (void)icon_tooltype_summarize(diagnostic, &summary);
        if (summary.application_count != 5 ||
        summary.graphical_count != 4 ||
            summary.duplicate_count != 2 ||
            summary.malformed_count != 1)
        {
            fprintf(stderr, "diagnostic counts: app=%lu graph=%lu dup=%lu malformed=%lu key=%s\n",
                    (unsigned long)summary.application_count,
                    (unsigned long)summary.graphical_count,
                    (unsigned long)summary.duplicate_count,
                    (unsigned long)summary.malformed_count,
                    summary.duplicate_key);
        }
        success &= expect(
            summary.application_count == 5 &&
            summary.graphical_count == 4 &&
            summary.duplicate_count == 2 &&
            strcmp(summary.duplicate_key, "MODE") == 0 &&
            summary.malformed_count == 1,
            "diagnostic summary classifies application and graphical entries");
    }

    return success ? 0 : 1;
}
