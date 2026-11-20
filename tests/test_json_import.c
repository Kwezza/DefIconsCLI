#include "deficons_json_import.h"
#include "deficons_json.h"
#include "deficons_parser.h"
#include "deficons_serializer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TEST_OUTPUT_CAPACITY (32UL * 1024UL)

typedef struct MemoryWriter {
    unsigned char *data;
    size_t size;
} MemoryWriter;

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
    data = (unsigned char *)malloc(length == 0 ? 1 : (size_t)length);
    if (data == NULL)
    {
        fclose(file);
        return 0;
    }
    if (length != 0 &&
        fread(data, 1, (size_t)length, file) != (size_t)length)
    {
        free(data);
        fclose(file);
        return 0;
    }
    fclose(file);
    *data_out = data;
    *size_out = (size_t)length;
    return 1;
}

static int memory_write(void *context, const char *data, size_t size)
{
    MemoryWriter *writer = (MemoryWriter *)context;
    if (size > TEST_OUTPUT_CAPACITY - writer->size)
    {
        return 0;
    }
    memcpy(writer->data + writer->size, data, size);
    writer->size += size;
    return 1;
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

static void write_u32(unsigned char *data, unsigned long value)
{
    data[0] = (unsigned char)(value >> 24);
    data[1] = (unsigned char)(value >> 16);
    data[2] = (unsigned char)(value >> 8);
    data[3] = (unsigned char)value;
}

static int build_database(const unsigned char *record,
                          size_t record_size,
                          unsigned char **data_out,
                          size_t *size_out)
{
    size_t logical_size;
    size_t payload_size;
    size_t total_size;
    unsigned char *data;

    logical_size = record_size + 1;
    if (logical_size < record_size)
    {
        return 0;
    }
    payload_size = (logical_size + 3) & ~(size_t)3;
    total_size = 32 + payload_size + 4;
    data = (unsigned char *)malloc(total_size);
    if (data == NULL)
    {
        return 0;
    }
    memset(data, 0, total_size);
    write_u32(data, 0x000003f3UL);
    write_u32(data + 8, 1);
    write_u32(data + 20, (unsigned long)(payload_size / 4));
    write_u32(data + 24, 0x000003eaUL);
    write_u32(data + 28, (unsigned long)(payload_size / 4));
    memcpy(data + 32, record, record_size);
    write_u32(data + 32 + payload_size, 0x000003f2UL);
    *data_out = data;
    *size_out = total_size;
    return 1;
}

static int memory_contains(const MemoryWriter *writer, const char *text)
{
    size_t text_size = strlen(text);
    size_t index;

    if (text_size > writer->size)
    {
        return 0;
    }
    for (index = 0; index <= writer->size - text_size; index++)
    {
        if (memcmp(writer->data + index, text, text_size) == 0)
        {
            return 1;
        }
    }
    return 0;
}

static int test_record_roundtrip(const char *label,
                                 const unsigned char *record,
                                 size_t record_size,
                                 const char *required_json)
{
    unsigned char *source = NULL;
    unsigned char *serialized = NULL;
    size_t source_size = 0;
    size_t serialized_size = 0;
    DeficonsDatabase *database = NULL;
    DeficonsParseError parse_error;
    DeficonsJsonImportType imported;
    DeficonsJsonImportError import_error;
    DeficonsSerializeError serialize_error;
    DeficonsJsonError json_error;
    MemoryWriter writer;
    DeficonsJsonWriter json_writer;
    int result = 0;

    memset(&imported, 0, sizeof(imported));
    memset(&writer, 0, sizeof(writer));
    if (!build_database(record, record_size, &source, &source_size) ||
        deficons_parse_database(source, source_size, &database,
                                &parse_error) != DEFICONS_PARSE_OK ||
        database->type_count != 1)
    {
        fprintf(stderr, "FAIL %s structural parse\n", label);
        goto cleanup;
    }
    writer.data = (unsigned char *)malloc(TEST_OUTPUT_CAPACITY);
    writer.size = 0;
    if (writer.data == NULL)
    {
        goto cleanup;
    }
    json_writer.write = memory_write;
    json_writer.context = &writer;
    if (deficons_json_export_type(database, 0, &json_writer,
                                  &json_error) != DEFICONS_JSON_OK ||
        (required_json != NULL &&
         !memory_contains(&writer, required_json)))
    {
        fprintf(stderr, "FAIL %s JSON export\n", label);
        fwrite(writer.data, 1, writer.size, stderr);
        fputc('\n', stderr);
        goto cleanup;
    }
    if (deficons_json_import_type(writer.data, writer.size,
                                  &imported, &import_error) !=
            DEFICONS_JSON_IMPORT_OK ||
        imported.record_size != record_size ||
        memcmp(imported.record, record, record_size) != 0)
    {
        fprintf(stderr, "FAIL %s JSON import\n", label);
        fprintf(stderr, "  record sizes: expected %lu, got %lu\n",
                (unsigned long)record_size,
                (unsigned long)imported.record_size);
        goto cleanup;
    }
    deficons_json_import_free(&imported);
    if (deficons_serialize_size(database, &serialized_size,
                                &serialize_error) !=
            DEFICONS_SERIALIZE_OK ||
        (serialized = (unsigned char *)malloc(serialized_size)) == NULL ||
        deficons_serialize(database, serialized, serialized_size,
                           &serialized_size, &serialize_error) !=
            DEFICONS_SERIALIZE_OK ||
        serialized_size != source_size ||
        memcmp(serialized, source, source_size) != 0)
    {
        fprintf(stderr, "FAIL %s binary serialization\n", label);
        goto cleanup;
    }
    printf("PASS %s binary/JSON round trip (%lu record bytes)\n",
           label, (unsigned long)record_size);
    result = 1;

cleanup:
    deficons_json_import_free(&imported);
    deficons_free_database(database);
    free(serialized);
    free(source);
    free(writer.data);
    return result;
}

static int test_binary_rule_cases(void)
{
    static const unsigned char catalog[] = {
        'c','a','t','a','l','o','g',0,
        1,0,8,11,'C','T','L','G','F','V','E','R',0,0,0,0
    };
    static const unsigned char country[] = {
        'c','o','u','n','t','r','y',0,
        1,0,8,42,
        'P','R','E','F','P','R','H','D',
        0,0,0,6,0,0,0,0,0,0,'C','T','R','Y',
        0,0,1,0xf8,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        0
    };
    unsigned char maximum[1 + 3 + 128 + 1 + 10];
    unsigned char mixed[1 + 3 + 127 + 1 + 10];
    unsigned char *record;
    size_t index;
    int result = 1;

    if (!test_record_roundtrip(
            "OS4.1 catalog", catalog, sizeof(catalog),
            "\"bytesHex\": \"43544C4746564552000000\"") ||
        !test_record_roundtrip(
            "OS4.1 country", country, sizeof(country),
            "\"bytesHex\": "
            "\"50524546505248440000000600000000000043545259000001F8000000000000"
            "00000000000000000000\""))
    {
        result = 0;
    }

    record = maximum;
    memcpy(record, "maxneg", 7);
    memcpy(record + 7, "\0", 1);
    record[7] = 1;
    record[8] = 0;
    record[9] = 0;
    record[10] = 0x80;
    memset(record + 11, 0, 128);
    record[139] = 0;
    if (!test_record_roundtrip("signed -128/all NULL", record, 140, NULL))
    {
        result = 0;
    }

    record = maximum;
    memcpy(record, "maxpos", 7);
    record[7] = 1;
    record[8] = 0;
    record[9] = 0;
    record[10] = 127;
    memset(record + 11, 'A', 127);
    record[138] = 0;
    if (!test_record_roundtrip(
            "signed 127/long printable", record, 139, NULL))
    {
        result = 0;
    }

    record = mixed;
    memcpy(record, "mixed", 6);
    record[6] = 1;
    record[7] = 0;
    record[8] = 16;
    record[9] = 127;
    for (index = 0; index < 127; index++)
    {
        record[10 + index] = (unsigned char)(index + 1);
    }
    record[10] = '"';
    record[11] = '\\';
    record[12] = 0;
    record[13] = 0xff;
    record[137] = 0;
    if (!test_record_roundtrip(
            "signed 127/mixed binary", record, 138, NULL))
    {
        result = 0;
    }
    return result;
}

int main(int argc, char **argv)
{
    static const unsigned char expected_flac[] = {
        0x66, 0x6c, 0x61, 0x63, 0x00,
        0x01, 0x00, 0x00, 0x04, 0x66, 0x4c, 0x61, 0x43,
        0x07,
        0x05, 0x23, 0x3f, 0x2e, 0x66, 0x6c, 0x61, 0x63, 0x00,
        0x00
    };
    unsigned char *flac_json = NULL;
    size_t flac_size = 0;
    unsigned char *database_bytes = NULL;
    size_t database_size = 0;
    unsigned char *output_bytes = NULL;
    DeficonsDatabase *database = NULL;
    DeficonsJsonImportType imported;
    DeficonsJsonImportError import_error;
    DeficonsParseError parse_error;
    DeficonsJsonError json_error;
    int success = 1;
    size_t index;

    memset(&imported, 0, sizeof(imported));
    output_bytes = (unsigned char *)malloc(TEST_OUTPUT_CAPACITY);
    if (argc != 3 || output_bytes == NULL)
    {
        fprintf(stderr, "Usage: test_json_import FLAC_JSON SAMPLE\n");
        success = 0;
        goto cleanup;
    }
    if (!read_file(argv[1], &flac_json, &flac_size) ||
        deficons_json_import_type(flac_json, flac_size,
                                  &imported, &import_error) !=
            DEFICONS_JSON_IMPORT_OK)
    {
        fprintf(stderr, "FAIL real FLAC fixture import\n");
        success = 0;
        goto cleanup;
    }
    if (!expect(imported.record_size == sizeof(expected_flac) &&
                    memcmp(imported.record, expected_flac,
                           sizeof(expected_flac)) == 0 &&
                    strcmp(imported.type_name, "flac") == 0 &&
                    imported.has_parent &&
                    strcmp(imported.parent_name, "sound") == 0 &&
                    imported.action_count == 4,
                "real FLAC fixture reconstructs its exact binary record"))
    {
        success = 0;
    }
    deficons_json_import_free(&imported);

    if (!read_file(argv[2], &database_bytes, &database_size) ||
        deficons_parse_database(database_bytes, database_size,
                                &database, &parse_error) !=
            DEFICONS_PARSE_OK)
    {
        fprintf(stderr, "FAIL import regression fixture parse\n");
        success = 0;
        goto cleanup;
    }
    for (index = 0; index < database->type_count; index++)
    {
        MemoryWriter writer;
        DeficonsJsonWriter json_writer;
        const DeficonsRawRecord *record = &database->records[index];
        const unsigned char *expected =
            database->raw_data + database->payload_offset +
            record->payload_offset;

        writer.data = output_bytes;
        writer.size = 0;
        json_writer.write = memory_write;
        json_writer.context = &writer;
        if (deficons_json_export_type(database, index,
                                      &json_writer, &json_error) !=
                DEFICONS_JSON_OK ||
            deficons_json_import_type(writer.data, writer.size,
                                      &imported, &import_error) !=
                DEFICONS_JSON_IMPORT_OK)
        {
            fprintf(stderr, "FAIL portable import for '%s'\n",
                    database->types[index].type_name);
            success = 0;
            goto cleanup;
        }
        if (imported.record_size != record->record_size ||
            memcmp(imported.record, expected, record->record_size) != 0)
        {
            fprintf(stderr, "FAIL record mismatch for '%s'\n",
                    database->types[index].type_name);
            success = 0;
            deficons_json_import_free(&imported);
            goto cleanup;
        }
        deficons_json_import_free(&imported);
    }
    if (!expect(database->type_count == 124,
                "all archived exported type records import losslessly"))
    {
        success = 0;
    }

    if (deficons_json_import_type(NULL, 0, &imported, &import_error) !=
            DEFICONS_JSON_IMPORT_INVALID_ARGUMENT ||
        deficons_json_import_type(flac_json, flac_size, NULL,
                                  &import_error) !=
            DEFICONS_JSON_IMPORT_INVALID_ARGUMENT ||
        deficons_json_import_type(flac_json, flac_size,
                                  &imported, NULL) !=
            DEFICONS_JSON_IMPORT_OK)
    {
        fprintf(stderr, "FAIL invalid importer arguments\n");
        success = 0;
    }
    deficons_json_import_free(&imported);
    if (!expect(success, "import ownership and argument checks"))
    {
        success = 0;
    }
if (!test_binary_rule_cases())
{
    success = 0;
}

cleanup:
    deficons_json_import_free(&imported);
    deficons_free_database(database);
    free(output_bytes);
    free(database_bytes);
    free(flac_json);
    return success ? 0 : 1;
}
