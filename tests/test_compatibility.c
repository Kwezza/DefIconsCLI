#include "deficons_compatibility.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Buffer {
    unsigned char *data;
    size_t size;
} Buffer;

typedef struct Reports {
    DeficonsCompatibilityReport values[16];
    size_t count;
} Reports;

static int read_file(const char *path, Buffer *buffer)
{
    FILE *file = fopen(path, "rb");
    long length;

    memset(buffer, 0, sizeof(*buffer));
    file = fopen(path, "rb");
    if (file == NULL || fseek(file, 0, SEEK_END) != 0 ||
        (length = ftell(file)) <= 0 ||
        fseek(file, 0, SEEK_SET) != 0)
    {
        if (file != NULL)
        {
            fclose(file);
        }
        return 0;
    }
    buffer->data = (unsigned char *)malloc((size_t)length);
    if (buffer->data == NULL)
    {
        fclose(file);
        return 0;
    }
    if (fread(buffer->data, 1, (size_t)length, file) !=
            (size_t)length ||
        fclose(file) != 0)
    {
        free(buffer->data);
        memset(buffer, 0, sizeof(*buffer));
        return 0;
    }
    buffer->size = (size_t)length;
    return 1;
}

static int expect_record(
    const char *label,
    unsigned char opcode,
    const unsigned char *operand,
    size_t operand_size,
    unsigned char encoded_length,
    DeficonsCompatibilityStatus expected)
{
    unsigned char record[160];
    size_t position = 0;
    DeficonsCompatibilityReport report;
    DeficonsCompatibilityStatus status;

    record[position++] = 'x';
    record[position++] = 0;
    record[position++] = opcode;
    if (opcode == 1)
    {
        record[position++] = 0;
        record[position++] = 8;
    }
    record[position++] = encoded_length;
    memcpy(record + position, operand, operand_size);
    position += operand_size;
    record[position++] = 0;
    status = deficons_compatibility_check_record(
        record, position, "x", &report);
    if (status != expected)
    {
        fprintf(stderr, "FAIL %s: expected %d, got %d\n",
                label, (int)expected, (int)status);
        return 0;
    }
    if (expected == DEFICONS_COMPATIBILITY_UNSAFE_EDITOR_RULE &&
        report.escaped_length <=
            DEFICONS_EDITOR_COMPAT_MAX_ESCAPED_LENGTH)
    {
        fprintf(stderr, "FAIL %s: missing compatibility details\n",
                label);
        return 0;
    }
    printf("PASS %s\n", label);
    return 1;
}

static int test_boundaries(void)
{
    unsigned char operand[128];
    int result = 1;

    memset(operand, 0, sizeof(operand));
    memset(operand + 76 / 4, 'A', 3);
    if (!expect_record("escaped length 79", 1, operand, 22, 22,
                       DEFICONS_COMPATIBILITY_OK))
    {
        result = 0;
    }
    memset(operand, 0, 20);
    if (!expect_record("escaped length 80", 1, operand, 20, 20,
                       DEFICONS_COMPATIBILITY_OK))
    {
        result = 0;
    }
    memset(operand, 0, 20);
    operand[20] = 'A';
    if (!expect_record("escaped length 81", 1, operand, 21, 21,
                       DEFICONS_COMPATIBILITY_UNSAFE_EDITOR_RULE))
    {
        result = 0;
    }
    memset(operand, 0, 23);
    memset(operand + 23, '"', 11);
    memset(operand + 34, 'A', 6);
    if (!expect_record("mixN23Q11", 1, operand, 40, 40,
                       DEFICONS_COMPATIBILITY_UNSAFE_EDITOR_RULE))
    {
        result = 0;
    }
    return result;
}

static void collect_report(const DeficonsCompatibilityReport *report,
                           void *context)
{
    Reports *reports = (Reports *)context;

    if (reports->count < sizeof(reports->values) /
                          sizeof(reports->values[0]))
    {
        reports->values[reports->count] = *report;
    }
    reports->count++;
}

