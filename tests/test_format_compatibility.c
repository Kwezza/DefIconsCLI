#include "deficons_parser.h"
#include "deficons_serializer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ACTIONS 256

typedef struct ByteBuffer {
    unsigned char *data;
    size_t size;
} ByteBuffer;

static int read_file(const char *path, ByteBuffer *buffer)
{
    FILE *file = fopen(path, "rb");
    long length;

    buffer->data = NULL;
    buffer->size = 0;
    if (file == NULL || fseek(file, 0, SEEK_END) != 0 ||
        (length = ftell(file)) < 0 ||
        (unsigned long)length > DEFICONS_MAX_DATABASE_SIZE ||
        fseek(file, 0, SEEK_SET) != 0)
    {
        if (file != NULL)
        {
            fclose(file);
        }
        return 0;
    }
    buffer->data = (unsigned char *)malloc((size_t)length + 1);
    if (buffer->data == NULL)
    {
        fclose(file);
        return 0;
    }
    buffer->size = fread(buffer->data, 1, (size_t)length, file);
    if (fclose(file) != 0 || buffer->size != (size_t)length)
    {
        free(buffer->data);
        buffer->data = NULL;
        buffer->size = 0;
        return 0;
    }
    return 1;
}

static size_t action_size(const unsigned char *record,
                          size_t record_size,
                          size_t position)
{
    unsigned char opcode = record[position];
    size_t operand_size;

    if (opcode == 0 || opcode == 7 || opcode == 8 || opcode == 20)
    {
        return 1;
    }
    if (opcode == 1)
    {
        unsigned char length;
        if (record_size - position < 4)
        {
            return 0;
        }
        length = record[position + 3];
        operand_size = 3 + (size_t)(length < 128 ? length : 256 - length);
    }
    else if (opcode == 2 || opcode == 3)
    {
        unsigned char length;
        if (record_size - position < 2)
        {
            return 0;
        }
        length = record[position + 1];
        operand_size = 1 + (size_t)(length < 128 ? length : 256 - length);
    }
    else if (opcode == 4)
    {
        operand_size = 4;
    }
    else if (opcode == 5 || opcode == 10 || opcode == 11 ||
             opcode == 12)
    {
        operand_size = 0;
        while (position + 1 + operand_size < record_size &&
               record[position + 1 + operand_size] != 0)
        {
            operand_size++;
        }
        if (position + 1 + operand_size >= record_size)
        {
            return 0;
        }
        operand_size++;
    }
    else if (opcode == 6)
    {
        operand_size = 8;
    }
    else if (opcode == 13)
    {
        operand_size = 4;
    }
    else if (opcode == 14)
    {
        unsigned char length;
        if (record_size - position < 2)
        {
            return 0;
        }
        length = record[position + 1];
        operand_size = 1 + (size_t)(length < 128 ? length : 256 - length);
    }
    else
    {
        return 0;
    }
    if (operand_size > record_size - position - 1)
    {
        return 0;
    }
    return operand_size + 1;
}

static unsigned long read_u32(const unsigned char *data)
{
    return ((unsigned long)data[0] << 24) |
           ((unsigned long)data[1] << 16) |
           ((unsigned long)data[2] << 8) |
           (unsigned long)data[3];
}

