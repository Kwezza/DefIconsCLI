#include "icon_tooltypes.h"

#include <stdlib.h>
#include <string.h>

static char ascii_upper(char character)
{
    return character >= 'a' && character <= 'z'
        ? (char)(character - 'a' + 'A') : character;
}

static int text_equal(const char *left, const char *right)
{
    while (*left != '\0' && *right != '\0')
    {
        if (ascii_upper(*left++) != ascii_upper(*right++))
        {
            return 0;
        }
    }
    return *left == '\0' && *right == '\0';
}

static int key_equal(const char *entry, const char *key,
                     int *disabled_out, const char **body_out)
{
    const char *body = entry;
    const char *end;
    size_t key_size = strlen(key);
    size_t body_size;
    int disabled = 0;

    if (entry[0] == '(')
    {
        size_t size = strlen(entry);
        if (size < 2 || entry[size - 1] != ')')
        {
            return -1;
        }
        body = entry + 1;
        body_size = size - 2;
        disabled = 1;
    }
    else
    {
        body_size = strlen(body);
    }
    end = body + body_size;
    if (body_size < key_size ||
        (body_size > key_size && body[key_size] != '='))
    {
        return 0;
    }
    if (memcmp(body, key, key_size) != 0)
    {
        size_t index;
        for (index = 0; index < key_size; index++)
        {
            if (ascii_upper(body[index]) != ascii_upper(key[index]))
            {
                return 0;
            }
        }
    }
    if (body_size != key_size && body[key_size] != '=')
    {
        return 0;
    }
    if (disabled_out != NULL)
    {
        *disabled_out = disabled;
    }
    if (body_out != NULL)
    {
        *body_out = body;
    }
    return end != body || key_size == 0;
}

int icon_tooltype_key_valid(const char *key)
{
    const unsigned char *cursor;
    size_t size;

    if (key == NULL || key[0] == '\0' ||
        key[0] == '(' || key[0] == '=')
    {
        return 0;
    }
    size = strlen(key);
    if (size >= DEFICONS_TOOLTYPE_KEY_MAX)
    {
        return 0;
    }
    cursor = (const unsigned char *)key;
    while (*cursor != '\0')
    {
        if (*cursor < 33 || *cursor > 126 ||
            *cursor == '=' || *cursor == '(' || *cursor == ')')
        {
            return 0;
        }
        cursor++;
    }
    return 1;
}

int icon_tooltype_key_protected(const char *key)
{
    static const char *const protected_keys[] = {
        "IM1", "IM2", "IM3", "IM4", "IM5", "IM6", "IM7", "IM8"
    };
    size_t index;

    for (index = 0;
         index < sizeof(protected_keys) / sizeof(protected_keys[0]);
         index++)
    {
        if (text_equal(key, protected_keys[index]))
        {
            return 1;
        }
    }
    return 0;
}

static char *copy_string(const char *text)
{
    size_t size = strlen(text) + 1;
    char *copy = (char *)malloc(size);
    if (copy != NULL)
    {
        memcpy(copy, text, size);
    }
    return copy;
}

