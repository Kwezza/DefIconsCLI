#include "commands.h"
#include "deficons_backup_amiga.h"
#include "deficons_backup_args.h"
#include "deficons_check_amiga.h"
#include "deficons_console_style.h"
#include "deficons_database.h"
#include "deficons_diagnostics.h"
#include "deficons_import_args.h"
#include "deficons_import_amiga.h"
#include "deficons_requester.h"
#include "deficons_ini.h"
#include "deficons_merge.h"
#include "deficons_parser.h"
#include "deficons_test_amiga.h"
#include "deficons_workbench.h"
#include "icon_clone.h"
#include "icon_clone_amiga.h"
#include "icon_mutation.h"
#include "icon_resolver_amiga.h"

#include <dos/dos.h>
#include <exec/types.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Request a 64 KB application stack through VBCC startup code. */
size_t __stack = 65536UL;

#define DATABASE_ACTIVE_PATH "ENV:DefIcons.prefs"
#define DATABASE_PERSISTENT_PATH "ENVARC:deficons.prefs"
#define DATABASE_DEFAULT_PATH "SYS:Prefs/Env-Archive/deficons.prefs"
#define DATABASE_BUFFER_SIZE (DEFICONS_MAX_DATABASE_SIZE + 1UL)

const char version_tag[] = "\0$VER: DefIconsCLI 1.1 (11.12.2026)";

static void print_usage(void)
{
    deficons_diagnostic_printf(
            "DefIconsCLI: Hint: Use DefIconsCLI HELP for the command "
            "reference.\n");
}

static int help_ascii_upper(int value)
{
    if (value >= 'a' && value <= 'z')
    {
        return value - 'a' + 'A';
    }
    return value;
}

static int help_is_space(char value)
{
    return value == ' ' || value == '\t' || value == '\r' ||
           value == '\n';
}

enum StartupAction {
    STARTUP_NORMAL = 0,
    STARTUP_INTRO,
    STARTUP_HELP,
    STARTUP_HELP_ARGUMENTS
};

static enum StartupAction classify_startup_arguments(
    const char *raw_arguments)
{
    static const char help_command[] = "HELP";
    const char *position;
    size_t index;

    if (raw_arguments == NULL)
    {
        return STARTUP_INTRO;
    }
    position = raw_arguments;
    while (help_is_space(*position))
    {
        position++;
    }
    if (*position == '\0')
    {
        return STARTUP_INTRO;
    }
    for (index = 0; help_command[index] != '\0'; index++)
    {
        if (help_ascii_upper((unsigned char)position[index]) !=
            help_command[index])
        {
            return STARTUP_NORMAL;
        }
    }
    if (position[index] != '\0' && !help_is_space(position[index]))
    {
        return STARTUP_NORMAL;
    }
    position += 4;
    while (help_is_space(*position))
    {
        position++;
    }
    return *position == '\0' ? STARTUP_HELP : STARTUP_HELP_ARGUMENTS;
}

static int help_write_text(const char *text)
{
    BPTR output = Output();
    size_t written = 0;
    size_t size;

    if (output == 0 || text == NULL)
    {
        return 0;
    }
    size = strlen(text);
    while (written < size)
    {
        size_t remaining = size - written;
        LONG request = remaining > 0x7fffffffUL
            ? 0x7fffffffL
            : (LONG)remaining;
        LONG result = Write(output, (APTR)(text + written), request);

        if (result <= 0)
        {
            return 0;
        }
        written += (size_t)result;
    }
    return 1;
}

static int help_flush_output(void)
{
    BPTR output = Output();
    return output != 0 && Flush(output);
}

static int print_intro(void)
{
    return help_write_text(
        "\n"
        textBold "DefIconsCLI" textReset "  Manage how Workbench recognises and opens files.\n"
        "\n"
        "Browse file types and test which type DefIcons assigns to a file.\n"
        "Add, import or replace file type definitions, or delete types with\n"
        "no child types. Manage default icons, Default Tools and Tool Types.\n"
        "Check the DefIcons database for errors, missing icons and\n"
        "problems with Default Tools.\n"
        "\n"
        "Try DefIconsCLI LIST to browse file types.\n"
        "Use DefIconsCLI HELP for the full command reference.\n\n") &&
        help_flush_output();
}

static const char *const help_blocks[] = {
    "DefIconsCLI help\n"
    "\n"
    "Usage: DefIconsCLI <command> [arguments]\n"
    "Syntax entries below omit the repeated DefIconsCLI prefix.\n"
    "Braces select alternatives; brackets contain optional arguments.\n"
    "\n",
    "Common modes\n"
    "  IMPORT INI, DELETE, MOVE and RENAME default to DRYRUN. CLONEICON,\n"
    "  SETICON, DELETEICON, SETTOOL, SETTOOLTYPE, DELETETOOLTYPE and\n"
    "  RESTOREICON also default to DRYRUN. OUTPUT is only for database edits\n"
    "  and creates a new offline database file.\n"
    "  A mutation against an existing dedicated icon needs REPLACE even\n"
    "  during DRYRUN; CLONEICON never replaces and DELETEICON rejects it.\n"
    "  APPLY changes active ENV: state. SAVE changes persistent state first\n"
    "  and then synchronises active state. These alternatives are exclusive;\n"
    "  database edits reject DATABASE with APPLY or SAVE.\n"
    "\n",
    "  RESTORE with no mode retains its legacy persistent-then-active write.\n"
    "  BACKUP and BACKUPICON perform their copy immediately. With an explicit\n"
    "  RESTORE DATABASE, every accepted mode targets that single path.\n"
    "  UNSAFE overrides only the Workbench V47 floor and is refused by TEST.\n"
    "\n",
    "Inspect and diagnose\n"
    "  LIST [FLAT|VERBOSE|ICONS|INHERITED]\n"
    "    [DATABASE=<path>]\n"
    "    Show the type hierarchy. FLAT prints names only; VERBOSE adds\n"
    "    hierarchy details. ICONS inspects persistent icons; INHERITED lists\n"
    "    types without a dedicated persistent icon.\n"
    "\n",
    "  INFO TYPE=<name> [DATABASE=<path>]\n"
    "    Report hierarchy, icon sources, Default Tools and ToolTypes for\n"
    "    one type.\n"
    "\n",
    "  TEST <filename> [EXPECT <type>]\n"
    "    Identify a file through the active native provider. EXPECT makes a\n"
    "    different result a warning.\n"
    "\n",
    "  CHECK [VERBOSE] [TYPE=<name>] [DATABASE=<path>]\n"
    "    Check one database and, when requested, one type. VERBOSE prints\n"
    "    successful detail as well as findings.\n"
    "\n",
    "  CHECK ALL [VERBOSE|QUIET]\n"
    "    Compare active and persistent databases, inspect associated icons\n"
    "    and report bounded DefIconsCLI recovery files. It does not repair.\n"
    "\n",
    "Back up and restore the database\n"
    "  BACKUP FILE=<backup-file> [DATABASE=<path>]\n"
    "    Validate and copy the selected database to a new backup file.\n"
    "\n",
    "  RESTORE FILE=<backup-file> [DATABASE=<path>]\n"
    "    [DRYRUN|APPLY|SAVE]\n"
    "    Validate and restore a database. Omit the mode only when the legacy\n"
    "    persistent-then-active write is intended.\n"
    "\n",
    "Import, export and edit recognition types\n"
    "  EXPORT INI [TYPE=<name>] [DATABASE=<path>]\n"
    "    Write the full database, or one portable type, as DefIcons INI to\n"
    "    standard output.\n"
    "\n",
    "  IMPORT INI FILE=<ini-file> [DATABASE=<path>]\n"
    "    [REPLACE|FIRST|LAST|BEFORE=<type>|AFTER=<type>]\n"
    "    [OUTPUT=<prefs-file>|DRYRUN|APPLY|SAVE]\n"
    "    Import Scope=Type, or reconstruct Scope=Database. A full database\n"
    "    requires REPLACE and accepts no positioning argument.\n"
    "\n",
    "  MOVE TYPE=<name> [PARENT=<parent>]\n"
    "    [FIRST|LAST|BEFORE=<type>|AFTER=<type>]\n"
    "    [DATABASE=<path>]\n"
    "    [OUTPUT=<prefs-file>|DRYRUN|APPLY|SAVE]\n"
    "    Reposition or reparent one complete subtree. Supply PARENT or a\n"
    "    position.\n"
    "\n",
    "  RENAME TYPE=<name> NEWNAME=<new-name> [DATABASE=<path>]\n"
    "    [OUTPUT=<prefs-file>|DRYRUN|APPLY|SAVE]\n"
    "    Rename a type while retaining its hierarchy, rules and descendants.\n"
    "\n",
    "  DELETE TYPE=<name> [RECURSIVE] [DATABASE=<path>]\n"
    "    [OUTPUT=<prefs-file>|DRYRUN|APPLY|SAVE]\n"
    "    Delete a leaf, or one subtree when RECURSIVE is explicit.\n"
    "\n",
    "Manage default icons\n"
    "  CLONEICON TYPE=<name> [DRYRUN|APPLY|SAVE]\n"
    "    Create a dedicated icon from inherited or generic source metadata.\n"
    "\n",
    "  SETICON TYPE=<name> ICON=<path>\n"
    "    [DRYRUN|APPLY|SAVE] [REPLACE] [USESOURCE]\n"
    "    Install supplied icon artwork while preserving destination metadata\n"
    "    unless USESOURCE selects the supplied metadata too.\n"
    "\n",
    "  DELETEICON TYPE=<name> [DRYRUN|APPLY|SAVE]\n"
    "    Delete the selected dedicated default icon without changing the\n"
    "    recognition database.\n"
    "\n",
    "  BACKUPICON TYPE=<name> FILE=<backup>\n"
    "    [SCOPE=ACTIVE|PERSISTENT|EFFECTIVE] [REPLACE]\n"
    "    Copy one resolved icon byte-for-byte. EFFECTIVE is the default.\n"
    "\n",
    "  RESTOREICON TYPE=<name> FILE=<backup>\n"
    "    [DRYRUN|APPLY|SAVE] [REPLACE]\n"
    "    Restore one complete validated icon backup byte-for-byte.\n"
    "\n",
    "Manage Default Tools and Tool Types\n"
    "  SETTOOL TYPE=<name> {TOOL=<path>|CLEAR}\n"
    "    [DRYRUN|APPLY|SAVE] [REPLACE]\n"
    "    Set or clear a dedicated icon's Default Tool.\n"
    "\n",
    "  SETTOOLTYPE TYPE=<name> KEY=<key>\n"
    "    {VALUE=<value>|FLAG|ENABLE|DISABLE}\n"
    "    [DRYRUN|APPLY|SAVE] [REPLACE]\n"
    "    Add or change one application ToolType, or change its enabled state.\n"
    "\n",
    "  DELETETOOLTYPE TYPE=<name> KEY=<key>\n"
    "    [DRYRUN|APPLY|SAVE] [REPLACE]\n"
    "    Delete one application ToolType; a missing key is a no-op.\n"
};

