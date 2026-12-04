#include "deficons_ini.h"
#include "deficons_parser.h"
#include "deficons_serializer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TEST_OUTPUT_CAPACITY (256UL * 1024UL)

typedef struct MemoryWriter {
    unsigned char *data;
    size_t size;
    size_t capacity;
    size_t limit;
} MemoryWriter;

static int read_file(const char *path,
                     unsigned char **data_out,
                     size_t *size_out)
{
    FILE *file = fopen(path, "rb");
    long length;
    unsigned char *data;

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
    if (data == NULL ||
        (length != 0 &&
         fread(data, 1, (size_t)length, file) != (size_t)length) ||
        fclose(file) != 0)
    {
        free(data);
        return 0;
    }
    *data_out = data;
    *size_out = (size_t)length;
    return 1;
}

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

static int expect(int condition, const char *label)
{
    if (!condition)
    {
        fprintf(stderr, "FAIL %s\n", label);
        return 0;
    }
    printf("PASS %s\n", label);
    return 1;
}

static int export_full(const DeficonsDatabase *database,
                       MemoryWriter *output)
{
    DeficonsIniWriter writer;
    DeficonsIniError error;

    output->size = 0;
    writer.write = memory_write;
    writer.context = output;
    return deficons_ini_export(database, &writer, &error) ==
           DEFICONS_INI_OK;
}