static int append_action(unsigned char *record,
                         size_t *position,
                         unsigned char opcode,
                         const unsigned char *operand,
                         size_t operand_size)
{
    if (opcode != 1 || operand_size > 128)
    {
        return 0;
    }
    record[(*position)++] = opcode;
    record[(*position)++] = 0;
    record[(*position)++] = 8;
    record[(*position)++] =
        operand_size == 128 ? 0x80 : (unsigned char)operand_size;
    memcpy(record + *position, operand, operand_size);
    *position += operand_size;
    return 1;
}

static int test_multiple_violations(void)
{
    unsigned char record[512];
    unsigned char operand[128];
    size_t position = 0;
    size_t index;
    size_t violation_count = 0;
    size_t expected_lengths[] = { 81, 100, 132, 160 };
    Reports reports;
    DeficonsCompatibilityReport first;
    DeficonsCompatibilityStatus status;
    int result = 1;

    memset(&reports, 0, sizeof(reports));
    record[position++] = 'm';
    record[position++] = 'u';
    record[position++] = 'l';
    record[position++] = 't';
    record[position++] = 'i';
    record[position++] = 0;

    memset(operand, 'A', 81);
    result = result && append_action(record, &position, 1, operand, 81);
    memset(operand, 'B', 100);
    result = result && append_action(record, &position, 1, operand, 100);
    memset(operand, 0, 33);
    result = result && append_action(record, &position, 1, operand, 33);
    memset(operand, '"', 80);
    result = result && append_action(record, &position, 1, operand, 80);
    record[position++] = 0;

    status = deficons_compatibility_check_record_all(
        record, position, "multi", collect_report, &reports,
        &violation_count, &first);
    if (!result || status != DEFICONS_COMPATIBILITY_UNSAFE_EDITOR_RULE ||
        violation_count != 4 || reports.count != 4 ||
        first.escaped_length != expected_lengths[0])
    {
        fprintf(stderr, "FAIL multiple violation summary\n");
        return 0;
    }
    for (index = 0; index < violation_count; index++)
    {
        if (reports.values[index].escaped_length != expected_lengths[index] ||
            reports.values[index].opcode != 1 ||
            strcmp(reports.values[index].type_name, "multi") != 0)
        {
            fprintf(stderr, "FAIL multiple violation detail %lu\n",
                    (unsigned long)index);
            result = 0;
        }
    }
    if (result)
    {
        printf("PASS multiple incompatible operands are all reported\n");
    }
    return result;
}

static int test_independent_operand_policy(void)
{
    unsigned char record[256];
    unsigned char operand[80];
    size_t position = 0;
    size_t violation_count = 0;

    record[position++] = 'i';
    record[position++] = 'n';
    record[position++] = 'd';
    record[position++] = 0;
    memset(operand, 'A', 80);
    if (!append_action(record, &position, 1, operand, 80))
    {
        return 0;
    }
    record[position++] = 7;
    memset(operand, 'B', 80);
    if (!append_action(record, &position, 1, operand, 80))
    {
        return 0;
    }
    record[position++] = 0;
    if (deficons_compatibility_check_record_all(
            record, position, "ind", NULL, NULL, &violation_count,
            NULL) != DEFICONS_COMPATIBILITY_OK ||
        violation_count != 0)
    {
        fprintf(stderr,
                "FAIL aggregate length incorrectly rejects valid clauses\n");
        return 0;
    }
    printf("PASS operand lengths are evaluated independently across OR\n");
    return 1;
}

static int append_named_action(
    unsigned char *payload,
    size_t *position,
    const char *name,
    unsigned char length,
    unsigned char byte,
    int transition_code)
{
    size_t name_size = strlen(name);
    size_t transition_size = transition_code < 0
        ? (size_t)-transition_code : (size_t)transition_code;
    size_t index;

    if (*position + name_size + 1 + 1 + 3 + length + 1 + transition_size >
            DEFICONS_MAX_DATABASE_SIZE)
    {
        return 0;
    }
    memcpy(payload + *position, name, name_size + 1);
    *position += name_size + 1;
    payload[(*position)++] = 1;
    payload[(*position)++] = 0;
    payload[(*position)++] = 8;
    payload[(*position)++] = length;
    memset(payload + *position, byte, length);
    *position += length;
    payload[(*position)++] = 0;
    for (index = 0; index < transition_size; index++)
    {
        payload[(*position)++] = transition_code > 0 ? 1 : 2;
    }
    return 1;
}

