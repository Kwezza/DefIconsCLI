#include "deficons_backup_amiga.h"
#include "deficons_database.h"
#include "deficons_diagnostics.h"
#include "deficons_output_protection.h"
#include "deficons_parser.h"
#include "deficons_version.h"

#include <dos/dos.h>
#include <proto/dos.h>
#if defined(DEFICONS_BACKUP_NATIVE_TEST) || defined(DEFICONS_DIRECT_NATIVE_TEST)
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
#elif defined(DEFICONS_DIRECT_NATIVE_TEST)
#include "native_direct_paths.h"
#else
#ifndef DATABASE_ACTIVE_PATH
#define DATABASE_ACTIVE_PATH "ENV:deficons.prefs"
#endif
#ifndef DATABASE_PERSISTENT_PATH
#define DATABASE_PERSISTENT_PATH "ENVARC:deficons.prefs"
#endif
#ifndef DATABASE_DEFAULT_PATH
#define DATABASE_DEFAULT_PATH "SYS:Prefs/Env-Archive/deficons.prefs"
#endif
#endif

typedef struct BackupInput {
    unsigned char *data;
    size_t size;
} BackupInput;

typedef struct RestoreDestination {
    char path[BACKUP_PATH_MAX];
    char physical_path[BACKUP_PATH_MAX];
    char directory[BACKUP_PATH_MAX];
    char stage[BACKUP_PATH_MAX];
    char recovery[BACKUP_PATH_MAX];
    char held[BACKUP_PATH_MAX];
    int exists;
    int recovery_created;
    int committed;
    int staged;
    int held_original;
    int directory_created;
    int commit_attempted;
    int rollback_complete;
    int direct_write;
    int physical_shadow_write;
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

static int close_checked(BPTR file, const char *path, LONG *dos_error_out)
{
    if (!Close(file))
    {
        LONG close_error = IoErr();
        if (dos_error_out != NULL)
        {
            *dos_error_out = close_error;
        }
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Cannot close %s.\n", path);
        deficons_diagnostic_dos_error((long)close_error);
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
    if (!close_checked(file, path, dos_error_out))
    {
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

static int is_active_database_destination(const char *path)
{
    return same_lock_paths(path, DATABASE_ACTIVE_PATH) ||
           same_physical_path(path, DATABASE_ACTIVE_PATH);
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

static BPTR create_restore_stage_file(
    const char *parent,
    RestoreDestination *destination,
    LONG *dos_error_out)
{
    struct DateStamp stamp;
    unsigned long attempt;

    DateStamp(&stamp);
    for (attempt = 0; attempt < BACKUP_TEMP_ATTEMPTS; attempt++)
    {
        char prefix[32];
        char name[64];
        int length = sprintf(prefix, "DBK%04lx%06lx%04lx%02lx",
                             (unsigned long)stamp.ds_Days,
                             (unsigned long)stamp.ds_Minute,
                             (unsigned long)stamp.ds_Tick,
                             attempt);
        BPTR file;

        if (length < 0 || (size_t)length >= sizeof(prefix))
        {
            *dos_error_out = ERROR_LINE_TOO_LONG;
            return 0;
        }
        sprintf(name, "%s-stage.prefs", prefix);
        if (!append_component(parent, name, destination->stage,
                              sizeof(destination->stage)))
        {
            *dos_error_out = ERROR_LINE_TOO_LONG;
            return 0;
        }
        file = Open((STRPTR)destination->stage, MODE_NEWFILE);
        if (file != 0)
        {
            sprintf(name, "%s-recovery.prefs", prefix);
            if (!append_component(parent, name, destination->recovery,
                                  sizeof(destination->recovery)))
            {
                Close(file);
                DeleteFile((STRPTR)destination->stage);
                *dos_error_out = ERROR_LINE_TOO_LONG;
                return 0;
            }
            sprintf(name, "%s-held.prefs", prefix);
            if (!append_component(parent, name, destination->held,
                                  sizeof(destination->held)))
            {
                Close(file);
                DeleteFile((STRPTR)destination->stage);
                *dos_error_out = ERROR_LINE_TOO_LONG;
                return 0;
            }
            return file;
        }
        *dos_error_out = IoErr();
        if (*dos_error_out != ERROR_OBJECT_EXISTS)
        {
            return 0;
        }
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
        /* A failed close can leave an incomplete active shadow despite a
           successful Write and Flush. */
        if (!close_checked(destination_file, destination, dos_error_out))
        {
            result = 0;
        }
    }
    if (source_file != 0)
    {
        if (!close_checked(source_file, source, dos_error_out) && result)
        {
            result = 0;
        }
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

static int overwrite_file(const char *source,
                          const char *destination,
                          LONG *dos_error_out)
{
#ifdef _WIN32
    return copy_file(source, destination, dos_error_out);
#else
    unsigned char buffer[BACKUP_BUFFER_SIZE];
    BPTR source_file = Open((STRPTR)source, MODE_OLDFILE);
    BPTR destination_file;
    size_t bytes_written = 0;
    LONG count;

    if (source_file == 0)
    {
        *dos_error_out = IoErr();
        return 0;
    }
    destination_file = Open((STRPTR)destination, MODE_READWRITE);
    if (destination_file == 0)
    {
        *dos_error_out = IoErr();
        if (*dos_error_out != ERROR_OBJECT_NOT_FOUND &&
            *dos_error_out != ERROR_DIR_NOT_FOUND)
        {
            Close(source_file);
            return 0;
        }
        destination_file = Open((STRPTR)destination, MODE_NEWFILE);
        if (destination_file == 0)
        {
            *dos_error_out = IoErr();
            Close(source_file);
            return 0;
        }
    }
    if (Seek(destination_file, 0, OFFSET_BEGINNING) < 0)
    {
        *dos_error_out = IoErr();
        Close(destination_file);
        Close(source_file);
        return 0;
    }
    while ((count = Read(source_file, buffer, sizeof(buffer))) > 0)
    {
        if (Write(destination_file, buffer, count) != count)
        {
            *dos_error_out = IoErr();
            if (*dos_error_out == 0)
            {
                *dos_error_out = ERROR_DISK_FULL;
            }
            Close(destination_file);
            Close(source_file);
            return 0;
        }
        bytes_written += (size_t)count;
    }
    if (count < 0 ||
        SetFileSize(destination_file, (LONG)bytes_written,
                    OFFSET_BEGINNING) != (LONG)bytes_written ||
        !Flush(destination_file))
    {
        if (*dos_error_out == 0)
        {
            *dos_error_out = IoErr();
        }
        Close(destination_file);
        Close(source_file);
        return 0;
    }
    if (!Close(destination_file))
    {
        *dos_error_out = IoErr();
        Close(source_file);
        return 0;
    }
    if (!Close(source_file))
    {
        *dos_error_out = IoErr();
        return 0;
    }
    return 1;
#endif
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
            "DefIconsCLI: Error: Invalid %s.\n"
            "  Reason: %s\n"
            "  Byte: %lu.\n",
            description, deficons_parse_status_message(status),
            (unsigned long)parse_error.offset);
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
                    "DefIconsCLI: Error: Invalid backup path: %s.\n", backup);
            break;
        case DEFICONS_OUTPUT_PROTECTION_PROTECTED:
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: The backup destination is protected: %s.\n",
                    backup);
            break;
        case DEFICONS_OUTPUT_PROTECTION_EXISTS:
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: The backup file already exists: %s.\n",
                    backup);
            break;
        case DEFICONS_OUTPUT_PROTECTION_SOURCE_ALIAS:
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: The backup destination aliases the "
                    "source database.\n");
            break;
        case DEFICONS_OUTPUT_PROTECTION_DESTINATION_INSPECTION_FAILED:
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot inspect the backup destination %s.\n"
                    "  DOS error: %ld.\n",
                    result.problem_path, (long)result.dos_error);
            break;
        case DEFICONS_OUTPUT_PROTECTION_PARENT_INSPECTION_FAILED:
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot access the backup directory %s.\n",
                    result.problem_path);
            deficons_diagnostic_dos_error((long)result.dos_error);
            break;
        case DEFICONS_OUTPUT_PROTECTION_PROTECTED_PARENT_INSPECTION_FAILED:
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot inspect the protected directory %s.\n"
                    "  DOS error: %ld.\n",
                    result.problem_path, (long)result.dos_error);
            break;
        case DEFICONS_OUTPUT_PROTECTION_ALIAS_INSPECTION_FAILED:
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot inspect the source alias %s.\n"
                    "  DOS error: %ld.\n",
                    result.problem_path, (long)result.dos_error);
            break;
        case DEFICONS_OUTPUT_PROTECTION_SECONDARY_ALIAS:
        case DEFICONS_OUTPUT_PROTECTION_OK:
        default:
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Backup destination validation failed.\n");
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
                        "DefIconsCLI: Error: Insufficient memory to read the source database.\n");
                free(search.input);
                return DEFICONS_BACKUP_OUT_OF_MEMORY;
            }
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot read the source database.\n"
                    "  File: %s\n"
                    "  DOS error: %ld.\n", selected != NULL ? selected : "(unknown)",
                    (long)search.dos_error);
        }
        else if (explicit_database_path != NULL)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot open the specified database.\n"
                    "  File: %s\n"
                    "  DOS error: %ld.\n", explicit_database_path,
                    (long)search.dos_error);
        }
        else
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: No DefIcons database was found.\n"
                    "  Searched: ENV:, ENVARC:, %s.\n",
                    DATABASE_DEFAULT_PATH);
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
                "DefIconsCLI: Error: Cannot prepare the backup destination.\n"
                "  Operation: Create staging directory\n"
                "  Destination: %s\n"
                "  DOS error: %ld.\n",
                backup_path, (long)dos_error);
        deficons_free_types(types);
        free(search.input->data);
        free(search.input);
        return DEFICONS_BACKUP_ERROR;
    }
    directory_created = 1;
    if (!append_component(directory, "backup.prefs", staged,
                           sizeof(staged)))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Cannot prepare the staged backup path.\n"
                "  Destination: %s.\n",
                backup_path);
        if (!DeleteFile((STRPTR)directory))
        {
            LONG cleanup_error = IoErr();
            deficons_diagnostic_printf(
                    "DefIconsCLI: Warning: Cannot remove the backup staging directory.\n"
                    "  Directory: %s\n",
                    directory);
            deficons_diagnostic_dos_error((long)cleanup_error);
        }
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
                "DefIconsCLI: Error: Cannot create the staged backup.\n"
                "  Destination: %s\n"
                "  DOS error: %ld.\n",
                backup_path, (long)dos_error);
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
                "DefIconsCLI: Error: Cannot write the staged backup.\n"
                "  Destination: %s\n"
                "  DOS error: %ld.\n",
                backup_path, (long)dos_error);
        goto backup_cleanup;
    }
    if (!close_checked(file, staged, &dos_error))
    {
        file = 0;
        goto backup_cleanup;
    }
    file = 0;
    if (!output_bytes_equal(staged, search.input->data,
                            search.input->size, &dos_error))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: The staged backup failed verification.\n"
                "  Destination: %s\n"
                "  DOS error: %ld.\n",
                backup_path, (long)dos_error);
        goto backup_cleanup;
    }
    if (!Rename((STRPTR)staged, (STRPTR)backup_path))
    {
        dos_error = IoErr();
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Cannot create the backup.\n"
                "  Destination: %s\n"
                "  DOS error: %ld.\n", backup_path, (long)dos_error);
        goto backup_cleanup;
    }
    staged_created = 0;
    if (!output_bytes_equal(backup_path, search.input->data,
                            search.input->size, &dos_error))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: The completed backup failed verification.\n"
                "  Destination: %s\n"
                "  DOS error: %ld.\n",
                backup_path, (long)dos_error);
        DeleteFile((STRPTR)backup_path);
        goto backup_cleanup;
    }
    deficons_diagnostic_printf(
            "DefIconsCLI %s - Database Backup\n\n"
            "Source:       %s\n"
            "Destination:  %s\n"
            "Types: %lu\n"
            "Bytes copied: %lu\n"
            "Verification: Passed\n\n"
            "Status: Completed successfully\n",
            DEFICONS_CLI_VERSION, selected, backup_path,
            (unsigned long)type_count,
            (unsigned long)search.input->size);
    deficons_free_types(types);
    free(search.input->data);
    free(search.input);
    if (directory_created)
    {
        if (!DeleteFile((STRPTR)directory))
        {
            LONG cleanup_error = IoErr();
            deficons_diagnostic_printf(
                    "DefIconsCLI: Warning: The backup completed, but its staging directory could not be removed.\n"
                    "  Directory: %s\n",
                    directory);
            deficons_diagnostic_dos_error((long)cleanup_error);
        }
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
        if (!DeleteFile((STRPTR)directory))
        {
            LONG cleanup_error = IoErr();
            deficons_diagnostic_printf(
                    "DefIconsCLI: Warning: Cannot remove the backup staging directory.\n"
                    "  Directory: %s\n",
                    directory);
            deficons_diagnostic_dos_error((long)cleanup_error);
        }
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
                "DefIconsCLI: Error: The restore destination path is too long.\n"
                "  Destination: %s.\n",
                path);
        return 0;
    }
    strcpy(path_copy, path);
    memset(destination, 0, sizeof(*destination));
    strcpy(destination->path, path_copy);
    if (!split_path(destination->path, parent, sizeof(parent), NULL))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Invalid restore destination.\n"
                "  Destination: %s.\n",
                destination->path);
        return 0;
    }
    {
        BPTR parent_lock = Lock((STRPTR)parent, ACCESS_READ);
        if (parent_lock == 0)
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot access the restore directory.\n"
                    "  Directory: %s\n"
                    "  DOS error: %ld.\n", parent, (long)IoErr());
            return 0;
        }
        UnLock(parent_lock);
    }
    lock = Lock((STRPTR)destination->path, ACCESS_READ);
    destination->exists = lock != 0;
    if (lock != 0)
    {
#ifndef _WIN32
        if (!NameFromLock(lock, (STRPTR)destination->physical_path,
                          sizeof(destination->physical_path)))
        {
            destination->physical_path[0] = '\0';
        }
#endif
        UnLock(lock);
    }
    file = create_restore_stage_file(parent, destination, &dos_error);
    if (file == 0)
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Cannot create the staged restore.\n"
                "  Destination: %s\n"
                "  DOS error: %ld.\n", destination->path,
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
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Cannot write the staged restore.\n"
                "  Destination: %s\n",
                destination->path);
        deficons_diagnostic_dos_error((long)dos_error);
        return 0;
    }
    if (!close_checked(file, destination->stage, &dos_error))
    {
        return 0;
    }
    destination->staged = 1;
    if (!output_bytes_equal(destination->stage, backup, backup_size,
                            &dos_error))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: The staged restore failed verification.\n"
                "  Destination: %s\n"
                "  DOS error: %ld.\n", path, (long)dos_error);
        return 0;
    }

    if (destination->exists &&
        !copy_file(destination->path, destination->recovery, &dos_error))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Cannot preserve the restore destination.\n"
                "  Destination: %s\n"
                "  DOS error: %ld.\n", destination->path,
                (long)dos_error);
        return 0;
    }
    destination->recovery_created = destination->exists;
    if (destination->exists &&
        !files_equal(destination->path, destination->recovery,
                     &dos_error))
    {
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: The recovery copy failed verification.\n"
                "  Destination: %s\n"
                "  DOS error: %ld.\n", destination->path,
                (long)dos_error);
        return 0;
    }
    return 1;
}

