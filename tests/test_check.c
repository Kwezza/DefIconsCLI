#include "deficons_check.h"
#include "commands.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TEST_BUFFER_SIZE 32768

typedef struct TestBuffer {
    unsigned char bytes[TEST_BUFFER_SIZE];
    size_t size;
} TestBuffer;

typedef struct FakeIcon {
    const char *name;
    IconProbeStatus status;
    int icon_type;
    const char *default_tool;
    long error_code;
    int empty_tooltype;
    int tooltypes_readable;
    unsigned int calls;
    char **tooltypes;
} FakeIcon;

typedef struct FakeEnvironment {
    FakeIcon *icons;
    size_t icon_count;
    int fallback_enabled;
    unsigned int tool_calls;
} FakeEnvironment;

typedef struct FindingCounts {
    size_t ok;
    size_t warning;
    size_t error;
    size_t unverified;
} FindingCounts;

static int append_byte(TestBuffer *buffer, unsigned char value)
{
    if (buffer->size >= sizeof(buffer->bytes))
    {
        return 0;
    }
    buffer->bytes[buffer->size++] = value;
    return 1;
}

static int append_u32(TestBuffer *buffer, unsigned long value)
{
    return append_byte(buffer, (unsigned char)(value >> 24)) &&
           append_byte(buffer, (unsigned char)(value >> 16)) &&
           append_byte(buffer, (unsigned char)(value >> 8)) &&
           append_byte(buffer, (unsigned char)value);
}

static int append_data(TestBuffer *buffer,
                       const unsigned char *data,
                       size_t size)
{
    size_t index;

    for (index = 0; index < size; index++)
    {
        if (!append_byte(buffer, data[index]))
        {
            return 0;
        }
    }
    return 1;
}

static int append_string(TestBuffer *buffer, const char *text)
{
    return append_data(
               buffer, (const unsigned char *)text, strlen(text)) &&
           append_byte(buffer, 0);
}

static int append_type(TestBuffer *payload,
                       const char *name,
                       unsigned char hierarchy)
{
    static const unsigned char end_action[] = { 0 };

    return append_string(payload, name) &&
           append_data(payload, end_action, sizeof(end_action)) &&
           (hierarchy == 0 || append_byte(payload, hierarchy));
}

static int append_typed(TestBuffer *payload,
                        const char *name,
                        const unsigned char *actions,
                        size_t actions_size,
                        unsigned char hierarchy)
{
    return append_string(payload, name) &&
           append_data(payload, actions, actions_size) &&
           (hierarchy == 0 || append_byte(payload, hierarchy));
}

static int wrap_hunk(const TestBuffer *payload, TestBuffer *database)
{
    size_t padded_size = (payload->size + 3) & ~(size_t)3;
    size_t words = padded_size / 4;
    size_t index;

    database->size = 0;
    if (!append_u32(database, 0x3f3) ||
        !append_u32(database, 0) ||
        !append_u32(database, 1) ||
        !append_u32(database, 0) ||
        !append_u32(database, 0) ||
        !append_u32(database, (unsigned long)words) ||
        !append_u32(database, 0x3ea) ||
        !append_u32(database, (unsigned long)words) ||
        !append_data(database, payload->bytes, payload->size))
    {
        return 0;
    }
    for (index = payload->size; index < padded_size; index++)
    {
        if (!append_byte(database, 0))
        {
            return 0;
        }
    }
    return append_u32(database, 0x3f2);
}

static int build_database(TestBuffer *buffer)
{
    TestBuffer payload;

    payload.size = 0;
    if (!append_type(&payload, "archive", 1) ||
        !append_type(&payload, "child", 1) ||
        !append_type(&payload, "deep", 2) ||
        !append_type(&payload, "sibling", 2) ||
        !append_type(&payload, "broken", 0) ||
        !append_type(&payload, "emptyroot", 1) ||
        !append_type(&payload, "emptychild", 0) ||
        !append_byte(&payload, 0))
    {
        return 0;
    }
    return wrap_hunk(&payload, buffer);
}

static char *copy_text(const char *text)
{
    char *copy;
    size_t size;

    if (text == NULL)
    {
        return NULL;
    }
    size = strlen(text) + 1;
    copy = (char *)malloc(size);
    if (copy != NULL)
    {
        memcpy(copy, text, size);
    }
    return copy;
}