static int build_nested_fixture(Buffer *buffer)
{
    static const unsigned char prefix[] = {
        0, 0, 3, 0xf3,
        0, 0, 0, 0,
        0, 0, 0, 1,
        0, 0, 0, 0,
        0, 0, 0, 0,
        0, 0, 0, 0,
        0, 0, 3, 0xea,
        0, 0, 0, 0
    };
    unsigned char *payload;
    size_t position = 0;
    size_t payload_size;
    size_t total_size;
    unsigned long hunk_size;
    int ok;

    payload = (unsigned char *)malloc(2048);
    if (payload == NULL)
    {
        return 0;
    }
    memset(payload, 0, 2048);
    ok = append_named_action(payload, &position, "top", 21, 0, 1) &&
         append_named_action(payload, &position, "first-child",
                             81, 'A', 1) &&
         append_named_action(payload, &position, "deep",
                             41, 0, -1) &&
         append_named_action(payload, &position, "last-child",
                             41, '"', 0) &&
         append_named_action(payload, &position, "valid-sibling",
                             40, 'V', -1) &&
         append_named_action(payload, &position, "following-root",
                             81, 'R', 0);
    payload[position++] = 0;
    payload_size = (position + 3) & ~(size_t)3;
    total_size = sizeof(prefix) + payload_size + 4;
    buffer->data = (unsigned char *)malloc(total_size);
    if (!ok || buffer->data == NULL)
    {
        free(payload);
        free(buffer->data);
        memset(buffer, 0, sizeof(*buffer));
        return 0;
    }
    memcpy(buffer->data, prefix, sizeof(prefix));
    hunk_size = (unsigned long)(payload_size / 4);
    buffer->data[20] = (unsigned char)(hunk_size >> 24);
    buffer->data[21] = (unsigned char)(hunk_size >> 16);
    buffer->data[22] = (unsigned char)(hunk_size >> 8);
    buffer->data[23] = (unsigned char)hunk_size;
    buffer->data[28] = buffer->data[20];
    buffer->data[29] = buffer->data[21];
    buffer->data[30] = buffer->data[22];
    buffer->data[31] = buffer->data[23];
    memcpy(buffer->data + sizeof(prefix), payload, payload_size);
    buffer->data[total_size - 4] = 0;
    buffer->data[total_size - 3] = 0;
    buffer->data[total_size - 2] = 3;
    buffer->data[total_size - 1] = 0xf2;
    buffer->size = total_size;
    free(payload);
    return 1;
}

static int test_nested_traversal(void)
{
    Buffer buffer;
    DeficonsDatabase *database = NULL;
    DeficonsParseError parse_error;
    DeficonsCompatibilityReport first;
    Reports reports;
    size_t count = 0;
    DeficonsCompatibilityStatus status;
    int raw_ok;
    int database_ok;

    memset(&buffer, 0, sizeof(buffer));
    memset(&reports, 0, sizeof(reports));
    raw_ok = build_nested_fixture(&buffer) &&
             deficons_compatibility_check_raw_all(
                 buffer.data, buffer.size, collect_report, &reports,
                 &count, &first) ==
                 DEFICONS_COMPATIBILITY_UNSAFE_EDITOR_RULE;
    if (!raw_ok || count != 5 || reports.count != 5 ||
        reports.values[0].type_index != 0 ||
        reports.values[4].type_index != 5)
    {
        fprintf(stderr, "FAIL nested raw traversal\n");
        deficons_free_database(database);
        free(buffer.data);
        return 0;
    }
    database_ok = deficons_parse_database(
        buffer.data, buffer.size, &database, &parse_error) ==
        DEFICONS_PARSE_OK;
    memset(&reports, 0, sizeof(reports));
    count = 0;
    if (!database_ok)
    {
        fprintf(stderr, "FAIL parse nested fixture at %lu\n",
                (unsigned long)parse_error.offset);
    }
    status = database_ok
        ? deficons_compatibility_check_database_all(
              database, collect_report, &reports, &count, &first)
        : DEFICONS_COMPATIBILITY_INVALID_ARGUMENT;
    if (!database_ok || status != DEFICONS_COMPATIBILITY_UNSAFE_EDITOR_RULE ||
        database->type_count != 6 || count != 5 ||
        database->types[1].parent_index != 0 ||
        database->types[2].parent_index != 1 ||
        database->types[3].parent_index != 0 ||
        database->types[4].parent_index != 0 ||
        database->types[5].parent_index != -1)
    {
        fprintf(stderr, "FAIL nested parsed traversal or ownership\n");
        deficons_free_database(database);
        free(buffer.data);
        return 0;
    }
    deficons_free_database(database);
    free(buffer.data);
    printf("PASS nested records are all scanned with correct ownership\n");
    return 1;
}

