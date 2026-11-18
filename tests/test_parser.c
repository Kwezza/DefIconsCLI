#include "deficons_parser.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TEST_BUFFER_SIZE 32768

typedef struct TestBuffer {
    unsigned char bytes[TEST_BUFFER_SIZE];
    size_t size;
} TestBuffer;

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
    return append_data(buffer, (const unsigned char *)text, strlen(text)) &&
           append_byte(buffer, 0);
}

static int append_type(TestBuffer *payload,
                       const char *name,
                       const unsigned char *actions,
                       size_t actions_size,
                       unsigned char hierarchy)
{
    return append_string(payload, name) &&
           append_data(payload, actions, actions_size) &&
           append_byte(payload, hierarchy);
}

static int wrap_hunk(const TestBuffer *payload,
                     TestBuffer *database)
{
    size_t padded_size = (payload->size + 3) & ~(size_t)3;
    size_t hunk_size_words = padded_size / 4;
    size_t index;

    database->size = 0;
    if (!append_u32(database, 0x3f3) ||
        !append_u32(database, 0) ||
        !append_u32(database, 1) ||
        !append_u32(database, 0) ||
        !append_u32(database, 0) ||
        !append_u32(database, (unsigned long)hunk_size_words) ||
        !append_u32(database, 0x3ea) ||
        !append_u32(database, (unsigned long)hunk_size_words) ||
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

static int expect_status(const char *test_name,
                         const unsigned char *data,
                         size_t size,
                         DeficonsParseStatus expected)
{
    DeficonType *types = NULL;
    size_t count = 0;
    DeficonsParseError error;
    DeficonsParseStatus actual = deficons_parse(
        data, size, &types, &count, &error);

    deficons_free_types(types);
    if (actual != expected)
    {
        fprintf(stderr, "FAIL %s: got %s, expected %s at %lu\n",
                test_name, deficons_parse_status_message(actual),
                deficons_parse_status_message(expected),
                (unsigned long)error.offset);
        return 0;
    }
    printf("PASS %s\n", test_name);
    return 1;
}

static int test_truncated_record(void)
{
    TestBuffer payload;
    TestBuffer database;
    static const unsigned char end_actions[] = { 0 };

    payload.size = 0;
    if (!append_type(&payload, "root", end_actions,
                     sizeof(end_actions), 0) ||
        !wrap_hunk(&payload, &database))
    {
        return 0;
    }
    return expect_status("truncated hunk trailer", database.bytes,
                         database.size - 1, DEFICONS_PARSE_TRUNCATED);
}

static int test_valid_tree(void)
{
    static const unsigned char rules[] = {
        1, 0, 0, 0xff, 0x55,
        2, 0xfe, 0x11, 0x22,
        3, 1, 0x33,
        4, 0, 0, 0, 1,
        5, 'x', '*', 0,
        6, 0, 0, 0, 0, 0, 0, 0, 0,
        7, 8, 20, 0
    };
    static const unsigned char end_actions[] = { 0 };
    TestBuffer payload;
    TestBuffer database;
    DeficonType *types = NULL;
    size_t count = 0;
    DeficonsParseError error;
    DeficonsParseStatus status;
    int success = 0;

    payload.size = 0;
    if (!append_type(&payload, "root", rules, sizeof(rules), 1) ||
        !append_type(&payload, "child", end_actions,
                     sizeof(end_actions), 1) ||
        !append_type(&payload, "leaf", end_actions,
                     sizeof(end_actions), 2) ||
        !append_type(&payload, "sibling", end_actions,
                     sizeof(end_actions), 2) ||
        !append_type(&payload, "second-root", end_actions,
                     sizeof(end_actions), 0) ||
        !wrap_hunk(&payload, &database))
    {
        fprintf(stderr, "FAIL valid tree fixture construction\n");
        return 0;
    }

    status = deficons_parse(database.bytes, database.size,
                            &types, &count, &error);
    if (status != DEFICONS_PARSE_OK)
    {
        fprintf(stderr, "FAIL valid tree: %s at %lu\n",
                deficons_parse_status_message(status),
                (unsigned long)error.offset);
        goto cleanup;
    }
    if (count != 5 ||
        types[0].parent_index != -1 || types[0].generation != 1 ||
        !types[0].has_children ||
        types[1].parent_index != 0 || types[1].generation != 2 ||
        !types[1].has_children ||
        types[2].parent_index != 1 || types[2].generation != 3 ||
        types[2].has_children ||
        types[3].parent_index != 0 || types[3].generation != 2 ||
        types[4].parent_index != -1 || types[4].generation != 1)
    {
        fprintf(stderr, "FAIL valid tree relationships or source order\n");
        goto cleanup;
    }

    printf("PASS valid tree, known actions, order, and parent metadata\n");
    success = 1;

cleanup:
    deficons_free_types(types);
    return success;
}

static int test_header_failure(void)
{
    TestBuffer payload;
    TestBuffer database;

    payload.size = 0;
    if (!append_type(&payload, "root", (const unsigned char *)"\0", 1, 0) ||
        !wrap_hunk(&payload, &database))
    {
        return 0;
    }
    database.bytes[3] = 0;
    return expect_status("invalid header", database.bytes, database.size,
                         DEFICONS_PARSE_INVALID_HEADER);
}

static int test_unknown_action(void)
{
    TestBuffer payload;
    TestBuffer database;
    static const unsigned char action[] = { 99, 0 };

    payload.size = 0;
    if (!append_string(&payload, "root") ||
        !append_data(&payload, action, sizeof(action)) ||
        !append_byte(&payload, 0) ||
        !wrap_hunk(&payload, &database))
    {
        return 0;
    }
    return expect_status("unknown rule action", database.bytes, database.size,
                         DEFICONS_PARSE_UNSUPPORTED_FORMAT);
}

static int test_invalid_parent(void)
{
    TestBuffer payload;
    TestBuffer database;
    static const unsigned char end_actions[] = { 0 };

    payload.size = 0;
    if (!append_type(&payload, "root", end_actions,
                     sizeof(end_actions), 2) ||
        !append_byte(&payload, 0) ||
        !wrap_hunk(&payload, &database))
    {
        return 0;
    }
    return expect_status("parent-level underflow", database.bytes,
                         database.size, DEFICONS_PARSE_MALFORMED);
}

static int test_long_name(void)
{
    TestBuffer payload;
    TestBuffer database;
    char name[DEFICONS_MAX_TYPE_NAME + 8];
    static const unsigned char end_actions[] = { 0 };
    size_t index;

    for (index = 0; index < sizeof(name) - 1; index++)
    {
        name[index] = 'a';
    }
    name[sizeof(name) - 1] = '\0';
    payload.size = 0;
    if (!append_type(&payload, name, end_actions,
                     sizeof(end_actions), 0) ||
        !wrap_hunk(&payload, &database))
    {
        return 0;
    }
    return expect_status("overlong type name", database.bytes,
                         database.size, DEFICONS_PARSE_LIMIT_EXCEEDED);
}

static int test_too_deep(void)
{
    TestBuffer payload;
    TestBuffer database;
    static const unsigned char end_actions[] = { 0 };
    char name[16];
    unsigned int index;

    payload.size = 0;
    for (index = 0; index <= DEFICONS_MAX_GENERATION; index++)
    {
        sprintf(name, "n%u", index);
        if (!append_type(&payload, name, end_actions,
                         sizeof(end_actions),
                         index == DEFICONS_MAX_GENERATION
                             ? 0
                             : 1))
        {
            return 0;
        }
    }
    if (!wrap_hunk(&payload, &database))
    {
        return 0;
    }
    return expect_status("excessive hierarchy depth", database.bytes,
                         database.size, DEFICONS_PARSE_LIMIT_EXCEEDED);
}

static int test_sample(const char *path)
{
    FILE *file;
    unsigned char *data;
    size_t size;
    size_t count = 0;
    DeficonType *types = NULL;
    DeficonsParseError error;
    DeficonsParseStatus status;
    int result = 0;

    file = fopen(path, "rb");
    if (file == NULL)
    {
        fprintf(stderr, "FAIL sample open: %s\n", path);
        return 0;
    }
    data = (unsigned char *)malloc(DEFICONS_MAX_DATABASE_SIZE + 1UL);
    if (data == NULL)
    {
        fclose(file);
        fprintf(stderr, "FAIL sample allocation\n");
        return 0;
    }
    size = fread(data, 1, DEFICONS_MAX_DATABASE_SIZE + 1UL, file);
    if (ferror(file) || !feof(file) ||
        size > DEFICONS_MAX_DATABASE_SIZE)
    {
        fprintf(stderr, "FAIL sample read or size limit: %s\n", path);
        goto cleanup;
    }

    status = deficons_parse(data, size, &types, &count, &error);
    if (status != DEFICONS_PARSE_OK)
    {
        fprintf(stderr, "FAIL sample parse: %s at %lu\n",
                deficons_parse_status_message(status),
                (unsigned long)error.offset);
        goto cleanup;
    }
    if (count != 124 || strcmp(types[0].type_name, "project") != 0 ||
        types[0].parent_index != -1)
    {
        fprintf(stderr, "FAIL archived sample root or type count (%lu)\n",
                (unsigned long)count);
        goto cleanup;
    }

    printf("PASS archived database sample: %lu types (%s)\n",
           (unsigned long)count, path);
    result = 1;

cleanup:
    deficons_free_types(types);
    free(data);
    fclose(file);
    return result;
}

int main(int argc, char **argv)
{
    int failed = 0;
    unsigned char empty[] = { 0 };

    if (argc == 3 && strcmp(argv[1], "--sample") == 0)
    {
        return test_sample(argv[2]) ? 0 : 1;
    }
    if (argc != 1)
    {
        fprintf(stderr, "Usage: test_parser [--sample FILE]\n");
        return 2;
    }

    if (!test_valid_tree())
    {
        failed++;
    }
    if (!expect_status("empty input", empty, 0, DEFICONS_PARSE_TRUNCATED))
    {
        failed++;
    }
    if (!test_header_failure())
    {
        failed++;
    }
    if (!test_truncated_record())
    {
        failed++;
    }
    if (!expect_status("truncated hunk", empty, sizeof(empty),
                       DEFICONS_PARSE_TRUNCATED))
    {
        failed++;
    }
    if (!test_unknown_action())
    {
        failed++;
    }
    if (!test_invalid_parent())
    {
        failed++;
    }
    if (!test_long_name())
    {
        failed++;
    }
    if (!test_too_deep())
    {
        failed++;
    }

    if (failed != 0)
    {
        fprintf(stderr, "%d parser test(s) failed\n", failed);
        return 1;
    }
    printf("All parser tests passed\n");
    return 0;
}
