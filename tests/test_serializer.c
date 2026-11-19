#include "deficons_parser.h"
#include "deficons_serializer.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TEST_BUFFER_SIZE 32768
#define SHA256_BLOCK_SIZE 64

typedef struct TestBuffer {
    unsigned char bytes[TEST_BUFFER_SIZE];
    size_t size;
} TestBuffer;

typedef struct Sha256 {
    unsigned char block[SHA256_BLOCK_SIZE];
    unsigned long state[8];
    unsigned long long bit_count;
    size_t block_size;
} Sha256;

static const unsigned long sha256_constants[64] = {
    0x428a2f98UL, 0x71374491UL, 0xb5c0fbcfUL, 0xe9b5dba5UL,
    0x3956c25bUL, 0x59f111f1UL, 0x923f82a4UL, 0xab1c5ed5UL,
    0xd807aa98UL, 0x12835b01UL, 0x243185beUL, 0x550c7dc3UL,
    0x72be5d74UL, 0x80deb1feUL, 0x9bdc06a7UL, 0xc19bf174UL,
    0xe49b69c1UL, 0xefbe4786UL, 0x0fc19dc6UL, 0x240ca1ccUL,
    0x2de92c6fUL, 0x4a7484aaUL, 0x5cb0a9dcUL, 0x76f988daUL,
    0x983e5152UL, 0xa831c66dUL, 0xb00327c8UL, 0xbf597fc7UL,
    0xc6e00bf3UL, 0xd5a79147UL, 0x06ca6351UL, 0x14292967UL,
    0x27b70a85UL, 0x2e1b2138UL, 0x4d2c6dfcUL, 0x53380d13UL,
    0x650a7354UL, 0x766a0abbUL, 0x81c2c92eUL, 0x92722c85UL,
    0xa2bfe8a1UL, 0xa81a664bUL, 0xc24b8b70UL, 0xc76c51a3UL,
    0xd192e819UL, 0xd6990624UL, 0xf40e3585UL, 0x106aa070UL,
    0x19a4c116UL, 0x1e376c08UL, 0x2748774cUL, 0x34b0bcb5UL,
    0x391c0cb3UL, 0x4ed8aa4aUL, 0x5b9cca4fUL, 0x682e6ff3UL,
    0x748f82eeUL, 0x78a5636fUL, 0x84c87814UL, 0x8cc70208UL,
    0x90befffaUL, 0xa4506cebUL, 0xbef9a3f7UL, 0xc67178f2UL
};

static unsigned long rotate_right(unsigned long value, unsigned int count)
{
    return (value >> count) | (value << (32U - count));
}

static void sha256_transform(Sha256 *sha, const unsigned char *block)
{
    unsigned long words[64];
    unsigned long a;
    unsigned long b;
    unsigned long c;
    unsigned long d;
    unsigned long e;
    unsigned long f;
    unsigned long g;
    unsigned long h;
    size_t index;

    for (index = 0; index < 16; index++)
    {
        size_t offset = index * 4;
        words[index] = ((unsigned long)block[offset] << 24) |
                       ((unsigned long)block[offset + 1] << 16) |
                       ((unsigned long)block[offset + 2] << 8) |
                       (unsigned long)block[offset + 3];
    }
    for (index = 16; index < 64; index++)
    {
        unsigned long x = words[index - 15];
        unsigned long y = words[index - 2];
        unsigned long s0 = rotate_right(x, 7) ^ rotate_right(x, 18) ^
                           (x >> 3);
        unsigned long s1 = rotate_right(y, 17) ^ rotate_right(y, 19) ^
                           (y >> 10);
        words[index] = words[index - 16] + s0 + words[index - 7] + s1;
    }

    a = sha->state[0];
    b = sha->state[1];
    c = sha->state[2];
    d = sha->state[3];
    e = sha->state[4];
    f = sha->state[5];
    g = sha->state[6];
    h = sha->state[7];
    for (index = 0; index < 64; index++)
    {
        unsigned long sum1 = rotate_right(e, 6) ^ rotate_right(e, 11) ^
                             rotate_right(e, 25);
        unsigned long choose = (e & f) ^ ((~e) & g);
        unsigned long temp1 = h + sum1 + choose +
                              sha256_constants[index] + words[index];
        unsigned long sum0 = rotate_right(a, 2) ^ rotate_right(a, 13) ^
                             rotate_right(a, 22);
        unsigned long majority = (a & b) ^ (a & c) ^ (b & c);
        unsigned long temp2 = sum0 + majority;
        h = g;
        g = f;
        f = e;
        e = d + temp1;
        d = c;
        c = b;
        b = a;
        a = temp1 + temp2;
    }
    sha->state[0] += a;
    sha->state[1] += b;
    sha->state[2] += c;
    sha->state[3] += d;
    sha->state[4] += e;
    sha->state[5] += f;
    sha->state[6] += g;
    sha->state[7] += h;
}

