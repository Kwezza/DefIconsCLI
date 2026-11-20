#include "deficons_import_args.h"

#include <stddef.h>

static int ascii_upper(char value)
{
    return value >= 'a' && value <= 'z'
        ? value - 'a' + 'A'
        : (int)(unsigned char)value;
}

static int is_space(char value)
{
    return value == ' ' || value == '\t' || value == '\r' ||
           value == '\n';
}

static int text_equal(const char *text, const char *keyword)
{
    while (*keyword != '\0')
    {
        if (ascii_upper(*text) != ascii_upper(*keyword))
        {
            return 0;
        }
        text++;
        keyword++;
    }
    return 1;
}

static size_t text_length(const char *text)
{
    const char *end = text;
    while (*end != '\0')
    {
        end++;
    }
    return (size_t)(end - text);
}

static int token_keyword_count(const char *command_line,
                               const char *keyword)
{
    int count = 0;
    const char *position = command_line;

    while (*position != '\0')
    {
        char quote = '\0';

        while (is_space(*position))
        {
            position++;
        }
        if (*position == '\0')
        {
            break;
        }
        if (text_equal(position, keyword))
        {
            const char *end = position + text_length(keyword);
            if (*end == '=' || *end == '\0' || is_space(*end))
            {
                count++;
            }
        }

        while (*position != '\0' &&
               (quote != '\0' || !is_space(*position)))
        {
            if (quote == '\0' && (*position == '"' || *position == '\''))
            {
                quote = *position;
            }
            else if (quote != '\0' && *position == quote)
            {
                quote = '\0';
            }
            position++;
        }
    }
    return count;
}

DeficonsImportArgsStatus deficons_import_validate_args(
    const DeficonsImportArgs *arguments)
{
    size_t file_count;
    size_t output_count;
    size_t database_count;

    if (arguments == NULL || arguments->mode == NULL ||
        !text_equal(arguments->mode, "JSON") ||
        arguments->mode[4] != '\0')
    {
        return DEFICONS_IMPORT_ARGS_MISSING_MODE;
    }
    if (arguments->file == NULL)
    {
        return DEFICONS_IMPORT_ARGS_MISSING_FILE;
    }
    if (arguments->file[0] == '\0')
    {
        return DEFICONS_IMPORT_ARGS_EMPTY_FILE;
    }
    if (arguments->output == NULL)
    {
        return DEFICONS_IMPORT_ARGS_MISSING_OUTPUT;
    }
    if (arguments->output[0] == '\0')
    {
        return DEFICONS_IMPORT_ARGS_EMPTY_OUTPUT;
    }
    if (arguments->database != NULL && arguments->database[0] == '\0')
    {
        return DEFICONS_IMPORT_ARGS_EMPTY_DATABASE;
    }
    if (arguments->type != NULL || arguments->icon != NULL ||
        arguments->tool != NULL || arguments->forbidden_switches)
    {
        return DEFICONS_IMPORT_ARGS_UNKNOWN_ARGUMENTS;
    }
    if (arguments->raw_command_line != NULL)
    {
        file_count = (size_t)token_keyword_count(
            arguments->raw_command_line, "FILE");
        output_count = (size_t)token_keyword_count(
            arguments->raw_command_line, "OUTPUT");
        database_count = (size_t)token_keyword_count(
            arguments->raw_command_line, "DATABASE");
        if (file_count > 1 || output_count > 1 || database_count > 1)
        {
            return DEFICONS_IMPORT_ARGS_DUPLICATE;
        }
    }
    return DEFICONS_IMPORT_ARGS_OK;
}

const char *deficons_import_args_status_message(
    DeficonsImportArgsStatus status)
{
    switch (status)
    {
        case DEFICONS_IMPORT_ARGS_OK:
            return "valid IMPORT JSON arguments";
        case DEFICONS_IMPORT_ARGS_MISSING_MODE:
            return "IMPORT requires JSON";
        case DEFICONS_IMPORT_ARGS_MISSING_FILE:
            return "IMPORT JSON requires FILE=<json-file>";
        case DEFICONS_IMPORT_ARGS_EMPTY_FILE:
            return "IMPORT JSON FILE value is empty";
        case DEFICONS_IMPORT_ARGS_MISSING_OUTPUT:
            return "IMPORT JSON requires OUTPUT=<prefs-file>";
        case DEFICONS_IMPORT_ARGS_EMPTY_OUTPUT:
            return "IMPORT JSON OUTPUT value is empty";
        case DEFICONS_IMPORT_ARGS_EMPTY_DATABASE:
            return "IMPORT JSON DATABASE value is empty";
        case DEFICONS_IMPORT_ARGS_UNKNOWN_ARGUMENTS:
            return "IMPORT JSON accepts only FILE, DATABASE, and OUTPUT";
        case DEFICONS_IMPORT_ARGS_DUPLICATE:
            return "IMPORT JSON arguments must not be repeated";
        default:
            return "invalid IMPORT JSON arguments";
    }
}