static int tolerant_walk(const unsigned char *data,
                         size_t size,
                         unsigned long action_counts[ACTIONS])
{
    char names[DEFICONS_MAX_TYPES][DEFICONS_MAX_TYPE_NAME];
    int parents[DEFICONS_MAX_TYPES];
    unsigned int generations[DEFICONS_MAX_TYPES];
    size_t position = 0;
    size_t count = 0;
    size_t duplicate_count = 0;
    size_t unknown_count = 0;
    size_t maximum_generation = 0;
    int parent_for_next = -1;
    const unsigned char *payload;
    size_t payload_size;

    if (size < 36 || read_u32(data) != 0x000003f3UL ||
        read_u32(data + 20) != read_u32(data + 28) ||
        read_u32(data + 24) != 0x000003eaUL)
    {
        printf("  tolerant=container-unrecognized\n");
        return 0;
    }
    payload_size = (size_t)read_u32(data + 20) * 4;
    if (payload_size > size - 32 || payload_size + 36 != size)
    {
        printf("  tolerant=container-length-mismatch\n");
        return 0;
    }
    payload = data + 32;

    while (position < payload_size && count < DEFICONS_MAX_TYPES)
    {
        size_t name_start = position;
        size_t name_size = 0;
        size_t record_size;
        size_t previous;

        if (payload[position] == 0)
        {
            position++;
            break;
        }
        while (position < payload_size && payload[position] != 0)
        {
            if (payload[position] < 0x20 || payload[position] > 0x7e ||
                name_size >= DEFICONS_MAX_TYPE_NAME - 1)
            {
                printf("  tolerant=invalid-name at-payload=%lu byte=%02X\n",
                       (unsigned long)position,
                       (unsigned int)payload[position]);
                return 0;
            }
            names[count][name_size++] = (char)payload[position++];
        }
        if (position >= payload_size || name_size == 0)
        {
            printf("  tolerant=truncated-or-empty-name\n");
            return 0;
        }
        names[count][name_size] = '\0';
        position++;
        parents[count] = parent_for_next;
        generations[count] = parent_for_next < 0
            ? 1
            : generations[parent_for_next] + 1;
        if (generations[count] > maximum_generation)
        {
            maximum_generation = generations[count];
        }
        for (previous = 0; previous < count; previous++)
        {
            if (strcmp(names[previous], names[count]) == 0)
            {
                printf("  duplicate=%s first=%lu second=%lu\n",
                       names[count], (unsigned long)previous,
                       (unsigned long)count);
                duplicate_count++;
                break;
            }
        }

        while (position < payload_size && payload[position] != 0)
        {
            unsigned char opcode = payload[position];
            size_t length = action_size(payload, payload_size, position);
            if (length == 0)
            {
                printf("  unknown-or-truncated opcode=%lu at-payload=%lu\n",
                       (unsigned long)opcode, (unsigned long)position);
                unknown_count++;
                return 0;
            }
            action_counts[opcode]++;
            position += length;
        }
        if (position >= payload_size)
        {
            printf("  tolerant=truncated-actions name=%s\n", names[count]);
            return 0;
        }
        action_counts[0]++;
        position++;
        record_size = position - name_start;
        if (record_size == 0)
        {
            return 0;
        }
        while (position < payload_size &&
               (payload[position] == 1 || payload[position] == 2))
        {
            if (payload[position] == 1)
            {
                parent_for_next = (int)count;
                position++;
            }
            else
            {
                position++;
                if (parent_for_next < 0)
                {
                    printf("  tolerant=hierarchy-underflow at-payload=%lu\n",
                           (unsigned long)(position - 1));
                    return 0;
                }
                parent_for_next = parents[parent_for_next];
            }
        }
        count++;
    }
    if (count == DEFICONS_MAX_TYPES)
    {
        printf("  tolerant=type-limit\n");
        return 0;
    }
    while (position < payload_size && payload[position] == 0)
    {
        position++;
    }
    printf("  tolerant-types=%lu duplicates=%lu unknown-actions=%lu "
           "max-generation=%lu consumed=%lu/%lu hierarchy=%s\n",
           (unsigned long)count, (unsigned long)duplicate_count,
           (unsigned long)unknown_count,
           (unsigned long)maximum_generation,
           (unsigned long)position, (unsigned long)payload_size,
           position == payload_size ? "valid" : "trailing-data");
    return position == payload_size;
}