static IconProbeStatus fake_icon_probe(
    const char *path,
    int *icon_type_out,
    IconScope *source_scope_out,
    int *used_fallback_out,
    char **resolved_path_out,
    char **default_tool_out,
    char ***tooltypes_out,
    size_t *tooltype_count_out,
    size_t *empty_tooltype_count_out,
    int *tooltypes_readable_out,
    long *error_code_out,
    void *context)
{
    FakeEnvironment *environment = (FakeEnvironment *)context;
    size_t index;

    *icon_type_out = 0;
    *source_scope_out = ICON_SCOPE_PERSISTENT;
    *used_fallback_out = 0;
    *resolved_path_out = NULL;
    *default_tool_out = NULL;
    *tooltypes_out = NULL;
    *tooltype_count_out = 0;
    *empty_tooltype_count_out = 0;
    *tooltypes_readable_out = 1;
    *error_code_out = 0;

    if (!environment->fallback_enabled &&
        (strstr(path, "def_project") != NULL ||
         strstr(path, "def_tool") != NULL))
    {
        return ICON_PROBE_MISSING;
    }
    for (index = 0; index < environment->icon_count; index++)
    {
        FakeIcon *icon = &environment->icons[index];
        if (strstr(path, icon->name) != NULL)
        {
            char resolved[DEFICONS_ICON_PATH_MAX];
            size_t length;

            icon->calls++;
            *icon_type_out = icon->icon_type;
            *error_code_out = icon->error_code;
            *tooltype_count_out = icon->empty_tooltype ? 1 : 0;
            *empty_tooltype_count_out =
                icon->empty_tooltype ? 1 : 0;
            *tooltypes_readable_out = icon->tooltypes_readable;
            if (icon->status != ICON_PROBE_FOUND)
            {
                return icon->status;
            }
            length = (size_t)snprintf(
                resolved, sizeof(resolved),
                "Workbench:Prefs/Env-Archive/Sys/%s.info",
                icon->name);
            if (length >= sizeof(resolved))
            {
                return ICON_PROBE_OUT_OF_MEMORY;
            }
            *resolved_path_out = copy_text(resolved);
            *default_tool_out = copy_text(icon->default_tool);
            if (icon->tooltypes != NULL)
            {
                size_t count = 0;
                size_t item;
                while (icon->tooltypes[count] != NULL)
                {
                    count++;
                }
                *tooltypes_out = (char **)calloc(
                    count + 1, sizeof(char *));
                if (*tooltypes_out == NULL)
                {
                    return ICON_PROBE_OUT_OF_MEMORY;
                }
                for (item = 0; item < count; item++)
                {
                    (*tooltypes_out)[item] =
                        copy_text(icon->tooltypes[item]);
                    if ((*tooltypes_out)[item] == NULL)
                    {
                        icon_tooltype_free(*tooltypes_out);
                        *tooltypes_out = NULL;
                        return ICON_PROBE_OUT_OF_MEMORY;
                    }
                }
                *tooltype_count_out = count;
            }
            if (*resolved_path_out == NULL ||
                (icon->default_tool != NULL &&
                 *default_tool_out == NULL))
            {
                free(*resolved_path_out);
                free(*default_tool_out);
                *resolved_path_out = NULL;
                *default_tool_out = NULL;
                return ICON_PROBE_OUT_OF_MEMORY;
            }
            return ICON_PROBE_FOUND;
        }
    }
    return ICON_PROBE_MISSING;
}

static DeficonsCheckToolStatus fake_tool_probe(
    const char *tool_path,
    long *error_code_out,
    void *context)
{
    FakeEnvironment *environment = (FakeEnvironment *)context;

    environment->tool_calls++;
    *error_code_out = 0;
    if (strcmp(tool_path, "Work:Tools/Found") == 0)
    {
        return DEFICONS_CHECK_TOOL_FOUND;
    }
    if (strcmp(tool_path, "Work:Tools/Missing") == 0)
    {
        *error_code_out = 205;
        return DEFICONS_CHECK_TOOL_MISSING;
    }
    if (strcmp(tool_path, "DH9:Unavailable") == 0)
    {
        *error_code_out = 103;
        return DEFICONS_CHECK_TOOL_ERROR;
    }
    return DEFICONS_CHECK_TOOL_UNVERIFIED;
}

