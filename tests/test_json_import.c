#include "deficons_json_import.h"
#include "deficons_json.h"
#include "deficons_parser.h"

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

cleanup:
    deficons_json_import_free(&imported);
    deficons_free_database(database);
    free(output_bytes);
    free(database_bytes);
    free(flac_json);
    return success ? 0 : 1;
}