static int collect_actions(const DeficonsDatabase *database,
                           unsigned long counts[ACTIONS])
{
    size_t type_index;

    for (type_index = 0; type_index < database->type_count; type_index++)
    {
        const DeficonsRawRecord *raw = &database->records[type_index];
        const unsigned char *record = database->raw_data +
            database->payload_offset + raw->payload_offset;
        size_t name_size = strlen(database->types[type_index].type_name) + 1;
        size_t position = name_size;

        while (position < raw->record_size)
        {
            unsigned char opcode = record[position];
            size_t size = action_size(record, raw->record_size, position);
            if (size == 0)
            {
                fprintf(stderr, "record %lu: invalid action at %lu\n",
                        (unsigned long)type_index,
                        (unsigned long)position);
                return 0;
            }
            counts[opcode]++;
            position += size;
            if (opcode == 0)
            {
                break;
            }
        }
        if (position != raw->record_size || record[position - 1] != 0)
        {
            return 0;
        }
    }
    return 1;
}

static int inspect_file(const char *path)
{
    ByteBuffer input;
    DeficonsDatabase *database = NULL;
    DeficonsParseError parse_error;
    DeficonsSerializeError serialize_error;
    DeficonsParseStatus parse_status;
    unsigned long action_counts[ACTIONS] = { 0 };
    unsigned long tolerant_action_counts[ACTIONS] = { 0 };
    size_t output_size = 0;
    unsigned char *output = NULL;
    int result = 1;
    size_t index;

    if (!read_file(path, &input))
    {
        fprintf(stderr, "%s: read failed or exceeds parser limit\n", path);
        return 0;
    }
    tolerant_walk(input.data, input.size, tolerant_action_counts);
    printf("  tolerant-actions=");
    for (index = 0; index < ACTIONS; index++)
    {
        if (tolerant_action_counts[index] != 0)
        {
            printf(" %lu:%lu", (unsigned long)index,
                   tolerant_action_counts[index]);
        }
    }
    printf("\n");
    parse_status = deficons_parse_database(input.data, input.size,
                                           &database, &parse_error);
    printf("FILE %s size=%lu status=%s offset=%lu detail=%lu\n",
           path, (unsigned long)input.size,
           deficons_parse_status_message(parse_status),
           (unsigned long)parse_error.offset,
           parse_error.detail);
    if (parse_status != DEFICONS_PARSE_OK)
    {
        size_t start = parse_error.offset > 16
            ? parse_error.offset - 16
            : 0;
        size_t end = parse_error.offset + 32 < input.size
            ? parse_error.offset + 32
            : input.size;
        printf("  context=");
        for (index = start; index < end; index++)
        {
            unsigned char value = input.data[index];
            printf("%c", value >= 0x20 && value <= 0x7e
                             ? (char)value
                             : '.');
        }
        printf("\n  hex=");
        for (index = start; index < end; index++)
        {
            printf("%02X", (unsigned int)input.data[index]);
        }
        printf("\n");
        free(input.data);
        return result;
    }

    printf("  types=%lu payload=%lu..%lu hunk=%lu\n",
           (unsigned long)database->type_count,
           (unsigned long)database->payload_offset,
           (unsigned long)(database->payload_offset +
                           database->payload_size),
           database->hunk_kind);
    printf("  first=");
    for (index = 0;
         index < database->type_count && index < 8;
         index++)
    {
        printf("%s%s", index == 0 ? "" : ",",
               database->types[index].type_name);
    }
    printf("\n");

    if (!collect_actions(database, action_counts))
    {
        result = 0;
    }
    printf("  actions=");
    for (index = 0; index < ACTIONS; index++)
    {
        if (action_counts[index] != 0)
        {
            printf(" %lu:%lu", (unsigned long)index,
                   action_counts[index]);
        }
    }
    printf("\n");

    if (deficons_serialize_size(database, &output_size,
                                &serialize_error) == DEFICONS_SERIALIZE_OK)
    {
        output = (unsigned char *)malloc(output_size);
    }
    if (output == NULL ||
        deficons_serialize(database, output, output_size, &output_size,
                           &serialize_error) != DEFICONS_SERIALIZE_OK)
    {
        printf("  roundtrip=serialize-failed\n");
        result = 0;
    }
    else
    {
        printf("  roundtrip=%s first-difference=",
               input.size == output_size &&
               memcmp(input.data, output, input.size) == 0
                   ? "byte-identical"
                   : "different");
        if (input.size != output_size)
        {
            printf("size\n");
        }
        else
        {
            for (index = 0; index < input.size; index++)
            {
                if (input.data[index] != output[index])
                {
                    printf("%lu\n", (unsigned long)index);
                    break;
                }
            }
            if (index == input.size)
            {
                printf("none\n");
            }
        }
    }

    free(output);
    deficons_free_database(database);
    free(input.data);
    return result;
}