static void sha256_init(Sha256 *sha)
{
    static const unsigned long initial[8] = {
        0x6a09e667UL, 0xbb67ae85UL, 0x3c6ef372UL, 0xa54ff53aUL,
        0x510e527fUL, 0x9b05688cUL, 0x1f83d9abUL, 0x5be0cd19UL
    };
    memcpy(sha->state, initial, sizeof(initial));
    sha->bit_count = 0;
    sha->block_size = 0;
}

static void sha256_update(Sha256 *sha,
                          const unsigned char *data,
                          size_t size)
{
    size_t index;
    for (index = 0; index < size; index++)
    {
        sha->block[sha->block_size++] = data[index];
        if (sha->block_size == SHA256_BLOCK_SIZE)
        {
            sha256_transform(sha, sha->block);
            sha->block_size = 0;
            sha->bit_count += 512;
        }
    }
}

static void sha256_final(Sha256 *sha, unsigned char digest[32])
{
    unsigned long long bit_count =
        sha->bit_count + (unsigned long long)sha->block_size * 8ULL;
    size_t index;

    sha->block[sha->block_size++] = 0x80;
    if (sha->block_size > 56)
    {
        while (sha->block_size < 64)
        {
            sha->block[sha->block_size++] = 0;
        }
        sha256_transform(sha, sha->block);
        sha->block_size = 0;
    }
    while (sha->block_size < 56)
    {
        sha->block[sha->block_size++] = 0;
    }
    for (index = 0; index < 8; index++)
    {
        sha->block[63 - index] = (unsigned char)(bit_count >> (index * 8));
    }
    sha256_transform(sha, sha->block);
    for (index = 0; index < 8; index++)
    {
        digest[index * 4] = (unsigned char)(sha->state[index] >> 24);
        digest[index * 4 + 1] = (unsigned char)(sha->state[index] >> 16);
        digest[index * 4 + 2] = (unsigned char)(sha->state[index] >> 8);
        digest[index * 4 + 3] = (unsigned char)sha->state[index];
    }
}

static void sha256(const unsigned char *data,
                   size_t size,
                   unsigned char digest[32])
{
    Sha256 sha;
    sha256_init(&sha);
    sha256_update(&sha, data, size);
    sha256_final(&sha, digest);
}

static int append_byte(TestBuffer *buffer, unsigned char value)
{
    if (buffer->size >= sizeof(buffer->bytes))
    {
        return 0;
    }
    buffer->bytes[buffer->size++] = value;
    return 1;
}

static int append_bytes(TestBuffer *buffer,
                        const unsigned char *bytes,
                        size_t size)
{
    size_t index;
    for (index = 0; index < size; index++)
    {
        if (!append_byte(buffer, bytes[index]))
        {
            return 0;
        }
    }
    return 1;
}

static int append_u32(TestBuffer *buffer, unsigned long value)
{
    return append_byte(buffer, (unsigned char)(value >> 24)) &&
           append_byte(buffer, (unsigned char)(value >> 16)) &&
           append_byte(buffer, (unsigned char)(value >> 8)) &&
           append_byte(buffer, (unsigned char)value);
}

static int append_string(TestBuffer *buffer, const char *text)
{
    return append_bytes(buffer, (const unsigned char *)text,
                        strlen(text)) &&
           append_byte(buffer, 0);
}