static char *build_entry(const IconToolTypeChange *change,
                         const char *old_entry)
{
    size_t key_size = strlen(change->key);
    size_t value_size = change->value == NULL ? 0 : strlen(change->value);
    size_t size = key_size + value_size + 4;
    char *entry;
    int disabled = 0;
    const char *body;
    char *cursor;

    if (change->action == ICON_TOOLTYPE_ENABLE ||
        change->action == ICON_TOOLTYPE_DISABLE)
    {
        (void)key_equal(old_entry, change->key, &disabled, &body);
        if (change->action == ICON_TOOLTYPE_DISABLE)
        {
            disabled = 1;
        }
        else
        {
            disabled = 0;
        }
        size = strlen(old_entry) + 2;
        entry = (char *)malloc(size);
        if (entry == NULL)
        {
            return NULL;
        }
        if (disabled)
        {
            if (old_entry[0] == '(')
            {
                memcpy(entry, old_entry, strlen(old_entry) + 1);
            }
            else
            {
                entry[0] = '(';
                memcpy(entry + 1, old_entry, strlen(old_entry) + 1);
                entry[strlen(old_entry) + 1] = ')';
                entry[strlen(old_entry) + 2] = '\0';
            }
        }
        else
        {
            if (old_entry[0] == '(')
            {
                memcpy(entry, old_entry + 1, strlen(old_entry) - 2);
                entry[strlen(old_entry) - 2] = '\0';
            }
            else
            {
                memcpy(entry, old_entry, strlen(old_entry) + 1);
            }
        }
        return entry;
    }

    entry = (char *)malloc(size);
    if (entry == NULL)
    {
        return NULL;
    }
    cursor = entry;
    if (old_entry != NULL)
    {
        const char *old_key = old_entry[0] == '('
            ? old_entry + 1 : old_entry;
        memcpy(cursor, old_key, key_size);
    }
    else
    {
        memcpy(cursor, change->key, key_size);
    }
    cursor += key_size;
    if (change->action == ICON_TOOLTYPE_VALUE)
    {
        *cursor++ = '=';
        if (value_size != 0)
        {
            memcpy(cursor, change->value, value_size);
            cursor += value_size;
        }
    }
    *cursor = '\0';
    return entry;
}

IconToolTypeStatus icon_tooltype_transform(
    char **input,
    const IconToolTypeChange *change,
    char ***output_out)
{
    char **output;
    size_t count = 0;
    size_t index;
    size_t match_index = (size_t)-1;
    size_t matches = 0;
    int malformed = 0;

    if (output_out == NULL || change == NULL ||
        !icon_tooltype_key_valid(change->key))
    {
        return ICON_TOOLTYPE_INVALID_KEY;
    }
    *output_out = NULL;
    if ((change->action == ICON_TOOLTYPE_VALUE &&
         (change->value == NULL ||
          strlen(change->value) >= DEFICONS_TOOLTYPE_VALUE_MAX)) ||
        (change->action != ICON_TOOLTYPE_VALUE && change->value != NULL))
    {
        return ICON_TOOLTYPE_TOO_LARGE;
    }
    if (icon_tooltype_key_protected(change->key))
    {
        return ICON_TOOLTYPE_PROTECTED;
    }
    while (input != NULL && input[count] != NULL)
    {
        int disabled = 0;
        int relation = key_equal(input[count], change->key,
                                 &disabled, NULL);
        if (relation < 0)
        {
            malformed = 1;
        }
        else if (relation > 0)
        {
            matches++;
            if (match_index == (size_t)-1)
            {
                match_index = count;
            }
        }
        count++;
    }
    if (malformed && change->action != ICON_TOOLTYPE_ENABLE &&
        change->action != ICON_TOOLTYPE_DISABLE)
    {
        return ICON_TOOLTYPE_MALFORMED;
    }
    if (matches > 1)
    {
        return ICON_TOOLTYPE_AMBIGUOUS;
    }
    if ((change->action == ICON_TOOLTYPE_ENABLE ||
         change->action == ICON_TOOLTYPE_DISABLE) && matches == 0)
    {
        return ICON_TOOLTYPE_NOT_FOUND;
    }
    if (change->action == ICON_TOOLTYPE_DELETE && matches == 0)
    {
        return ICON_TOOLTYPE_NO_CHANGE;
    }
    output = (char **)calloc(
        count + (matches == 0 ? 1 : 0) + 1, sizeof(char *));
    if (output == NULL)
    {
        return ICON_TOOLTYPE_OUT_OF_MEMORY;
    }
    for (index = 0; index < count; index++)
    {
        if (index == match_index && change->action == ICON_TOOLTYPE_DELETE)
        {
            continue;
        }
        if (index == match_index)
        {
            output[index] = build_entry(change, input[index]);
        }
        else
        {
            output[index] = copy_string(input[index]);
        }
        if (index != match_index ||
            change->action != ICON_TOOLTYPE_DELETE)
        {
            if (output[index] == NULL)
            {
                icon_tooltype_free(output);
                return ICON_TOOLTYPE_OUT_OF_MEMORY;
            }
        }
    }
    if (matches == 0)
    {
        output[count] = build_entry(change, NULL);
        if (output[count] == NULL)
        {
            icon_tooltype_free(output);
            return ICON_TOOLTYPE_OUT_OF_MEMORY;
        }
    }
    if (matches == 1 && change->action == ICON_TOOLTYPE_DELETE)
    {
        size_t destination = 0;
        for (index = 0; index < count; index++)
        {
            if (output[index] != NULL)
            {
                output[destination++] = output[index];
            }
        }
        output[destination] = NULL;
    }
    if (matches == 1 &&
        (change->action == ICON_TOOLTYPE_VALUE ||
         change->action == ICON_TOOLTYPE_FLAG ||
         change->action == ICON_TOOLTYPE_ENABLE ||
         change->action == ICON_TOOLTYPE_DISABLE) &&
        strcmp(input[match_index], output[match_index]) == 0)
    {
        icon_tooltype_free(output);
        return ICON_TOOLTYPE_NO_CHANGE;
    }
    *output_out = output;
    return ICON_TOOLTYPE_OK;
}