static size_t help_block_lines(const char *text)
{
    size_t lines = 0;

    while (*text != '\0')
    {
        if (*text++ == '\n')
        {
            lines++;
        }
    }
    return lines;
}

static int help_line_equals(const char *line,
                            size_t length,
                            const char *expected)
{
    size_t expected_length = strlen(expected);

    return length == expected_length &&
           strncmp(line, expected, length) == 0;
}

static int help_line_is_heading(const char *line, size_t length)
{
    static const char *const headings[] = {
        "DefIconsCLI help",
        "Common modes",
        "Inspect and diagnose",
        "Back up and restore the database",
        "Import, export and edit recognition types",
        "Manage default icons",
        "Manage Default Tools and Tool Types"
    };
    size_t index;

    for (index = 0;
         index < sizeof(headings) / sizeof(headings[0]);
         index++)
    {
        if (help_line_equals(line, length, headings[index]))
        {
            return 1;
        }
    }
    return 0;
}

static int help_line_is_command_syntax(const char *line, size_t length)
{
    static const char *const prefixes[] = {
        "  LIST ",
        "  INFO TYPE=",
        "  TEST <",
        "  CHECK ",
        "  BACKUP FILE=",
        "  RESTORE FILE=",
        "  EXPORT INI ",
        "  IMPORT INI FILE=",
        "  MOVE TYPE=",
        "  RENAME TYPE=",
        "  DELETE TYPE=",
        "  CLONEICON TYPE=",
        "  SETICON TYPE=",
        "  DELETEICON TYPE=",
        "  BACKUPICON TYPE=",
        "  RESTOREICON TYPE=",
        "  SETTOOL TYPE=",
        "  SETTOOLTYPE TYPE=",
        "  DELETETOOLTYPE TYPE="
    };
    size_t index;

    for (index = 0;
         index < sizeof(prefixes) / sizeof(prefixes[0]);
         index++)
    {
        size_t prefix_length = strlen(prefixes[index]);

        if (length >= prefix_length &&
            strncmp(line, prefixes[index], prefix_length) == 0)
        {
            return 1;
        }
    }
    return 0;
}

static int help_write_size(const char *text, size_t size)
{
    BPTR output = Output();
    size_t written = 0;

    if (output == 0 || (text == NULL && size != 0))
    {
        return 0;
    }
    while (written < size)
    {
        size_t remaining = size - written;
        LONG request = remaining > 0x7fffffffUL
            ? 0x7fffffffL
            : (LONG)remaining;
        LONG result = Write(output, (APTR)(text + written), request);

        if (result <= 0)
        {
            return 0;
        }
        written += (size_t)result;
    }
    return 1;
}

static int help_write_block(const char *text, int styled)
{
    const char *position = text;

    while (*position != '\0')
    {
        const char *line_end = strchr(position, '\n');
        size_t length = line_end == NULL
            ? strlen(position)
            : (size_t)(line_end - position);
        int is_heading = help_line_is_heading(position, length);
        int is_syntax =
            help_line_is_command_syntax(position, length);

        if (styled && is_heading &&
            (!help_write_text(textWhite textBold) ||
             !help_write_size(position, length) ||
             !help_write_text(textReset)))
        {
            return 0;
        }
        else if (styled && is_syntax &&
                 (!help_write_text(textBold) ||
                  !help_write_size(position, length) ||
                  !help_write_text(textReset)))
        {
            return 0;
        }
        else if (!styled && !help_write_size(position, length))
        {
            return 0;
        }
        else if (styled && !is_heading && !is_syntax &&
                 !help_write_size(position, length))
        {
            return 0;
        }
        if (line_end == NULL)
        {
            break;
        }
        if (!help_write_text("\n"))
        {
            return 0;
        }
        position = line_end + 1;
    }
    return 1;
}

static int parse_console_decimal(const char **position, int *value)
{
    const char *cursor = *position;
    unsigned long parsed = 0;

    if (*cursor < '0' || *cursor > '9')
    {
        return 0;
    }
    while (*cursor >= '0' && *cursor <= '9')
    {
        parsed = parsed * 10UL + (unsigned long)(*cursor - '0');
        if (parsed > 1000UL)
        {
            return 0;
        }
        cursor++;
    }
    *position = cursor;
    *value = (int)parsed;
    return 1;
}

static int parse_console_size_reply(const char *reply,
                                    int *rows_out,
                                    int *columns_out)
{
    int top;
    int left;
    int rows;
    int columns;
    const char *position = reply;

    if (position == NULL || *position++ != '\x9b' ||
        !parse_console_decimal(&position, &top) ||
        *position++ != ';' ||
        !parse_console_decimal(&position, &left) ||
        *position++ != ';' ||
        !parse_console_decimal(&position, &rows) ||
        *position++ != ';' ||
        !parse_console_decimal(&position, &columns) ||
        *position++ != ' ' || *position++ != 'r' ||
        *position != '\0' || top != 1 || left != 1)
    {
        return 0;
    }
    if (rows < 5 || rows > 200 || columns < 20 || columns > 300)
    {
        return 0;
    }
    *rows_out = rows;
    *columns_out = columns;
    return 1;
}

static size_t probe_help_page_lines(void)
{
    BPTR console = 0;
    char reply[64];
    size_t reply_size = 0;
    int raw_entered = 0;
    int complete = 0;
    int rows = 0;
    int columns = 0;

    console = Open((STRPTR)"CONSOLE:", MODE_OLDFILE);
    if (console == 0)
    {
        return 22;
    }
    if (!SetMode(console, 1))
    {
        Close(console);
        return 22;
    }
    raw_entered = 1;
    if (Write(console, (APTR)("\x9b" "0 q"), 4) != 4)
    {
        goto cleanup;
    }

    /* Every read follows a bounded wait, including the first response byte. */
    while (reply_size < sizeof(reply) - 1)
    {
        LONG timeout = reply_size == 0 ? 500000L : 100000L;
        char character;

        if (!WaitForChar(console, timeout) ||
            Read(console, &character, 1) != 1)
        {
            break;
        }
        reply[reply_size++] = character;
        if (character == 'r')
        {
            complete = 1;
            break;
        }
    }
    reply[reply_size] = '\0';

cleanup:
    if (raw_entered)
    {
        SetMode(console, 0);
    }
    Close(console);
    if (complete &&
        parse_console_size_reply(reply, &rows, &columns))
    {
        return columns > 0 && rows > 4
            ? (size_t)(rows - 2) : 22;
    }
    return 22;
}

enum HelpPagerKey {
    HELP_PAGER_EOF = 0,
    HELP_PAGER_NEXT,
    HELP_PAGER_QUIT
};

static enum HelpPagerKey help_pager_read_key(BPTR input)
{
    for (;;)
    {
        char character;

        if ((SetSignal(0, SIGBREAKF_CTRL_C) & SIGBREAKF_CTRL_C) != 0)
        {
            return HELP_PAGER_QUIT;
        }
        if (!WaitForChar(input, 100000L))
        {
            if (!IsInteractive(input))
            {
                return HELP_PAGER_EOF;
            }
            continue;
        }
        if (Read(input, &character, 1) != 1)
        {
            return HELP_PAGER_EOF;
        }
        if (character == ' ' ||
            character == '\r' || character == '\n')
        {
            return HELP_PAGER_NEXT;
        }
        if (character == 'q' || character == 'Q' || character == 3)
        {
            return HELP_PAGER_QUIT;
        }
    }
}

static int print_full_help(void)
{
    BPTR input = Input();
    BPTR output = Output();
    size_t page_lines = 22;
    size_t lines_on_page = 0;
    size_t block_index;
    int interactive = input != 0 && output != 0 &&
        IsInteractive(input) && IsInteractive(output);
    int raw_entered = 0;
    int result = 1;

    if (interactive)
    {
        page_lines = probe_help_page_lines();
        raw_entered = SetMode(input, 1) ? 1 : 0;
    }

    for (block_index = 0;
         block_index <
             sizeof(help_blocks) / sizeof(help_blocks[0]);
         block_index++)
    {
        size_t block_lines =
            help_block_lines(help_blocks[block_index]);

        if (raw_entered && lines_on_page != 0 &&
            lines_on_page + block_lines > page_lines)
        {
            enum HelpPagerKey key;

            if (!help_write_text(
                    textReverse textItalic
                    "Space: next page   Q: quit"
                    textItalicOff textReverseOff textReset) ||
                !help_flush_output())
            {
                result = 0;
                break;
            }
            key = help_pager_read_key(input);
            /* Return to column one and erase the pager prompt before the page. */
            if (!help_write_text("\r\x1b[K"))
            {
                result = 0;
                break;
            }
            if (key != HELP_PAGER_NEXT)
            {
                if (!help_write_text("\n"))
                {
                    result = 0;
                }
                break;
            }
            lines_on_page = 0;
        }
        if (!help_write_block(
                help_blocks[block_index], interactive))
        {
            result = 0;
            break;
        }
        lines_on_page += block_lines;
    }

    if (raw_entered)
    {
        SetMode(input, 0);
    }
    if (result)
    {
        result = help_flush_output();
    }
    return result;
}

typedef struct DosOutput {
    BPTR handle;
    LONG error_code;
} DosOutput;

static int write_dos_output(void *context, const char *data, size_t size)
{
    DosOutput *output = (DosOutput *)context;
    size_t written = 0;

    while (written < size)
    {
        size_t remaining = size - written;
        LONG request = remaining > 0x7fffffffUL
            ? 0x7fffffffL
            : (LONG)remaining;
        LONG result = Write(output->handle,
                            (APTR)(data + written),
                            request);

        if (result <= 0)
        {
            output->error_code = IoErr();
            if (output->error_code == 0)
            {
                output->error_code = ERROR_DISK_FULL;
            }
            return 0;
        }
        written += (size_t)result;
    }
    return 1;
}

