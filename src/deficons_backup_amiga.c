#include "deficons_backup_amiga.h"
#include "deficons_database.h"
#include "deficons_diagnostics.h"
#include "deficons_output_protection.h"
#include "deficons_parser.h"

#include <dos/dos.h>
#include <proto/dos.h>
#ifdef DEFICONS_BACKUP_NATIVE_TEST
#include "native_dos_faults.h"
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BACKUP_PATH_MAX 1024
#define BACKUP_BUFFER_SIZE 512
#define BACKUP_MAX_DATABASE_SIZE 65536UL
#define BACKUP_TEMP_ATTEMPTS 32

#ifdef DEFICONS_BACKUP_NATIVE_TEST
#include "native_backup_paths.h"
#else
#define DATABASE_ACTIVE_PATH "ENV:deficons.prefs"
#define DATABASE_PERSISTENT_PATH "ENVARC:deficons.prefs"
#define DATABASE_DEFAULT_PATH "SYS:Prefs/Env-Archive/deficons.prefs"
#endif

typedef struct BackupInput {
    unsigned char *data;
    size_t size;
} BackupInput;

typedef struct RestoreDestination {
    char path[BACKUP_PATH_MAX];
    char directory[BACKUP_PATH_MAX];
    char stage[BACKUP_PATH_MAX];
    char recovery[BACKUP_PATH_MAX];
    char held[BACKUP_PATH_MAX];
    int exists;
    int committed;
    int staged;
    int held_original;
    int directory_created;
} RestoreDestination;

static int split_path(const char *path,
                      char *parent,
                      size_t parent_size,
                      const char **name_out)
{
    size_t length = strlen(path);
    size_t split = length;
    size_t parent_size_used;
    const char *name;

    while (split > 0 && path[split - 1] != '/' &&
           path[split - 1] != ':')
    {
        split--;
    }
    name = path + split;
    if (name_out != NULL)
    {
        *name_out = name;
    }
    if (split == 0)
    {
        return 0;
    }
    parent_size_used = split;
    if (parent_size_used >= parent_size)
    {
        return 0;
    }
    memcpy(parent, path, parent_size_used);
    parent[parent_size_used] = '\0';
    if (parent[parent_size_used - 1] == ':')
    {
        return name[0] != '\0';
    }
    return 1;
}

static int append_component(const char *parent,
                            const char *name,
                            char *path,
                            size_t path_size)
{
    size_t parent_size = strlen(parent);
    size_t name_size = strlen(name);
    int slash_needed =
        parent_size > 0 &&
        parent[parent_size - 1] != ':' &&
        parent[parent_size - 1] != '/';

    if (parent_size + (slash_needed ? 1 : 0) +
            name_size + 1 > path_size)
    {
        return 0;
    }
    memcpy(path, parent, parent_size);
    if (slash_needed)
    {
        path[parent_size++] = '/';
    }
    memcpy(path + parent_size, name, name_size + 1);
    return 1;
}

static int missing_error(LONG error_code)
{
    return error_code == ERROR_OBJECT_NOT_FOUND ||
           error_code == ERROR_DIR_NOT_FOUND;
}

static int close_checked(BPTR file, const char *path)
{
    if (!Close(file))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: failed closing %s (DOS error %ld)\n",
                path, (long)IoErr());
        return 0;
    }
    return 1;
}

static int read_input(const char *path,
                      BackupInput *input,
                      LONG *dos_error_out)
{
    BPTR file;
    unsigned char *data;
    size_t size = 0;

    input->data = NULL;
    input->size = 0;
    *dos_error_out = 0;
    file = Open((STRPTR)path, MODE_OLDFILE);
    if (file == 0)
    {
        *dos_error_out = IoErr();
        return 0;
    }
    data = (unsigned char *)malloc(BACKUP_MAX_DATABASE_SIZE);
    if (data == NULL)
    {
        Close(file);
        *dos_error_out = ERROR_NO_FREE_STORE;
        return -1;
    }
    for (;;)
    {
        size_t remaining = BACKUP_MAX_DATABASE_SIZE - size;
        if (remaining == 0)
        {
            unsigned char extra;
            LONG extra_count = Read(file, &extra, 1);
            if (extra_count < 0)
            {
                *dos_error_out = IoErr();
                free(data);
                Close(file);
                return -2;
            }
            if (extra_count != 0)
            {
                free(data);
                Close(file);
                *dos_error_out = ERROR_LINE_TOO_LONG;
                return -3;
            }
            break;
        }
        LONG count = Read(file, data + size,
                          remaining > BACKUP_BUFFER_SIZE
                              ? (LONG)BACKUP_BUFFER_SIZE
                              : (LONG)remaining);
        if (count < 0)
        {
            *dos_error_out = IoErr();
            free(data);
            Close(file);
            return -2;
        }
        if (count == 0)
        {
            break;
        }
        size += (size_t)count;
        if (size > BACKUP_MAX_DATABASE_SIZE)
        {
            free(data);
            Close(file);
            *dos_error_out = ERROR_LINE_TOO_LONG;
            return -3;
        }
    }
    if (!close_checked(file, path))
    {
        *dos_error_out = IoErr();
        free(data);
        return -2;
    }
    input->data = data;
    input->size = size;
    return 1;
}