static int commit_destination(RestoreDestination *destination)
{
    LONG dos_error = 0;

    destination->commit_attempted = 1;
    if (destination->direct_write)
    {
        if (files_equal(destination->stage, destination->path, &dos_error))
        {
            destination->committed = 1;
            destination->staged = 1;
            return 1;
        }
        if (!destination->exists)
        {
            if (!copy_file(destination->stage, destination->path, &dos_error))
            {
                deficons_diagnostic_printf(
                        "DefIconsCLI: Error: Cannot create the active shadow.\n"
                        "  Destination: %s\n"
                        "  DOS error: %ld.\n",
                        destination->path, (long)dos_error);
                return 0;
            }
            destination->staged = 1;
            destination->committed = 1;
            return 1;
        }
        if (destination->physical_shadow_write &&
            destination->physical_path[0] != '\0' &&
            !DeleteFile((STRPTR)destination->physical_path))
        {
            dos_error = IoErr();
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot replace the active shadow.\n"
                    "  Destination: %s\n"
                    "  DOS error: %ld.\n",
                    destination->path, (long)dos_error);
            return 0;
        }
        if (!(destination->physical_shadow_write &&
                  destination->physical_path[0] != '\0'
                  ? copy_file(destination->stage,
                              destination->physical_path, &dos_error)
                  : overwrite_file(destination->stage,
                                   destination->path, &dos_error)))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot install the active shadow.\n"
                    "  Destination: %s\n"
                    "  DOS error: %ld.\n",
                    destination->path, (long)dos_error);
            return 0;
        }
        destination->staged = 1;
        destination->committed = 1;
        return 1;
    }
    if (destination->exists)
    {
        if (!Rename((STRPTR)destination->path,
                    (STRPTR)destination->held))
        {
            dos_error = IoErr();
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Cannot preserve the existing destination.\n"
                    "  Destination: %s\n"
                    "  DOS error: %ld.\n", destination->path,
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
                "DefIconsCLI: Error: Cannot install the restored destination.\n"
                "  Destination: %s\n"
                "  DOS error: %ld.\n", destination->path,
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

    if (destination->direct_write)
    {
        LONG dos_error = 0;
        if (destination->exists)
        {
            if (destination->physical_shadow_write &&
                destination->physical_path[0] != '\0')
            {
                BPTR shadow = Lock(
                    (STRPTR)destination->physical_path, ACCESS_READ);
                if (shadow != 0)
                {
                    UnLock(shadow);
                    if (!DeleteFile(
                            (STRPTR)destination->physical_path))
                    {
                        dos_error = IoErr();
                    }
                }
            }
            if (!(destination->physical_shadow_write &&
                      destination->physical_path[0] != '\0'
                      ? copy_file(destination->recovery,
                                  destination->physical_path, &dos_error)
                      : overwrite_file(destination->recovery,
                                       destination->path, &dos_error)) ||
                !files_equal(destination->recovery, destination->path,
                             &dos_error))
            {
                deficons_diagnostic_printf(
                        "DefIconsCLI: Error: Rollback could not restore %s.\n"
                        "  DOS error: %ld.\n",
                        destination->path, (long)dos_error);
                return 0;
            }
        }
        else
        {
            BPTR lock = Lock((STRPTR)destination->path, ACCESS_READ);
            if (lock != 0)
            {
                UnLock(lock);
                if (!DeleteFile((STRPTR)destination->path))
                {
                    deficons_diagnostic_printf(
                            "DefIconsCLI: Error: Rollback could not remove "
                            "%s.\n  DOS error: %ld.\n",
                            destination->path, (long)IoErr());
                    return 0;
                }
            }
        }
        destination->committed = 0;
        return result;
    }
    if (destination->committed)
    {
        if (DeleteFile((STRPTR)destination->path))
        {
            destination->committed = 0;
        }
        else
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: Rollback could not remove %s.\n"
                    "  DOS error: %ld.\n", destination->path,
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
                    "DefIconsCLI: Error: Rollback could not restore %s.\n"
                    "  DOS error: %ld.\n", destination->path,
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
                        "DefIconsCLI: Error: Rollback could not remove the newly "
                        "created file %s.\n"
                        "  DOS error: %ld.\n",
                        destination->path, (long)IoErr());
                result = 0;
            }
        }
    }
    return result;
}