static int read_database_path(const char *database_path,
                         unsigned char **data_out,
                         size_t *size_out,
                         LONG *dos_error_out)
{
    BPTR file;
    unsigned char *data;
    size_t size = 0;
    int result = 0;

    *data_out = NULL;
    *size_out = 0;
    *dos_error_out = 0;

    file = Open((STRPTR)database_path, MODE_OLDFILE);
    if (file == 0)
    {
        *dos_error_out = IoErr();
        return 0;
    }

    data = (unsigned char *)malloc((size_t)DATABASE_BUFFER_SIZE);
    if (data == NULL)
    {
        Close(file);
        return -1;
    }

    for (;;)
    {
        size_t available = (size_t)DATABASE_BUFFER_SIZE - size;
        LONG bytes_read;

        bytes_read = Read(file, data + size, (LONG)available);
        if (bytes_read < 0)
        {
            *dos_error_out = IoErr();
            result = -3;
            goto cleanup;
        }
        if (bytes_read == 0)
        {
            break;
        }
        if ((size_t)bytes_read > available)
        {
            result = -3;
            goto cleanup;
        }

        size += (size_t)bytes_read;
        if (size > DEFICONS_MAX_DATABASE_SIZE)
        {
            result = -2;
            goto cleanup;
        }
    }
    *data_out = data;
    *size_out = size;
    data = NULL;
    result = 1;

cleanup:
    Close(file);
    free(data);
    return result;
}

static int load_check_database_scope(
    DeficonsCheckDatabaseScope *scope)
{
    unsigned char *data = NULL;
    size_t data_size = 0;
    LONG dos_error = 0;
    DeficonsParseError parse_error;
    int read_result = read_database_path(
        scope->path, &data, &data_size, &dos_error);

    memset(&parse_error, 0, sizeof(parse_error));
    scope->error_code = (long)dos_error;
    scope->parse_status = DEFICONS_PARSE_OK;
    scope->parse_offset = 0;
    scope->type_count = 0;
    scope->database = NULL;

    if (read_result == -1)
    {
        scope->state = DEFICONS_CHECK_DATABASE_OUT_OF_MEMORY;
        return 0;
    }
    if (read_result == 0)
    {
        scope->state = dos_error == ERROR_OBJECT_NOT_FOUND ||
                       dos_error == ERROR_DIR_NOT_FOUND
            ? DEFICONS_CHECK_DATABASE_UNAVAILABLE
            : DEFICONS_CHECK_DATABASE_READ_ERROR;
        return 1;
    }
    if (read_result != 1)
    {
        scope->state = DEFICONS_CHECK_DATABASE_READ_ERROR;
        return 1;
    }

    scope->parse_status = deficons_parse_database(
        data, data_size, &scope->database, &parse_error);
    free(data);
    scope->parse_offset = parse_error.offset;
    if (scope->parse_status == DEFICONS_PARSE_OUT_OF_MEMORY)
    {
        scope->state = DEFICONS_CHECK_DATABASE_OUT_OF_MEMORY;
        return 0;
    }
    if (scope->parse_status != DEFICONS_PARSE_OK)
    {
        scope->state = DEFICONS_CHECK_DATABASE_INVALID;
        return 1;
    }
    scope->state = DEFICONS_CHECK_DATABASE_VALID;
    scope->type_count = scope->database->type_count;
    scope->error_code = 0;
    return 1;
}

typedef struct MainDatabaseReadContext {
    unsigned char **data_out;
    size_t *size_out;
    long *dos_error_out;
    long errors[3];
    int results[3];
    size_t attempted;
} MainDatabaseReadContext;

static int read_database_candidate(const char *path, void *context)
{
    MainDatabaseReadContext *read_context =
        (MainDatabaseReadContext *)context;
    LONG dos_error = 0;
    int result = read_database_path(
        path, read_context->data_out, read_context->size_out, &dos_error);
    size_t index = read_context->attempted++;

    read_context->errors[index] = (long)dos_error;
    read_context->results[index] = result;
    *read_context->dos_error_out = dos_error;
    return result == -3 ? 0 : result;
}

static int read_database(unsigned char **data_out,
                         size_t *size_out,
                         LONG *dos_error_out,
                         const char **source_path_out)
{
    static const char *database_paths[] = {
        DATABASE_ACTIVE_PATH,
        DATABASE_PERSISTENT_PATH,
        DATABASE_DEFAULT_PATH
    };
    MainDatabaseReadContext context;
    size_t index;
    int result;

    *source_path_out = NULL;
    memset(&context, 0, sizeof(context));
    context.data_out = data_out;
    context.size_out = size_out;
    context.dos_error_out = dos_error_out;
    result = deficons_database_search(
        NULL, database_paths,
        sizeof(database_paths) / sizeof(database_paths[0]),
        read_database_candidate, &context, source_path_out);

    for (index = 0; index < context.attempted; index++)
    {
        if (context.results[index] == -3 ||
            (context.results[index] == 0 &&
             context.errors[index] != ERROR_OBJECT_NOT_FOUND &&
             context.errors[index] != ERROR_DIR_NOT_FOUND))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Warning: The database lookup failed.\n"
                    "  Operation: %s\n"
                    "  Path: %s\n"
                    "  Alternative database search: %s\n",
                    context.results[index] == -3 ? "Read" : "Open",
                    database_paths[index],
                    context.attempted > 1 ? "yes" : "no");
            deficons_diagnostic_dos_error(context.errors[index]);
        }
    }
    if (result == 1)
    {
        *dos_error_out = 0;
    }
    return result;
}