typedef struct SearchContext {
    BackupInput *input;
    int result;
    LONG dos_error;
} SearchContext;

static int read_search_candidate(const char *path, void *context)
{
    SearchContext *search = (SearchContext *)context;
    search->result = read_input(path, search->input, &search->dos_error);
    if (search->result == 1)
    {
        return 1;
    }
    if (search->result < 0)
    {
        return -1;
    }
    if (!missing_error(search->dos_error))
    {
        return -1;
    }
    return 0;
}

static int same_lock_paths(const char *left, const char *right)
{
    BPTR left_lock = Lock((STRPTR)left, ACCESS_READ);
    BPTR right_lock;
    LONG relation;

    if (left_lock == 0)
    {
        return 0;
    }
    right_lock = Lock((STRPTR)right, ACCESS_READ);
    if (right_lock == 0)
    {
        UnLock(left_lock);
        return 0;
    }
    relation = SameLock(left_lock, right_lock);
    UnLock(right_lock);
    UnLock(left_lock);
    return relation == LOCK_SAME;
}

static int same_physical_path(const char *left, const char *right)
{
    char left_parent[BACKUP_PATH_MAX];
    char right_parent[BACKUP_PATH_MAX];
    const char *left_name;
    const char *right_name;
    BPTR left_parent_lock;
    BPTR right_parent_lock;
    LONG relation;

    if (!split_path(left, left_parent, sizeof(left_parent), &left_name) ||
        !split_path(right, right_parent, sizeof(right_parent), &right_name))
    {
        return 0;
    }
    left_parent_lock = Lock((STRPTR)left_parent, ACCESS_READ);
    right_parent_lock = Lock((STRPTR)right_parent, ACCESS_READ);
    if (left_parent_lock == 0 || right_parent_lock == 0)
    {
        if (left_parent_lock != 0)
        {
            UnLock(left_parent_lock);
        }
        if (right_parent_lock != 0)
        {
            UnLock(right_parent_lock);
        }
        return same_lock_paths(left, right);
    }
    relation = SameLock(left_parent_lock, right_parent_lock);
    UnLock(right_parent_lock);
    UnLock(left_parent_lock);
    if (relation != LOCK_SAME)
    {
        return 0;
    }
    {
        size_t left_length = strlen(left_name);
        size_t right_length = strlen(right_name);
        if (left_length != right_length)
        {
            return 0;
        }
        {
            size_t index;
            for (index = 0; index < left_length; index++)
            {
                char left_char = left_name[index];
                char right_char = right_name[index];
                if (left_char >= 'a' && left_char <= 'z')
                {
                    left_char -= 'a' - 'A';
                }
                if (right_char >= 'a' && right_char <= 'z')
                {
                    right_char -= 'a' - 'A';
                }
                if (left_char != right_char)
                {
                    return 0;
                }
            }
        }
    }
    return 1;
}

static int create_temp_directory(const char *parent,
                                 char *directory,
                                 size_t directory_size,
                                 LONG *dos_error_out)
{
    struct DateStamp stamp;
    unsigned long attempt;

    DateStamp(&stamp);
    for (attempt = 0; attempt < BACKUP_TEMP_ATTEMPTS; attempt++)
    {
        char component[32];
        BPTR lock;
        int length = sprintf(component, "DBK%04lx%06lx%04lx%02lx",
                             (unsigned long)stamp.ds_Days,
                             (unsigned long)stamp.ds_Minute,
                             (unsigned long)stamp.ds_Tick,
                             attempt);
        if (length < 0 || (size_t)length >= sizeof(component) ||
            !append_component(parent, component, directory,
                              directory_size))
        {
            *dos_error_out = ERROR_LINE_TOO_LONG;
            return 0;
        }
        lock = CreateDir((STRPTR)directory);
        if (lock != 0)
        {
            UnLock(lock);
            return 1;
        }
        *dos_error_out = IoErr();
    }
    *dos_error_out = ERROR_OBJECT_EXISTS;
    return 0;
}