void icon_tooltype_free(char **tooltypes)
{
    size_t index = 0;
    if (tooltypes == NULL)
    {
        return;
    }
    while (tooltypes[index] != NULL)
    {
        free(tooltypes[index++]);
    }
    free(tooltypes);
}

static int tooltype_graphical_marker(const char *entry);

int icon_tooltype_classify(const char *entry,
                           char *key,
                           size_t key_size,
                           int *disabled_out)
{
    const char *body = entry;
    const char *separator;
    size_t length;

    if (tooltype_graphical_marker(entry))
    {
        return 0;
    }
    if (entry == NULL || entry[0] == '\0')
    {
        return -1;
    }
    if (entry[0] == '(')
    {
        size_t size = strlen(entry);
        if (size < 3 || entry[size - 1] != ')')
        {
            return -1;
        }
        body = entry + 1;
        if (disabled_out != NULL)
        {
            *disabled_out = 1;
        }
    }
    else if (disabled_out != NULL)
    {
        *disabled_out = 0;
    }
    separator = strchr(body, '=');
    length = separator == NULL ? strlen(body) : (size_t)(separator - body);
    if (body[0] == '(' || body[length - 1] == ')' || length == 0 ||
        length >= key_size)
    {
        return -1;
    }
    memcpy(key, body, length);
    key[length] = '\0';
    if (!icon_tooltype_key_valid(key))
    {
        return -1;
    }
    return icon_tooltype_key_protected(key) ? 0 : 1;
}

static int tooltype_graphical_marker(const char *entry)
{
    const char *cursor = entry;

    if (entry == NULL)
    {
        return 0;
    }
    if (strlen(entry) >= 4 &&
        (unsigned char)entry[0] == 0xBB &&
        (unsigned char)entry[1] == 0xBB &&
        (unsigned char)entry[2] == 0xBB &&
        (unsigned char)entry[3] == 0xBB)
    {
        /* Legacy NewIcons binary ToolTypes use a four-byte 0xBB prefix. */
        return 1;
    }
    while (*cursor == ' ' || *cursor == '\t')
    {
        cursor++;
    }
    /* NewIcons also uses leading-space attribution lines as comments. */
    return cursor != entry || *cursor == '\0' ||
           strncmp(cursor, "*** DON'T EDIT", 14) == 0;
}

