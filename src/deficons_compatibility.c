#include "deficons_compatibility.h"

#include <string.h>

#define HUNK_HEADER 0x000003f3UL
#define HUNK_CODE 0x000003e9UL
#define HUNK_DATA 0x000003eaUL
#define HUNK_END 0x000003f2UL

#define ACT_END 0
#define ACT_MATCH 1
#define ACT_SEARCH 2
#define ACT_SEARCHSKIPSPACES 3
#define ACT_FILESIZE 4
#define ACT_NAMEPATTERN 5
#define ACT_PROTECTION 6
#define ACT_OR 7
#define ACT_ISASCII 8
#define ACT_DOSDEVICE 10
#define ACT_DEVICENAME 11
#define ACT_CONTENTS 12
#define ACT_MINFILESIZE 13
#define ACT_DOSTYPE 14
#define ACT_MACROCLASS 20

static unsigned long read_u32(const unsigned char *data)
{
    return ((unsigned long)data[0] << 24) |
           ((unsigned long)data[1] << 16) |
           ((unsigned long)data[2] << 8) |
           (unsigned long)data[3];
}

static size_t signed_magnitude(unsigned char value)
{
    int signed_value = value < 128 ? (int)value : (int)value - 256;
    return (size_t)(signed_value < 0 ? -signed_value : signed_value);
}

static void clear_report(DeficonsCompatibilityReport *report,
                         DeficonsCompatibilityStatus status)
{
    if (report != NULL)
    {
        memset(report, 0, sizeof(*report));
        report->status = status;
    }
}

static void record_violation(
    DeficonsCompatibilityReport *report_out,
    size_t *violation_count,
    DeficonsCompatibilityViolationCallback callback,
    void *callback_context,
    size_t type_index,
    size_t absolute_offset,
    size_t payload_offset,
    size_t raw_length,
    size_t displayed_length,
    unsigned int opcode,
    const char *type_name)
{
    DeficonsCompatibilityReport report;

    memset(&report, 0, sizeof(report));
    report.status = DEFICONS_COMPATIBILITY_UNSAFE_EDITOR_RULE;
    report.type_index = type_index;
    report.absolute_offset = absolute_offset;
    report.payload_offset = payload_offset;
    report.raw_length = raw_length;
    report.escaped_length = displayed_length;
    report.opcode = opcode;
    memcpy(report.type_name, type_name, strlen(type_name) + 1);
    if (*violation_count == 0 && report_out != NULL)
    {
        memcpy(report_out, &report, sizeof(report));
    }
    if (callback != NULL)
    {
        callback(&report, callback_context);
    }
    if (*violation_count != (size_t)-1)
    {
        (*violation_count)++;
    }
}

static DeficonsCompatibilityStatus action_details(
    const unsigned char *record,
    size_t record_size,
    size_t position,
    size_t *action_size_out,
    size_t *data_offset_out,
    size_t *data_size_out)
{
    unsigned char opcode = record[position];
    size_t operand_size;
    size_t data_offset = position + 1;
    size_t data_size = 0;

    switch (opcode)
    {
        case ACT_END:
        case ACT_OR:
        case ACT_ISASCII:
        case ACT_MACROCLASS:
            operand_size = 0;
            break;
        case ACT_MATCH:
            if (record_size - position < 4)
            {
                return DEFICONS_COMPATIBILITY_NOT_APPLICABLE;
            }
            data_size = signed_magnitude(record[position + 3]);
            data_offset += 3;
            operand_size = 3 + data_size;
            break;
        case ACT_SEARCH:
        case ACT_SEARCHSKIPSPACES:
        case ACT_DOSTYPE:
            if (record_size - position < 2)
            {
                return DEFICONS_COMPATIBILITY_NOT_APPLICABLE;
            }
            data_size = signed_magnitude(record[position + 1]);
            data_offset++;
            operand_size = 1 + data_size;
            break;
        case ACT_FILESIZE:
        case ACT_MINFILESIZE:
            operand_size = 4;
            break;
        case ACT_NAMEPATTERN:
        case ACT_DOSDEVICE:
        case ACT_DEVICENAME:
        case ACT_CONTENTS:
            while (position + 1 + data_size < record_size &&
                   record[position + 1 + data_size] != 0)
            {
                data_size++;
            }
            if (position + 1 + data_size >= record_size)
            {
                return DEFICONS_COMPATIBILITY_NOT_APPLICABLE;
            }
            operand_size = data_size + 1;
            break;
        case ACT_PROTECTION:
            operand_size = 8;
            break;
        default:
            return DEFICONS_COMPATIBILITY_NOT_APPLICABLE;
    }
    if (operand_size > record_size - position - 1)
    {
        return DEFICONS_COMPATIBILITY_NOT_APPLICABLE;
    }
    *action_size_out = operand_size + 1;
    *data_offset_out = data_offset;
    *data_size_out = data_size;
    return DEFICONS_COMPATIBILITY_OK;
}