static int write_all(BPTR file,
                     const unsigned char *data,
                     size_t size,
                     LONG *dos_error_out)
{
    size_t written = 0;
    while (written < size)
    {
        size_t remaining = size - written;
        LONG request = remaining > BACKUP_BUFFER_SIZE
            ? BACKUP_BUFFER_SIZE : (LONG)remaining;
        LONG count = Write(file, (APTR)(data + written), request);
        if (count != request)
        {
            *dos_error_out = IoErr();
            if (*dos_error_out == 0)
            {
                *dos_error_out = ERROR_DISK_FULL;
            }
            return 0;
        }
        written += (size_t)count;
    }
    return 1;
}

static int copy_file(const char *source,
                     const char *destination,
                     LONG *dos_error_out)
{
    unsigned char buffer[BACKUP_BUFFER_SIZE];
    BPTR source_file = 0;
    BPTR destination_file = 0;
    int result = 0;

    source_file = Open((STRPTR)source, MODE_OLDFILE);
    if (source_file == 0)
    {
        *dos_error_out = IoErr();
        return 0;
    }
    destination_file = Open((STRPTR)destination, MODE_NEWFILE);
    if (destination_file == 0)
    {
        *dos_error_out = IoErr();
        Close(source_file);
        return 0;
    }
    for (;;)
    {
        LONG count = Read(source_file, buffer, sizeof(buffer));
        if (count < 0)
        {
            *dos_error_out = IoErr();
            goto cleanup;
        }
        if (count == 0)
        {
            break;
        }
        if (!write_all(destination_file, buffer, (size_t)count,
                       dos_error_out))
        {
            goto cleanup;
        }
    }
    if (!Flush(destination_file))
    {
        *dos_error_out = IoErr();
        if (*dos_error_out == 0)
        {
            *dos_error_out = ERROR_DISK_FULL;
        }
        goto cleanup;
    }
    result = 1;

cleanup:
    if (destination_file != 0)
    {
        Close(destination_file);
    }
    if (source_file != 0)
    {
        Close(source_file);
    }
    return result;
}

static int output_bytes_equal(const char *path,
                              const unsigned char *data,
                              size_t size,
                              LONG *dos_error_out)
{
    unsigned char buffer[BACKUP_BUFFER_SIZE];
    BPTR file = Open((STRPTR)path, MODE_OLDFILE);
    size_t offset = 0;

    *dos_error_out = 0;
    if (file == 0)
    {
        *dos_error_out = IoErr();
        return 0;
    }
    while (offset < size)
    {
        size_t remaining = size - offset;
        LONG count = Read(file, buffer,
                          remaining > sizeof(buffer)
                              ? (LONG)sizeof(buffer) : (LONG)remaining);
        if (count <= 0 || (size_t)count > remaining ||
            memcmp(buffer, data + offset, (size_t)count) != 0)
        {
            *dos_error_out = count < 0
                ? IoErr() : ERROR_OBJECT_WRONG_TYPE;
            Close(file);
            return 0;
        }
        offset += (size_t)count;
    }
    {
        LONG extra = Read(file, buffer, 1);
        if (extra != 0)
        {
            *dos_error_out = extra < 0
                ? IoErr() : ERROR_OBJECT_WRONG_TYPE;
            Close(file);
            return 0;
        }
    }
    Close(file);
    return 1;
}

static int files_equal(const char *left,
                       const char *right,
                       LONG *dos_error_out)
{
    unsigned char left_buffer[BACKUP_BUFFER_SIZE];
    unsigned char right_buffer[BACKUP_BUFFER_SIZE];
    BPTR left_file = Open((STRPTR)left, MODE_OLDFILE);
    BPTR right_file;

    *dos_error_out = 0;
    if (left_file == 0)
    {
        *dos_error_out = IoErr();
        return 0;
    }
    right_file = Open((STRPTR)right, MODE_OLDFILE);
    if (right_file == 0)
    {
        *dos_error_out = IoErr();
        Close(left_file);
        return 0;
    }
    for (;;)
    {
        LONG left_count = Read(left_file, left_buffer,
                               sizeof(left_buffer));
        LONG right_count = Read(right_file, right_buffer,
                                sizeof(right_buffer));
        if (left_count < 0 || right_count < 0)
        {
            *dos_error_out = left_count < 0 ? IoErr() : IoErr();
            Close(right_file);
            Close(left_file);
            return 0;
        }
        if (left_count != right_count ||
            memcmp(left_buffer, right_buffer,
                   (size_t)left_count) != 0)
        {
            *dos_error_out = ERROR_OBJECT_WRONG_TYPE;
            Close(right_file);
            Close(left_file);
            return 0;
        }
        if (left_count == 0)
        {
            break;
        }
    }
    Close(right_file);
    Close(left_file);
    return 1;
}