IconToolTypeStatus icon_tooltype_merge_seticon(
    char **target,
    char **source,
    char ***output_out)
{
    char **output;
    char key[DEFICONS_TOOLTYPE_KEY_MAX];
    size_t target_count = 0;
    size_t source_count = 0;
    size_t input_index;
    size_t output_index = 0;

    if (output_out == NULL)
    {
        return ICON_TOOLTYPE_INVALID_KEY;
    }
    *output_out = NULL;
    while (target != NULL && target[target_count] != NULL)
    {
        target_count++;
    }
    while (source != NULL && source[source_count] != NULL)
    {
        source_count++;
    }
    output = (char **)calloc(
        target_count + source_count + 1, sizeof(char *));
    if (output == NULL)
    {
        return ICON_TOOLTYPE_OUT_OF_MEMORY;
    }
    for (input_index = 0; input_index < target_count; input_index++)
    {
        key[0] = '\0';
        if (icon_tooltype_classify(
                target[input_index], key, sizeof(key), NULL) != 1)
        {
            if (tooltype_graphical_marker(target[input_index]) ||
                icon_tooltype_key_protected(key))
            {
                continue;
            }
            icon_tooltype_free(output);
            return ICON_TOOLTYPE_MALFORMED;
        }
        if (icon_tooltype_key_protected(key))
        {
            continue;
        }
        output[output_index] = copy_string(target[input_index]);
        if (output[output_index++] == NULL)
        {
            icon_tooltype_free(output);
            return ICON_TOOLTYPE_OUT_OF_MEMORY;
        }
    }
    for (input_index = 0; input_index < source_count; input_index++)
    {
        key[0] = '\0';
        int classification = icon_tooltype_classify(
            source[input_index], key, sizeof(key), NULL);
        if (classification != 1)
        {
            if (tooltype_graphical_marker(source[input_index]) ||
                icon_tooltype_key_protected(key))
            {
                output[output_index] = copy_string(source[input_index]);
                if (output[output_index++] == NULL)
                {
                    icon_tooltype_free(output);
                    return ICON_TOOLTYPE_OUT_OF_MEMORY;
                }
                continue;
            }
            icon_tooltype_free(output);
            return ICON_TOOLTYPE_MALFORMED;
        }
        if (!icon_tooltype_key_protected(key))
        {
            continue;
        }
        output[output_index] = copy_string(source[input_index]);
        if (output[output_index++] == NULL)
        {
            icon_tooltype_free(output);
            return ICON_TOOLTYPE_OUT_OF_MEMORY;
        }
    }
    if (output_index == 0)
    {
        free(output);
        output = NULL;
    }
    else
    {
        output[output_index] = NULL;
    }
    *output_out = output;
    return ICON_TOOLTYPE_OK;
}

int icon_tooltype_summarize(char **tooltypes,
                            IconToolTypeSummary *summary)
{
    size_t index;
    size_t count = 0;

    if (summary == NULL)
    {
        return 0;
    }
    memset(summary, 0, sizeof(*summary));
    while (tooltypes != NULL && tooltypes[count] != NULL)
    {
        count++;
    }
    for (index = 0; index < count; index++)
    {
        char key[DEFICONS_TOOLTYPE_KEY_MAX];
        int classification = icon_tooltype_classify(
            tooltypes[index], key, sizeof(key), NULL);

        if (classification > 0)
        {
            size_t previous;
            summary->application_count++;
            for (previous = 0; previous < index; previous++)
            {
                char previous_key[DEFICONS_TOOLTYPE_KEY_MAX];
                if (icon_tooltype_classify(
                        tooltypes[previous], previous_key,
                        sizeof(previous_key), NULL) > 0 &&
                    text_equal(previous_key, key))
                {
                    summary->duplicate_count++;
                    if (summary->duplicate_key[0] == '\0')
                    {
                        memcpy(summary->duplicate_key, previous_key,
                               strlen(previous_key) + 1);
                    }
                    break;
                }
            }
        }
        else if (classification == 0)
        {
            summary->graphical_count++;
        }
        else
        {
            summary->malformed_count++;
        }
    }
    return 1;
}

const char *icon_tooltype_status_name(IconToolTypeStatus status)
{
    switch (status)
    {
        case ICON_TOOLTYPE_OK: return "OK";
        case ICON_TOOLTYPE_NO_CHANGE: return "NO CHANGE";
        case ICON_TOOLTYPE_INVALID_KEY: return "INVALID KEY";
        case ICON_TOOLTYPE_MALFORMED: return "MALFORMED";
        case ICON_TOOLTYPE_AMBIGUOUS: return "AMBIGUOUS";
        case ICON_TOOLTYPE_NOT_FOUND: return "NOT FOUND";
        case ICON_TOOLTYPE_PROTECTED: return "PROTECTED";
        case ICON_TOOLTYPE_TOO_LARGE: return "TOO LARGE";
        default: return "OUT OF MEMORY";
    }
}