static void count_finding(const DeficonsCheckFinding *finding,
                          void *context)
{
    FindingCounts *counts = (FindingCounts *)context;

    if (finding->severity == DEFICONS_CHECK_OK)
    {
        counts->ok++;
    }
    else if (finding->severity == DEFICONS_CHECK_WARNING)
    {
        counts->warning++;
    }
    else if (finding->severity == DEFICONS_CHECK_ERROR)
    {
        counts->error++;
    }
    else if (finding->severity == DEFICONS_CHECK_UNVERIFIED)
    {
        counts->unverified++;
    }
}

static int expect_size(const char *name, size_t actual, size_t expected)
{
    if (actual != expected)
    {
        fprintf(stderr, "FAIL %s: got %lu, expected %lu\n",
                name, (unsigned long)actual, (unsigned long)expected);
        return 0;
    }
    printf("PASS %s\n", name);
    return 1;
}

static int run_comprehensive_check(DeficonsDatabase *database)
{
    FakeIcon icons[] = {
        { "def_archive", ICON_PROBE_FOUND, 4, NULL, 0, 0, 1, 0, NULL },
        { "def_sibling", ICON_PROBE_FOUND, 3,
          "Work:Tools/Found", 0, 1, 1, 0, NULL },
        { "def_broken", ICON_PROBE_ERROR, 0, NULL, 212, 0, 1, 0, NULL },
        { "def_project", ICON_PROBE_FOUND, 4,
          "Work:Tools/Missing", 0, 0, 0, 0, NULL }
    };
    FakeEnvironment environment;
    FindingCounts findings;
    DeficonsCheckSummary summary;
    IconResolver resolver;
    size_t child_index = 1;
    int failed = 0;

    memset(&environment, 0, sizeof(environment));
    environment.icons = icons;
    environment.icon_count = sizeof(icons) / sizeof(icons[0]);
    environment.fallback_enabled = 1;
    memset(&findings, 0, sizeof(findings));
    if (!icon_resolver_init(
            &resolver, database->types, database->type_count,
            fake_icon_probe, &environment))
    {
        return 0;
    }
    if (!deficons_check_run(
            database, &resolver, 0, 0, 0, fake_tool_probe, &environment,
            count_finding, &findings, &summary))
    {
        icon_resolver_dispose(&resolver);
        return 0;
    }
    failed += !expect_size("all seven types checked",
                           summary.types_checked, 7);
    failed += !expect_size("direct icon count", summary.direct_icons, 2);
    failed += !expect_size("inherited icon count",
                           summary.inherited_types, 2);
    failed += !expect_size("generic fallback count",
                           summary.fallback_types, 2);
    failed += !expect_size("invalid icon count",
                           summary.invalid_icons, 1);
    failed += !expect_size("shared icon checks deduplicated",
                           summary.unique_icons_checked, 3);
    failed += !expect_size("shared tools deduplicated",
                           summary.unique_tools_checked, 2);
    failed += !expect_size("found Default Tool count",
                           summary.tools_found, 1);
    failed += !expect_size("missing Default Tool count",
                           summary.tools_missing, 1);
    failed += !expect_size("unset Default Tool count",
                           summary.tools_unset, 1);
    failed += !expect_size("invalid icon finding deduplicated",
                           summary.errors, 1);
    failed += !expect_size("ToolTypes and tool/path warnings",
                           summary.warnings, 3);
    failed += !expect_size("unverified Default Tools",
                           summary.unverified, 1);
    if (icons[0].calls != 1 || icons[3].calls != 1 ||
        environment.tool_calls != 2)
    {
        fprintf(stderr, "FAIL repeated icon or tool probes\n");
        failed++;
    }
    else
    {
        printf("PASS cached icon and unique-tool probes\n");
    }
    if (command_check(
            database, &resolver, 0, 0, 0,
            fake_tool_probe, &environment,
            "TEST:deficons.prefs") != COMMAND_RESOLUTION_ERROR)
    {
        fprintf(stderr, "FAIL CHECK command report return classification\n");
        failed++;
    }
    else
    {
        printf("PASS CHECK command report and return classification\n");
    }
    icon_resolver_dispose(&resolver);

    memset(&environment, 0, sizeof(environment));
    environment.icons = icons;
    environment.icon_count = sizeof(icons) / sizeof(icons[0]);
    environment.fallback_enabled = 0;
    memset(&findings, 0, sizeof(findings));
    if (!icon_resolver_init(
            &resolver, database->types, database->type_count,
            fake_icon_probe, &environment) ||
        !deficons_check_run(
            database, &resolver, child_index, 1, 1,
            fake_tool_probe, &environment,
            count_finding, &findings, &summary))
    {
        icon_resolver_dispose(&resolver);
        return 0;
    }
    failed += !expect_size("TYPE checks one requested definition",
                           summary.types_checked, 1);
    failed += !expect_size("TYPE retains inherited resolution",
                           summary.inherited_types, 1);
    failed += !expect_size("verbose reports successful type",
                           findings.ok, 1);
    failed += !expect_size("TYPE probes no unrelated corrupt icon",
                           icons[2].calls, 1);
    icon_resolver_dispose(&resolver);

    return failed == 0;
}