static int validate_database(const BackupInput *input,
                             const char *description)
{
    DeficonType *types = NULL;
    size_t type_count = 0;
    DeficonsParseError parse_error;
    DeficonsParseStatus status =
        deficons_parse(input->data, input->size, &types,
                       &type_count, &parse_error);

    if (status == DEFICONS_PARSE_OK)
    {
        deficons_free_types(types);
        return 1;
    }
    deficons_diagnostic_printf(
            "DefIconsCLI: invalid %s: %s at byte %lu",
            description, deficons_parse_status_message(status),
            (unsigned long)parse_error.offset);
    if (parse_error.detail != 0)
    {
        deficons_diagnostic_printf( " (detail %lu)",
                (unsigned long)parse_error.detail);
    }
    deficons_diagnostic_printf( "\n");
    return 0;
}

static int check_backup_destination(const char *backup,
                                    const char *source)
{
    DeficonsOutputProtectionResult result;

    if (deficons_validate_create_only_output(
            backup, source, NULL, DEFICONS_OUTPUT_PARENT_EXPLICIT,
            &result) == DEFICONS_OUTPUT_PROTECTION_OK)
    {
        return 1;
    }
    switch (result.status)
    {
        case DEFICONS_OUTPUT_PROTECTION_INVALID:
            deficons_diagnostic_printf(
                    "DefIconsCLI: invalid backup path: %s\n", backup);
            break;
        case DEFICONS_OUTPUT_PROTECTION_PROTECTED:
            deficons_diagnostic_printf(
                    "DefIconsCLI: backup destination is protected: %s\n",
                    backup);
            break;
        case DEFICONS_OUTPUT_PROTECTION_EXISTS:
            deficons_diagnostic_printf(
                    "DefIconsCLI: backup file already exists: %s\n",
                    backup);
            break;
        case DEFICONS_OUTPUT_PROTECTION_SOURCE_ALIAS:
            deficons_diagnostic_printf(
                    "DefIconsCLI: backup destination aliases the "
                    "source database\n");
            break;
        case DEFICONS_OUTPUT_PROTECTION_DESTINATION_INSPECTION_FAILED:
            deficons_diagnostic_printf(
                    "DefIconsCLI: cannot inspect backup destination %s "
                    "(DOS error %ld)\n",
                    result.problem_path, (long)result.dos_error);
            break;
        case DEFICONS_OUTPUT_PROTECTION_PARENT_INSPECTION_FAILED:
            deficons_diagnostic_printf(
                    "DefIconsCLI: cannot access backup directory %s "
                    "(DOS error %ld)\n",
                    result.problem_path, (long)result.dos_error);
            break;
        case DEFICONS_OUTPUT_PROTECTION_PROTECTED_PARENT_INSPECTION_FAILED:
            deficons_diagnostic_printf(
                    "DefIconsCLI: cannot inspect protected directory %s "
                    "(DOS error %ld)\n",
                    result.problem_path, (long)result.dos_error);
            break;
        case DEFICONS_OUTPUT_PROTECTION_ALIAS_INSPECTION_FAILED:
            deficons_diagnostic_printf(
                    "DefIconsCLI: cannot inspect source alias %s "
                    "(DOS error %ld)\n",
                    result.problem_path, (long)result.dos_error);
            break;
        case DEFICONS_OUTPUT_PROTECTION_SECONDARY_ALIAS:
        case DEFICONS_OUTPUT_PROTECTION_OK:
        default:
            deficons_diagnostic_printf(
                    "DefIconsCLI: backup destination validation failed\n");
            break;
    }
    return 0;
}

