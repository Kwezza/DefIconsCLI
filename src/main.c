#include "commands.h"
#include "deficons_parser.h"
#include "icon_clone.h"
#include "icon_clone_amiga.h"
#include "icon_resolver_amiga.h"

#include <dos/dos.h>
#include <exec/types.h>
#include <proto/dos.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DATABASE_ACTIVE_PATH "ENV:deficons.prefs"
#define DATABASE_PERSISTENT_PATH "ENVARC:deficons.prefs"
#define DATABASE_DEFAULT_PATH "SYS:Prefs/Env-Archive/deficons.prefs"
#define DATABASE_BUFFER_SIZE (DEFICONS_MAX_DATABASE_SIZE + 1UL)

static void print_usage(FILE *stream)
{
    fprintf(stream,
            "Usage:\n"
            "  DefIconsCLI LIST [FLAT|VERBOSE|ICONS|INHERITED]\n"
            "  DefIconsCLI INFO TYPE=<name>\n"
            "  DefIconsCLI CLONEICON TYPE=<name> [DRYRUN|APPLY|SAVE]\n"
            "  LIST             Display the DefIcons type hierarchy\n"
            "  LIST FLAT        Print one type name per line\n"
            "  LIST VERBOSE     Include parent, generation, and child status\n"
            "  LIST ICONS       Inspect active and persistent default icons\n"
            "  LIST INHERITED   List types without a direct active icon\n"
            "  INFO TYPE=<name> Inspect one type and its icon inheritance\n"
            "  CLONEICON        Copy an inherited icon; default mode is DRYRUN\n");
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
    size_t index;
    size_t attempted = 0;
    int result = 0;
    LONG last_error = 0;
    LONG errors[3] = { 0, 0, 0 };
    int results[3] = { 0, 0, 0 };

    *source_path_out = NULL;
    for (index = 0;
         index < sizeof(database_paths) / sizeof(database_paths[0]);
         index++)
    {
        *source_path_out = database_paths[index];
        result = read_database_path(database_paths[index],
                                    data_out, size_out, &last_error);
        results[index] = result;
        errors[index] = last_error;
        attempted++;
        if (result == 1)
        {
            *source_path_out = database_paths[index];
            *dos_error_out = 0;
            break;
        }
        if (result == -1 || result == -2)
        {
            break;
        }
    }

    for (index = 0; index < attempted; index++)
    {
        if (results[index] == 0 || results[index] == -3)
        {
            fprintf(stderr,
                    "DefIconsCLI: DOS operation=%s path=%s error=%ld fallback-attempted=%s\n",
                    results[index] == -3 ? "Read" : "Open",
                    database_paths[index], (long)errors[index],
                    attempted > 1 ? "yes" : "no");
        }
    }
    *dos_error_out = last_error;
    return result;
}