static int test_missing_icons_and_tools(DeficonsDatabase *database)
{
    FakeIcon icons[] = {
        { "def_archive", ICON_PROBE_FOUND, 4,
          "DH9:Unavailable", 0, 0, 1, 0, NULL }
    };
    FakeEnvironment environment;
    DeficonsCheckSummary summary;
    IconResolver resolver;
    int failed = 0;

    memset(&environment, 0, sizeof(environment));
    environment.icons = icons;
    environment.icon_count = sizeof(icons) / sizeof(icons[0]);
    environment.fallback_enabled = 0;
    if (!icon_resolver_init(
            &resolver, database->types, database->type_count,
            fake_icon_probe, &environment) ||
        !deficons_check_run(
            database, &resolver, 0, 0, 0,
            fake_tool_probe, &environment, NULL, NULL, &summary))
    {
        return 0;
    }
    failed += !expect_size("missing affected type count",
                           summary.missing_icons, 3);
    failed += !expect_size("missing branch finding deduplicated",
                           summary.errors, 2);
    failed += !expect_size("inaccessible tool is unverified",
                           summary.tools_unverified, 1);
    icon_resolver_dispose(&resolver);
    return failed == 0;
}

static int test_comprehensive_baseline(DeficonsDatabase *database)
{
    FakeIcon icons[] = {
        { "def_archive", ICON_PROBE_FOUND, 4,
          "Work:Tools/Found", 0, 0, 1, 0, NULL }
    };
    FakeEnvironment environment;
    DeficonsCheckSummary summary;
    IconResolver resolver;

    memset(&environment, 0, sizeof(environment));
    environment.icons = icons;
    environment.icon_count = 1;
    environment.fallback_enabled = 1;
    if (!icon_resolver_init(
            &resolver, database->types, database->type_count,
            fake_icon_probe, &environment))
    {
        return 0;
    }
    if (!deficons_check_run_all(
            database, &resolver, 0, fake_tool_probe, &environment,
            NULL, NULL, &summary))
    {
        icon_resolver_dispose(&resolver);
        return 0;
    }
    icon_resolver_dispose(&resolver);
    return expect_size("CHECK ALL traverses every type",
                       summary.types_checked, database->type_count) &&
           expect_size("CHECK ALL has no false scope findings",
                       summary.infos, 0);
}

static int test_parser_rejection(const TestBuffer *valid_database)
{
    DeficonsDatabase *database = NULL;
    DeficonsParseError error;
    TestBuffer invalid = *valid_database;
    DeficonsParseStatus status;

    invalid.bytes[3] = 0;
    status = deficons_parse_database(
        invalid.bytes, invalid.size, &database, &error);
    if (status != DEFICONS_PARSE_INVALID_HEADER || database != NULL)
    {
        fprintf(stderr, "FAIL malformed database is rejected\n");
        return 0;
    }

    printf("PASS malformed database fails before CHECK traversal\n");
    return 1;
}

static int test_tooltype_diagnostics(DeficonsDatabase *database)
{
    static char *entries[] = {
        "MODE=FAST", "mode=SLOW", "(BROKEN", "IM1=payload", NULL
    };
    FakeIcon icons[] = {
        { "def_archive", ICON_PROBE_FOUND, 4,
          "Work:Tools/Found", 0, 0, 1, 0, entries }
    };
    FakeEnvironment environment;
    DeficonsCheckSummary summary;
    IconResolver resolver;
    int failed = 0;

    memset(&environment, 0, sizeof(environment));
    environment.icons = icons;
    environment.icon_count = 1;
    if (!icon_resolver_init(
            &resolver, database->types, database->type_count,
            fake_icon_probe, &environment) ||
        !deficons_check_run(
            database, &resolver, 0, 1, 0,
            fake_tool_probe, &environment, NULL, NULL, &summary))
    {
        return 0;
    }
    failed += !expect_size(
        "CHECK reports duplicate and malformed ToolTypes without graphical false positives",
        summary.errors, 2);
    if (command_info(
            &resolver, database->types, database->type_count, 0,
            "TEST:deficons.prefs") != COMMAND_SUCCESS)
    {
        fprintf(stderr, "FAIL INFO with application ToolTypes\n");
        failed++;
    }
    icon_resolver_dispose(&resolver);
    return failed == 0;
}