static int deficons_main(void)
{
    LONG arguments[31] = {
        0, 0, 0, 0, 0, 0, 0, 0, 0,
        0,         0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
    };
    struct RDArgs *read_args;
    const char *command;
    const char *mode_text;
    const char *type_text;
    const char *icon_path_text;
    const char *tool_path_text;
    const char *database_path_text;
    const char *ini_path_text;
    const char *file_path_text;
    const char *output_path_text;
    const char *expected_type_text;
    const char *reference_type_text = NULL;
    const char *parent_type_text;
    const char *new_name_text;
    const char *tooltype_key_text;
    const char *tooltype_value_text;
    const char *scope_text;
    const char *raw_command_line;
    char type_text_copy[DEFICONS_MAX_TYPE_NAME];
    char icon_path_copy[DEFICONS_ICON_PATH_MAX];
    char tool_path_copy[DEFICONS_ICON_PATH_MAX];
    char database_path_copy[DEFICONS_ICON_PATH_MAX];
    char ini_path_copy[DEFICONS_ICON_PATH_MAX];
    char file_path_copy[DEFICONS_ICON_PATH_MAX];
    char output_path_copy[DEFICONS_ICON_PATH_MAX];
    char expected_type_copy[DEFICONS_MAX_TYPE_NAME];
    char reference_type_copy[DEFICONS_MAX_TYPE_NAME];
    char parent_type_copy[DEFICONS_MAX_TYPE_NAME];
    char new_name_copy[DEFICONS_MAX_TYPE_NAME];
    char tooltype_key_copy[DEFICONS_TOOLTYPE_KEY_MAX];
    char tooltype_value_copy[DEFICONS_TOOLTYPE_VALUE_MAX];
    DeficonsListMode mode = DEFICONS_LIST_TREE;
    int is_info_command = 0;
    int is_clone_command = 0;
    int is_mutation_command = 0;
    int is_export_command = 0;
    int is_import_command = 0;
    int is_delete_command = 0;
    int is_move_command = 0;
    int is_rename_command = 0;
    int is_backup_command = 0;
    int is_restore_command = 0;
    int is_check_command = 0;
    int is_test_command = 0;
    int is_backupicon_command = 0;
    int is_restoreicon_command = 0;
    int uses_icon_resolver = 0;
    IconCloneMode clone_mode = ICON_CLONE_DRYRUN;
    IconMutationMode mutation_mode = ICON_MUTATION_DRYRUN;
    IconMutationKind mutation_kind = ICON_MUTATION_SETICON;
    IconBackupScope mutation_backup_scope = ICON_BACKUP_SCOPE_EFFECTIVE;
    IconMutationPolicy mutation_policy = ICON_MUTATION_PRESERVE_TOOL;
    unsigned char *database = NULL;
    size_t database_size = 0;
    LONG dos_error = 0;
    const char *database_source = NULL;
    int read_result;
    DeficonType *types = NULL;
    size_t type_count = 0;
    DeficonsParseError parse_error;
    DeficonsParseStatus parse_status;
    DeficonsDatabase *parsed_database = NULL;
    DeficonsCheckDatabaseScope active_database_scope;
    DeficonsCheckDatabaseScope persistent_database_scope;
    DosOutput ini_output;
    DeficonsIniWriter ini_writer;
    DeficonsIniError ini_error;
    DeficonsIniStatus ini_status;
    DeficonsImportArgsStatus import_args_status;
    DeficonsDeleteArgsStatus delete_args_status;
    DeficonsImportAmigaStatus import_status;
    DeficonsImportArgs import_arguments;
    DeficonsDeleteArgs delete_arguments;
    DeficonsMoveArgs move_arguments;
    DeficonsRenameArgs rename_arguments;
    DeficonsMergePosition import_position = DEFICONS_MERGE_LAST_CHILD;
    size_t info_type_index = 0;
    int type_lookup;
    int command_result;
    int exit_code = RETURN_ERROR;
    int selected_clone_modes;
    int selected_mutation_flags;
    int selected_position_args;
    int mutation_replace = 0;
    int mutation_usesource = 0;
    int mutation_clear = 0;
    IconToolTypeAction tooltype_action = ICON_TOOLTYPE_VALUE;
    int check_verbose = 0;
    int check_all = 0;
    int check_quiet = 0;
    int unsafe_enabled = 0;
    enum StartupAction startup_action;
    DeficonsWorkbenchVersions workbench_versions;
    DeficonsWorkbenchDecision workbench_decision;
    static IconCloneReport clone_report;
    static IconMutationReport mutation_report;
    static DeficonsTestReport test_report;
    IconMutationRequest mutation_request;
#ifdef DEFICONS_NATIVE_MUTATION_TEST
    /* Isolate native CLI write tests without replacing system assignments. */
    static const IconMutationRoots mutation_roots = {
        "RAM:DefIconsCLI-P2-Native-CLI/Active/Sys",
        "Workbench:DefIconsCLI-Phase2-Completion-20261127/NativeCLI/Persistent/Sys"
    };
#else
    static const IconMutationRoots mutation_roots = {
        "ENV:Sys",
        "ENVARC:Sys"
    };
#endif
    IconResolver resolver;
    int resolver_initialized = 0;
    int icon_library_open = 0;
    int database_available = 1;
    DeficonsDatabaseEditMode database_edit_mode =
        DEFICONS_DATABASE_EDIT_OFFLINE;

    memset(&resolver, 0, sizeof(resolver));
    memset(&active_database_scope, 0, sizeof(active_database_scope));
    memset(&persistent_database_scope, 0,
           sizeof(persistent_database_scope));
    active_database_scope.label = "Active";
    active_database_scope.path = DATABASE_ACTIVE_PATH;
    persistent_database_scope.label = "Persistent";
    persistent_database_scope.path = DATABASE_PERSISTENT_PATH;
    raw_command_line = (const char *)GetArgStr();
    startup_action = classify_startup_arguments(raw_command_line);
    if (startup_action == STARTUP_INTRO)
    {
        if (!print_intro())
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot write the introduction.\n");
            return RETURN_ERROR;
        }
        return RETURN_OK;
    }
    if (startup_action == STARTUP_HELP)
    {
        if (!print_full_help())
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot write the HELP reference.\n");
            return RETURN_ERROR;
        }
        return RETURN_OK;
    }
    if (startup_action == STARTUP_HELP_ARGUMENTS)
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: HELP does not accept arguments.\n");
        print_usage();
        return RETURN_ERROR;
    }
    read_args = ReadArgs(DEFICONS_READARGS_TEMPLATE, arguments, NULL);
    if (read_args == NULL)
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Invalid command-line arguments.\n");
        print_usage();
        return RETURN_ERROR;
    }

    command = (const char *)(ULONG)arguments[0];
    if (arguments[19] != 0 &&
        !icon_resolver_name_equal(command, "SETTOOL"))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: CLEAR is valid only for SETTOOL.\n");
        print_usage();
        FreeArgs(read_args);
        return RETURN_ERROR;
    }
    unsafe_enabled = arguments[18] != 0;
    if (unsafe_enabled && !deficons_command_accepts_unsafe(command))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: TEST does not support UNSAFE.\n");
        print_usage();
        FreeArgs(read_args);
        return RETURN_ERROR;
    }
    deficons_workbench_probe_amiga(&workbench_versions);
    workbench_decision =
        deficons_workbench_decide(&workbench_versions, unsafe_enabled);
    if (!deficons_workbench_print_diagnostic(
            stderr, &workbench_versions, workbench_decision) &&
        workbench_decision != DEFICONS_WORKBENCH_ACCEPTED)
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Cannot write the Workbench compatibility diagnostic.\n");
        FreeArgs(read_args);
        return RETURN_ERROR;
    }
    if (workbench_decision == DEFICONS_WORKBENCH_REJECTED)
    {
        FreeArgs(read_args);
        return (int)deficons_workbench_return_code(workbench_decision);
    }

    mode_text = (const char *)(ULONG)arguments[1];
    type_text = (const char *)(ULONG)arguments[2];
    icon_path_text = (const char *)(ULONG)arguments[3];
    tool_path_text = (const char *)(ULONG)arguments[4];
    database_path_text = (const char *)(ULONG)arguments[10];
    ini_path_text = (const char *)(ULONG)arguments[11];
    file_path_text = (const char *)(ULONG)arguments[11];
    output_path_text = (const char *)(ULONG)arguments[12];
    expected_type_text = (const char *)(ULONG)arguments[17];
    parent_type_text = (const char *)(ULONG)arguments[20];
    new_name_text = (const char *)(ULONG)arguments[21];
    tooltype_key_text = (const char *)(ULONG)arguments[23];
    tooltype_value_text = (const char *)(ULONG)arguments[24];
    scope_text = (const char *)(ULONG)arguments[28];
    if ((tooltype_key_text != NULL || tooltype_value_text != NULL ||
         arguments[25] != 0 || arguments[26] != 0 ||
         arguments[27] != 0) &&
        !icon_resolver_name_equal(command, "SETTOOLTYPE") &&
        !icon_resolver_name_equal(command, "DELETETOOLTYPE"))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: ToolType arguments are valid only for "
                "SETTOOLTYPE and DELETETOOLTYPE.\n");
        print_usage();
        FreeArgs(read_args);
        return RETURN_ERROR;
    }
    selected_clone_modes = (arguments[5] != 0) +
                           (arguments[6] != 0) +
                           (arguments[7] != 0);
    selected_mutation_flags = selected_clone_modes;
    selected_position_args = (arguments[13] != 0) +
                             (arguments[14] != 0) +
                             (arguments[15] != 0) +
                             (arguments[16] != 0);
    if ((parent_type_text != NULL &&
         !icon_resolver_name_equal(command, "MOVE")) ||
        (new_name_text != NULL &&
         !icon_resolver_name_equal(command, "RENAME")) ||
        (arguments[22] != 0 &&
         !icon_resolver_name_equal(command, "DELETE")))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: PARENT, NEWNAME or RECURSIVE "
                "was supplied to an unsupported command.\n");
        print_usage();
        FreeArgs(read_args);
        return RETURN_ERROR;
    }
    if (expected_type_text != NULL &&
        !icon_resolver_name_equal(command, "TEST"))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: EXPECT is only valid with TEST.\n");
        print_usage();
        FreeArgs(read_args);
        return RETURN_ERROR;
    }
    if (scope_text != NULL &&
        !icon_resolver_name_equal(command, "BACKUPICON"))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: SCOPE is valid only for BACKUPICON.\n");
        print_usage();
        FreeArgs(read_args);
        return RETURN_ERROR;
    }
    if (icon_resolver_name_equal(command, "EXPORT"))
    {
        is_export_command = 1;
        if (mode_text == NULL ||
            !icon_resolver_name_equal(mode_text, "INI") ||
            icon_path_text != NULL ||
            tool_path_text != NULL || ini_path_text != NULL ||
            output_path_text != NULL || selected_clone_modes != 0 ||
            arguments[8] != 0 || arguments[9] != 0 ||
            selected_position_args != 0)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: EXPORT requires INI and accepts only TYPE=<name> and DATABASE=<path>.\n");
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
    }
    else if (icon_resolver_name_equal(command, "IMPORT"))
    {
        is_import_command = 1;
        import_arguments.mode = mode_text;
        import_arguments.file = ini_path_text;
        import_arguments.output = output_path_text;
        import_arguments.database = database_path_text;
        import_arguments.first = arguments[13] != 0;
        import_arguments.last = arguments[14] != 0;
        import_arguments.before = (const char *)(ULONG)arguments[15];
        import_arguments.after = (const char *)(ULONG)arguments[16];
        import_arguments.type = type_text;
        import_arguments.icon = icon_path_text;
        import_arguments.tool = tool_path_text;
        import_arguments.replace = arguments[8] != 0;
        import_arguments.dryrun = arguments[5] != 0;
        import_arguments.apply = arguments[6] != 0;
        import_arguments.save = arguments[7] != 0;
        import_arguments.forbidden_switches = arguments[9] != 0;
        import_arguments.raw_command_line = raw_command_line;
        import_args_status =
            deficons_import_validate_args(&import_arguments);
        if (import_args_status != DEFICONS_IMPORT_ARGS_OK)
        {
            deficons_diagnostic_printf( "DefIconsCLI: Error: %s.\n",
                    deficons_import_args_status_message(
                        import_args_status));
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        database_edit_mode = arguments[6] != 0
            ? DEFICONS_DATABASE_EDIT_APPLY
            : arguments[7] != 0
                ? DEFICONS_DATABASE_EDIT_SAVE
                : output_path_text == NULL
                    ? DEFICONS_DATABASE_EDIT_DRYRUN
                    : DEFICONS_DATABASE_EDIT_OFFLINE;
        if (import_arguments.first)
        {
            import_position = DEFICONS_MERGE_FIRST_CHILD;
        }
        else if (import_arguments.before != NULL)
        {
            import_position = DEFICONS_MERGE_BEFORE_TYPE;
            reference_type_text = import_arguments.before;
        }
        else if (import_arguments.after != NULL)
        {
            import_position = DEFICONS_MERGE_AFTER_TYPE;
            reference_type_text = import_arguments.after;
        }
    }
    else if (icon_resolver_name_equal(command, "DELETE"))
    {
        is_delete_command = 1;
        delete_arguments.type = type_text;
        delete_arguments.output = output_path_text;
        delete_arguments.database = database_path_text;
        delete_arguments.mode = mode_text;
        delete_arguments.file = ini_path_text;
        delete_arguments.icon = icon_path_text;
        delete_arguments.tool = tool_path_text;
        delete_arguments.first = arguments[13] != 0;
        delete_arguments.last = arguments[14] != 0;
        delete_arguments.before = (const char *)(ULONG)arguments[15];
        delete_arguments.after = (const char *)(ULONG)arguments[16];
        delete_arguments.dryrun = arguments[5] != 0;
        delete_arguments.apply = arguments[6] != 0;
        delete_arguments.save = arguments[7] != 0;
        delete_arguments.recursive = arguments[22] != 0;
        delete_arguments.forbidden_switches =
            arguments[8] != 0 || arguments[9] != 0;
        delete_arguments.raw_command_line = raw_command_line;
        delete_args_status =
            deficons_delete_validate_args(&delete_arguments);
        if (delete_args_status != DEFICONS_DELETE_ARGS_OK)
        {
            deficons_diagnostic_printf( "DefIconsCLI: Error: %s.\n",
                    deficons_delete_args_status_message(
                        delete_args_status));
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        database_edit_mode = arguments[6] != 0
            ? DEFICONS_DATABASE_EDIT_APPLY
            : arguments[7] != 0
                ? DEFICONS_DATABASE_EDIT_SAVE
                : output_path_text == NULL
                    ? DEFICONS_DATABASE_EDIT_DRYRUN
                    : DEFICONS_DATABASE_EDIT_OFFLINE;
    }
    else if (icon_resolver_name_equal(command, "MOVE"))
    {
        is_move_command = 1;
        move_arguments.type = type_text;
        move_arguments.parent = parent_type_text;
        move_arguments.first = arguments[13] != 0;
        move_arguments.last = arguments[14] != 0;
        move_arguments.before = (const char *)(ULONG)arguments[15];
        move_arguments.after = (const char *)(ULONG)arguments[16];
        move_arguments.output = output_path_text;
        move_arguments.database = database_path_text;
        move_arguments.dryrun = arguments[5] != 0;
        move_arguments.apply = arguments[6] != 0;
        move_arguments.save = arguments[7] != 0;
        move_arguments.forbidden_switches =
            mode_text != NULL || icon_path_text != NULL ||
            tool_path_text != NULL || ini_path_text != NULL ||
            arguments[8] != 0 || arguments[9] != 0 ||
            arguments[19] != 0 || new_name_text != NULL ||
            arguments[22] != 0;
        move_arguments.raw_command_line = raw_command_line;
        delete_args_status =
            deficons_move_validate_args(&move_arguments);
        if (delete_args_status != DEFICONS_DELETE_ARGS_OK)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: MOVE arguments are invalid: %s.\n",
                    deficons_delete_args_status_message(delete_args_status));
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        database_edit_mode = arguments[6] != 0
            ? DEFICONS_DATABASE_EDIT_APPLY
            : arguments[7] != 0
                ? DEFICONS_DATABASE_EDIT_SAVE
                : output_path_text == NULL
                    ? DEFICONS_DATABASE_EDIT_DRYRUN
                    : DEFICONS_DATABASE_EDIT_OFFLINE;
        if (move_arguments.first)
        {
            import_position = DEFICONS_MERGE_FIRST_CHILD;
        }
        else if (move_arguments.before != NULL)
        {
            import_position = DEFICONS_MERGE_BEFORE_TYPE;
            reference_type_text = move_arguments.before;
        }
        else if (move_arguments.after != NULL)
        {
            import_position = DEFICONS_MERGE_AFTER_TYPE;
            reference_type_text = move_arguments.after;
        }
    }
    else if (icon_resolver_name_equal(command, "RENAME"))
    {
        is_rename_command = 1;
        rename_arguments.type = type_text;
        rename_arguments.new_name = new_name_text;
        rename_arguments.output = output_path_text;
        rename_arguments.database = database_path_text;
        rename_arguments.dryrun = arguments[5] != 0;
        rename_arguments.apply = arguments[6] != 0;
        rename_arguments.save = arguments[7] != 0;
        rename_arguments.forbidden_switches =
            mode_text != NULL || icon_path_text != NULL ||
            tool_path_text != NULL || ini_path_text != NULL ||
            arguments[8] != 0 || arguments[9] != 0 ||
            arguments[13] != 0 || arguments[14] != 0 ||
            arguments[15] != 0 || arguments[16] != 0 ||
            arguments[19] != 0 || parent_type_text != NULL ||
            arguments[22] != 0;
        rename_arguments.raw_command_line = raw_command_line;
        delete_args_status =
            deficons_rename_validate_args(&rename_arguments);
        if (delete_args_status != DEFICONS_DELETE_ARGS_OK)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: RENAME arguments are invalid: %s.\n",
                    deficons_delete_args_status_message(delete_args_status));
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        database_edit_mode = arguments[6] != 0
            ? DEFICONS_DATABASE_EDIT_APPLY
            : arguments[7] != 0
                ? DEFICONS_DATABASE_EDIT_SAVE
                : output_path_text == NULL
                    ? DEFICONS_DATABASE_EDIT_DRYRUN
                    : DEFICONS_DATABASE_EDIT_OFFLINE;
    }
    else if (icon_resolver_name_equal(command, "BACKUP"))
    {
        is_backup_command = 1;
        {
            DeficonsBackupArgs backup_arguments;
            DeficonsBackupArgsStatus backup_args_status;
            backup_arguments.file = file_path_text;
            backup_arguments.database = database_path_text;
            backup_arguments.raw_command_line = raw_command_line;
            backup_args_status =
                deficons_backup_validate_args(&backup_arguments);
            if (backup_args_status != DEFICONS_BACKUP_ARGS_OK)
            {
                deficons_diagnostic_printf("DefIconsCLI: Error: %s.\n",
                    deficons_backup_args_status_message(
                        backup_args_status));
                print_usage();
                FreeArgs(read_args);
                return RETURN_ERROR;
            }
        }
        if (file_path_text == NULL ||
            mode_text != NULL || type_text != NULL ||
            icon_path_text != NULL || tool_path_text != NULL ||
            selected_clone_modes != 0 || arguments[8] != 0 ||
            arguments[9] != 0 || output_path_text != NULL ||
            selected_position_args != 0)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: BACKUP requires FILE=<backup-file> and accepts only DATABASE=<path>.\n");
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
    }
    else if (icon_resolver_name_equal(command, "RESTORE"))
    {
        is_restore_command = 1;
        {
            DeficonsBackupArgs restore_arguments;
            DeficonsBackupArgsStatus restore_args_status;
            restore_arguments.file = file_path_text;
            restore_arguments.database = database_path_text;
            restore_arguments.raw_command_line = raw_command_line;
            restore_args_status =
                deficons_backup_validate_args(&restore_arguments);
            if (restore_args_status != DEFICONS_BACKUP_ARGS_OK)
            {
                deficons_diagnostic_printf("DefIconsCLI: Error: %s.\n",
                    deficons_backup_args_status_message(
                        restore_args_status));
                print_usage();
                FreeArgs(read_args);
                return RETURN_ERROR;
            }
        }
        if (file_path_text == NULL ||
            mode_text != NULL || type_text != NULL ||
            icon_path_text != NULL || tool_path_text != NULL ||
            selected_clone_modes > 1 || arguments[8] != 0 ||
            arguments[9] != 0 || output_path_text != NULL ||
            selected_position_args != 0)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: RESTORE requires FILE=<backup-file>, permits DATABASE=<path>, and accepts at most one of DRYRUN, APPLY and SAVE.\n");
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
    }
    else if (icon_resolver_name_equal(command, "TEST"))
    {
        is_test_command = 1;
        if (database_path_text != NULL)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: DATABASE cannot be used with TEST. "
                    "TEST operates exclusively on the active DefIcons database.\n");
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        if (mode_text == NULL || type_text != NULL ||
            icon_path_text != NULL || tool_path_text != NULL ||
            selected_clone_modes != 0 || arguments[8] != 0 ||
            arguments[9] != 0 || ini_path_text != NULL ||
            output_path_text != NULL || selected_position_args != 0)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: TEST requires <filename> and optionally EXPECT <type>.\n");
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        if (strlen(mode_text) >= sizeof(file_path_copy))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: The file path exceeds %u characters.\n",
                    (unsigned int)(sizeof(file_path_copy) - 1));
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        if (expected_type_text != NULL &&
            strlen(expected_type_text) >= DEFICONS_MAX_TYPE_NAME)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: The EXPECT type exceeds %u characters.\n",
                    (unsigned int)(DEFICONS_MAX_TYPE_NAME - 1));
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        if (expected_type_text != NULL)
        {
            strcpy(expected_type_copy, expected_type_text);
            expected_type_text = expected_type_copy;
        }
        strcpy(file_path_copy, mode_text);
        mode_text = NULL;
        uses_icon_resolver = 1;
    }
    else if (icon_resolver_name_equal(command, "INFO"))
    {
        is_info_command = 1;
        if (mode_text != NULL || type_text == NULL ||
            selected_clone_modes != 0 || icon_path_text != NULL ||
            tool_path_text != NULL || arguments[8] != 0 ||
            arguments[9] != 0 ||
            ini_path_text != NULL || output_path_text != NULL ||
            selected_position_args != 0)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: INFO requires TYPE=<name> and optionally DATABASE=<path>.\n");
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        uses_icon_resolver = 1;
    }
    else if (icon_resolver_name_equal(command, "CHECK"))
    {
        int positional_all =
            mode_text != NULL && icon_resolver_name_equal(mode_text, "ALL");
        int positional_verbose =
            mode_text != NULL &&
            icon_resolver_name_equal(mode_text, "VERBOSE");
        int switch_verbose = arguments[29] != 0;
        int switch_quiet = arguments[30] != 0;

        is_check_command = 1;
        if ((mode_text != NULL &&
             !positional_all && !positional_verbose) ||
            icon_path_text != NULL || tool_path_text != NULL ||
            selected_clone_modes != 0 || arguments[8] != 0 ||
            arguments[9] != 0 || ini_path_text != NULL ||
            output_path_text != NULL || selected_position_args != 0 ||
            ((positional_verbose || switch_verbose) && switch_quiet) ||
            (positional_verbose && switch_verbose) ||
            (switch_quiet && !positional_all) ||
            (positional_all && type_text != NULL) ||
            (positional_all && database_path_text != NULL))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: CHECK accepts VERBOSE, TYPE=<name> and DATABASE=<path>, or CHECK ALL with one of VERBOSE and QUIET.\n");
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        check_all = positional_all;
        check_verbose = positional_verbose || switch_verbose;
        check_quiet = switch_quiet;
        uses_icon_resolver = 1;
    }
    else if (icon_resolver_name_equal(command, "CLONEICON"))
    {
        is_clone_command = 1;
        if (mode_text != NULL || type_text == NULL ||
            selected_clone_modes > 1 || icon_path_text != NULL ||
            tool_path_text != NULL || arguments[8] != 0 ||
            arguments[9] != 0 || database_path_text != NULL ||
            ini_path_text != NULL || output_path_text != NULL ||
            selected_position_args != 0)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: CLONEICON requires TYPE=<name> and at most one mode.\n");
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        if (arguments[6] != 0)
        {
            clone_mode = ICON_CLONE_APPLY;
        }
        else if (arguments[7] != 0)
        {
            clone_mode = ICON_CLONE_SAVE;
        }
        uses_icon_resolver = 1;
    }
    else if (icon_resolver_name_equal(command, "BACKUPICON"))
    {
        is_backupicon_command = 1;
        is_mutation_command = 1;
        mutation_kind = ICON_MUTATION_BACKUPICON;
        mutation_replace = arguments[8] != 0;
        if (mode_text != NULL || type_text == NULL || file_path_text == NULL ||
            icon_path_text != NULL || tool_path_text != NULL ||
            selected_mutation_flags != 0 || arguments[9] != 0 ||
            database_path_text != NULL || output_path_text != NULL ||
            selected_position_args != 0 || arguments[19] != 0)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: BACKUPICON requires TYPE=<name> and FILE=<backup>, with optional SCOPE and REPLACE.\n");
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        if (scope_text != NULL)
        {
            if (icon_resolver_name_equal(scope_text, "ACTIVE"))
            {
                mutation_backup_scope = ICON_BACKUP_SCOPE_ACTIVE;
            }
            else if (icon_resolver_name_equal(scope_text, "PERSISTENT"))
            {
                mutation_backup_scope = ICON_BACKUP_SCOPE_PERSISTENT;
            }
            else if (icon_resolver_name_equal(scope_text, "EFFECTIVE"))
            {
                mutation_backup_scope = ICON_BACKUP_SCOPE_EFFECTIVE;
            }
            else
            {
                deficons_diagnostic_printf(
                        "DefIconsCLI: Error: SCOPE must be ACTIVE, PERSISTENT or EFFECTIVE.\n");
                print_usage();
                FreeArgs(read_args);
                return RETURN_ERROR;
            }
        }
        uses_icon_resolver = 1;
    }
    else if (icon_resolver_name_equal(command, "RESTOREICON"))
    {
        is_restoreicon_command = 1;
        is_mutation_command = 1;
        mutation_kind = ICON_MUTATION_RESTOREICON;
        mutation_replace = arguments[8] != 0;
        if (mode_text != NULL || type_text == NULL || file_path_text == NULL ||
            icon_path_text != NULL || tool_path_text != NULL ||
            selected_mutation_flags > 1 || arguments[9] != 0 ||
            database_path_text != NULL || output_path_text != NULL ||
            selected_position_args != 0 || arguments[19] != 0)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: RESTOREICON requires TYPE=<name>, FILE=<backup> and at most one mode.\n");
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        if (arguments[6] != 0)
        {
            mutation_mode = ICON_MUTATION_APPLY;
        }
        else if (arguments[7] != 0)
        {
            mutation_mode = ICON_MUTATION_SAVE;
        }
        uses_icon_resolver = 1;
    }
    else if (icon_resolver_name_equal(command, "SETICON") ||
             icon_resolver_name_equal(command, "SETTOOL") ||
             icon_resolver_name_equal(command, "SETTOOLTYPE") ||
             icon_resolver_name_equal(command, "DELETETOOLTYPE") ||
             icon_resolver_name_equal(command, "DELETEICON"))
    {
        int is_tooltype_command =
            icon_resolver_name_equal(command, "SETTOOLTYPE") ||
            icon_resolver_name_equal(command, "DELETETOOLTYPE");
        int selected_tooltype_actions =
            (tooltype_value_text != NULL) + (arguments[25] != 0) +
            (arguments[26] != 0) + (arguments[27] != 0);

        is_mutation_command = 1;
        mutation_kind = icon_resolver_name_equal(command, "SETICON")
            ? ICON_MUTATION_SETICON
            : icon_resolver_name_equal(command, "SETTOOL")
                ? ICON_MUTATION_SETTOOL
                : icon_resolver_name_equal(command, "SETTOOLTYPE")
                    ? ICON_MUTATION_SETTOOLTYPE
                    : icon_resolver_name_equal(command, "DELETETOOLTYPE")
                        ? ICON_MUTATION_DELETETOOLTYPE
                        : ICON_MUTATION_DELETEICON;
        mutation_replace = arguments[8] != 0;
        mutation_usesource = arguments[9] != 0;
        mutation_clear = arguments[19] != 0;
        if (mode_text != NULL || type_text == NULL ||
            selected_mutation_flags > 1 ||
            (mutation_kind == ICON_MUTATION_SETICON &&
             (icon_path_text == NULL || tool_path_text != NULL)) ||
            (mutation_kind == ICON_MUTATION_SETTOOL &&
            (((tool_path_text == NULL) != mutation_clear) ||
             icon_path_text != NULL ||
              mutation_usesource)) ||
            (is_tooltype_command &&
             (tooltype_key_text == NULL ||
              icon_path_text != NULL || tool_path_text != NULL ||
              mutation_clear || mutation_usesource ||
              (mutation_kind == ICON_MUTATION_DELETETOOLTYPE &&
               selected_tooltype_actions != 0) ||
              (mutation_kind == ICON_MUTATION_SETTOOLTYPE &&
               selected_tooltype_actions != 1))) ||
            (!is_tooltype_command &&
             (tooltype_key_text != NULL ||
              selected_tooltype_actions != 0)) ||
            (mutation_kind == ICON_MUTATION_DELETEICON &&
             (icon_path_text != NULL || tool_path_text != NULL ||
              mutation_replace || mutation_usesource || mutation_clear)) ||
            selected_position_args != 0 ||
            database_path_text != NULL || ini_path_text != NULL ||
            output_path_text != NULL)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: %s requires TYPE and its matching ICON or TOOL argument, with at most one mode.\n",
                    command);
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        if (tooltype_value_text != NULL)
        {
            tooltype_action = ICON_TOOLTYPE_VALUE;
        }
        else if (arguments[25] != 0)
        {
            tooltype_action = ICON_TOOLTYPE_FLAG;
        }
        else if (arguments[26] != 0)
        {
            tooltype_action = ICON_TOOLTYPE_ENABLE;
        }
        else if (arguments[27] != 0)
        {
            tooltype_action = ICON_TOOLTYPE_DISABLE;
        }
        else
        {
            tooltype_action = ICON_TOOLTYPE_DELETE;
        }
        if (arguments[6] != 0)
        {
            mutation_mode = ICON_MUTATION_APPLY;
        }
        else if (arguments[7] != 0)
        {
            mutation_mode = ICON_MUTATION_SAVE;
        }
        if (mutation_usesource)
        {
            mutation_policy = ICON_MUTATION_USE_SOURCE;
        }
        uses_icon_resolver = 1;
    }
    else if (!icon_resolver_name_equal(command, "LIST"))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Unsupported command: %s.\n", command);
        print_usage();
        FreeArgs(read_args);
        return RETURN_ERROR;
    }
    else if (type_text != NULL || selected_clone_modes != 0 ||
             icon_path_text != NULL || tool_path_text != NULL ||
             arguments[8] != 0 || arguments[9] != 0 ||
             selected_position_args != 0 ||
             ini_path_text != NULL || output_path_text != NULL ||
             scope_text != NULL || arguments[30] != 0 ||
             (arguments[29] != 0 && mode_text != NULL))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: LIST accepts only one display mode and DATABASE=<path>.\n");
        print_usage();
        FreeArgs(read_args);
        return RETURN_ERROR;
    }
    else if (mode_text != NULL)
    {
        if (icon_resolver_name_equal(mode_text, "FLAT"))
        {
            mode = DEFICONS_LIST_FLAT;
        }
        else if (icon_resolver_name_equal(mode_text, "VERBOSE"))
        {
            mode = DEFICONS_LIST_VERBOSE;
        }
        else if (icon_resolver_name_equal(mode_text, "ICONS"))
        {
            mode = DEFICONS_LIST_ICONS;
            uses_icon_resolver = 1;
        }
        else if (icon_resolver_name_equal(mode_text, "INHERITED"))
        {
            mode = DEFICONS_LIST_INHERITED;
            uses_icon_resolver = 1;
        }
        else
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Unsupported LIST mode: %s.\n",
                    mode_text);
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
    }
    else if (arguments[29] != 0)
    {
        mode = DEFICONS_LIST_VERBOSE;
    }
    if ((arguments[29] != 0 || arguments[30] != 0) &&
        !icon_resolver_name_equal(command, "CHECK") &&
        !icon_resolver_name_equal(command, "LIST"))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: VERBOSE and QUIET are supported only by "
                "CHECK and LIST modes that accept them.\n");
        print_usage();
        FreeArgs(read_args);
        return RETURN_ERROR;
    }
    if (type_text != NULL)
    {
        size_t type_text_length = strlen(type_text);
        if (type_text_length >= sizeof(type_text_copy))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: The TYPE name exceeds %u characters.\n",
                    (unsigned int)(sizeof(type_text_copy) - 1));
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        memcpy(type_text_copy, type_text, type_text_length + 1);
        type_text = type_text_copy;
    }
    if (icon_path_text != NULL)
    {
        size_t path_length = strlen(icon_path_text);
        if (path_length >= sizeof(icon_path_copy))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: The ICON path exceeds %u characters.\n",
                    (unsigned int)(sizeof(icon_path_copy) - 1));
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        memcpy(icon_path_copy, icon_path_text, path_length + 1);
        icon_path_text = icon_path_copy;
    }
    if (tool_path_text != NULL)
    {
        size_t path_length = strlen(tool_path_text);
        if (path_length >= sizeof(tool_path_copy))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: The TOOL path exceeds %u characters.\n",
                    (unsigned int)(sizeof(tool_path_copy) - 1));
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        memcpy(tool_path_copy, tool_path_text, path_length + 1);
        tool_path_text = tool_path_copy;
    }
    if (tooltype_key_text != NULL)
    {
        size_t key_length = strlen(tooltype_key_text);
        if (key_length >= sizeof(tooltype_key_copy))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: The ToolType KEY exceeds %u characters.\n",
                    (unsigned int)(sizeof(tooltype_key_copy) - 1));
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        memcpy(tooltype_key_copy, tooltype_key_text, key_length + 1);
        tooltype_key_text = tooltype_key_copy;
    }
    if (tooltype_value_text != NULL)
    {
        size_t value_length = strlen(tooltype_value_text);
        if (value_length >= sizeof(tooltype_value_copy))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: The ToolType VALUE exceeds %u characters.\n",
                    (unsigned int)(sizeof(tooltype_value_copy) - 1));
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        memcpy(tooltype_value_copy, tooltype_value_text, value_length + 1);
        tooltype_value_text = tooltype_value_copy;
    }
    if (database_path_text != NULL)
    {
        size_t path_length = strlen(database_path_text);
        if (path_length >= sizeof(database_path_copy))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: The DATABASE path exceeds %u characters.\n",
                    (unsigned int)(sizeof(database_path_copy) - 1));
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        memcpy(database_path_copy, database_path_text, path_length + 1);
        database_path_text = database_path_copy;
    }
    if (ini_path_text != NULL)
    {
        size_t path_length = strlen(ini_path_text);
        if (path_length >= sizeof(ini_path_copy))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: The FILE path exceeds %u characters.\n",
                    (unsigned int)(sizeof(ini_path_copy) - 1));
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        memcpy(ini_path_copy, ini_path_text, path_length + 1);
        ini_path_text = ini_path_copy;
        if (is_backup_command || is_restore_command ||
            is_backupicon_command || is_restoreicon_command)
        {
            memcpy(file_path_copy, ini_path_text, path_length + 1);
            file_path_text = file_path_copy;
        }
    }
    if (output_path_text != NULL)
    {
        size_t path_length = strlen(output_path_text);
        if (path_length >= sizeof(output_path_copy))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: The OUTPUT path exceeds %u characters.\n",
                    (unsigned int)(sizeof(output_path_copy) - 1));
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        memcpy(output_path_copy, output_path_text, path_length + 1);
        output_path_text = output_path_copy;
    }
    if (reference_type_text != NULL)
    {
        size_t reference_length = strlen(reference_type_text);
        if (reference_length >= sizeof(reference_type_copy))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: The position reference exceeds %u characters.\n",
                    (unsigned int)(sizeof(reference_type_copy) - 1));
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        memcpy(reference_type_copy, reference_type_text,
               reference_length + 1);
        reference_type_text = reference_type_copy;
    }
    if (parent_type_text != NULL)
    {
        size_t length = strlen(parent_type_text);
        if (length >= sizeof(parent_type_copy))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: The PARENT type exceeds %u characters.\n",
                    (unsigned int)(sizeof(parent_type_copy) - 1));
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        memcpy(parent_type_copy, parent_type_text, length + 1);
        parent_type_text = parent_type_copy;
    }
    if (new_name_text != NULL)
    {
        size_t length = strlen(new_name_text);
        if (length >= sizeof(new_name_copy))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: The NEWNAME value exceeds %u characters.\n",
                    (unsigned int)(sizeof(new_name_copy) - 1));
            print_usage();
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        memcpy(new_name_copy, new_name_text, length + 1);
        new_name_text = new_name_copy;
    }
    FreeArgs(read_args);

    if (is_backup_command)
    {
        DeficonsBackupStatus backup_status =
            deficons_backup_run(file_path_text, database_path_text);
        return backup_status == DEFICONS_BACKUP_OK
            ? RETURN_OK
            : backup_status == DEFICONS_BACKUP_OUT_OF_MEMORY
                ? RETURN_FAIL : RETURN_ERROR;
    }
    if (is_restore_command)
    {
        DeficonsRestoreMode restore_mode =
            arguments[5] != 0 ? DEFICONS_RESTORE_DRYRUN
            : arguments[6] != 0 ? DEFICONS_RESTORE_APPLY
            : arguments[7] != 0 ? DEFICONS_RESTORE_SAVE
            : DEFICONS_RESTORE_LEGACY;
        DeficonsBackupStatus restore_status =
            deficons_restore_run_mode(
                file_path_text, database_path_text, restore_mode);
        return restore_status == DEFICONS_BACKUP_OK
            ? RETURN_OK
            : restore_status == DEFICONS_BACKUP_OUT_OF_MEMORY
                ? RETURN_FAIL : RETURN_ERROR;
    }
    if (is_import_command)
    {
        const char *source_path = database_path_text;
        if (database_edit_mode != DEFICONS_DATABASE_EDIT_OFFLINE &&
            database_edit_mode != DEFICONS_DATABASE_EDIT_DRYRUN &&
            source_path == NULL)
        {
            source_path = DATABASE_ACTIVE_PATH;
        }
        else if (database_edit_mode == DEFICONS_DATABASE_EDIT_DRYRUN &&
                 source_path == NULL)
        {
            source_path = DATABASE_ACTIVE_PATH;
        }
        import_status = deficons_import_amiga_run_mode(
            ini_path_text, source_path, output_path_text,
            database_edit_mode,
            import_position, reference_type_text,
            import_arguments.replace);
        return import_status == DEFICONS_IMPORT_AMIGA_OK
            ? RETURN_OK
            : import_status == DEFICONS_IMPORT_AMIGA_WARNING
                ? RETURN_WARN
            : import_status == DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY
                ? RETURN_FAIL : RETURN_ERROR;
    }
    if (is_delete_command)
    {
        const char *source_path = database_path_text;
        if (database_edit_mode != DEFICONS_DATABASE_EDIT_OFFLINE &&
            source_path == NULL)
        {
            source_path = DATABASE_ACTIVE_PATH;
        }
        import_status = deficons_delete_amiga_run_mode(
            type_text, source_path, output_path_text,
            database_edit_mode, delete_arguments.recursive);
        return import_status == DEFICONS_IMPORT_AMIGA_OK
            ? RETURN_OK
            : import_status == DEFICONS_IMPORT_AMIGA_WARNING
                ? RETURN_WARN
            : import_status == DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY
                ? RETURN_FAIL : RETURN_ERROR;
    }
    if (is_move_command)
    {
        const char *source_path = database_path_text;
        if (database_edit_mode != DEFICONS_DATABASE_EDIT_OFFLINE &&
            source_path == NULL)
        {
            source_path = DATABASE_ACTIVE_PATH;
        }
        import_status = deficons_move_amiga_run_mode(
            type_text, parent_type_text,
            source_path, output_path_text,
            database_edit_mode, import_position, reference_type_text);
        return import_status == DEFICONS_IMPORT_AMIGA_OK
            ? RETURN_OK
            : import_status == DEFICONS_IMPORT_AMIGA_WARNING
                ? RETURN_WARN
            : import_status == DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY
                ? RETURN_FAIL : RETURN_ERROR;
    }
    if (is_rename_command)
    {
        const char *source_path = database_path_text;
        if (database_edit_mode != DEFICONS_DATABASE_EDIT_OFFLINE &&
            source_path == NULL)
        {
            source_path = DATABASE_ACTIVE_PATH;
        }
        import_status = deficons_rename_amiga_run_mode(
            type_text, new_name_text, source_path, output_path_text,
            database_edit_mode);
        return import_status == DEFICONS_IMPORT_AMIGA_OK
            ? RETURN_OK
            : import_status == DEFICONS_IMPORT_AMIGA_WARNING
                ? RETURN_WARN
            : import_status == DEFICONS_IMPORT_AMIGA_OUT_OF_MEMORY
                ? RETURN_FAIL : RETURN_ERROR;
    }

    if (is_check_command && check_all)
    {
        int active_loaded =
            load_check_database_scope(&active_database_scope);
        int persistent_loaded =
            load_check_database_scope(&persistent_database_scope);

        if (!active_loaded || !persistent_loaded)
        {
            deficons_free_database(active_database_scope.database);
            deficons_free_database(persistent_database_scope.database);
            return RETURN_FAIL;
        }
        if (active_database_scope.state ==
                DEFICONS_CHECK_DATABASE_VALID)
        {
            parsed_database = active_database_scope.database;
            database_source = active_database_scope.path;
        }
        else if (persistent_database_scope.state ==
                     DEFICONS_CHECK_DATABASE_VALID)
        {
            parsed_database = persistent_database_scope.database;
            database_source = persistent_database_scope.path;
        }
        else
        {
            parsed_database = NULL;
            database_source =
                "(no valid installed recognition database)";
        }
        if (parsed_database != NULL)
        {
            types = parsed_database->types;
            type_count = parsed_database->type_count;
        }
        parse_status = DEFICONS_PARSE_OK;
        database_available = parsed_database != NULL;
        read_result = 1;
    }
    else if (is_test_command)
    {
        database_source = DATABASE_ACTIVE_PATH;
        read_result = read_database_path(database_source,
                                         &database, &database_size,
                                         &dos_error);
    }
    else if (database_path_text != NULL)
    {
        database_source = database_path_text;
        read_result = read_database_path(database_path_text,
                                         &database, &database_size,
                                         &dos_error);
    }
    else
    {
        read_result = read_database(&database, &database_size, &dos_error,
                                    &database_source);
    }
    if (!(is_check_command && check_all) && read_result == 0)
    {
        if (is_test_command)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Warning: The active DefIcons database is unavailable.\n"
                    "  File: %s\n"
                    "  DOS error: %ld\n"
                    "  Type hierarchy: Not included in the TEST report.\n",
                    DATABASE_ACTIVE_PATH, (long)dos_error);
        }
        else if (database_path_text != NULL)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot open the DefIcons database.\n"
                    "  File: %s\n",
                    database_path_text);
            deficons_diagnostic_dos_error((long)dos_error);
        }
        else if (dos_error == ERROR_OBJECT_NOT_FOUND ||
            dos_error == ERROR_DIR_NOT_FOUND)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: No DefIcons database was found.\n"
                    "  Searched: ENV:, ENVARC:, %s.\n",
                    DATABASE_DEFAULT_PATH);
        }
        else
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot open a DefIcons database.\n"
                    "  Searched: ENV:, ENVARC:, %s\n",
                    DATABASE_DEFAULT_PATH);
            deficons_diagnostic_dos_error((long)dos_error);
        }
        if (!is_test_command)
        {
            return RETURN_ERROR;
        }
        database_available = 0;
    }
    if (!(is_check_command && check_all) && read_result == -1)
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Insufficient memory to read the DefIcons database.\n");
        if (!is_test_command)
        {
            return RETURN_FAIL;
        }
        database_available = 0;
    }
    if (!(is_check_command && check_all) && read_result == -2)
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: The DefIcons database exceeds the %lu-byte limit.\n",
                (unsigned long)DEFICONS_MAX_DATABASE_SIZE);
        if (!is_test_command)
        {
            return RETURN_ERROR;
        }
        database_available = 0;
    }
    if (!(is_check_command && check_all) && read_result == -3)
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Cannot read the DefIcons database.\n"
                "  File: %s\n",
                database_source);
        deficons_diagnostic_dos_error((long)dos_error);
        if (!is_test_command)
        {
            return RETURN_ERROR;
        }
        database_available = 0;
    }
    if (!(is_check_command && check_all) &&
        database_available && !is_test_command &&
        database_path_text == NULL &&
        strcmp(database_source, DATABASE_ACTIVE_PATH) != 0)
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Info: The active database is unavailable.\n"
                "  Using persistent database: %s.\n",
                database_source);
    }

    if (!database_available && !(is_check_command && check_all))
    {
        parse_status = DEFICONS_PARSE_OK;
        database_source = "(DefIcons database unavailable; hierarchy omitted)";
    }
    else if ((is_check_command && check_all))
    {
        parse_status = DEFICONS_PARSE_OK;
    }
    else if (is_export_command || is_check_command)
    {
        parse_status = deficons_parse_database(database, database_size,
                                               &parsed_database,
                                               &parse_error);
        if (parse_status == DEFICONS_PARSE_OK)
        {
            types = parsed_database->types;
            type_count = parsed_database->type_count;
        }
    }
    else
    {
        parse_status = deficons_parse(database, database_size,
                                      &types, &type_count, &parse_error);
    }
    free(database);
    if (parse_status != DEFICONS_PARSE_OK)
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Cannot parse the DefIcons database.\n"
                "  File: %s\n"
                "  Reason: %s\n"
                "  Byte: %lu.\n",
                database_source,
                deficons_parse_status_message(parse_status),
                (unsigned long)parse_error.offset);
        if (is_test_command)
        {
            type_count = 0;
            types = NULL;
            parse_status = DEFICONS_PARSE_OK;
            database_source =
                "(DefIcons database unreadable; hierarchy omitted)";
        }
        else if (parse_status == DEFICONS_PARSE_OUT_OF_MEMORY)
        {
            return RETURN_FAIL;
        }
        else
        {
            return RETURN_ERROR;
        }
    }

    if (is_export_command)
    {
        if (type_text != NULL)
        {
            type_lookup = icon_resolver_find_type(types, type_count,
                                                  type_text,
                                                  &info_type_index);
            if (type_lookup == 0)
            {
                deficons_diagnostic_printf(
                        "DefIconsCLI: Error: Unknown DefIcons type: %s.\n",
                        type_text);
                deficons_free_database(parsed_database);
                return RETURN_ERROR;
            }
            if (type_lookup < 0)
            {
                deficons_diagnostic_printf(
                        "DefIconsCLI: Error: Ambiguous DefIcons type name: %s.\n",
                        type_text);
                deficons_free_database(parsed_database);
                return RETURN_ERROR;
            }
        }
        ini_output.handle = Output();
        ini_output.error_code = 0;
        ini_writer.write = write_dos_output;
        ini_writer.context = &ini_output;
        if (type_text == NULL)
        {
            ini_status = deficons_ini_export(
                parsed_database, &ini_writer, &ini_error);
        }
        else
        {
            ini_status = deficons_ini_export_type(
                parsed_database, info_type_index, &ini_writer, &ini_error);
        }
        if (ini_status != DEFICONS_INI_OK)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot complete INI export.\n"
                    "  Reason: %s\n"
                    "  Byte: %lu",
                    deficons_ini_status_message(ini_status),
                    (unsigned long)ini_error.offset);
            if (ini_output.error_code != 0)
            {
                deficons_diagnostic_printf( "\n  DOS error: %ld",
                        (long)ini_output.error_code);
            }
            deficons_diagnostic_printf( "\n");
            deficons_free_database(parsed_database);
            return RETURN_ERROR;
        }
        if (!Flush(ini_output.handle))
        {
            LONG flush_error = IoErr();
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot complete INI export.\n"
                    "  DOS error: %ld.\n",
                    (long)flush_error);
            deficons_free_database(parsed_database);
            return RETURN_ERROR;
        }
        deficons_free_database(parsed_database);
        return type_count == 0 ? RETURN_WARN : RETURN_OK;
    }

    if (is_info_command || is_clone_command || is_mutation_command ||
        (is_check_command && type_text != NULL))
    {
        type_lookup = icon_resolver_find_type(types, type_count,
                                              type_text, &info_type_index);
        if (type_lookup == 0)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Unknown DefIcons type: %s.\n",
                    type_text);
            if (is_check_command)
            {
                deficons_free_database(parsed_database);
            }
            else
            {
                deficons_free_types(types);
            }
            return RETURN_ERROR;
        }
        if (type_lookup < 0)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Ambiguous DefIcons type name: %s.\n",
                    type_text);
            if (is_check_command)
            {
                deficons_free_database(parsed_database);
            }
            else
            {
                deficons_free_types(types);
            }
            return RETURN_ERROR;
        }
    }

    if (!uses_icon_resolver)
    {
        if (!command_list(types, type_count, mode, database_source))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot write the LIST report to stdout.\n");
            if (is_check_command)
            {
                deficons_free_database(parsed_database);
            }
            else
            {
                deficons_free_types(types);
            }
            return RETURN_ERROR;
        }
        exit_code = type_count == 0 ? RETURN_WARN : RETURN_OK;
    }
    else
    {
        if (!icon_resolver_open_library())
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot open icon.library.\n");
            if (is_check_command)
            {
                deficons_free_database(parsed_database);
            }
            else
            {
                deficons_free_types(types);
            }
            return RETURN_ERROR;
        }
        icon_library_open = 1;
        if (!icon_resolver_init(&resolver, types, type_count,
                                icon_resolver_probe_amiga,
                                icon_resolver_library_context()))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Insufficient memory to initialise icon inspection.\n");
            exit_code = RETURN_FAIL;
        }
        else
        {
            resolver_initialized = 1;
            if (is_test_command)
            {
                IconResolution active;
                IconResolution persistent;
                size_t identified_type_index = 0;
                int identified_type_found;

                deficons_test_report_init(&test_report);
                deficons_test_identify_amiga(file_path_copy, &test_report);
                identified_type_found = icon_resolver_find_type(
                    types, type_count, test_report.identified_type,
                    &identified_type_index);
                if (test_report.status == DEFICONS_TEST_IDENTIFIED &&
                    identified_type_found > 0)
                {
                    if (!icon_resolver_resolve(
                            &resolver, identified_type_index,
                            ICON_SCOPE_ACTIVE, &active) ||
                        !icon_resolver_resolve(
                            &resolver, identified_type_index,
                            ICON_SCOPE_PERSISTENT, &persistent))
                    {
                        command_result = COMMAND_OUT_OF_MEMORY;
                    }
                    else
                    {
                        const char *template_type =
                            active.source_type[0] != '\0'
                                ? active.source_type
                                : test_report.identified_type;

                        if (deficons_test_load_template_amiga(
                                template_type,
                                &test_report.template_icon) < 0)
                        {
                            test_report.status =
                                DEFICONS_TEST_OUT_OF_MEMORY;
                        }
                        command_result = command_test(
                            &test_report, expected_type_text,
                            types, type_count, &active, &persistent,
                            database_source);
                    }
                }
                else
                {
                    if (test_report.status == DEFICONS_TEST_IDENTIFIED &&
                        deficons_test_load_template_amiga(
                            test_report.identified_type,
                            &test_report.template_icon) < 0)
                    {
                        test_report.status = DEFICONS_TEST_OUT_OF_MEMORY;
                    }
                    command_result = command_test(
                        &test_report, expected_type_text,
                        types, type_count, NULL, NULL, database_source);
                }
            }
            else if (is_info_command)
            {
                command_result = command_info(&resolver, types, type_count,
                                              info_type_index, database_source);
            }
            else if (is_clone_command)
            {
                IconCloneStatus clone_status = icon_clone_run(
                    &resolver, types, type_count, info_type_index, clone_mode,
                    icon_clone_amiga_file_ops(), NULL, &clone_report);

                if (command_cloneicon(&clone_report, database_source) !=
                    COMMAND_SUCCESS)
                {
                    deficons_diagnostic_printf(
                            "DefIconsCLI: Error: Cannot write the CLONEICON report.\n");
                    command_result = COMMAND_OUTPUT_ERROR;
                }
                else if (clone_status == ICON_CLONE_OUT_OF_MEMORY)
                {
                    command_result = COMMAND_OUT_OF_MEMORY;
                }
                else if (clone_status == ICON_CLONE_SUCCESS)
                {
                    command_result = COMMAND_SUCCESS;
                }
                else
                {
                    command_result = COMMAND_RESOLUTION_ERROR;
                }
            }
            else if (is_mutation_command)
            {
                IconMutationStatus mutation_status;

                if ((mutation_kind == ICON_MUTATION_SETICON ||
                     mutation_kind == ICON_MUTATION_SETTOOL) &&
                    !icon_mutation_library_version_supported(
                        icon_resolver_library_version()))
                {
                    deficons_diagnostic_printf(
                            "DefIconsCLI: Error: SETICON and SETTOOL require icon.library V44 or newer.\n");
                    command_result = COMMAND_RESOLUTION_ERROR;
                }
                else
                {
                    int mutation_report_result;

                    memset(&mutation_request, 0, sizeof(mutation_request));
                    mutation_request.kind = mutation_kind;
                    mutation_request.mode = mutation_mode;
                    mutation_request.policy = mutation_policy;
                    mutation_request.type_name = type_text;
                    mutation_request.icon_path = icon_path_text;
                    mutation_request.tool_path = tool_path_text;
                    mutation_request.backup_path = file_path_text;
                    mutation_request.backup_scope = mutation_backup_scope;
                    mutation_request.clear_default_tool = mutation_clear;
                    mutation_request.replace = mutation_replace;
                    mutation_request.tooltype_change.action =
                        tooltype_action;
                    mutation_request.tooltype_change.key =
                        tooltype_key_text;
                    mutation_request.tooltype_change.value =
                        tooltype_action == ICON_TOOLTYPE_VALUE
                            ? tooltype_value_text : NULL;
                    mutation_status = icon_mutation_run(
                        &resolver, types, type_count, info_type_index,
                        &mutation_request, &mutation_roots,
                        icon_clone_amiga_mutation_file_ops(), NULL,
                        &mutation_report);
                    mutation_report_result = command_icon_mutation(
                        &mutation_report, database_source);
                    if (mutation_report_result == COMMAND_OUTPUT_ERROR)
                    {
                        command_result = COMMAND_OUTPUT_ERROR;
                    }
                    else if (mutation_status == ICON_MUTATION_OUT_OF_MEMORY)
                    {
                        command_result = COMMAND_OUT_OF_MEMORY;
                    }
                    else if (mutation_status != ICON_MUTATION_SUCCESS)
                    {
                        command_result = COMMAND_RESOLUTION_ERROR;
                    }
                    else
                    {
                        command_result = mutation_report_result;
                    }
                }
            }
            else if (is_check_command)
            {
                command_result = check_all
                    ? command_check_all(
                        parsed_database, &resolver, check_verbose,
                        check_quiet, deficons_check_probe_tool_amiga, NULL,
                        deficons_check_probe_recovery_amiga,
                        &active_database_scope,
                        &persistent_database_scope,
                        database_source)
                    : command_check(
                        parsed_database, &resolver, info_type_index,
                        type_text != NULL, check_verbose,
                        deficons_check_probe_tool_amiga, NULL,
                        database_source);
            }
            else if (mode == DEFICONS_LIST_ICONS)
            {
                command_result = command_list_icons(&resolver, types,
                                                    type_count,
                                                    database_source);
            }
            else
            {
                command_result = command_list_inherited(&resolver, types,
                                                        type_count,
                                                        database_source);
            }

            if (command_result == COMMAND_OUT_OF_MEMORY)
            {
                deficons_diagnostic_printf(
                        "DefIconsCLI: Error: Insufficient memory during icon inspection.\n");
                exit_code = RETURN_FAIL;
            }
            else if (command_result == COMMAND_UNSUPPORTED)
            {
                exit_code = RETURN_FAIL;
            }
            else if (command_result == COMMAND_OUTPUT_ERROR)
            {
                deficons_diagnostic_printf(
                        "DefIconsCLI: Error: Cannot write the inspection report.\n");
                exit_code = RETURN_ERROR;
            }
            else if (command_result == COMMAND_RESOLUTION_ERROR)
            {
                if (!is_clone_command && !is_mutation_command &&
                    !is_check_command && !is_test_command)
                {
                    deficons_diagnostic_printf(
                            "DefIconsCLI: Error: One or more icon files could not be inspected reliably.\n");
                }
                exit_code = RETURN_ERROR;
            }
            else if (command_result == COMMAND_WARNINGS)
            {
                exit_code = RETURN_WARN;
            }
            else
            {
                exit_code =
                    type_count == 0 && !is_test_command
                        ? RETURN_WARN
                        : RETURN_OK;
            }
        }
    }

    if (resolver_initialized)
    {
        icon_resolver_dispose(&resolver);
    }
    if (icon_library_open)
    {
        icon_resolver_close_library();
    }
    if (is_test_command)
    {
        deficons_test_report_dispose(&test_report);
    }
    if (is_check_command && check_all)
    {
        deficons_free_database(active_database_scope.database);
        deficons_free_database(persistent_database_scope.database);
    }
    else if (is_check_command)
    {
        deficons_free_database(parsed_database);
    }
    else
    {
        deficons_free_types(types);
    }
    return exit_code;
}

int main(void)
{
    DeficonsRequesterState requester_state;
    int result;

    deficons_requester_suppress(&requester_state);
    result = deficons_main();
    deficons_requester_restore(&requester_state);
    return result;
}