static int test_every_byte_escape_weight(void)
{
    unsigned int value;

    for (value = 0; value <= 0xff; value++)
    {
        unsigned char operand[80];
        DeficonsCompatibilityReport report;
        DeficonsCompatibilityStatus expected;
        unsigned char record[86];
        size_t position = 0;

        memset(operand, 'A', sizeof(operand));
        operand[0] = (unsigned char)value;
        record[position++] = 'b';
        record[position++] = 0;
        record[position++] = 2;
        record[position++] = 80;
        memcpy(record + position, operand, sizeof(operand));
        position += sizeof(operand);
        record[position++] = 0;
        expected = value == '"' || value == '\\' ||
                   value < 0x20 || value > 0x7e
            ? DEFICONS_COMPATIBILITY_UNSAFE_EDITOR_RULE
            : DEFICONS_COMPATIBILITY_OK;
        if (deficons_compatibility_check_record(
                record, position, "b", &report) != expected)
        {
            fprintf(stderr, "FAIL byte escape weight %02x\n", value);
            return 0;
        }
    }
    printf("PASS all byte values use the documented escape weight\n");
    return 1;
}

static int test_signed_and_escape_forms(void)
{
    unsigned char operand[128];
    int result = 1;

    memset(operand, 0, sizeof(operand));
    if (!expect_record("signed -128 is unsafe by expansion", 1,
                       operand, 128, 0x80,
                       DEFICONS_COMPATIBILITY_UNSAFE_EDITOR_RULE))
    {
        result = 0;
    }
    memset(operand, 'A', 40);
    if (!expect_record("40-printable MATCH remains compatible", 1,
                       operand, 40, 40,
                       DEFICONS_COMPATIBILITY_OK))
    {
        result = 0;
    }
    memset(operand, '"', 40);
    if (!expect_record("40 quoted bytes reach cutoff", 2,
                       operand, 40, 40,
                       DEFICONS_COMPATIBILITY_OK))
    {
        result = 0;
    }
    memset(operand, '\\', 40);
    if (!expect_record("40 backslashes reach cutoff", 3,
                       operand, 40, 40,
                       DEFICONS_COMPATIBILITY_OK))
    {
        result = 0;
    }
    memset(operand, '"', 41);
    if (!expect_record("41 quoted bytes cross cutoff", 2,
                       operand, 41, 41,
                       DEFICONS_COMPATIBILITY_UNSAFE_EDITOR_RULE))
    {
        result = 0;
    }
    memset(operand, '\\', 41);
    if (!expect_record("41 backslashes cross cutoff", 3,
                       operand, 41, 41,
                       DEFICONS_COMPATIBILITY_UNSAFE_EDITOR_RULE))
    {
        result = 0;
    }
    memset(operand, 'A', 127);
    if (!expect_record("signed 127 printable is oversized only once "
                       "expanded", 2, operand, 127, 127,
                       DEFICONS_COMPATIBILITY_UNSAFE_EDITOR_RULE))
    {
        result = 0;
    }
    return result;
}