typedef struct FixtureExpectation {
    const char *path;
    DeficonsParseStatus status;
    size_t error_offset;
    size_t type_count;
} FixtureExpectation;

static int verify_fixture(const FixtureExpectation *fixture)
{
    ByteBuffer input;
    DeficonsDatabase *database = NULL;
    DeficonsParseError parse_error;
    DeficonsSerializeError serialize_error;
    DeficonsSerializeStatus serialize_status;
    DeficonsParseStatus parse_status;
    unsigned char *output = NULL;
    size_t output_size = 0;
    int result = 0;

    if (!read_file(fixture->path, &input))
    {
        fprintf(stderr, "FAIL read %s\n", fixture->path);
        return 0;
    }
    parse_status = deficons_parse_database(input.data, input.size,
                                           &database, &parse_error);
    if (parse_status != fixture->status ||
        (parse_status != DEFICONS_PARSE_OK &&
         parse_error.offset != fixture->error_offset))
    {
        fprintf(stderr, "FAIL fixture result %s: %s at %lu\n",
                fixture->path,
                deficons_parse_status_message(parse_status),
                (unsigned long)parse_error.offset);
        goto cleanup;
    }
    if (parse_status == DEFICONS_PARSE_OK)
    {
        if (database->type_count != fixture->type_count ||
            strcmp(database->types[0].type_name, "project") != 0 ||
            strcmp(database->types[1].type_name, "sound") != 0 ||
            database->types[1].parent_index != 0)
        {
            fprintf(stderr, "FAIL fixture hierarchy %s\n", fixture->path);
            goto cleanup;
        }
        if (deficons_serialize_size(database, &output_size,
                                    &serialize_error) !=
                DEFICONS_SERIALIZE_OK ||
            output_size != input.size)
        {
            fprintf(stderr, "FAIL round-trip size %s\n", fixture->path);
            goto cleanup;
        }
        output = (unsigned char *)malloc(output_size);
        if (output == NULL)
        {
            fprintf(stderr, "FAIL round-trip allocation %s\n",
                    fixture->path);
            goto cleanup;
        }
        serialize_status = deficons_serialize(
            database, output, output_size, &output_size, &serialize_error);
        if (serialize_status != DEFICONS_SERIALIZE_OK ||
            memcmp(input.data, output, input.size) != 0)
        {
            fprintf(stderr, "FAIL round-trip bytes %s\n", fixture->path);
            goto cleanup;
        }
    }
    printf("PASS fixture expectation %s\n", fixture->path);
    result = 1;

cleanup:
    free(output);
    deficons_free_database(database);
    free(input.data);
    return result;
}

static int expect_corruption(const char *name,
                             const unsigned char *data,
                             size_t size,
                             DeficonsParseStatus expected)
{
    DeficonsDatabase *database = NULL;
    DeficonsParseError error;
    DeficonsParseStatus status = deficons_parse_database(
        data, size, &database, &error);

    deficons_free_database(database);
    if (status != expected || database != NULL)
    {
        fprintf(stderr, "FAIL corruption %s: %s at %lu\n", name,
                deficons_parse_status_message(status),
                (unsigned long)error.offset);
        return 0;
    }
    printf("PASS corruption %s\n", name);
    return 1;
}