DeficonsBackupStatus deficons_backup_run(
    const char *backup_path,
    const char *explicit_database_path)
{
    static const char *fallbacks[] = {
        DATABASE_ACTIVE_PATH,
        DATABASE_PERSISTENT_PATH,
        DATABASE_DEFAULT_PATH
    };
    SearchContext search;
    const char *selected = NULL;
    BPTR file = 0;
    char parent[BACKUP_PATH_MAX];
    char directory[BACKUP_PATH_MAX];
    char staged[BACKUP_PATH_MAX];
    int directory_created = 0;
    int staged_created = 0;
    LONG dos_error = 0;
    int search_result;
    DeficonType *types = NULL;
    size_t type_count = 0;
    DeficonsParseError parse_error;

    memset(&search, 0, sizeof(search));
    search.input = (BackupInput *)malloc(sizeof(BackupInput));
    if (search.input == NULL)
    {
        return DEFICONS_BACKUP_OUT_OF_MEMORY;
    }
    memset(search.input, 0, sizeof(BackupInput));
    search_result = deficons_database_search(
        explicit_database_path, fallbacks,
        sizeof(fallbacks) / sizeof(fallbacks[0]),
        read_search_candidate, &search, &selected);
    if (search_result != 1)
    {
        if (search.result < 0)
        {
            if (search.result == -1)
            {
                deficons_diagnostic_printf(
                        "DefIconsCLI: insufficient memory to read source database\n");
                free(search.input);
                return DEFICONS_BACKUP_OUT_OF_MEMORY;
            }
            deficons_diagnostic_printf(
                    "DefIconsCLI: cannot read source database %s "
                    "(DOS error %ld)\n", selected != NULL ? selected : "",
                    (long)search.dos_error);
        }
        else if (explicit_database_path != NULL)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: cannot open specified database %s "
                    "(DOS error %ld)\n", explicit_database_path,
                    (long)search.dos_error);
        }
        else
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: no DefIcons database found in ENV:, "
                    "ENVARC:, or %s\n", DATABASE_DEFAULT_PATH);
        }
        free(search.input);
        return DEFICONS_BACKUP_ERROR;
    }
    if (!check_backup_destination(backup_path, selected))
    {
        free(search.input->data);
        free(search.input);
        return DEFICONS_BACKUP_ERROR;
    }
    if (!validate_database(search.input, "source database"))
    {
        free(search.input->data);
        free(search.input);
        return DEFICONS_BACKUP_ERROR;
    }
    if (deficons_parse(search.input->data, search.input->size,
                       &types, &type_count, &parse_error) !=
            DEFICONS_PARSE_OK)
    {
        free(search.input->data);
        free(search.input);
        return DEFICONS_BACKUP_ERROR;
    }

    if (!split_path(backup_path, parent, sizeof(parent), NULL) ||
        !create_temp_directory(parent, directory, sizeof(directory),
                               &dos_error))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: cannot create backup staging directory "
                "(DOS error %ld)\n", (long)dos_error);
        deficons_free_types(types);
        free(search.input->data);
        free(search.input);
        return DEFICONS_BACKUP_ERROR;
    }
    directory_created = 1;
    if (!append_component(directory, "backup.prefs", staged,
                           sizeof(staged)))
    {
        DeleteFile((STRPTR)directory);
        deficons_free_types(types);
        free(search.input->data);
        free(search.input);
        return DEFICONS_BACKUP_ERROR;
    }
    file = Open((STRPTR)staged, MODE_NEWFILE);
    if (file == 0)
    {
        dos_error = IoErr();
        deficons_diagnostic_printf(
                "DefIconsCLI: cannot create staged backup "
                "(DOS error %ld)\n", (long)dos_error);
        goto backup_cleanup;
    }
    staged_created = 1;
    if (!write_all(file, search.input->data, search.input->size,
                   &dos_error) || !Flush(file))
    {
        if (dos_error == 0)
        {
            dos_error = IoErr();
        }
        deficons_diagnostic_printf(
                "DefIconsCLI: failed writing staged backup "
                "(DOS error %ld)\n", (long)dos_error);
        goto backup_cleanup;
    }
    if (!close_checked(file, staged))
    {
        file = 0;
        dos_error = IoErr();
        goto backup_cleanup;
    }
    file = 0;
    if (!output_bytes_equal(staged, search.input->data,
                            search.input->size, &dos_error))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: staged backup failed verification "
                "(DOS error %ld)\n", (long)dos_error);
        goto backup_cleanup;
    }
    if (!Rename((STRPTR)staged, (STRPTR)backup_path))
    {
        dos_error = IoErr();
        deficons_diagnostic_printf(
                "DefIconsCLI: cannot create backup %s "
                "(DOS error %ld)\n", backup_path, (long)dos_error);
        goto backup_cleanup;
    }
    staged_created = 0;
    if (!output_bytes_equal(backup_path, search.input->data,
                            search.input->size, &dos_error))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: completed backup failed verification "
                "(DOS error %ld)\n", (long)dos_error);
        DeleteFile((STRPTR)backup_path);
        goto backup_cleanup;
    }
    deficons_diagnostic_printf(
            "Source: %s\n"
            "Backup: %s\n"
            "Types: %lu\n"
            "Bytes copied: %lu\n"
            "Backup verification: PASS\n\n"
            "Backup completed successfully.\n",
            selected, backup_path,
            (unsigned long)type_count,
            (unsigned long)search.input->size);
    deficons_free_types(types);
    free(search.input->data);
    free(search.input);
    if (directory_created)
    {
        DeleteFile((STRPTR)directory);
    }
    return DEFICONS_BACKUP_OK;

