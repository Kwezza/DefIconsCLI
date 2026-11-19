#include "deficons_parser.h"
#include "deficons_serializer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned char *read_file(const char *path, size_t *size_out)
{
    FILE *file;
    unsigned char *data;
    long length;

    file = fopen(path, "rb");
    if (file == NULL)
    {
        perror("open input");
        return NULL;
    }
    if (fseek(file, 0, SEEK_END) != 0 ||
        (length = ftell(file)) < 0 ||
        fseek(file, 0, SEEK_SET) != 0)
    {
        fprintf(stderr, "Cannot determine input size: %s\n", path);
        fclose(file);
        return NULL;
    }
    data = (unsigned char *)malloc((size_t)length);
    if (data == NULL && length != 0)
    {
        fprintf(stderr, "Out of memory reading %s\n", path);
        fclose(file);
        return NULL;
    }
    if ((size_t)length != fread(data, 1, (size_t)length, file))
    {
        fprintf(stderr, "Cannot read complete input: %s\n", path);
        free(data);
        fclose(file);
        return NULL;
    }
    if (fclose(file) != 0)
    {
        fprintf(stderr, "Cannot close input: %s\n", path);
        free(data);
        return NULL;
    }
    *size_out = (size_t)length;
    return data;
}

static int databases_match(const DeficonsDatabase *left,
                           const DeficonsDatabase *right)
{
    size_t index;

    if (left->type_count != right->type_count)
    {
        return 0;
    }
    for (index = 0; index < left->type_count; index++)
    {
        const DeficonsRawRecord *left_record = &left->records[index];
        const DeficonsRawRecord *right_record = &right->records[index];
        size_t left_size = left_record->record_size +
                           left_record->transition_size;
        size_t right_size = right_record->record_size +
                            right_record->transition_size;

        if (strcmp(left->types[index].type_name,
                   right->types[index].type_name) != 0 ||
            left->types[index].parent_index !=
                right->types[index].parent_index ||
            left->types[index].generation !=
                right->types[index].generation ||
            left_size != right_size ||
            memcmp(left->raw_data + left->payload_offset +
                       left_record->payload_offset,
                   right->raw_data + right->payload_offset +
                       right_record->payload_offset,
                   left_size) != 0)
        {
            return 0;
        }
    }
    return 1;
}

static int write_file(const char *path,
                      const unsigned char *data,
                      size_t size)
{
    FILE *file = fopen(path, "wb");
    if (file == NULL)
    {
        perror("open output");
        return 0;
    }
    if (fwrite(data, 1, size, file) != size)
    {
        fprintf(stderr, "Cannot write complete output: %s\n", path);
        fclose(file);
        return 0;
    }
    if (fclose(file) != 0)
    {
        fprintf(stderr, "Cannot close output: %s\n", path);
        return 0;
    }
    return 1;
}

int main(int argc, char **argv)
{
    unsigned char *input = NULL;
    unsigned char *output = NULL;
    size_t input_size = 0;
    size_t output_size = 0;
    size_t required_size = 0;
    DeficonsDatabase *database = NULL;
    DeficonsDatabase *reparsed = NULL;
    DeficonsParseError parse_error;
    DeficonsSerializeError serialize_error;
    int result = 1;

    if (argc != 3)
    {
        fprintf(stderr, "Usage: deficons_roundtrip INPUT OUTPUT\n");
        return 2;
    }
    input = read_file(argv[1], &input_size);
    if (input == NULL)
    {
        goto cleanup;
    }
    if (deficons_parse_database(input, input_size, &database,
                                &parse_error) != DEFICONS_PARSE_OK)
    {
        fprintf(stderr, "Input parse failed: %s at offset %lu\n",
                deficons_parse_status_message(parse_error.status),
                (unsigned long)parse_error.offset);
        goto cleanup;
    }
    if (deficons_serialize_size(database, &required_size,
                                &serialize_error) !=
        DEFICONS_SERIALIZE_OK)
    {
        fprintf(stderr, "Cannot size output: %s\n",
                deficons_serialize_status_message(
                    serialize_error.status));
        goto cleanup;
    }
    output = (unsigned char *)malloc(required_size);
    if (output == NULL)
    {
        fprintf(stderr, "Out of memory allocating output\n");
        goto cleanup;
    }
    if (deficons_serialize(database, output, required_size, &output_size,
                           &serialize_error) != DEFICONS_SERIALIZE_OK)
    {
        fprintf(stderr, "Serialization failed: %s\n",
                deficons_serialize_status_message(
                    serialize_error.status));
        goto cleanup;
    }
    if (deficons_parse_database(output, output_size, &reparsed,
                                &parse_error) != DEFICONS_PARSE_OK)
    {
        fprintf(stderr, "Generated output parse failed: %s at offset %lu\n",
                deficons_parse_status_message(parse_error.status),
                (unsigned long)parse_error.offset);
        goto cleanup;
    }
    if (!databases_match(database, reparsed))
    {
        fprintf(stderr, "Generated hierarchy or raw records changed\n");
        goto cleanup;
    }
    if (!write_file(argv[2], output, output_size))
    {
        goto cleanup;
    }
    printf("PASS serialized %lu types into %lu bytes\n",
           (unsigned long)database->type_count,
           (unsigned long)output_size);
    result = 0;

cleanup:
    deficons_free_database(reparsed);
    deficons_free_database(database);
    free(output);
    free(input);
    return result;
}
