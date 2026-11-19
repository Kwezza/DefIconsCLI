#include "deficons_json.h"
#include "deficons_parser.h"
#include "deficons_serializer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TEST_OUTPUT_CAPACITY (256UL * 1024UL)

typedef struct MemoryWriter {
    char *data;
    size_t size;
    size_t capacity;
    size_t limit;
} MemoryWriter;

static int memory_write(void *context, const char *data, size_t size)
{
    MemoryWriter *writer = (MemoryWriter *)context;
    size_t limit = writer->limit == 0 ? writer->capacity : writer->limit;

    if (size > limit - writer->size)
    {
        return 0;
    }
    memcpy(writer->data + writer->size, data, size);
    writer->size += size;
    return 1;
}

static int read_file(const char *path,
                     unsigned char **data_out,
                     size_t *size_out)
{
    FILE *file = fopen(path, "rb");
    long length;
    unsigned char *data;

    *data_out = NULL;
    *size_out = 0;
    if (file == NULL ||
        fseek(file, 0, SEEK_END) != 0 ||
        (length = ftell(file)) < 0 ||
        fseek(file, 0, SEEK_SET) != 0)
    {
        if (file != NULL)
        {
            fclose(file);
        }
        return 0;
    }
    data = (unsigned char *)malloc((size_t)length);
    if (data == NULL)
    {
        fclose(file);
        return 0;
    }
    if (fread(data, 1, (size_t)length, file) != (size_t)length ||
        fclose(file) != 0)
    {
        free(data);
        return 0;
    }
    *data_out = data;
    *size_out = (size_t)length;
    return 1;
}

static int export_memory(const DeficonsDatabase *database,
                         MemoryWriter *output)
{
    DeficonsJsonWriter writer;
    DeficonsJsonError error;

    writer.write = memory_write;
    writer.context = output;
    return deficons_json_export(database, &writer, &error) ==
           DEFICONS_JSON_OK;
}

static int export_type_memory(const DeficonsDatabase *database,
                              size_t type_index,
                              MemoryWriter *output)
{
    DeficonsJsonWriter writer;
    DeficonsJsonError error;

    writer.write = memory_write;
    writer.context = output;
    return deficons_json_export_type(database, type_index, &writer, &error) ==
           DEFICONS_JSON_OK;
}

static int contains(const MemoryWriter *output, const char *text)
{
    size_t text_size = strlen(text);
    size_t index;

    if (text_size > output->size)
    {
        return 0;
    }
    for (index = 0; index <= output->size - text_size; index++)
    {
        if (memcmp(output->data + index, text, text_size) == 0)
        {
            return 1;
        }
    }
    return 0;
}

static int expect(int condition, const char *message)
{
    if (!condition)
    {
        fprintf(stderr, "FAIL %s\n", message);
        return 0;
    }
    printf("PASS %s\n", message);
    return 1;
}