static int delete_released_object(const char *path)
{
#ifndef _WIN32
    char physical_path[BACKUP_PATH_MAX];
#endif
    unsigned int attempt;

    /* The 3.2 ENV handler can retain a short-lived lock after a shadow write. */
    for (attempt = 0; attempt < 5; attempt++)
    {
        LONG dos_error;

        if (DeleteFile((STRPTR)path))
        {
            return 1;
        }
        dos_error = IoErr();
        if (dos_error != ERROR_OBJECT_IN_USE &&
            dos_error != ERROR_OBJECT_NOT_FOUND)
        {
            return 0;
        }
#ifndef _WIN32
        if (dos_error == ERROR_OBJECT_NOT_FOUND)
        {
            BPTR object_lock = Lock((STRPTR)path, ACCESS_READ);
            if (object_lock != 0)
            {
                int named = NameFromLock(
                    object_lock, (STRPTR)physical_path,
                    sizeof(physical_path));
                UnLock(object_lock);
                if (named && DeleteFile((STRPTR)physical_path))
                {
                    return 1;
                }
            }
        }
        Delay(10);
#endif
    }
    return 0;
}

static int cleanup_destination(RestoreDestination *destination)
{
    int result = 1;

    if (destination->held_original)
    {
        if (delete_released_object(destination->held))
        {
            destination->held_original = 0;
        }
        else
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Warning: Cannot remove held original %s.\n"
                    "  DOS error: %ld.\n",
                    destination->held, (long)IoErr());
            result = 0;
        }
    }
    if (destination->recovery_created)
    {
        if (!delete_released_object(destination->recovery))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Warning: Cannot remove recovery file %s.\n"
                    "  DOS error: %ld.\n",
                    destination->recovery, (long)IoErr());
            result = 0;
        }
    }
    if (destination->staged)
    {
        if (!delete_released_object(destination->stage))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Warning: Cannot remove staged file %s.\n"
                    "  DOS error: %ld.\n",
                    destination->stage, (long)IoErr());
            result = 0;
        }
    }
    if (destination->directory_created)
    {
        if (!delete_released_object(destination->directory))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Warning: Cannot remove the recovery directory %s.\n"
                    "  DOS error: %ld.\n", destination->directory,
                    (long)IoErr());
            result = 0;
        }
    }
    return result;
}