backup_cleanup:
    if (file != 0)
    {
        Close(file);
    }
    if (staged_created)
    {
        DeleteFile((STRPTR)staged);
    }
    if (directory_created)
    {
        DeleteFile((STRPTR)directory);
    }
    deficons_free_types(types);
    free(search.input->data);
    free(search.input);
    return DEFICONS_BACKUP_ERROR;
}

static int prepare_destination(RestoreDestination *destination,
                               const char *path,
                               const unsigned char *backup,
                               size_t backup_size)
{
    char path_copy[BACKUP_PATH_MAX];
    char parent[BACKUP_PATH_MAX];
    LONG dos_error = 0;
    BPTR lock;
    BPTR file;

    if (strlen(path) >= sizeof(path_copy))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: restore destination path is too long: %s\n",
                path);
        return 0;
    }
    strcpy(path_copy, path);
    memset(destination, 0, sizeof(*destination));
    strcpy(destination->path, path_copy);
    if (!split_path(destination->path, parent, sizeof(parent), NULL))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: invalid restore destination: %s\n",
                destination->path);
        return 0;
    }
    {
        BPTR parent_lock = Lock((STRPTR)parent, ACCESS_READ);
        if (parent_lock == 0)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: cannot access restore directory %s "
                    "(DOS error %ld)\n", parent, (long)IoErr());
            return 0;
        }
        UnLock(parent_lock);
    }
    lock = Lock((STRPTR)destination->path, ACCESS_READ);
    destination->exists = lock != 0;
    if (lock != 0)
    {
        UnLock(lock);
    }
    if (!create_temp_directory(parent, destination->directory,
                               sizeof(destination->directory), &dos_error))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: cannot create restore staging directory "
                "(DOS error %ld)\n", (long)dos_error);
        return 0;
    }
    destination->directory_created = 1;
    if (!append_component(destination->directory, "stage.prefs",
                           destination->stage,
                           sizeof(destination->stage)) ||
        !append_component(destination->directory, "recovery.prefs",
                          destination->recovery,
                          sizeof(destination->recovery)) ||
        !append_component(destination->directory, "held.prefs",
                          destination->held,
                          sizeof(destination->held)))
    {
        return 0;
    }

    file = Open((STRPTR)destination->stage, MODE_NEWFILE);
    if (file == 0)
    {
        dos_error = IoErr();
        deficons_diagnostic_printf(
                "DefIconsCLI: cannot create staged restore for %s "
                "(DOS error %ld)\n", destination->path,
                (long)dos_error);
        return 0;
    }
    if (!write_all(file, backup, backup_size, &dos_error) ||
        !Flush(file))
    {
        if (dos_error == 0)
        {
            dos_error = IoErr();
        }
        Close(file);
        DeleteFile((STRPTR)destination->stage);
        return 0;
    }
    if (!close_checked(file, destination->stage))
    {
        return 0;
    }
    destination->staged = 1;
    if (!output_bytes_equal(destination->stage, backup, backup_size,
                            &dos_error))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: staged restore failed verification for %s "
                "(DOS error %ld)\n", path, (long)dos_error);
        return 0;
    }

    if (destination->exists &&
        !copy_file(destination->path, destination->recovery, &dos_error))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: cannot preserve destination %s "
                "(DOS error %ld)\n", destination->path,
                (long)dos_error);
        return 0;
    }
    if (destination->exists &&
        !files_equal(destination->path, destination->recovery,
                     &dos_error))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: recovery copy failed verification for %s "
                "(DOS error %ld)\n", destination->path,
                (long)dos_error);
        return 0;
    }
    return 1;
}