static int append_type(TestBuffer *payload,
                       const char *name,
                       const unsigned char *actions,
                       size_t actions_size,
                       const unsigned char *transitions,
                       size_t transitions_size)
{
    return append_string(payload, name) &&
           append_bytes(payload, actions, actions_size) &&
           append_bytes(payload, transitions, transitions_size);
}

static int wrap_hunk(const TestBuffer *payload, TestBuffer *database)
{
    size_t padded_size = (payload->size + 3) & ~(size_t)3;
    size_t words = padded_size / 4;
    size_t index;

    database->size = 0;
    if (!append_u32(database, 0x3f3) || !append_u32(database, 0) ||
        !append_u32(database, 1) || !append_u32(database, 0) ||
        !append_u32(database, 0) ||
        !append_u32(database, (unsigned long)words) ||
        !append_u32(database, 0x3ea) ||
        !append_u32(database, (unsigned long)words) ||
        !append_bytes(database, payload->bytes, payload->size))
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

static int read_file(const char *path,
                     unsigned char **data_out,
                     size_t *size_out)
{
    FILE *file = fopen(path, "rb");
    unsigned char *data;
    size_t size;

    if (file == NULL)
    {
        return 0;
    }
    data = (unsigned char *)malloc(DEFICONS_MAX_DATABASE_SIZE + 1UL);
    if (data == NULL)
    {
        fclose(file);
        return 0;
    }
    size = fread(data, 1, DEFICONS_MAX_DATABASE_SIZE + 1UL, file);
    if (ferror(file) || !feof(file) ||
        size > DEFICONS_MAX_DATABASE_SIZE)
    {
        free(data);
        fclose(file);
        return 0;
    }
    fclose(file);
    *data_out = data;
    *size_out = size;
    return 1;
}

static int bytes_equal(const unsigned char *expected,
                       const unsigned char *actual,
                       size_t expected_size,
                       size_t actual_size)
{
    size_t index;
    size_t common = expected_size < actual_size
                        ? expected_size
                        : actual_size;
    if (expected_size != actual_size)
    {
        fprintf(stderr,
                "FAIL byte comparison: expected %lu bytes, got %lu bytes\n",
                (unsigned long)expected_size,
                (unsigned long)actual_size);
    }
    for (index = 0; index < common; index++)
    {
        if (expected[index] != actual[index])
        {
            fprintf(stderr,
                    "FAIL byte comparison at %lu: expected %02X, got %02X\n",
                    (unsigned long)index,
                    (unsigned int)expected[index],
                    (unsigned int)actual[index]);
            return 0;
        }
    }
    return expected_size == actual_size;
}

static int databases_equal(const DeficonsDatabase *left,
                           const DeficonsDatabase *right)
{
    size_t index;
    if (left->type_count != right->type_count)
    {
        fprintf(stderr, "FAIL type count changed: %lu != %lu\n",
                (unsigned long)left->type_count,
                (unsigned long)right->type_count);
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
            fprintf(stderr, "FAIL type/action changed at type %lu\n",
                    (unsigned long)index);
            return 0;
        }
    }
    return 1;
}