static int export_type(const DeficonsDatabase *database,
                       size_t index,
                       MemoryWriter *output)
{
    DeficonsIniWriter writer;
    DeficonsIniError error;

    output->size = 0;
    writer.write = memory_write;
    writer.context = output;
    return deficons_ini_export_type(database, index, &writer, &error) ==
           DEFICONS_INI_OK;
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

static int expect_invalid(const char *label,
                          const unsigned char *data,
                          size_t data_size)
{
    DeficonsImportedType imported;
    DeficonsIniError error;
    DeficonsIniStatus status;

    memset(&imported, 0, sizeof(imported));
    status = deficons_ini_import_type(data, data_size, &imported, &error);
    deficons_ini_import_free(&imported);
    return expect(status != DEFICONS_INI_OK, label);
}

static int expect_invalid_database(const char *label,
                                   const unsigned char *data,
                                   size_t data_size)
{
    DeficonsDatabase *database = NULL;
    DeficonsIniError error;
    DeficonsIniStatus status;

    status = deficons_ini_import_database(
        data, data_size, &database, &error);
    deficons_free_database(database);
    return expect(status != DEFICONS_INI_OK, label);
}

static int test_allocation_failure(const MemoryWriter *source)
{
    DeficonsImportedType imported;
    DeficonsIniError error;
    DeficonsIniStatus status;

    memset(&imported, 0, sizeof(imported));
    deficons_ini_test_fail_allocations_after(0);
    status = deficons_ini_import_type(
        source->data, source->size, &imported, &error);
    deficons_ini_test_fail_allocations_after((size_t)-1);
    deficons_ini_import_free(&imported);
    return expect(status == DEFICONS_INI_OUT_OF_MEMORY,
                  "allocation failure is reported before output");
}

static int test_crlf(const unsigned char *source, size_t source_size)
{
    unsigned char *crlf;
    size_t index;
    size_t output = 0;
    DeficonsImportedType imported;
    DeficonsIniError error;
    DeficonsIniStatus status;

    crlf = (unsigned char *)malloc(source_size * 2 + 1);
    if (crlf == NULL)
    {
        return 0;
    }
    for (index = 0; index < source_size; index++)
    {
        crlf[output++] = source[index];
        if (source[index] == '\n')
        {
            crlf[output - 1] = '\r';
            crlf[output++] = '\n';
        }
    }
    status = deficons_ini_import_type(crlf, output, &imported, &error);
    free(crlf);
    deficons_ini_import_free(&imported);
    return expect(status == DEFICONS_INI_OK, "CRLF input is accepted");
}

static int test_rule_boundaries(void)
{
    unsigned char hex128[257];
    unsigned char hex127[255];
    char definition[2048];
    size_t size;
    DeficonsImportedType imported;
    DeficonsIniError error;
    const unsigned char *actions;
    int result;

    memset(hex128, '0', sizeof(hex128) - 1);
    memset(hex127, 'A', sizeof(hex127) - 1);
    hex128[sizeof(hex128) - 1] = '\0';
    hex127[sizeof(hex127) - 1] = '\0';
    size = (size_t)sprintf(
        definition,
        "[DefIcons]\nVersion=1\nScope=Type\n"
        "\n[Type]\nName=limits\nParent=\n"
        "\n[Rules]\n"
        "Rule1=MATCH,65535,-128,%s\n"
        "Rule2=SEARCH,127,%s\n"
        "Rule3=SEARCHSKIPSPACES,-1,AB\n"
        "Rule4=FILESIZE,4294967295\n"
        "Rule5=NAMEPATTERN,\"a,b\\x00ignored\"\n"
        "Rule6=PROTECTION,4294967295,0\n"
        "Rule7=ISASCII\n"
        "Rule8=MACROCLASS\n"
        "Rule9=END\n",
        hex128, hex127);
    memset(&imported, 0, sizeof(imported));
    result = deficons_ini_import_type(
        (const unsigned char *)definition, size,
        &imported, &error) == DEFICONS_INI_VALIDATION;
    result = expect(result,
                    "embedded NUL in filename pattern is rejected");
    deficons_ini_import_free(&imported);
    size = (size_t)sprintf(
        definition,
        "[DefIcons]\nVersion=1\nScope=Type\n"
        "\n[Type]\nName=limits\nParent=\n"
        "\n[Rules]\n"
        "Rule1=MATCH,65535,-128,%s\n"
        "Rule2=SEARCH,127,%s\n"
        "Rule3=SEARCHSKIPSPACES,-1,AB\n"
        "Rule4=FILESIZE,4294967295\n"
        "Rule5=NAMEPATTERN,\"a,b\"\n"
        "Rule6=PROTECTION,4294967295,0\n"
        "Rule7=ISASCII\n"
        "Rule8=MACROCLASS\n"
        "Rule9=END\n",
        hex128, hex127);
    result &= deficons_ini_import_type(
        (const unsigned char *)definition, size,
        &imported, &error) == DEFICONS_INI_OK;
    actions = imported.record + 7;
    result &= expect(
        result &&
        imported.action_count == 9 &&
        actions[0] == 1 && actions[1] == 255 && actions[2] == 255 &&
        actions[3] == 128 &&
        actions[132] == 2 && actions[133] == 127 &&
        actions[134] == 170 && actions[260] == 170,
        "numeric and signed operand boundaries are lossless");
    deficons_ini_import_free(&imported);
    return result;
}

int main(int argc, char **argv)
{
    unsigned char *source = NULL;
    size_t source_size = 0;
    DeficonsDatabase *database = NULL;
    DeficonsDatabase *serialized_database = NULL;
    DeficonsParseError parse_error;
    DeficonsSerializeError serialize_error;
    unsigned char *serialized = NULL;
    size_t serialized_size = 0;
    MemoryWriter full;
    MemoryWriter repeated;
    MemoryWriter targeted;
    MemoryWriter roundtrip;
    DeficonsIniWriter failing_writer;
    DeficonsIniError ini_error;
    DeficonsImportedType imported;
    DeficonsDatabase *imported_full = NULL;
    int success = 1;
    size_t index;

    memset(&full, 0, sizeof(full));
    memset(&repeated, 0, sizeof(repeated));
    memset(&targeted, 0, sizeof(targeted));
    memset(&roundtrip, 0, sizeof(roundtrip));
    memset(&imported, 0, sizeof(imported));
    full.capacity = repeated.capacity = targeted.capacity =
        roundtrip.capacity = TEST_OUTPUT_CAPACITY;
    full.data = (unsigned char *)malloc(TEST_OUTPUT_CAPACITY);
    repeated.data = (unsigned char *)malloc(TEST_OUTPUT_CAPACITY);
    targeted.data = (unsigned char *)malloc(TEST_OUTPUT_CAPACITY);
    roundtrip.data = (unsigned char *)malloc(TEST_OUTPUT_CAPACITY);
    if (argc != 2 || full.data == NULL || repeated.data == NULL ||
        targeted.data == NULL || roundtrip.data == NULL)
    {
        fprintf(stderr, "Usage: test_ini SAMPLE\n");
        success = 0;
        goto cleanup;
    }
    if (!read_file(argv[1], &source, &source_size) ||
        deficons_parse_database(source, source_size, &database,
                                &parse_error) != DEFICONS_PARSE_OK)
    {
        fprintf(stderr, "FAIL fixture parse\n");
        success = 0;
        goto cleanup;
    }
    if (!expect(database->type_count == 124,
                "sample INI database contains 124 types") ||
        !expect(export_full(database, &full) &&
                    export_full(database, &repeated) &&
                    full.size == repeated.size &&
                    memcmp(full.data, repeated.data, full.size) == 0,
                "full INI export is deterministic") ||
        !expect(contains(&full, "Scope=Database\n") &&
                    contains(&full, "TypeCount=124\n") &&
                    contains(&full, "Index=124\n") &&
                    !contains(&full, "binaryOffset"),
                "full INI export is ordered and source-independent"))
    {
        success = 0;
    }
    if (success)
    {
        DeficonsIniStatus full_status = deficons_ini_import_database(
            full.data, full.size, &imported_full, &ini_error);
        if (!expect(full_status == DEFICONS_INI_OK,
                    "database-scope INI imports to a production database") ||
            !expect(imported_full != NULL &&
                        export_full(imported_full, &roundtrip) &&
                        roundtrip.size == full.size &&
                        memcmp(roundtrip.data, full.data, full.size) == 0,
                    "database-scope INI round-trips deterministically"))
        {
            success = 0;
        }
    }
    for (index = 0; index < database->type_count; index++)
    {
        const DeficonsRawRecord *record = &database->records[index];
        const unsigned char *record_data =
            database->raw_data + database->payload_offset +
            record->payload_offset;
        const DeficonType *type = &database->types[index];

        if (!export_type(database, index, &targeted) ||
            deficons_ini_import_type(targeted.data, targeted.size,
                                     &imported, &ini_error) !=
                DEFICONS_INI_OK)
        {
            fprintf(stderr, "FAIL INI round trip for '%s'\n",
                    type->type_name);
            success = 0;
            goto cleanup;
        }
        if (imported.record_size != record->record_size ||
            memcmp(imported.record, record_data,
                   record->record_size) != 0 ||
            strcmp(imported.type_name, type->type_name) != 0 ||
            imported.has_parent != (type->parent_index >= 0) ||
            (imported.has_parent &&
             strcmp(imported.parent_name,
                    database->types[type->parent_index].type_name) != 0))
        {
            fprintf(stderr, "FAIL exact record for '%s'\n",
                    type->type_name);
            success = 0;
            goto cleanup;
        }
        deficons_ini_import_free(&imported);
    }
    if (!expect(success, "all 124 recognition records round-trip byte-for-byte"))
    {
        goto cleanup;
    }

    if (!export_type(database, 0, &targeted))
    {
        success = 0;
        goto cleanup;
    }
    if (!test_crlf(targeted.data, targeted.size))
    {
        success = 0;
    }
    if (!expect(contains(&targeted, "[DefIcons]\nVersion=1\nScope=Type") &&
                    contains(&targeted, "\n[Type]\nName=") &&
                    contains(&targeted, "\n[Rules]\nRule1=END\n"),
                "portable INI has a single importable definition"))
    {
        success = 0;
    }
    if (!test_rule_boundaries())
    {
        success = 0;
    }
    if (!test_allocation_failure(&targeted))
    {
        success = 0;
    }

    {
        static const char *invalid[] = {
            "",
            "[DefIcons]\n",
            "[DefIcons]\nVersion=2\nScope=Type\n",
            "[DefIcons]\nVersion=1\nVersion=1\nScope=Type\n",
            "[DefIcons]\nVersion=1\nScope=Type\n[Type]\nName=x\n"
            "Parent=\n[Rules]\nRule2=END\n",
            "[DefIcons]\nVersion=1\nScope=Type\n[Type]\nName=x\n"
            "Parent=\n[Rules]\nRule1=MATCH,0,1,0\nRule2=END\n",
            "[DefIcons]\nVersion=1\nScope=Type\n[Type]\nName=x\n"
            "Parent=\n[Rules]\nRule1=MATCH,0,2,41\nRule2=END\n",
            "[DefIcons]\nVersion=1\nScope=Type\n[Type]\nName=x\n"
            "Parent=\n[Rules]\nRule1=UNKNOWN\nRule2=END\n",
            "[DefIcons]\nVersion=1\nScope=Type\n[Type]\nName=x\n"
            "Parent=\n[Rules]\nRule1=OR\nRule2=END\n",
            "[DefIcons]\nVersion=1\nScope=Type\n[Type]\nName=x\n"
            "Parent=\n[Rules]\nRule1=OR,1\n",
            "[DefIcons]\nVersion=1\nScope=Type\n[Type]\nName=x\n"
            "Parent=\n[Rules]\nRule1=ISASCII\nRule2=OR\nRule3=END\n",
            "[DefIcons]\nVersion=1\nScope=Type\n[Type]\nName=x\n"
            "Parent=\n[Rules]\nRule1=ISASCII\n",
            "[DefIcons]\nVersion=1\nScope=Type\n[Type]\nName=x\n"
            "Parent=\n[Rules]\nRule1=END\nRule2=END\n",
            "[DefIcons]\nVersion=1\nScope=Type\n[Type]\nName=x\n"
            "Parent=\n[Rules]\nRule1=MATCH,65536,1,00\nRule2=END\n",
            "[DefIcons]\nVersion=1\nScope=Type\n[Type]\nName=x\n"
            "Parent=\n[Rules]\nRule1=SEARCH,129,00\nRule2=END\n",
            "[DefIcons]\nVersion=1\nScope=Type\n[Type]\nName=x\n"
            "Parent=\n[Rules]\nRule1=FILESIZE,4294967296\nRule2=END\n",
            "[DefIcons]\nVersion=1\nScope=Type\n[Type]\nName=\n"
            "Parent=\n[Rules]\nRule1=END\n",
            "[DefIcons]\nVersion=1\nScope=Type\n[Type]\nName=x\n"
            "Parent=\nParent=\n[Rules]\nRule1=END\n",
            "[DefIcons]\nVersion=1\nScope=Type\n[Type]\nName=x\n"
            "Parent=\nUnknown=value\n[Rules]\nRule1=END\n",
            "[DefIcons]\nVersion=1\nScope=Type\n[Type]\nName=x\n"
            "Parent=\n[Rules]\nRule1=END\nUnexpected=value\n",
            "[DefIcons]\nVersion=1\nScope=Type\n[Type]\nName=\"x\"\n"
            "Parent=\n[Rules]\nRule1=END\n"
        };
        const char *labels[] = {
            "empty input is rejected", "incomplete header is rejected",
            "unsupported version is rejected",
            "duplicate version is rejected", "rule numbering is strict",
            "odd hexadecimal input is rejected", "length mismatch is rejected",
            "unknown opcode is rejected", "leading OR is rejected",
            "unexpected operands are rejected", "trailing OR is rejected",
            "missing END is rejected", "content after END is rejected",
            "MATCH offset overflow is rejected",
            "signed length overflow is rejected",
            "u32 overflow is rejected", "empty names are rejected",
            "duplicate parent is rejected", "unknown type property is rejected",
            "unexpected property is rejected", "quoted name is accepted"
        };
        size_t item;

        for (item = 0; item < sizeof(invalid) / sizeof(invalid[0]);
             item++)
        {
            int valid = item == sizeof(invalid) / sizeof(invalid[0]) - 1;
            if (valid)
            {
                DeficonsImportedType value;
                DeficonsIniError error;
                int accepted = deficons_ini_import_type(
                    (const unsigned char *)invalid[item],
                    strlen(invalid[item]), &value, &error) ==
                    DEFICONS_INI_OK;
                deficons_ini_import_free(&value);
                if (!expect(accepted, labels[item]))
                {
                    success = 0;
                }
            }
            else if (!expect_invalid(
                         labels[item], (const unsigned char *)invalid[item],
                         strlen(invalid[item])))
            {
                success = 0;
            }
        }
    }
    {
        static const char *invalid_database[] = {
            "[DefIcons]\nVersion=1\nScope=Database\nTypeCount=1\n"
            "\n[Type]\nIndex=2\nName=root\nParent=\n"
            "\n[Rules]\nRule1=END\n",
            "[DefIcons]\nVersion=1\nScope=Database\nTypeCount=2\n"
            "\n[Type]\nIndex=1\nName=dup\nParent=\n"
            "\n[Rules]\nRule1=END\n"
            "\n[Type]\nIndex=2\nName=dup\nParent=\n"
            "\n[Rules]\nRule1=END\n",
            "[DefIcons]\nVersion=1\nScope=Database\nTypeCount=1\n"
            "\n[Type]\nIndex=1\nName=child\nParent=missing\n"
            "\n[Rules]\nRule1=END\n",
            "[DefIcons]\nVersion=1\nScope=Database\nTypeCount=2\n"
            "\n[Type]\nIndex=1\nName=child\nParent=parent\n"
            "\n[Rules]\nRule1=END\n"
            "\n[Type]\nIndex=2\nName=parent\nParent=\n"
            "\n[Rules]\nRule1=END\n"
        };
        const char *labels[] = {
            "database scope requires contiguous indexes",
            "database scope rejects duplicate type names",
            "database scope rejects missing parents",
            "database scope rejects parent ordering violations"
        };
        size_t item;

        for (item = 0;
             item < sizeof(invalid_database) / sizeof(invalid_database[0]);
             item++)
        {
            if (!expect_invalid_database(
                    labels[item],
                    (const unsigned char *)invalid_database[item],
                    strlen(invalid_database[item])))
            {
                success = 0;
            }
        }
    }

    if (deficons_serialize_size(database, &serialized_size,
                                &serialize_error) ==
            DEFICONS_SERIALIZE_OK)
    {
        serialized = (unsigned char *)malloc(serialized_size);
    }
    if (serialized == NULL ||
        deficons_serialize(database, serialized, serialized_size,
                           &serialized_size, &serialize_error) !=
            DEFICONS_SERIALIZE_OK ||
        deficons_parse_database(serialized, serialized_size,
                                &serialized_database, &parse_error) !=
            DEFICONS_PARSE_OK ||
        !export_full(serialized_database, &roundtrip) ||
        !expect(roundtrip.size == full.size &&
                    memcmp(roundtrip.data, full.data, full.size) == 0,
                "serializer round trip preserves INI output"))
    {
        success = 0;
        goto cleanup;
    }

    failing_writer.write = memory_write;
    failing_writer.context = &targeted;
    targeted.limit = 8;
    targeted.size = 0;
    if (!expect(deficons_ini_export_type(
                    database, 1, &failing_writer, &ini_error) ==
                    DEFICONS_INI_OUTPUT_ERROR,
                "INI export reports output failures"))
    {
        success = 0;
    }
    if (!expect(deficons_ini_export_type(
                    database, database->type_count,
                    &failing_writer, &ini_error) ==
                    DEFICONS_INI_INVALID_ARGUMENT,
                "invalid targeted type indexes are rejected"))
    {
        success = 0;
    }

cleanup:
    deficons_ini_import_free(&imported);
    deficons_free_database(imported_full);
    deficons_free_database(serialized_database);
    deficons_free_database(database);
    free(serialized);
    free(source);
    free(full.data);
    free(repeated.data);
    free(targeted.data);
    free(roundtrip.data);
    return success ? 0 : 1;
}