static int parse_fixture(const TestBuffer *bytes,
                        DeficonsDatabase **database_out)
{
    DeficonsParseError error;
    DeficonsParseStatus status;

    status = deficons_parse_database(
        bytes->bytes, bytes->size, database_out, &error);
    if (status != DEFICONS_PARSE_OK)
    {
        fprintf(stderr, "alternative fixture parse failed: %s at %lu\n",
                deficons_parse_status_message(status),
                (unsigned long)error.offset);
    }
    return status == DEFICONS_PARSE_OK;
}

static int build_alternative_database(
    TestBuffer *bytes,
    int include_added,
    int include_deleted_type,
    int replace_child_rule)
{
    static const unsigned char end_action[] = { 0 };
    static const unsigned char replacement[] = {
        1, 0, 0, 2, 'F', 'L', 0
    };
    TestBuffer payload;

    payload.size = 0;
    if (!append_typed(
            &payload, "root", end_action, sizeof(end_action),
            include_deleted_type ? 1 : 0) ||
        (include_deleted_type &&
         !append_typed(
             &payload, "child",
             replace_child_rule ? replacement : end_action,
             replace_child_rule ? sizeof(replacement) :
                                 sizeof(end_action),
             include_added ? 2 : 0)) ||
        (include_added &&
         !append_typed(
             &payload, "added", end_action, sizeof(end_action), 0)) ||
        !append_byte(&payload, 0))
    {
        return 0;
    }
    return wrap_hunk(&payload, bytes);
}

static int test_alternative_database_views(void)
{
    TestBuffer base_bytes;
    TestBuffer added_bytes;
    TestBuffer deleted_bytes;
    TestBuffer replaced_bytes;
    DeficonsDatabase *base = NULL;
    DeficonsDatabase *added = NULL;
    DeficonsDatabase *deleted = NULL;
    DeficonsDatabase *replaced = NULL;
    FakeIcon icons[] = {
        { "def_root", ICON_PROBE_FOUND, 4,
          "Work:Tools/Found", 0, 0, 1, 0, NULL }
    };
    FakeEnvironment environment;
    IconResolver resolver;
    size_t index;
    int success = 0;
    int stage = 0;

    if (!build_alternative_database(
            &base_bytes, 0, 1, 0) ||
        !build_alternative_database(
            &added_bytes, 1, 1, 0) ||
        !build_alternative_database(
            &deleted_bytes, 0, 0, 0) ||
        !build_alternative_database(
            &replaced_bytes, 0, 1, 1) ||
        !parse_fixture(&base_bytes, &base) ||
        !parse_fixture(&added_bytes, &added) ||
        !parse_fixture(&deleted_bytes, &deleted) ||
        !parse_fixture(&replaced_bytes, &replaced))
    {
        stage = 1;
        goto cleanup;
    }

    if (base->type_count != 2 ||
        added->type_count != 3 ||
        deleted->type_count != 1 ||
        replaced->type_count != 2 ||
        icon_resolver_find_type(
            added->types, added->type_count, "added", &index) != 1 ||
        icon_resolver_find_type(
            deleted->types, deleted->type_count, "child", &index) != 0 ||
        icon_resolver_find_type(
            replaced->types, replaced->type_count, "child", &index) != 1 ||
        replaced->records[1].record_size ==
            base->records[1].record_size)
    {
        stage = 2;
        goto cleanup;
    }
    printf("PASS alternative databases expose added, deleted and replaced definitions\n");

    memset(&environment, 0, sizeof(environment));
    environment.icons = icons;
    environment.icon_count = sizeof(icons) / sizeof(icons[0]);
    environment.fallback_enabled = 0;
    if (!icon_resolver_init(
            &resolver, added->types, added->type_count,
            fake_icon_probe, &environment))
    {
        stage = 3;
        goto cleanup;
    }
    if (command_list(
            added->types, added->type_count,
            DEFICONS_LIST_VERBOSE, "TEST:added.prefs") != 1 ||
        command_list_icons(
            &resolver, added->types, added->type_count,
            "TEST:added.prefs") != COMMAND_SUCCESS ||
        command_list_inherited(
            &resolver, added->types, added->type_count,
            "TEST:added.prefs") != COMMAND_SUCCESS ||
        command_info(
            &resolver, added->types, added->type_count, 2,
            "TEST:added.prefs") != COMMAND_SUCCESS)
    {
        stage = 4;
        icon_resolver_dispose(&resolver);
        goto cleanup;
    }
    icon_resolver_dispose(&resolver);
    printf("PASS selected database drives LIST, icon listing, inheritance and INFO\n");
    success = 1;

cleanup:
    deficons_free_database(replaced);
    deficons_free_database(deleted);
    deficons_free_database(added);
    deficons_free_database(base);
    if (!success)
    {
        fprintf(stderr,
                "FAIL alternative database read-only views (stage %d)\n",
                stage);
    }
    return success;
}