static int commit_destination(RestoreDestination *destination)
{
    LONG dos_error = 0;

    if (destination->exists)
    {
        if (!Rename((STRPTR)destination->path,
                    (STRPTR)destination->held))
        {
            dos_error = IoErr();
            deficons_diagnostic_printf(
                    "DefIconsCLI: cannot preserve existing destination %s "
                    "(DOS error %ld)\n", destination->path,
                    (long)dos_error);
            return 0;
        }
        destination->held_original = 1;
    }
    if (!Rename((STRPTR)destination->stage,
                (STRPTR)destination->path))
    {
        dos_error = IoErr();
        deficons_diagnostic_printf(
                "DefIconsCLI: cannot install restored destination %s "
                "(DOS error %ld)\n", destination->path,
                (long)dos_error);
        return 0;
    }
    destination->staged = 0;
    destination->committed = 1;
    return 1;
}

static int rollback_destination(RestoreDestination *destination)
{
    int result = 1;

    if (destination->committed)
    {
        if (DeleteFile((STRPTR)destination->path))
        {
            destination->committed = 0;
        }
        else
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: rollback could not remove %s "
                    "(DOS error %ld)\n", destination->path,
                    (long)IoErr());
            result = 0;
        }
    }
    if (destination->held_original)
    {
        if (!Rename((STRPTR)destination->held,
                    (STRPTR)destination->path))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: rollback could not restore %s "
                    "(DOS error %ld)\n", destination->path,
                    (long)IoErr());
            result = 0;
        }
        else
        {
            destination->held_original = 0;
        }
    }
    else if (!destination->exists && !destination->committed)
    {
        BPTR lock = Lock((STRPTR)destination->path, ACCESS_READ);
        if (lock != 0)
        {
            UnLock(lock);
            if (!DeleteFile((STRPTR)destination->path))
            {
                deficons_diagnostic_printf(
                        "DefIconsCLI: rollback could not remove newly "
                        "created %s (DOS error %ld)\n",
                        destination->path, (long)IoErr());
                result = 0;
            }
        }
    }
    return result;
}

static void cleanup_destination(RestoreDestination *destination)
{
    if (destination->held_original)
    {
        DeleteFile((STRPTR)destination->held);
        destination->held_original = 0;
    }
    if (destination->exists)
    {
        DeleteFile((STRPTR)destination->recovery);
    }
    if (destination->staged)
    {
        DeleteFile((STRPTR)destination->stage);
    }
    if (destination->directory_created)
    {
        if (!DeleteFile((STRPTR)destination->directory))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: cannot remove recovery directory %s "
                    "(DOS error %ld)\n", destination->directory,
                    (long)IoErr());
        }
    }
}