DeficonsBackupStatus deficons_install_generated_database(
    const unsigned char *data,
    size_t size,
    int save)
{
    RestoreDestination destinations[2];
    int destination_count = 1;
    int index;
    int success = 1;
    int rollback_ok = 1;
    LONG dos_error = 0;

    memset(destinations, 0, sizeof(destinations));
    if (save)
    {
        /* SAVE is persistent-first, but one physical database is updated once. */
        strncpy(destinations[0].path, DATABASE_PERSISTENT_PATH,
                sizeof(destinations[0].path) - 1);
        strncpy(destinations[1].path, DATABASE_ACTIVE_PATH,
                sizeof(destinations[1].path) - 1);
        if (same_lock_paths(destinations[0].path,
                            destinations[1].path) ||
            same_physical_path(destinations[0].path,
                               destinations[1].path))
        {
            memset(&destinations[1], 0, sizeof(destinations[1]));
        }
        else
        {
            destination_count = 2;
        }
    }
    else
    {
        strncpy(destinations[0].path, DATABASE_ACTIVE_PATH,
                sizeof(destinations[0].path) - 1);
        if (same_lock_paths(DATABASE_ACTIVE_PATH,
                            DATABASE_PERSISTENT_PATH) ||
            same_physical_path(DATABASE_ACTIVE_PATH,
                               DATABASE_PERSISTENT_PATH))
        {
            deficons_diagnostic_printf(
                    "DefIconsCLI: Error: APPLY cannot guarantee active-only "
                    "storage because ENV:DefIcons.prefs and "
                    "ENVARC:DefIcons.prefs resolve to the same physical "
                    "database.\n"
                    "Use SAVE, or separate the assignments, before writing.\n");
            return DEFICONS_BACKUP_ERROR;
        }
    }

    for (index = 0; index < destination_count; index++)
    {
        if (!prepare_destination(&destinations[index],
                                 destinations[index].path,
                                 data, size))
        {
            success = 0;
            break;
        }
        destinations[index].direct_write =
            (!save && index == 0) ||
            (save && destination_count == 2 && index == 1);
        if (destinations[index].direct_write &&
            is_active_database_destination(destinations[index].path))
        {
            destinations[index].physical_shadow_write =
#ifndef _WIN32
                1
#else
                0
#endif
                ;
        }
    }
    if (!success)
    {
        deficons_diagnostic_printf(
                "Transaction: Not started; no installed database changed.\n");
        for (index = 0; index < destination_count; index++)
        {
            cleanup_destination(&destinations[index]);
        }
        return DEFICONS_BACKUP_ERROR;
    }

    for (index = 0; index < destination_count; index++)
    {
        if (!commit_destination(&destinations[index]) ||
            !output_bytes_equal(destinations[index].path,
                                data, size, &dos_error))
        {
            if (destinations[index].committed)
            {
                deficons_diagnostic_printf(
                        "DefIconsCLI: Error: The installed database failed verification.\n"
                        "  Destination: %s\n"
                        "  DOS error: %ld.\n",
                        destinations[index].path, (long)dos_error);
            }
            success = 0;
            break;
        }
    }
    if (success)
    {
        int cleanup_ok = 1;
        deficons_diagnostic_printf("Transaction: Committed and verified\n");
        for (index = 0; index < destination_count; index++)
        {
            deficons_diagnostic_printf(
                    "  %s: Updated and verified\n",
                    destinations[index].path);
            if (!cleanup_destination(&destinations[index]))
            {
                cleanup_ok = 0;
            }
        }
        return cleanup_ok
            ? DEFICONS_BACKUP_OK
            : DEFICONS_BACKUP_WARNING;
    }

    /* Reverse order restores ENV before ENVARC after a partial SAVE. */
    for (index = destination_count - 1; index >= 0; index--)
    {
        if (!destinations[index].commit_attempted)
        {
            continue;
        }
        if (!rollback_destination(&destinations[index]))
        {
            rollback_ok = 0;
        }
        else
        {
            destinations[index].rollback_complete = 1;
        }
    }
    deficons_diagnostic_printf(
            "Transaction: %s\n", rollback_ok
                ? "Failed and rolled back"
                : "Failed; rollback incomplete");
    for (index = 0; index < destination_count; index++)
    {
        if (!destinations[index].commit_attempted)
        {
            deficons_diagnostic_printf(
                    "  %s: Not changed\n", destinations[index].path);
        }
        else if (destinations[index].rollback_complete)
        {
            deficons_diagnostic_printf(
                    "  %s: Original restored\n",
                    destinations[index].path);
        }
        else
        {
            deficons_diagnostic_printf(
                    "  %s: Recovery required\n",
                    destinations[index].path);
            if (destinations[index].recovery[0] != '\0')
            {
                deficons_diagnostic_printf(
                        "    Recovery copy: %s\n",
                        destinations[index].recovery);
            }
            if (destinations[index].held_original)
            {
                deficons_diagnostic_printf(
                        "    Held original: %s\n",
                        destinations[index].held);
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
    return DEFICONS_BACKUP_ERROR;
}

DeficonsBackupStatus deficons_restore_run(
    const char *backup_path,
    const char *explicit_database_path)
{
    return deficons_restore_run_mode(
        backup_path, explicit_database_path, DEFICONS_RESTORE_LEGACY);
}

DeficonsBackupStatus deficons_restore_run_mode(
    const char *backup_path,
    const char *explicit_database_path,
    DeficonsRestoreMode mode)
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
                "DefIconsCLI: Error: Cannot read the backup.\n"
                "  File: %s\n"
                "  DOS error: %ld.\n",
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
                    "DefIconsCLI: Error: The restore source aliases the destination.\n");
            free(backup.data);
            return DEFICONS_BACKUP_ERROR;
        }
        strncpy(active->path, explicit_database_path,
                sizeof(active->path) - 1);
    }
    else if (mode == DEFICONS_RESTORE_APPLY)
    {
        strncpy(destinations[0].path, DATABASE_ACTIVE_PATH,
                sizeof(destinations[0].path) - 1);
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
                    "DefIconsCLI: Error: The restore source aliases destination %s.\n",
                    destinations[index].path);
            free(backup.data);
            return DEFICONS_BACKUP_ERROR;
        }
    }

    if (mode == DEFICONS_RESTORE_DRYRUN)
    {
        deficons_diagnostic_printf(
            "DefIconsCLI %s - Database Restore Preview\n\n"
            "Source:       %s\n"
            "Types: %lu\n"
            "Bytes to restore: %lu\n\n"
            "Destinations\n",
            DEFICONS_CLI_VERSION, backup_path, (unsigned long)type_count,
            (unsigned long)backup.size);
        for (index = 0; index < destination_count; index++)
        {
            deficons_diagnostic_printf(
                "  %s: Validated; no changes made\n",
                destinations[index].path);
        }
        deficons_diagnostic_printf(
            "\nStatus: Preview completed successfully\n"
            "No files modified.\n");
        free(backup.data);
        return DEFICONS_BACKUP_OK;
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
        destinations[index].direct_write =
#ifndef _WIN32
            is_active_database_destination(destinations[index].path) &&
            (explicit_database_path != NULL ||
             mode == DEFICONS_RESTORE_APPLY ||
             (mode != DEFICONS_RESTORE_APPLY &&
              destination_count == 2 && index == 1))
#else
            0
#endif
            ;
        destinations[index].physical_shadow_write =
#ifndef _WIN32
            destinations[index].direct_write
#else
            0
#endif
            ;
    }
    if (!success)
    {
        deficons_diagnostic_printf("\nResults\n");
        for (index = 0; index < destination_count; index++)
        {
            deficons_diagnostic_printf(
                    "  %s: Not changed\n",
                    destinations[index].path);
        }
        deficons_diagnostic_printf("Status: Failed\n");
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
                    "DefIconsCLI: Error: The restored destination failed verification.\n"
                    "  Destination: %s\n"
                    "  DOS error: %ld.\n",
                    destinations[index].path, (long)dos_error);
            success = 0;
            break;
        }
    }

    if (!success)
    {
        int rollback_ok = 1;
        deficons_diagnostic_printf(
                "DefIconsCLI: Error: Restore failed.\n\n"
                "Results\n");
        for (index = destination_count - 1; index >= 0; index--)
        {
            if (!rollback_destination(&destinations[index]))
            {
                rollback_ok = 0;
            }
            else
            {
                destinations[index].rollback_complete = 1;
            }
        }
        for (index = 0; index < destination_count; index++)
        {
            const char *state;
            if (!destinations[index].commit_attempted)
            {
                state = "Not changed";
            }
            else if (destinations[index].rollback_complete)
            {
                state = destinations[index].exists
                    ? "Original restored" : "Created file removed";
            }
            else
            {
                state = "Recovery required";
            }
            deficons_diagnostic_printf(
                    "  %s: %s\n",
                    destinations[index].path, state);
        }
        deficons_diagnostic_printf(
                "\nStatus: Failed\n"
                "Rollback %s.\n",
                rollback_ok ? "completed" : "failed");
        if (!rollback_ok)
        {
            for (index = 0; index < destination_count; index++)
            {
                if (destinations[index].exists)
                {
                    if (destinations[index].held_original)
                    {
                        deficons_diagnostic_printf(
                                "DefIconsCLI: Warning: Manual recovery is required.\n"
                                "  Destination: %s\n"
                                "  Held original: %s\n"
                                "  Recovery copy: %s\n"
                                "Do not delete the recovery files.\n",
                                destinations[index].path,
                                destinations[index].held,
                                destinations[index].recovery);
                    }
                    else
                    {
                        deficons_diagnostic_printf(
                                "DefIconsCLI: Warning: Manual recovery is required.\n"
                                "  Destination: %s\n"
                                "  Recovery copy: %s\n"
                                "Do not delete the recovery file.\n",
                                destinations[index].path,
                                destinations[index].recovery);
                    }
                }
                else if (destinations[index].committed)
                {
                    deficons_diagnostic_printf(
                            "DefIconsCLI: Warning: Manual recovery is required.\n"
                            "  Destination: %s\n"
                            "The failed rollback left the newly created file at %s.\n",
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
        cleanup_destination(&destinations[index]);
    }
    deficons_diagnostic_printf(
            "DefIconsCLI %s - Database Restore\n\n"
            "Source:       %s\n"
            "Types: %lu\n"
            "Bytes restored: %lu\n"
            "Verification: Passed\n\n"
            "Status: Completed successfully\n"
            "DefIcons may require a restart to load the restored rules.\n",
            DEFICONS_CLI_VERSION, backup_path, (unsigned long)type_count,
            (unsigned long)backup.size);
    deficons_diagnostic_printf("\nDestinations\n");
    for (index = 0; index < destination_count; index++)
    {
        deficons_diagnostic_printf(
                "  %s: Restored and verified\n",
                destinations[index].path);
    }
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