static void set_test_u32(TestBuffer *buffer, size_t offset,
                         unsigned long value)
{
    buffer->bytes[offset] = (unsigned char)(value >> 24);
    buffer->bytes[offset + 1] = (unsigned char)(value >> 16);
    buffer->bytes[offset + 2] = (unsigned char)(value >> 8);
    buffer->bytes[offset + 3] = (unsigned char)value;
}

static int add_terminal_padding(const TestBuffer *source,
                                TestBuffer *padded)
{
    unsigned long words =
        ((unsigned long)source->bytes[20] << 24) |
        ((unsigned long)source->bytes[21] << 16) |
        ((unsigned long)source->bytes[22] << 8) |
        (unsigned long)source->bytes[23];

    if (source->size + 4 > sizeof(padded->bytes))
    {
        return 0;
    }
    memcpy(padded->bytes, source->bytes, source->size - 4);
    memset(padded->bytes + source->size - 4, 0, 4);
    memcpy(padded->bytes + source->size,
           source->bytes + source->size - 4, 4);
    padded->size = source->size + 4;
    set_test_u32(padded, 20, words + 1);
    set_test_u32(padded, 28, words + 1);
    return 1;
}

static int test_database_scope_comparison(const TestBuffer *bytes)
{
    TestBuffer padded_bytes;
    TestBuffer divergent_bytes;
    DeficonsDatabase *active = NULL;
    DeficonsDatabase *equivalent = NULL;
    DeficonsDatabase *divergent = NULL;
    DeficonsCheckDatabaseScope active_scope;
    DeficonsCheckDatabaseScope persistent_scope;
    DeficonsCheckSummary summary;
    DeficonsParseError error;
    int failed = 0;

    if (!add_terminal_padding(bytes, &padded_bytes) ||
        !build_alternative_database(&divergent_bytes, 0, 1, 0) ||
        deficons_parse_database(
            bytes->bytes, bytes->size, &active, &error) !=
                DEFICONS_PARSE_OK ||
        deficons_parse_database(
            padded_bytes.bytes, padded_bytes.size, &equivalent, &error) !=
                DEFICONS_PARSE_OK ||
        deficons_parse_database(
            divergent_bytes.bytes, divergent_bytes.size,
            &divergent, &error) != DEFICONS_PARSE_OK)
    {
        return 0;
    }

    memset(&active_scope, 0, sizeof(active_scope));
    memset(&persistent_scope, 0, sizeof(persistent_scope));
    active_scope.label = "Active";
    active_scope.path = "ENV:DefIcons.prefs";
    active_scope.state = DEFICONS_CHECK_DATABASE_VALID;
    active_scope.database = active;
    active_scope.type_count = active->type_count;
    persistent_scope.label = "Persistent";
    persistent_scope.path = "ENVARC:DefIcons.prefs";
    persistent_scope.state = DEFICONS_CHECK_DATABASE_VALID;
    persistent_scope.database = active;
    persistent_scope.type_count = active->type_count;

    failed += deficons_check_compare_databases(
        &active_scope, &persistent_scope) !=
            DEFICONS_CHECK_DATABASE_IDENTICAL;
    persistent_scope.database = equivalent;
    persistent_scope.type_count = equivalent->type_count;
    failed += deficons_check_compare_databases(
        &active_scope, &persistent_scope) !=
            DEFICONS_CHECK_DATABASE_EQUIVALENT;
    persistent_scope.database = divergent;
    persistent_scope.type_count = divergent->type_count;
    failed += deficons_check_compare_databases(
        &active_scope, &persistent_scope) !=
            DEFICONS_CHECK_DATABASE_DIVERGENT;
    if (failed != 0)
    {
        fprintf(stderr, "FAIL installed database comparison classes\n");
    }
    else
    {
        printf("PASS installed database comparison classes ignore terminal padding\n");
    }

    persistent_scope.state = DEFICONS_CHECK_DATABASE_UNAVAILABLE;
    persistent_scope.database = NULL;
    persistent_scope.type_count = 0;
    failed += !deficons_check_run_database_scopes(
        &active_scope, &persistent_scope, 0, NULL, NULL, &summary);
    failed += !expect_size("unavailable scope remains an error",
                           summary.errors, 1);
    if (summary.types_checked != 0)
    {
        fprintf(stderr, "FAIL database scope check traverses no icons\n");
        failed++;
    }

    active_scope.state = DEFICONS_CHECK_DATABASE_INVALID;
    active_scope.database = NULL;
    active_scope.type_count = 0;
    failed += deficons_check_compare_databases(
        &active_scope, &persistent_scope) !=
            DEFICONS_CHECK_DATABASE_NOT_COMPARABLE;
    printf("PASS unavailable and invalid scopes are independently reported\n");

    deficons_free_database(divergent);
    deficons_free_database(equivalent);
    deficons_free_database(active);
    return failed == 0;
}