DeficonsBackupStatus deficons_restore_run(
    const char *backup_path,
    const char *explicit_database_path)
{
    BackupInput backup;
    RestoreDestination destinations[2];
    RestoreDestination *active = &destinations[0];
    int destination_count = 1;
    int index;
    int success = 1;
    LONG dos_error = 0;
    DeficonType *types = NULL;
    size_t type_count = 0;
    DeficonsParseError parse_error;

    memset(&backup, 0, sizeof(backup));
    if (read_input(backup_path, &backup, &dos_error) != 1)
    {
        if (dos_error == ERROR_NO_FREE_STORE)
        {
            return DEFICONS_BACKUP_OUT_OF_MEMORY;
        }
        deficons_diagnostic_printf(
                "DefIconsCLI: cannot read backup %s (DOS error %ld)\n",
                backup_path, (long)dos_error);
        return DEFICONS_BACKUP_ERROR;
    }
    if (!validate_database(&backup, "backup database"))
    {
        free(backup.data);
        return DEFICONS_BACKUP_ERROR;
    }
    if (deficons_parse(backup.data, backup.size, &types,
                       &type_count, &parse_error) != DEFICONS_PARSE_OK)
    {
        free(backup.data);
        return DEFICONS_BACKUP_ERROR;
    }
    deficons_free_types(types);

    memset(destinations, 0, sizeof(destinations));
    if (explicit_database_path != NULL)
    {
        if (same_lock_paths(backup_path, explicit_database_path))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: restore source aliases destination\n");
            free(backup.data);
            return DEFICONS_BACKUP_ERROR;
        }
        strncpy(active->path, explicit_database_path,
                sizeof(active->path) - 1);
    }
    else
    {
        strncpy(destinations[0].path, DATABASE_PERSISTENT_PATH,
                sizeof(destinations[0].path) - 1);
        strncpy(destinations[1].path, DATABASE_ACTIVE_PATH,
                sizeof(destinations[1].path) - 1);
        if (same_lock_paths(destinations[0].path,
                            destinations[1].path) ||
            same_physical_path(destinations[0].path,
                               destinations[1].path))
        {
            destination_count = 1;
            memset(&destinations[1], 0, sizeof(destinations[1]));
        }
        else
        {
            destination_count = 2;
        }
    }

    for (index = 0; index < destination_count; index++)
    {
        if (same_lock_paths(backup_path, destinations[index].path) ||
            same_physical_path(backup_path, destinations[index].path))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: restore source aliases destination %s\n",
                    destinations[index].path);
            free(backup.data);
            return DEFICONS_BACKUP_ERROR;
        }
    }

    for (index = 0; index < destination_count; index++)
    {
        if (!prepare_destination(&destinations[index],
                                 destinations[index].path,
                                 backup.data, backup.size))
        {
            success = 0;
            break;
        }
    }
    if (!success)
    {
        for (index = 0; index < destination_count; index++)
        {
            cleanup_destination(&destinations[index]);
        }
        free(backup.data);
        return DEFICONS_BACKUP_ERROR;
    }

    for (index = 0; index < destination_count; index++)
    {
        if (!commit_destination(&destinations[index]))
        {
            success = 0;
            break;
        }
        if (!output_bytes_equal(destinations[index].path,
                                backup.data, backup.size, &dos_error))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: restored destination failed verification "
                    "%s (DOS error %ld)\n",
                    destinations[index].path, (long)dos_error);
            success = 0;
            break;
        }
    }

    if (!success)
    {
        int rollback_ok = 1;
        for (index = destination_count - 1; index >= 0; index--)
        {
            if (!rollback_destination(&destinations[index]))
            {
                rollback_ok = 0;
            }
        }
        deficons_diagnostic_printf(
                "DefIconsCLI: restore failed; rollback %s\n",
                rollback_ok ? "completed" : "failed");
        if (!rollback_ok)
        {
            for (index = 0; index < destination_count; index++)
            {
                if (destinations[index].exists)
                {
                    deficons_diagnostic_printf(
                            "DefIconsCLI: recovery files for %s are %s "
                            "and %s\n",
                            destinations[index].path,
                            destinations[index].held,
                            destinations[index].recovery);
                }
                else if (destinations[index].committed)
                {
                    deficons_diagnostic_printf(
                            "DefIconsCLI: %s did not originally exist; "
                            "the failed rollback left the new file at %s\n",
                            destinations[index].path,
                            destinations[index].path);
                }
            }
        }
        if (rollback_ok)
        {
            for (index = 0; index < destination_count; index++)
            {
                cleanup_destination(&destinations[index]);
            }
        }
        free(backup.data);
        return DEFICONS_BACKUP_ERROR;
    }

    for (index = 0; index < destination_count; index++)
    {
        if (destinations[index].held_original)
        {
            DeleteFile((STRPTR)destinations[index].held);
        }
        cleanup_destination(&destinations[index]);
    }
    deficons_diagnostic_printf(
            "Restore source: %s\n"
            "Types: %lu\n"
            "Bytes restored: %lu\n"
            "Destination verification: PASS\n\n"
            "Database files restored successfully.\n"
            "DefIcons may require a restart to load the restored rules.\n",
            backup_path, (unsigned long)type_count,
            (unsigned long)backup.size);
    free(backup.data);
    return DEFICONS_BACKUP_OK;
}

#ifdef DEFICONS_NATIVE_DIAGNOSTICS
int deficons_diagnostic_write_all(BPTR file,
                                  const unsigned char *data,
                                  size_t size,
                                  LONG *dos_error)
{
    return write_all(file, data, size, dos_error);
}

int deficons_diagnostic_copy_file(const char *source,
                                  const char *destination,
                                  LONG *dos_error)
{
    return copy_file(source, destination, dos_error);
}

int deficons_diagnostic_output_bytes_equal(const char *path,
                                           const unsigned char *data,
                                           size_t size,
                                           LONG *dos_error)
{
    return output_bytes_equal(path, data, size, dos_error);
}
#endif