int main(int argc, char **argv)
{
    unsigned char *source = NULL;
    size_t source_size = 0;
    unsigned char *serialized = NULL;
    size_t serialized_size = 0;
    DeficonsDatabase *database = NULL;
    DeficonsDatabase *roundtrip_database = NULL;
    DeficonsParseError parse_error;
    DeficonsSerializeError serialize_error;
    DeficonsSerializeStatus serialize_status;
    MemoryWriter first;
    MemoryWriter second;
    MemoryWriter roundtrip_output;
    MemoryWriter targeted_output;
    MemoryWriter roundtrip_targeted_output;
    DeficonsJsonWriter failing_writer;
    DeficonsJsonError json_error;
    int success = 1;
    unsigned long cookie;

    first.data = (char *)malloc(TEST_OUTPUT_CAPACITY);
    second.data = (char *)malloc(TEST_OUTPUT_CAPACITY);
    roundtrip_output.data = (char *)malloc(TEST_OUTPUT_CAPACITY);
    targeted_output.data = (char *)malloc(TEST_OUTPUT_CAPACITY);
    roundtrip_targeted_output.data = (char *)malloc(TEST_OUTPUT_CAPACITY);
    if (argc != 2 || first.data == NULL || second.data == NULL ||
        roundtrip_output.data == NULL || targeted_output.data == NULL ||
        roundtrip_targeted_output.data == NULL)
    {
        fprintf(stderr, "Usage: test_json SAMPLE\n");
        success = 0;
        goto cleanup;
    }
    first.size = 0;
    first.capacity = TEST_OUTPUT_CAPACITY;
    first.limit = 0;
    second.size = 0;
    second.capacity = TEST_OUTPUT_CAPACITY;
    second.limit = 0;
    roundtrip_output.size = 0;
    roundtrip_output.capacity = TEST_OUTPUT_CAPACITY;
    roundtrip_output.limit = 0;
    targeted_output.size = 0;
    targeted_output.capacity = TEST_OUTPUT_CAPACITY;
    targeted_output.limit = 0;
    roundtrip_targeted_output.size = 0;
    roundtrip_targeted_output.capacity = TEST_OUTPUT_CAPACITY;
    roundtrip_targeted_output.limit = 0;

    if (!read_file(argv[1], &source, &source_size) ||
        deficons_parse_database(source, source_size, &database,
                                &parse_error) != DEFICONS_PARSE_OK)
    {
        fprintf(stderr, "Cannot parse JSON test fixture.\n");
        success = 0;
        goto cleanup;
    }
    if (!expect(database->type_count == 124,
                "sample JSON type count is 124"))
    {
        success = 0;
        goto cleanup;
    }
    if (!export_memory(database, &first) ||
        !export_memory(database, &second))
    {
        fprintf(stderr, "FAIL sample JSON export\n");
        success = 0;
        goto cleanup;
    }
    if (!expect(first.size == second.size &&
                    memcmp(first.data, second.data, first.size) == 0,
                "JSON output is deterministic"))
    {
        success = 0;
    }
    if (!expect(contains(&first,
                         "\"rawOperandsHex\": \"000002FFFB\"") &&
                    contains(&first,
                             "\"pattern\": \"#?.mp3\"") &&
                    contains(&first,
                             "\"action\": \"END\"") &&
                    contains(&first,
                             "\"hunkType\": \"HUNK_DATA\""),
                "JSON preserves MP3 actions and database metadata"))
    {
        success = 0;
    }
    if (!export_type_memory(database, 1, &targeted_output) ||
        !expect(contains(&targeted_output, "\"format\": \"DefIconsType\"") &&
                    contains(&targeted_output, "\"name\": \"sound\"") &&
                    contains(&targeted_output, "\"action\": \"MACROCLASS\"") &&
                    contains(&targeted_output, "\"action\": \"END\"") &&
                    !contains(&targeted_output, "binaryOffset") &&
                    !contains(&targeted_output, "parentIndex") &&
                    !contains(&targeted_output, "rawRecordHex"),
                "portable JSON excludes source-specific fields"))
    {
        success = 0;
    }

    serialize_status = deficons_serialize_size(
        database, &serialized_size, &serialize_error);
    serialized = (unsigned char *)malloc(serialized_size);
    if (serialize_status != DEFICONS_SERIALIZE_OK ||
        serialized == NULL ||
        deficons_serialize(database, serialized, serialized_size,
                           &serialized_size, &serialize_error) !=
            DEFICONS_SERIALIZE_OK ||
        deficons_parse_database(serialized, serialized_size,
                                &roundtrip_database, &parse_error) !=
            DEFICONS_PARSE_OK ||
        !export_memory(roundtrip_database, &roundtrip_output) ||
        !export_type_memory(roundtrip_database, 1,
                            &roundtrip_targeted_output))
    {
        fprintf(stderr, "FAIL serializer round-trip JSON export\n");
        success = 0;
        goto cleanup;
    }
    if (!expect(first.size == roundtrip_output.size &&
                    memcmp(first.data, roundtrip_output.data,
                           first.size) == 0,
                "original and serialized databases export identically"))
    {
        success = 0;
    }
    if (!expect(targeted_output.size == roundtrip_targeted_output.size &&
                    memcmp(targeted_output.data,
                           roundtrip_targeted_output.data,
                           targeted_output.size) == 0,
                "targeted exports survive serializer round trips"))
    {
        success = 0;
    }

    failing_writer.write = memory_write;
    failing_writer.context = &first;
    first.limit = 8;
    first.size = 0;
    if (!expect(deficons_json_export(database, &failing_writer,
                                    &json_error) ==
                    DEFICONS_JSON_OUTPUT_ERROR &&
                    json_error.status == DEFICONS_JSON_OUTPUT_ERROR,
                "JSON output failures are reported"))
    {
        success = 0;
    }
    targeted_output.limit = 8;
    targeted_output.size = 0;
    failing_writer.context = &targeted_output;
    if (!expect(deficons_json_export_type(
                    database, 1, &failing_writer, &json_error) ==
                    DEFICONS_JSON_OUTPUT_ERROR,
                "targeted JSON output failures are reported"))
    {
        success = 0;
    }
    if (!expect(deficons_json_export_type(
                    database, database->type_count,
                    &failing_writer, &json_error) ==
                    DEFICONS_JSON_INVALID_ARGUMENT,
                "invalid targeted JSON type indexes are rejected"))
    {
        success = 0;
    }
    cookie = database->validation_cookie;
    database->validation_cookie = 0;
    if (!expect(deficons_json_export(database, &failing_writer,
                                    &json_error) ==
                    DEFICONS_JSON_INVALID_DATABASE,
                "unexpected database state is rejected"))
    {
        success = 0;
    }
    database->validation_cookie = cookie;

cleanup:
    deficons_free_database(roundtrip_database);
    deficons_free_database(database);
    free(serialized);
    free(source);
    free(first.data);
    free(second.data);
    free(roundtrip_output.data);
    free(roundtrip_targeted_output.data);
    free(targeted_output.data);
    return success ? 0 : 1;
}