static int test_recovery_artifact_classification(void)
{
    int failed = 0;

    failed += deficons_check_classify_recovery_artifact(
        "DBK06a8012345123456-recovery.prefs", 0) !=
            DEFICONS_CHECK_RECOVERY_RETAINED_FILE;
    failed += deficons_check_classify_recovery_artifact(
        "DBK06a8012345123456-stage.prefs", 0) !=
            DEFICONS_CHECK_RECOVERY_TEMPORARY_FILE;
    failed += deficons_check_classify_recovery_artifact(
        "DBK06a8012345123456-held.prefs", 0) !=
            DEFICONS_CHECK_RECOVERY_POSSIBLE_FILE;
    failed += deficons_check_classify_recovery_artifact(
        "DBK06a8012345123456", 1) !=
            DEFICONS_CHECK_RECOVERY_TRANSACTION_DIRECTORY;
    failed += deficons_check_classify_recovery_artifact(
        "DIC06a8012345123456", 1) !=
            DEFICONS_CHECK_RECOVERY_TRANSACTION_DIRECTORY;
    failed += deficons_check_classify_recovery_artifact(
        "DBK-not-a-transaction", 1) !=
            DEFICONS_CHECK_RECOVERY_NONE;
    failed += deficons_check_classify_recovery_artifact(
        "unrelated.prefs", 0) != DEFICONS_CHECK_RECOVERY_NONE;
    if (failed != 0)
    {
        fprintf(stderr, "FAIL recovery artifact classification\n");
        return 0;
    }
    printf("PASS recovery artifact classification excludes unrelated files\n");
    return 1;
}

int main(int argc, char **argv)
{
    TestBuffer bytes;
    DeficonsDatabase *database = NULL;
    DeficonsParseError error;
    int success = 1;

    (void)argc;
    (void)argv;
    if (!build_database(&bytes))
    {
        fprintf(stderr, "FAIL CHECK fixture construction\n");
        return 1;
    }
    if (deficons_parse_database(
            bytes.bytes, bytes.size, &database, &error) != DEFICONS_PARSE_OK)
    {
        fprintf(stderr, "FAIL CHECK fixture parse: %s\n",
                deficons_parse_status_message(error.status));
        return 1;
    }
    success = run_comprehensive_check(database) && success;
    success = test_missing_icons_and_tools(database) && success;
    success = test_comprehensive_baseline(database) && success;
    success = test_tooltype_diagnostics(database) && success;
    success = test_parser_rejection(&bytes) && success;
    success = test_alternative_database_views() && success;
    success = test_database_scope_comparison(&bytes) && success;
    success = test_recovery_artifact_classification() && success;
    deficons_free_database(database);

    if (!success)
    {
        return 1;
    }
    printf("All CHECK tests passed\n");
    return 0;
}