static int test_historical_fixtures(void)
{
    static const struct {
        const char *path;
        DeficonsCompatibilityStatus expected;
    } fixtures[] = {
        { "tests/fixtures/DefIconsVersions/4.0/DefIcons.prefs",
          DEFICONS_COMPATIBILITY_OK },
        { "tests/fixtures/DefIconsVersions/4.1/DefIcons.prefs",
          DEFICONS_COMPATIBILITY_UNSAFE_EDITOR_RULE },
        { "tests/fixtures/DefIconsVersions/Aros/deficons.prefs",
          DEFICONS_COMPATIBILITY_OK },
        { "tests/fixtures/DefIconsVersions/DefIcons44/deficons.prefs",
          DEFICONS_COMPATIBILITY_OK },
        { "tests/fixtures/DefIconsVersions/NewIconsV4/deficons.prefs",
          DEFICONS_COMPATIBILITY_OK },
        { "tests/fixtures/DefIconsVersions/OS3.2/deficons.prefs",
          DEFICONS_COMPATIBILITY_OK },
        { "tests/fixtures/DefIconsVersions/OS3.9/deficons.prefs",
          DEFICONS_COMPATIBILITY_OK },
        { "tests/fixtures/DefIconsVersions/scalos/deficons.prefs",
          DEFICONS_COMPATIBILITY_OK }
    };
    size_t index;
    int result = 1;

    for (index = 0; index < sizeof(fixtures) / sizeof(fixtures[0]);
         index++)
    {
        Buffer buffer;
        DeficonsCompatibilityReport report;
        DeficonsCompatibilityStatus status;
        if (!read_file(fixtures[index].path, &buffer))
        {
            fprintf(stderr, "FAIL read %s\n", fixtures[index].path);
            result = 0;
            continue;
        }
        status = deficons_compatibility_check_raw(
            buffer.data, buffer.size, &report);
        if (status != fixtures[index].expected)
        {
            fprintf(stderr, "FAIL fixture %s: expected %d, got %d\n",
                    fixtures[index].path, (int)fixtures[index].expected,
                    (int)status);
            result = 0;
        }
        else
        {
            printf("PASS compatibility fixture %s\n",
                   fixtures[index].path);
            if (status == DEFICONS_COMPATIBILITY_UNSAFE_EDITOR_RULE)
            {
                if (strcmp(report.type_name, "country") != 0 ||
                    report.escaped_length != 132 ||
                    report.raw_length != 42)
                {
                    fprintf(stderr, "FAIL OS4.1 compatibility details\n");
                    result = 0;
                }
            }
        }
        free(buffer.data);
    }
    return result;
}

static int test_read_only_parser_remains_unchanged(void)
{
    Buffer buffer;
    DeficonsDatabase *database = NULL;
    DeficonsParseError parse_error;
    DeficonsCompatibilityReport report;

    if (!read_file(
            "tests/generated/DefaultIconsCrashInvestigation/"
            "EscapedLength-040-to-140.prefs",
            &buffer) ||
        deficons_parse_database(buffer.data, buffer.size,
                                &database, &parse_error) !=
            DEFICONS_PARSE_OK ||
        deficons_compatibility_check_database(
            database, &report) !=
            DEFICONS_COMPATIBILITY_UNSAFE_EDITOR_RULE)
    {
        deficons_free_database(database);
        free(buffer.data);
        fprintf(stderr,
                "FAIL read-only parsing and compatibility separation\n");
        return 0;
    }
    deficons_free_database(database);
    free(buffer.data);
    printf("PASS read-only parser remains independent of editor guard\n");
    return 1;
}

int main(void)
{
    int result = 1;

    if (!test_boundaries() ||
        !test_signed_and_escape_forms() ||
        !test_multiple_violations() ||
        !test_independent_operand_policy() ||
        !test_nested_traversal() ||
        !test_every_byte_escape_weight() ||
        !test_historical_fixtures() ||
        !test_read_only_parser_remains_unchanged())
    {
        result = 0;
    }
    if (result)
    {
        printf("All editor compatibility tests passed\n");
    }
    return result ? 0 : 1;
}