static int roundtrip_bytes(const unsigned char *data,
                           size_t size,
                           size_t expected_types,
                           const char *label)
{
    DeficonsDatabase *original = NULL;
    DeficonsDatabase *generated = NULL;
    DeficonsParseError parse_error;
    DeficonsSerializeError serialize_error;
    DeficonsParseStatus parse_status;
    DeficonsSerializeStatus serialize_status;
    unsigned char *output = NULL;
    size_t required_size = 0;
    size_t output_size = 0;
    int result = 0;

    parse_status = deficons_parse_database(
        data, size, &original, &parse_error);
    if (parse_status != DEFICONS_PARSE_OK)
    {
        fprintf(stderr, "FAIL %s parse: %s at %lu\n", label,
                deficons_parse_status_message(parse_status),
                (unsigned long)parse_error.offset);
        goto cleanup;
    }
    if (original->type_count != expected_types)
    {
        fprintf(stderr, "FAIL %s type count: %lu\n", label,
                (unsigned long)original->type_count);
        goto cleanup;
    }

    serialize_status = deficons_serialize_size(
        original, &required_size, &serialize_error);
    if (serialize_status != DEFICONS_SERIALIZE_OK ||
        required_size != size)
    {
        fprintf(stderr, "FAIL %s size: %s expected %lu got %lu\n",
                label,
                deficons_serialize_status_message(serialize_status),
                (unsigned long)size, (unsigned long)required_size);
        goto cleanup;
    }
    output = (unsigned char *)malloc(required_size);
    if (output == NULL)
    {
        fprintf(stderr, "FAIL %s allocation\n", label);
        goto cleanup;
    }
    serialize_status = deficons_serialize(
        original, output, required_size, &output_size,
        &serialize_error);
    if (serialize_status != DEFICONS_SERIALIZE_OK ||
        output_size != required_size)
    {
        fprintf(stderr, "FAIL %s serialization: %s expected %lu got %lu\n",
                label,
                deficons_serialize_status_message(serialize_status),
                (unsigned long)required_size, (unsigned long)output_size);
        goto cleanup;
    }
    if (!bytes_equal(data, output, size, output_size))
    {
        goto cleanup;
    }
    parse_status = deficons_parse_database(
        output, output_size, &generated, &parse_error);
    if (parse_status != DEFICONS_PARSE_OK)
    {
        fprintf(stderr, "FAIL %s generated parse: %s at %lu\n", label,
                deficons_parse_status_message(parse_status),
                (unsigned long)parse_error.offset);
        goto cleanup;
    }
    if (!databases_equal(original, generated))
    {
        goto cleanup;
    }

    {
        unsigned char original_digest[32];
        unsigned char generated_digest[32];
        sha256(data, size, original_digest);
        sha256(output, output_size, generated_digest);
        if (memcmp(original_digest, generated_digest, 32) != 0)
        {
            fprintf(stderr, "FAIL %s SHA-256 mismatch\n", label);
            goto cleanup;
        }
    }

    printf("PASS %s byte round trip: %lu types, %lu bytes\n",
           label, (unsigned long)expected_types, (unsigned long)size);
    result = 1;

cleanup:
    free(output);
    deficons_free_database(generated);
    deficons_free_database(original);
    return result;
}

static int test_archived_database(const char *path)
{
    static const unsigned char expected_hash[32] = {
        0x3c, 0xe7, 0x9c, 0x99, 0x98, 0x44, 0xec, 0x6d,
        0xe2, 0x65, 0xc9, 0x7e, 0x05, 0x03, 0x99, 0x75,
        0x3a, 0x82, 0xa2, 0xde, 0xb7, 0x0d, 0x14, 0x2e,
        0x1c, 0x12, 0xb0, 0x7e, 0x7d, 0x8f, 0xdd, 0xba
    };
    unsigned char *data = NULL;
    unsigned char digest[32];
    size_t size = 0;
    int result = 0;

    if (!read_file(path, &data, &size))
    {
        fprintf(stderr, "FAIL archived sample read: %s\n", path);
        return 0;
    }
    if (size != 2752)
    {
        fprintf(stderr, "FAIL archived sample size: %lu\n",
                (unsigned long)size);
        goto cleanup;
    }
    sha256(data, size, digest);
    if (memcmp(digest, expected_hash, 32) != 0)
    {
        fprintf(stderr, "FAIL archived sample SHA-256 baseline\n");
        goto cleanup;
    }
    result = roundtrip_bytes(data, size, 124, "archived database");

cleanup:
    free(data);
    return result;
}