static size_t escaped_length(const unsigned char *data, size_t size)
{
    size_t index;
    size_t length = 0;
    for (index = 0; index < size; index++)
    {
        if (data[index] == '"' || data[index] == '\\')
        {
            length += 2;
        }
        else if (data[index] < 0x20 || data[index] >= 0x7f)
        {
            length += 4;
        }
        else
        {
            length++;
        }
    }
    return length;
}

static DeficonsCompatibilityStatus check_action_stream(
    const unsigned char *record,
    size_t record_size,
    const char *type_name,
    size_t type_index,
    size_t absolute_record_offset,
    size_t payload_record_offset,
    DeficonsCompatibilityViolationCallback callback,
    void *callback_context,
    size_t *violation_count,
    DeficonsCompatibilityReport *first_report_out)
{
    size_t name_size = strlen(type_name);
    size_t position;

    if (name_size >= record_size ||
        memcmp(record, type_name, name_size) != 0 ||
        record[name_size] != 0)
    {
        return DEFICONS_COMPATIBILITY_NOT_APPLICABLE;
    }
    position = name_size + 1;
    while (position < record_size)
    {
        size_t action_size;
        size_t data_offset;
        size_t data_size;
        size_t displayed;
        unsigned char opcode = record[position];
        DeficonsCompatibilityStatus status = action_details(
            record, record_size, position, &action_size,
            &data_offset, &data_size);

        if (status != DEFICONS_COMPATIBILITY_OK)
        {
            return status;
        }
        displayed = escaped_length(record + data_offset, data_size);
        if (displayed > DEFICONS_EDITOR_COMPAT_MAX_ESCAPED_LENGTH)
        {
            record_violation(
                first_report_out, violation_count, callback,
                callback_context, type_index,
                absolute_record_offset + position,
                payload_record_offset + position,
                data_size, displayed, opcode, type_name);
        }
        position += action_size;
        if (opcode == ACT_END)
        {
            return position == record_size
                ? DEFICONS_COMPATIBILITY_OK
                : DEFICONS_COMPATIBILITY_NOT_APPLICABLE;
        }
    }
    return DEFICONS_COMPATIBILITY_NOT_APPLICABLE;
}

DeficonsCompatibilityStatus deficons_compatibility_check_record_all(
    const unsigned char *record,
    size_t record_size,
    const char *type_name,
    DeficonsCompatibilityViolationCallback callback,
    void *callback_context,
    size_t *violation_count_out,
    DeficonsCompatibilityReport *first_report_out)
{
    DeficonsCompatibilityStatus status;
    size_t violation_count = 0;

    clear_report(first_report_out, DEFICONS_COMPATIBILITY_OK);
    if (violation_count_out != NULL)
    {
        *violation_count_out = 0;
    }
    if (record == NULL || type_name == NULL ||
        record_size == 0 ||
        strlen(type_name) >= DEFICONS_MAX_TYPE_NAME)
    {
        clear_report(first_report_out,
                     DEFICONS_COMPATIBILITY_INVALID_ARGUMENT);
        return DEFICONS_COMPATIBILITY_INVALID_ARGUMENT;
    }
    status = check_action_stream(record, record_size, type_name, 0,
                                 0, 0, callback, callback_context,
                                 &violation_count, first_report_out);
    if (violation_count_out != NULL)
    {
        *violation_count_out = violation_count;
    }
    return status == DEFICONS_COMPATIBILITY_OK && violation_count != 0
        ? DEFICONS_COMPATIBILITY_UNSAFE_EDITOR_RULE
        : status;
}

DeficonsCompatibilityStatus deficons_compatibility_check_record(
    const unsigned char *record,
    size_t record_size,
    const char *type_name,
    DeficonsCompatibilityReport *report_out)
{
    return deficons_compatibility_check_record_all(
        record, record_size, type_name, NULL, NULL, NULL, report_out);
}