int main(void)
{
    LONG arguments[6] = { 0, 0, 0, 0, 0, 0 };
    struct RDArgs *read_args;
    const char *command;
    const char *mode_text;
    const char *type_text;
    char type_text_copy[DEFICONS_MAX_TYPE_NAME];
    DeficonsListMode mode = DEFICONS_LIST_TREE;
    int is_info_command = 0;
    int is_clone_command = 0;
    int uses_icon_resolver = 0;
    IconCloneMode clone_mode = ICON_CLONE_DRYRUN;
    unsigned char *database = NULL;
    size_t database_size = 0;
    LONG dos_error = 0;
    const char *database_source = NULL;
    int read_result;
    DeficonType *types = NULL;
    size_t type_count = 0;
    DeficonsParseError parse_error;
    DeficonsParseStatus parse_status;
    size_t info_type_index = 0;
    int type_lookup;
    int command_result;
    int exit_code = RETURN_ERROR;
    int selected_clone_modes;
    static IconCloneReport clone_report;
    IconResolver resolver;
    int resolver_initialized = 0;
    int icon_library_open = 0;

    memset(&resolver, 0, sizeof(resolver));
    read_args = ReadArgs(
        "COMMAND/A,MODE,TYPE/K,DRYRUN/S,APPLY/S,SAVE/S",
        arguments, NULL);
    if (read_args == NULL)
    {
        fprintf(stderr, "DefIconsCLI: invalid command-line arguments\n");
        print_usage(stderr);
        return RETURN_ERROR;
    }

    command = (const char *)(ULONG)arguments[0];
    mode_text = (const char *)(ULONG)arguments[1];
    type_text = (const char *)(ULONG)arguments[2];
    selected_clone_modes = (arguments[3] != 0) +
                           (arguments[4] != 0) +
                           (arguments[5] != 0);
    if (icon_resolver_name_equal(command, "INFO"))
    {
        is_info_command = 1;
        if (mode_text != NULL || type_text == NULL ||
            selected_clone_modes != 0)
        {
            fprintf(stderr, "DefIconsCLI: INFO requires TYPE=<name>\n");
            print_usage(stderr);
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        uses_icon_resolver = 1;
    }
    else if (icon_resolver_name_equal(command, "CLONEICON"))
    {
        is_clone_command = 1;
        if (mode_text != NULL || type_text == NULL ||
            selected_clone_modes > 1)
        {
            fprintf(stderr,
                    "DefIconsCLI: CLONEICON requires TYPE=<name> and at most one mode\n");
            print_usage(stderr);
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        if (arguments[4] != 0)
        {
            clone_mode = ICON_CLONE_APPLY;
        }
        else if (arguments[5] != 0)
        {
            clone_mode = ICON_CLONE_SAVE;
        }
        uses_icon_resolver = 1;
    }
    else if (!icon_resolver_name_equal(command, "LIST"))
    {
        fprintf(stderr, "DefIconsCLI: unsupported command: %s\n", command);
        print_usage(stderr);
        FreeArgs(read_args);
        return RETURN_ERROR;
    }
    else if (type_text != NULL || selected_clone_modes != 0)
    {
        fprintf(stderr, "DefIconsCLI: LIST does not accept TYPE=<name>\n");
        print_usage(stderr);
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
            fprintf(stderr, "DefIconsCLI: unsupported LIST mode: %s\n",
                    mode_text);
            print_usage(stderr);
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
    }
    if (type_text != NULL)
    {
        size_t type_text_length = strlen(type_text);
        if (type_text_length >= sizeof(type_text_copy))
        {
            fprintf(stderr, "DefIconsCLI: TYPE name exceeds %u characters\n",
                    (unsigned int)(sizeof(type_text_copy) - 1));
            FreeArgs(read_args);
            return RETURN_ERROR;
        }
        memcpy(type_text_copy, type_text, type_text_length + 1);
        type_text = type_text_copy;
    }
    FreeArgs(read_args);

    read_result = read_database(&database, &database_size, &dos_error,
                                &database_source);
    if (read_result == 0)
    {
        if (dos_error == ERROR_OBJECT_NOT_FOUND ||
            dos_error == ERROR_DIR_NOT_FOUND)
        {
            fprintf(stderr,
                    "DefIconsCLI: no DefIcons database found in ENV:, ENVARC:, or %s\n",
                    DATABASE_DEFAULT_PATH);
        }
        else
        {
            fprintf(stderr,
                    "DefIconsCLI: cannot open DefIcons database in ENV:, ENVARC:, or %s (DOS error %ld)\n",
                    DATABASE_DEFAULT_PATH, dos_error);
        }
        return RETURN_ERROR;
    }
    if (read_result == -1)
    {
        fprintf(stderr, "DefIconsCLI: insufficient memory to read database\n");
        return RETURN_FAIL;
    }
    if (read_result == -2)
    {
        fprintf(stderr, "DefIconsCLI: database exceeds the %lu-byte limit\n",
                (unsigned long)DEFICONS_MAX_DATABASE_SIZE);
        return RETURN_ERROR;
    }
    if (read_result == -3)
    {
        fprintf(stderr,
                "DefIconsCLI: read failed for %s (DOS error %ld)\n",
                database_source, dos_error);
        return RETURN_ERROR;
    }
    if (strcmp(database_source, DATABASE_ACTIVE_PATH) != 0)
    {
        fprintf(stderr,
                "DefIconsCLI: active database unavailable; using saved snapshot %s\n",
                database_source);
    }

    parse_status = deficons_parse(database, database_size,
                                  &types, &type_count, &parse_error);
    free(database);
    if (parse_status != DEFICONS_PARSE_OK)
    {
        fprintf(stderr, "DefIconsCLI: %s at byte %lu",
                deficons_parse_status_message(parse_status),
                (unsigned long)parse_error.offset);
        if (parse_error.detail != 0)
        {
            fprintf(stderr, " (detail %lu)", parse_error.detail);
        }
        fprintf(stderr, "\n");
        if (parse_status == DEFICONS_PARSE_OUT_OF_MEMORY)
        {
            return RETURN_FAIL;
        }
        return RETURN_ERROR;
    }

    if (is_info_command || is_clone_command)
    {
        type_lookup = icon_resolver_find_type(types, type_count,
                                              type_text, &info_type_index);
        if (type_lookup == 0)
        {
            fprintf(stderr, "DefIconsCLI: unknown DefIcons type: %s\n",
                    type_text);
            deficons_free_types(types);
            return RETURN_ERROR;
        }
        if (type_lookup < 0)
        {
            fprintf(stderr, "DefIconsCLI: ambiguous DefIcons type name: %s\n",
                    type_text);
            deficons_free_types(types);
            return RETURN_ERROR;
        }
    }

    if (!uses_icon_resolver)
    {
        if (!command_list(types, type_count, mode, database_source))
        {
            fprintf(stderr, "DefIconsCLI: failed writing list to stdout\n");
            deficons_free_types(types);
            return RETURN_ERROR;
        }
        exit_code = type_count == 0 ? RETURN_WARN : RETURN_OK;
    }
    else
    {
        if (!icon_resolver_open_library())
        {
            fprintf(stderr, "DefIconsCLI: cannot open icon.library\n");
            deficons_free_types(types);
            return RETURN_ERROR;
        }
        icon_library_open = 1;
        if (!icon_resolver_init(&resolver, types, type_count,
                                icon_resolver_probe_amiga,
                                icon_resolver_library_context()))
        {
            fprintf(stderr, "DefIconsCLI: insufficient memory to initialize icon inspection\n");
            exit_code = RETURN_FAIL;
        }
        else
        {
            resolver_initialized = 1;
            if (is_info_command)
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
                    fprintf(stderr,
                            "DefIconsCLI: failed writing CLONEICON output\n");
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
                fprintf(stderr, "DefIconsCLI: insufficient memory during icon inspection\n");
                exit_code = RETURN_FAIL;
            }
            else if (command_result == COMMAND_OUTPUT_ERROR)
            {
                fprintf(stderr, "DefIconsCLI: failed writing inspection output\n");
                exit_code = RETURN_ERROR;
            }
            else if (command_result == COMMAND_RESOLUTION_ERROR)
            {
                if (!is_clone_command)
                {
                    fprintf(stderr,
                            "DefIconsCLI: one or more icon files could not be inspected reliably\n");
                }
                exit_code = RETURN_ERROR;
            }
            else
            {
                exit_code = type_count == 0 ? RETURN_WARN : RETURN_OK;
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
    deficons_free_types(types);
    return exit_code;
}
