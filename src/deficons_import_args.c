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

static int token_keyword_has_value(const char *command_line,
                                   const char *keyword)
{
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
            if (*end == '=')
            {
                return 1;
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
    return 0;
}

DeficonsImportArgsStatus deficons_import_validate_args(
    const DeficonsImportArgs *arguments)
{
    size_t file_count;
    size_t output_count;
    size_t database_count;
    size_t first_count = 0;
    size_t last_count = 0;
    size_t before_count = 0;
    size_t after_count = 0;
    size_t replace_count = 0;
    int position_count;

    if (arguments == NULL || arguments->mode == NULL ||
        !text_equal(arguments->mode, "INI") ||
        arguments->mode[3] != '\0')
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
    if (arguments->output != NULL && arguments->output[0] == '\0')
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
        first_count = (size_t)token_keyword_count(
            arguments->raw_command_line, "FIRST");
        last_count = (size_t)token_keyword_count(
            arguments->raw_command_line, "LAST");
        before_count = (size_t)token_keyword_count(
            arguments->raw_command_line, "BEFORE");
        after_count = (size_t)token_keyword_count(
            arguments->raw_command_line, "AFTER");
        replace_count = (size_t)token_keyword_count(
            arguments->raw_command_line, "REPLACE");
        if (file_count > 1 || output_count > 1 || database_count > 1 ||
            first_count > 1 || last_count > 1 ||
            before_count > 1 || after_count > 1 || replace_count > 1 ||
            token_keyword_count(arguments->raw_command_line, "DRYRUN") > 1 ||
            token_keyword_count(arguments->raw_command_line, "APPLY") > 1 ||
            token_keyword_count(arguments->raw_command_line, "SAVE") > 1)
        {
            return DEFICONS_IMPORT_ARGS_DUPLICATE;
        }
        if (token_keyword_has_value(
                arguments->raw_command_line, "FIRST") ||
            token_keyword_has_value(
                arguments->raw_command_line, "LAST"))
        {
            return DEFICONS_IMPORT_ARGS_POSITION_SWITCH_VALUE;
        }
        if (token_keyword_has_value(
                arguments->raw_command_line, "REPLACE"))
        {
            return DEFICONS_IMPORT_ARGS_REPLACE_SWITCH_VALUE;
        }
        if (before_count != 0 && arguments->before == NULL)
        {
            return DEFICONS_IMPORT_ARGS_MISSING_BEFORE;
        }
        if (after_count != 0 && arguments->after == NULL)
        {
            return DEFICONS_IMPORT_ARGS_MISSING_AFTER;
        }
    }
    if (arguments->before != NULL && arguments->before[0] == '\0')
    {
        return DEFICONS_IMPORT_ARGS_MISSING_BEFORE;
    }
    if (arguments->after != NULL && arguments->after[0] == '\0')
    {
        return DEFICONS_IMPORT_ARGS_MISSING_AFTER;
    }
    position_count = (arguments->first != 0) + (arguments->last != 0) +
                     (arguments->before != NULL) +
                     (arguments->after != NULL);
    if (position_count > 1)
    {
        return DEFICONS_IMPORT_ARGS_CONFLICTING_POSITION;
    }
    if (arguments->replace && position_count != 0)
    {
        return DEFICONS_IMPORT_ARGS_REPLACE_POSITION_CONFLICT;
    }
    {
        int mode_count = (arguments->dryrun != 0) +
                         (arguments->apply != 0) +
                         (arguments->save != 0);
        if (mode_count > 1 ||
            (arguments->output != NULL && mode_count != 0))
        {
            return DEFICONS_IMPORT_ARGS_MODE_CONFLICT;
        }
        if (arguments->database != NULL &&
            (arguments->apply != 0 || arguments->save != 0))
        {
            return DEFICONS_IMPORT_ARGS_DATABASE_WITH_DIRECT_MODE;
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
            return "valid IMPORT INI arguments";
        case DEFICONS_IMPORT_ARGS_MISSING_MODE:
            return "IMPORT requires INI";
        case DEFICONS_IMPORT_ARGS_MISSING_FILE:
            return "IMPORT INI requires FILE=<ini-file>";
        case DEFICONS_IMPORT_ARGS_EMPTY_FILE:
            return "IMPORT INI FILE value is empty";
        case DEFICONS_IMPORT_ARGS_EMPTY_OUTPUT:
            return "IMPORT INI OUTPUT value is empty";
        case DEFICONS_IMPORT_ARGS_EMPTY_DATABASE:
            return "IMPORT INI DATABASE value is empty";
        case DEFICONS_IMPORT_ARGS_UNKNOWN_ARGUMENTS:
            return "IMPORT INI accepts FILE, DATABASE, REPLACE or one "
                   "positioning mode, and OUTPUT";
        case DEFICONS_IMPORT_ARGS_DUPLICATE:
            return "IMPORT INI arguments must not be repeated";
        case DEFICONS_IMPORT_ARGS_MISSING_BEFORE:
            return "IMPORT INI BEFORE requires a type name";
        case DEFICONS_IMPORT_ARGS_MISSING_AFTER:
            return "IMPORT INI AFTER requires a type name";
        case DEFICONS_IMPORT_ARGS_CONFLICTING_POSITION:
            return "IMPORT INI positioning modes are mutually exclusive";
        case DEFICONS_IMPORT_ARGS_POSITION_SWITCH_VALUE:
            return "IMPORT INI FIRST and LAST do not accept values";
        case DEFICONS_IMPORT_ARGS_REPLACE_SWITCH_VALUE:
            return "IMPORT INI REPLACE does not accept a value";
        case DEFICONS_IMPORT_ARGS_REPLACE_POSITION_CONFLICT:
            return "IMPORT INI REPLACE cannot be combined with positioning";
        case DEFICONS_IMPORT_ARGS_MODE_CONFLICT:
            return "OUTPUT, DRYRUN, APPLY and SAVE are mutually exclusive";
        case DEFICONS_IMPORT_ARGS_DATABASE_WITH_DIRECT_MODE:
            return "DATABASE cannot be combined with APPLY or SAVE";
        default:
            return "invalid IMPORT INI arguments";
    }
}

DeficonsDeleteArgsStatus deficons_delete_validate_args(
    const DeficonsDeleteArgs *arguments)
{
    if (arguments == NULL || arguments->type == NULL)
    {
        return DEFICONS_DELETE_ARGS_MISSING_TYPE;
    }
    if (arguments->type[0] == '\0')
    {
        return DEFICONS_DELETE_ARGS_EMPTY_TYPE;
    }
    if (arguments->output != NULL && arguments->output[0] == '\0')
    {
        return DEFICONS_DELETE_ARGS_EMPTY_OUTPUT;
    }
    if (arguments->database != NULL && arguments->database[0] == '\0')
    {
        return DEFICONS_DELETE_ARGS_EMPTY_DATABASE;
    }
    if (arguments->mode != NULL || arguments->file != NULL ||
        arguments->icon != NULL || arguments->tool != NULL ||
        arguments->first != 0 || arguments->last != 0 ||
        arguments->before != NULL || arguments->after != NULL ||
        arguments->forbidden_switches)
    {
        return DEFICONS_DELETE_ARGS_UNKNOWN_ARGUMENTS;
    }
    if (arguments->raw_command_line != NULL &&
        (token_keyword_count(arguments->raw_command_line, "TYPE") > 1 ||
         token_keyword_count(arguments->raw_command_line, "OUTPUT") > 1 ||
         token_keyword_count(arguments->raw_command_line, "DATABASE") > 1 ||
         token_keyword_count(arguments->raw_command_line, "RECURSIVE") > 1 ||
         token_keyword_count(arguments->raw_command_line, "DRYRUN") > 1 ||
         token_keyword_count(arguments->raw_command_line, "APPLY") > 1 ||
         token_keyword_count(arguments->raw_command_line, "SAVE") > 1))
    {
        return DEFICONS_DELETE_ARGS_DUPLICATE;
    }
    {
        int mode_count = (arguments->dryrun != 0) +
                         (arguments->apply != 0) +
                         (arguments->save != 0);
        if (mode_count > 1 ||
            (arguments->output != NULL && mode_count != 0))
        {
            return DEFICONS_DELETE_ARGS_MODE_CONFLICT;
        }
        if (arguments->database != NULL &&
            (arguments->apply != 0 || arguments->save != 0))
        {
            return DEFICONS_DELETE_ARGS_DATABASE_WITH_DIRECT_MODE;
        }
    }
    return DEFICONS_DELETE_ARGS_OK;
}

DeficonsDeleteArgsStatus deficons_move_validate_args(
    const DeficonsMoveArgs *arguments)
{
    int position_count;
    int mode_count;

    if (arguments == NULL || arguments->type == NULL)
    {
        return DEFICONS_DELETE_ARGS_MISSING_TYPE;
    }
    if (arguments->type[0] == '\0')
    {
        return DEFICONS_DELETE_ARGS_EMPTY_TYPE;
    }
    if ((arguments->parent != NULL && arguments->parent[0] == '\0') ||
        (arguments->before != NULL && arguments->before[0] == '\0') ||
        (arguments->after != NULL && arguments->after[0] == '\0'))
    {
        return DEFICONS_DELETE_ARGS_UNKNOWN_ARGUMENTS;
    }
    if (arguments->forbidden_switches)
    {
        return DEFICONS_DELETE_ARGS_UNKNOWN_ARGUMENTS;
    }
    position_count = arguments->first + arguments->last +
        (arguments->before != NULL) + (arguments->after != NULL);
    if (position_count > 1)
    {
        return DEFICONS_DELETE_ARGS_MODE_CONFLICT;
    }
    if (position_count == 0 && arguments->parent == NULL)
    {
        return DEFICONS_DELETE_ARGS_UNKNOWN_ARGUMENTS;
    }
    mode_count = arguments->dryrun + arguments->apply + arguments->save;
    if (mode_count > 1 || (arguments->output != NULL && mode_count != 0))
    {
        return DEFICONS_DELETE_ARGS_MODE_CONFLICT;
    }
    if (arguments->database != NULL &&
        (arguments->apply || arguments->save))
    {
        return DEFICONS_DELETE_ARGS_DATABASE_WITH_DIRECT_MODE;
    }
    if (arguments->output != NULL && arguments->output[0] == '\0')
    {
        return DEFICONS_DELETE_ARGS_EMPTY_OUTPUT;
    }
    if (arguments->database != NULL && arguments->database[0] == '\0')
    {
        return DEFICONS_DELETE_ARGS_EMPTY_DATABASE;
    }
    if (arguments->raw_command_line != NULL &&
        (token_keyword_count(arguments->raw_command_line, "TYPE") > 1 ||
         token_keyword_count(arguments->raw_command_line, "PARENT") > 1 ||
         token_keyword_count(arguments->raw_command_line, "OUTPUT") > 1 ||
         token_keyword_count(arguments->raw_command_line, "DATABASE") > 1 ||
         token_keyword_count(arguments->raw_command_line, "FIRST") > 1 ||
         token_keyword_count(arguments->raw_command_line, "LAST") > 1 ||
         token_keyword_count(arguments->raw_command_line, "BEFORE") > 1 ||
         token_keyword_count(arguments->raw_command_line, "AFTER") > 1 ||
         token_keyword_count(arguments->raw_command_line, "DRYRUN") > 1 ||
         token_keyword_count(arguments->raw_command_line, "APPLY") > 1 ||
         token_keyword_count(arguments->raw_command_line, "SAVE") > 1 ||
         token_keyword_has_value(arguments->raw_command_line, "FIRST") ||
         token_keyword_has_value(arguments->raw_command_line, "LAST") ||
         (token_keyword_count(arguments->raw_command_line, "BEFORE") &&
          arguments->before == NULL) ||
         (token_keyword_count(arguments->raw_command_line, "AFTER") &&
          arguments->after == NULL)))
    {
        return DEFICONS_DELETE_ARGS_DUPLICATE;
    }
    return DEFICONS_DELETE_ARGS_OK;
}

DeficonsDeleteArgsStatus deficons_rename_validate_args(
    const DeficonsRenameArgs *arguments)
{
    int mode_count;

    if (arguments == NULL || arguments->type == NULL)
    {
        return DEFICONS_DELETE_ARGS_MISSING_TYPE;
    }
    if (arguments->type[0] == '\0')
    {
        return DEFICONS_DELETE_ARGS_EMPTY_TYPE;
    }
    if (arguments->new_name == NULL || arguments->new_name[0] == '\0' ||
        arguments->forbidden_switches)
    {
        return DEFICONS_DELETE_ARGS_UNKNOWN_ARGUMENTS;
    }
    mode_count = arguments->dryrun + arguments->apply + arguments->save;
    if (mode_count > 1 || (arguments->output != NULL && mode_count != 0))
    {
        return DEFICONS_DELETE_ARGS_MODE_CONFLICT;
    }
    if (arguments->database != NULL &&
        (arguments->apply || arguments->save))
    {
        return DEFICONS_DELETE_ARGS_DATABASE_WITH_DIRECT_MODE;
    }
    if (arguments->output != NULL && arguments->output[0] == '\0')
    {
        return DEFICONS_DELETE_ARGS_EMPTY_OUTPUT;
    }
    if (arguments->database != NULL && arguments->database[0] == '\0')
    {
        return DEFICONS_DELETE_ARGS_EMPTY_DATABASE;
    }
    if (arguments->raw_command_line != NULL &&
        (token_keyword_count(arguments->raw_command_line, "TYPE") > 1 ||
         token_keyword_count(arguments->raw_command_line, "NEWNAME") > 1 ||
         token_keyword_count(arguments->raw_command_line, "OUTPUT") > 1 ||
         token_keyword_count(arguments->raw_command_line, "DATABASE") > 1 ||
         token_keyword_count(arguments->raw_command_line, "DRYRUN") > 1 ||
         token_keyword_count(arguments->raw_command_line, "APPLY") > 1 ||
         token_keyword_count(arguments->raw_command_line, "SAVE") > 1))
    {
        return DEFICONS_DELETE_ARGS_DUPLICATE;
    }
    return DEFICONS_DELETE_ARGS_OK;
}

const char *deficons_delete_args_status_message(
    DeficonsDeleteArgsStatus status)
{
    switch (status)
    {
        case DEFICONS_DELETE_ARGS_OK:
            return "valid DELETE arguments";
        case DEFICONS_DELETE_ARGS_MISSING_TYPE:
            return "DELETE requires TYPE=<name>";
        case DEFICONS_DELETE_ARGS_EMPTY_TYPE:
            return "DELETE TYPE value is empty";
        case DEFICONS_DELETE_ARGS_EMPTY_OUTPUT:
            return "DELETE OUTPUT value is empty";
        case DEFICONS_DELETE_ARGS_EMPTY_DATABASE:
            return "DELETE DATABASE value is empty";
        case DEFICONS_DELETE_ARGS_UNKNOWN_ARGUMENTS:
            return "the command contains missing or unsupported arguments";
        case DEFICONS_DELETE_ARGS_DUPLICATE:
            return "DELETE arguments must not be repeated";
        case DEFICONS_DELETE_ARGS_MODE_CONFLICT:
            return "OUTPUT, DRYRUN, APPLY and SAVE are mutually exclusive";
        case DEFICONS_DELETE_ARGS_DATABASE_WITH_DIRECT_MODE:
            return "DATABASE cannot be combined with APPLY or SAVE";
        default:
            return "invalid DELETE arguments";
    }
}