DeficonsCompatibilityStatus deficons_compatibility_check_database_all(
    const DeficonsDatabase *database,
    DeficonsCompatibilityViolationCallback callback,
    void *callback_context,
    size_t *violation_count_out,
    DeficonsCompatibilityReport *first_report_out)
{
    size_t index;
    size_t violation_count = 0;

    clear_report(first_report_out, DEFICONS_COMPATIBILITY_OK);
    if (violation_count_out != NULL)
    {
        *violation_count_out = 0;
    }
    if (database == NULL ||
        database->validation_cookie != DEFICONS_DATABASE_COOKIE ||
        database->raw_data == NULL)
    {
        clear_report(first_report_out,
                     DEFICONS_COMPATIBILITY_INVALID_ARGUMENT);
        return DEFICONS_COMPATIBILITY_INVALID_ARGUMENT;
    }
    for (index = 0; index < database->type_count; index++)
    {
        const DeficonsRawRecord *record = &database->records[index];
        DeficonsCompatibilityStatus status;

        if (record->record_size > database->payload_size ||
            record->payload_offset >
                database->payload_size - record->record_size)
        {
            clear_report(first_report_out,
                         DEFICONS_COMPATIBILITY_NOT_APPLICABLE);
            return DEFICONS_COMPATIBILITY_NOT_APPLICABLE;
        }
        status = check_action_stream(
            database->raw_data + database->payload_offset +
                record->payload_offset,
            record->record_size,
            database->types[index].type_name,
            index,
            database->payload_offset + record->payload_offset,
            record->payload_offset,
            callback, callback_context, &violation_count,
            first_report_out);
        if (status != DEFICONS_COMPATIBILITY_OK)
        {
            return status;
        }
    }
    if (violation_count_out != NULL)
    {
        *violation_count_out = violation_count;
    }
    return violation_count == 0
        ? DEFICONS_COMPATIBILITY_OK
        : DEFICONS_COMPATIBILITY_UNSAFE_EDITOR_RULE;
}

DeficonsCompatibilityStatus deficons_compatibility_check_database(
    const DeficonsDatabase *database,
    DeficonsCompatibilityReport *report_out)
{
    return deficons_compatibility_check_database_all(
        database, NULL, NULL, NULL, report_out);
}

