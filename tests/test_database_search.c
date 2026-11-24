#include "deficons_database.h"

#include <stdio.h>
#include <string.h>

typedef struct SearchFixture {
    const char *available_path;
    const char *calls[4];
    size_t call_count;
} SearchFixture;

static int read_candidate(const char *path, void *context)
{
    SearchFixture *fixture = (SearchFixture *)context;

    if (fixture->call_count >=
        sizeof(fixture->calls) / sizeof(fixture->calls[0]))
    {
        return -1;
    }
    fixture->calls[fixture->call_count++] = path;
    return strcmp(path, fixture->available_path) == 0 ? 1 : 0;
}

static int expect_search(
    const char *label,
    const char *explicit_path,
    const char *available_path,
    const char *expected_path,
    const char *const *expected_calls,
    size_t expected_call_count,
    int expected_result)
{
    static const char *fallback_paths[] = {
        "ENV:deficons.prefs",
        "ENVARC:deficons.prefs",
        "SYS:Prefs/Env-Archive/deficons.prefs"
    };
    SearchFixture fixture;
    const char *selected_path = NULL;
    int result;
    size_t index;

    memset(&fixture, 0, sizeof(fixture));
    fixture.available_path = available_path;
    result = deficons_database_search(
        explicit_path, fallback_paths,
        sizeof(fallback_paths) / sizeof(fallback_paths[0]),
        read_candidate, &fixture, &selected_path);

    if (result != expected_result ||
        ((expected_path == NULL) != (selected_path == NULL)) ||
        (expected_path != NULL &&
         strcmp(selected_path, expected_path) != 0) ||
        fixture.call_count != expected_call_count)
    {
        fprintf(stderr, "FAIL %s\n", label);
        return 0;
    }
    for (index = 0; index < expected_call_count; index++)
    {
        if (strcmp(fixture.calls[index], expected_calls[index]) != 0)
        {
            fprintf(stderr, "FAIL %s call %lu\n",
                    label, (unsigned long)index);
            return 0;
        }
    }
    printf("PASS %s\n", label);
    return 1;
}

int main(void)
{
    static const char *first_call[] = {
        "ENV:deficons.prefs"
    };
    static const char *second_calls[] = {
        "ENV:deficons.prefs",
        "ENVARC:deficons.prefs"
    };
    static const char *third_calls[] = {
        "ENV:deficons.prefs",
        "ENVARC:deficons.prefs",
        "SYS:Prefs/Env-Archive/deficons.prefs"
    };
    static const char *explicit_call[] = {
        "Work:custom.prefs"
    };
    static const char *missing_explicit_call[] = {
        "Work:missing.prefs"
    };
    int failed = 0;

    failed += !expect_search(
        "active database selected first", NULL, "ENV:deficons.prefs",
        "ENV:deficons.prefs", first_call, 1, 1);
    failed += !expect_search(
        "persistent database fallback", NULL, "ENVARC:deficons.prefs",
        "ENVARC:deficons.prefs", second_calls, 2, 1);
    failed += !expect_search(
        "SYS archive database fallback", NULL,
        "SYS:Prefs/Env-Archive/deficons.prefs",
        "SYS:Prefs/Env-Archive/deficons.prefs", third_calls, 3, 1);
    failed += !expect_search(
        "missing database reports the last candidate", NULL,
        "RAM:missing.prefs", "SYS:Prefs/Env-Archive/deficons.prefs",
        third_calls, 3, 0);
    failed += !expect_search(
        "explicit DATABASE takes precedence", "Work:custom.prefs",
        "Work:custom.prefs", "Work:custom.prefs",
        explicit_call, 1, 1);
    failed += !expect_search(
        "unavailable explicit DATABASE does not fall back",
        "Work:missing.prefs", "ENV:deficons.prefs",
        "Work:missing.prefs", missing_explicit_call, 1, 0);

    if (failed != 0)
    {
        fprintf(stderr, "%d database search test(s) failed\n", failed);
        return 1;
    }
    printf("All database search tests passed\n");
    return 0;
}
