#include "deficons_backup_args.h"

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

DeficonsBackupArgsStatus deficons_backup_validate_args(
    const DeficonsBackupArgs *arguments)
{
    size_t file_count;
    size_t database_count;

    if (arguments == NULL)
    {
        return DEFICONS_BACKUP_ARGS_MISSING_FILE;
    }
    if (arguments->file == NULL)
    {
        return DEFICONS_BACKUP_ARGS_MISSING_FILE;
    }
    if (arguments->file[0] == '\0')
    {
        return DEFICONS_BACKUP_ARGS_EMPTY_FILE;
    }
    if (arguments->database != NULL && arguments->database[0] == '\0')
    {
        return DEFICONS_BACKUP_ARGS_EMPTY_DATABASE;
    }
    if (arguments->raw_command_line != NULL)
    {
        file_count = (size_t)token_keyword_count(
            arguments->raw_command_line, "FILE");
        database_count = (size_t)token_keyword_count(
            arguments->raw_command_line, "DATABASE");
        if (file_count > 1 || database_count > 1)
        {
            return DEFICONS_BACKUP_ARGS_DUPLICATE;
        }
    }
    return DEFICONS_BACKUP_ARGS_OK;
}

const char *deficons_backup_args_status_message(
    DeficonsBackupArgsStatus status)
{
    switch (status)
    {
        case DEFICONS_BACKUP_ARGS_OK:
            return "valid BACKUP or RESTORE arguments";
        case DEFICONS_BACKUP_ARGS_MISSING_FILE:
            return "BACKUP and RESTORE require FILE=<backup-file>";
        case DEFICONS_BACKUP_ARGS_EMPTY_FILE:
            return "FILE=<backup-file> must not be empty";
        case DEFICONS_BACKUP_ARGS_EMPTY_DATABASE:
            return "DATABASE=<path> must not be empty";
        case DEFICONS_BACKUP_ARGS_UNKNOWN_ARGUMENTS:
            return "BACKUP and RESTORE accept only FILE=<backup-file> and DATABASE=<path>";
        case DEFICONS_BACKUP_ARGS_DUPLICATE:
            return "duplicate FILE or DATABASE argument";
    }
    return "unknown BACKUP or RESTORE argument error";
}