static int test_corruptions(const char *path)
{
    ByteBuffer input;
    unsigned char *variant;
    int result = 1;

    if (!read_file(path, &input))
    {
        fprintf(stderr, "FAIL corruption source read\n");
        return 0;
    }
    variant = (unsigned char *)malloc(input.size + 1);
    if (variant == NULL)
    {
        free(input.data);
        return 0;
    }

    if (!expect_corruption("empty", input.data, 0,
                           DEFICONS_PARSE_TRUNCATED))
    {
        result = 0;
    }
    if (!expect_corruption("truncated header", input.data, 3,
                           DEFICONS_PARSE_TRUNCATED))
    {
        result = 0;
    }
    if (!expect_corruption("truncated hunk trailer", input.data,
                           input.size - 1,
                           DEFICONS_PARSE_TRUNCATED))
    {
        result = 0;
    }

    memcpy(variant, input.data, input.size);
    variant[20] = 0xff;
    variant[21] = 0xff;
    variant[22] = 0xff;
    variant[23] = 0xff;
    if (!expect_corruption("oversized hunk field", variant, input.size,
                           DEFICONS_PARSE_UNSUPPORTED_FORMAT))
    {
        result = 0;
    }

    memcpy(variant, input.data, input.size);
    variant[40] = 99;
    if (!expect_corruption("unknown action", variant, input.size,
                           DEFICONS_PARSE_UNSUPPORTED_FORMAT))
    {
        result = 0;
    }

    memcpy(variant, input.data, input.size);
    variant[32] = 0x1f;
    if (!expect_corruption("malformed name string", variant, input.size,
                           DEFICONS_PARSE_UNSUPPORTED_FORMAT))
    {
        result = 0;
    }

    memcpy(variant, input.data, input.size);
    variant[41] = 2;
    if (!expect_corruption("invalid hierarchy", variant, input.size,
                           DEFICONS_PARSE_MALFORMED))
    {
        result = 0;
    }

    memcpy(variant, input.data, input.size);
    variant[input.size] = 0;
    if (!expect_corruption("unexpected trailing data", variant,
                           input.size + 1,
                           DEFICONS_PARSE_INVALID_HEADER))
    {
        result = 0;
    }

    free(variant);
    free(input.data);
    return result;
}

int main(int argc, char **argv)
{
    static const FixtureExpectation fixtures[] = {
        { "tests/fixtures/DefIconsVersions/4.0/DefIcons.prefs",
          DEFICONS_PARSE_MALFORMED, 725, 0 },
        { "tests/fixtures/DefIconsVersions/4.1/DefIcons.prefs",
          DEFICONS_PARSE_MALFORMED, 2723, 0 },
        { "tests/fixtures/DefIconsVersions/Aros/deficons.prefs",
          DEFICONS_PARSE_MALFORMED, 1375, 0 },
        { "tests/fixtures/DefIconsVersions/DefIcons44/deficons.prefs",
          DEFICONS_PARSE_MALFORMED, 1175, 0 },
        { "tests/fixtures/DefIconsVersions/NewIconsV4/deficons.prefs",
          DEFICONS_PARSE_MALFORMED, 929, 0 },
        { "tests/fixtures/DefIconsVersions/OS3.2/deficons.prefs",
          DEFICONS_PARSE_OK, 0, 124 },
        { "tests/fixtures/DefIconsVersions/OS3.9/deficons.prefs",
          DEFICONS_PARSE_MALFORMED, 1201, 0 },
        { "tests/fixtures/DefIconsVersions/scalos/deficons.prefs",
          DEFICONS_PARSE_MALFORMED, 1375, 0 }
    };
    size_t index;
    int failed = 0;

    if (argc > 1)
    {
        for (index = 1; index < (size_t)argc; index++)
        {
            if (!inspect_file(argv[index]))
            {
                failed++;
            }
        }
        return failed == 0 ? 0 : 1;
    }

    for (index = 0; index < sizeof(fixtures) / sizeof(fixtures[0]); index++)
    {
        if (!verify_fixture(&fixtures[index]))
        {
            failed++;
        }
    }
    if (!test_corruptions(fixtures[5].path))
    {
        failed++;
    }
    if (failed != 0)
    {
        fprintf(stderr, "%d compatibility test(s) failed\n", failed);
        return 1;
    }
    printf("All historical format compatibility tests passed\n");
    return 0;
}