static int test_synthetic_database(void)
{
    static const unsigned char complex_rules[] = {
        1, 0, 8, 4, 'W', 'A', 'V', 'E',
        2, 0xfe, 0x11, 0x00,
        5, '#', '?', '.', 'x', 0,
        7,
        1, 0, 0, 0xff, 0x00,
        6, 0, 0, 0, 1, 0, 0, 0, 2,
        8, 20, 0
    };
    static const unsigned char end_rules[] = { 0 };
    static const unsigned char down[] = { 1 };
    static const unsigned char up_twice[] = { 2, 2 };
    static const unsigned char up_once[] = { 2 };
    TestBuffer payload;
    TestBuffer database;
    char maximum_name[DEFICONS_MAX_TYPE_NAME];
    size_t index;
    int result;

    for (index = 0; index < DEFICONS_MAX_TYPE_NAME - 1; index++)
    {
        maximum_name[index] = 'n';
    }
    maximum_name[DEFICONS_MAX_TYPE_NAME - 1] = '\0';
    payload.size = 0;
    if (!append_type(&payload, "root", complex_rules,
                     sizeof(complex_rules), down, sizeof(down)) ||
        !append_type(&payload, "first-child", end_rules,
                     sizeof(end_rules), down, sizeof(down)) ||
        !append_type(&payload, maximum_name, end_rules,
                     sizeof(end_rules), up_twice, sizeof(up_twice)) ||
        !append_type(&payload, "second-root", end_rules,
                     sizeof(end_rules), down, sizeof(down)) ||
        !append_type(&payload, "child-a", end_rules,
                     sizeof(end_rules), (const unsigned char *)"",
                     0) ||
        !append_type(&payload, "child-b", end_rules,
                     sizeof(end_rules), up_once, sizeof(up_once)) ||
        !append_type(&payload, "third-root", end_rules,
                     sizeof(end_rules), (const unsigned char *)"", 0) ||
        !append_byte(&payload, 0) ||
        !wrap_hunk(&payload, &database))
    {
        fprintf(stderr, "FAIL synthetic fixture construction\n");
        return 0;
    }
    result = roundtrip_bytes(database.bytes, database.size, 7,
                             "synthetic hierarchy and actions");
    if (database.size % 4 != 0)
    {
        fprintf(stderr, "FAIL synthetic hunk alignment\n");
        return 0;
    }
    return result;
}

static int test_serializer_failures(const char *path)
{
    unsigned char *data = NULL;
    size_t size = 0;
    DeficonsDatabase *database = NULL;
    DeficonsParseError parse_error;
    DeficonsSerializeError error;
    DeficonsSerializeStatus status;
    unsigned char small_output[4];
    size_t output_size = 0;
    int result = 1;

    if (!read_file(path, &data, &size) ||
        deficons_parse_database(data, size, &database,
                                &parse_error) != DEFICONS_PARSE_OK)
    {
        fprintf(stderr, "FAIL serializer failure fixture setup\n");
        free(data);
        return 0;
    }

    status = deficons_serialize(
        database, small_output, sizeof(small_output), &output_size, &error);
    if (status != DEFICONS_SERIALIZE_BUFFER_TOO_SMALL ||
        output_size != size)
    {
        fprintf(stderr, "FAIL undersized output handling\n");
        result = 0;
    }
    database->records[0].record_size = (size_t)-1;
    status = deficons_serialize_size(database, &output_size, &error);
    if (status != DEFICONS_SERIALIZE_OVERFLOW &&
        status != DEFICONS_SERIALIZE_INVALID_DATABASE)
    {
        fprintf(stderr, "FAIL serializer overflow rejection: %s\n",
                deficons_serialize_status_message(status));
        result = 0;
    }
    database->records[0].record_size = 0;
    status = deficons_serialize_size(database, &output_size, &error);
    if (status != DEFICONS_SERIALIZE_INVALID_DATABASE)
    {
        fprintf(stderr, "FAIL invalid parsed database rejection\n");
        result = 0;
    }

    if (result)
    {
        printf("PASS serializer bounds and malformed-state failures\n");
    }
    deficons_free_database(database);
    free(data);
    return result;
}

int main(int argc, char **argv)
{
    int failed = 0;
    if (argc != 2)
    {
        fprintf(stderr, "Usage: test_serializer SAMPLE\n");
        return 2;
    }

    if (!test_archived_database(argv[1]))
    {
        failed++;
    }
    if (!test_synthetic_database())
    {
        failed++;
    }
    if (!test_serializer_failures(argv[1]))
    {
        failed++;
    }
    if (failed != 0)
    {
        fprintf(stderr, "%d serializer test(s) failed\n", failed);
        return 1;
    }
    printf("All serializer tests passed\n");
    return 0;
}