DeficonsCompatibilityStatus deficons_compatibility_check_raw_all(
    const unsigned char *data,
    size_t size,
    DeficonsCompatibilityViolationCallback callback,
    void *callback_context,
    size_t *violation_count_out,
    DeficonsCompatibilityReport *first_report_out)
{
    size_t position = 0;
    size_t payload_offset;
    size_t payload_size;
    unsigned long value;
    unsigned long hunk_size;
    size_t type_index = 0;
    size_t violation_count = 0;

    clear_report(first_report_out, DEFICONS_COMPATIBILITY_OK);
    if (violation_count_out != NULL)
    {
        *violation_count_out = 0;
    }
    if (data == NULL)
    {
        clear_report(first_report_out,
                     DEFICONS_COMPATIBILITY_INVALID_ARGUMENT);
        return DEFICONS_COMPATIBILITY_INVALID_ARGUMENT;
    }
    if (size < 36 || read_u32(data) != HUNK_HEADER)
    {
        clear_report(first_report_out,
                     DEFICONS_COMPATIBILITY_NOT_APPLICABLE);
        return DEFICONS_COMPATIBILITY_NOT_APPLICABLE;
    }
    position = 4;
    for (;;)
    {
        if (size - position < 4)
        {
            goto not_applicable;
        }
        value = read_u32(data + position);
        position += 4;
        if (value == 0)
        {
            break;
        }
        if (value > (size - position) / 4)
        {
            goto not_applicable;
        }
        position += (size_t)value * 4;
    }
    if (size - position < 16)
    {
        goto not_applicable;
    }
    if (read_u32(data + position) != 1 ||
        read_u32(data + position + 4) != 0 ||
        read_u32(data + position + 8) != 0)
    {
        goto not_applicable;
    }
    position += 12;
    hunk_size = read_u32(data + position);
    position += 4;
    if (hunk_size > DEFICONS_MAX_DATABASE_SIZE / 4 ||
        size - position < 8)
    {
        goto not_applicable;
    }
    value = read_u32(data + position);
    position += 4;
    if (value != HUNK_DATA && value != HUNK_CODE)
    {
        goto not_applicable;
    }
    if (read_u32(data + position) != hunk_size)
    {
        goto not_applicable;
    }
    position += 4;
    payload_offset = position;
    payload_size = (size_t)hunk_size * 4;
    if (payload_size > size - position ||
        payload_size + 4 > size - position)
    {
        goto not_applicable;
    }
    if (read_u32(data + position + payload_size) != HUNK_END ||
        position + payload_size + 4 != size)
    {
        goto not_applicable;
    }

    position = 0;
    while (position < payload_size)
    {
        const unsigned char *payload = data + payload_offset;
        const unsigned char *record = payload + position;
        size_t record_offset = position;
        size_t name_size = 0;
        char name[DEFICONS_MAX_TYPE_NAME];
        size_t action_position;
        int saw_end = 0;

        if (record[0] == 0)
        {
            while (position < payload_size && payload[position] == 0)
            {
                position++;
            }
            break;
        }
        while (position < payload_size && payload[position] != 0)
        {
            unsigned char character = payload[position++];
            if (character < 0x20 || character > 0x7e ||
                name_size >= DEFICONS_MAX_TYPE_NAME - 1)
            {
                goto not_applicable;
            }
            name[name_size++] = (char)character;
        }
        if (position >= payload_size || name_size == 0)
        {
            goto not_applicable;
        }
        name[name_size] = '\0';
        position++;
        action_position = position - record_offset;
        for (;;)
        {
            size_t action_size;
            size_t data_offset;
            size_t data_size;
            size_t displayed;
            DeficonsCompatibilityStatus status;

            if (action_position >= payload_size - record_offset)
            {
                goto not_applicable;
            }
            status = action_details(record, payload_size - record_offset,
                                    action_position, &action_size,
                                    &data_offset, &data_size);
            if (status != DEFICONS_COMPATIBILITY_OK)
            {
                goto not_applicable;
            }
            displayed = escaped_length(record + data_offset, data_size);
            if (displayed >
                    DEFICONS_EDITOR_COMPAT_MAX_ESCAPED_LENGTH)
            {
                record_violation(
                    first_report_out, &violation_count, callback,
                    callback_context, type_index,
                    payload_offset + record_offset + action_position,
                    record_offset + action_position,
                    data_size,
                    displayed,
                    record[action_position], name);
            }
            action_position += action_size;
            if (record[action_position - action_size] == ACT_END)
            {
                saw_end = 1;
                break;
            }
        }
        if (!saw_end)
        {
            goto not_applicable;
        }
        position = record_offset + action_position;
        while (position < payload_size &&
               (payload[position] == 1 || payload[position] == 2))
        {
            position++;
        }
        type_index++;
    }
    if (position != payload_size)
    {
        goto not_applicable;
    }
    if (violation_count_out != NULL)
    {
        *violation_count_out = violation_count;
    }
    return violation_count == 0
        ? DEFICONS_COMPATIBILITY_OK
        : DEFICONS_COMPATIBILITY_UNSAFE_EDITOR_RULE;

not_applicable:
    clear_report(first_report_out, DEFICONS_COMPATIBILITY_NOT_APPLICABLE);
    if (violation_count_out != NULL)
    {
        *violation_count_out = 0;
    }
    return DEFICONS_COMPATIBILITY_NOT_APPLICABLE;
}

DeficonsCompatibilityStatus deficons_compatibility_check_raw(
    const unsigned char *data,
    size_t size,
    DeficonsCompatibilityReport *report_out)
{
    return deficons_compatibility_check_raw_all(
        data, size, NULL, NULL, NULL, report_out);
}

const char *deficons_compatibility_status_message(
    DeficonsCompatibilityStatus status)
{
    switch (status)
    {
        case DEFICONS_COMPATIBILITY_OK:
            return "editor-compatible rule lengths";
        case DEFICONS_COMPATIBILITY_NOT_APPLICABLE:
            return "compatibility scan not applicable";
        case DEFICONS_COMPATIBILITY_UNSAFE_EDITOR_RULE:
            return "unsafe recognition rule for AmigaOS 3.2 Advanced Settings";
        case DEFICONS_COMPATIBILITY_INVALID_ARGUMENT:
            return "invalid compatibility scanner argument";
        default:
            return "unknown compatibility status";
    }
}
