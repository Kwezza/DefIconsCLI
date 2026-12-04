#include "deficons_backup_amiga.h"
#include "host_dos_backend.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#define TEST_ROOT "test-output/backup-restore-host"
#define TEST_PATH_MAX 2048

typedef struct ByteBuffer {
    unsigned char *data;
    size_t size;
} ByteBuffer;

static ByteBuffer valid;
static ByteBuffer alternate;
static char diagnostics[65536];
static size_t diagnostic_size;
static int tests_run;
static int tests_passed;
static const char *current_test;

int deficons_diagnostic_printf(const char *format, ...)
{
    char buffer[4096];
    va_list arguments;
    int length;
    size_t available;

    va_start(arguments, format);
    length = vsnprintf(buffer, sizeof(buffer), format, arguments);
    va_end(arguments);
    if (length < 0)
    {
        return -1;
    }

    if ((size_t)length >= sizeof(buffer))
    {
        length = (int)sizeof(buffer) - 1;
    }
    available = sizeof(diagnostics) - diagnostic_size - 1;
    if ((size_t)length > available)
    {
        length = (int)available;
    }
    memcpy(diagnostics + diagnostic_size, buffer, (size_t)length);
    diagnostic_size += (size_t)length;
    diagnostics[diagnostic_size] = '\0';
    return length;
}

int deficons_dos_error_text(long error_code, char *buffer,
                            unsigned long buffer_size)
{
    (void)error_code;
    if (buffer != NULL && buffer_size != 0)
    {
        buffer[0] = '\0';
    }
    return 0;
}

int deficons_diagnostic_dos_error(long error_code)
{
    return deficons_diagnostic_printf("  DOS error: %ld.\n", error_code);
}

static int fail_at(const char *file, int line, const char *condition)
{
    fprintf(stderr, "FAIL %s: %s at %s:%d\n",
            current_test, condition, file, line);
    if (diagnostic_size != 0)
    {
        fprintf(stderr, "%s", diagnostics);
    }
    return 0;
}

#define CHECK(condition) \
    do { if (!(condition)) return fail_at(__FILE__, __LINE__, #condition); } while (0)

static void join_path(const char *left, const char *right,
                      char *result, size_t result_size)
{
    size_t length = strlen(left);

    if (length != 0 && left[length - 1] != '\\' &&
        left[length - 1] != '/')
    {
        (void)snprintf(result, result_size, "%s/%s", left, right);
    }
    else
    {
        (void)snprintf(result, result_size, "%s%s", left, right);
    }
}

static int directory_exists(const char *path)
{
    DWORD attributes = GetFileAttributesA(path);
    return attributes != INVALID_FILE_ATTRIBUTES &&
           (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

static int ensure_directory(const char *path)
{
    char copy[TEST_PATH_MAX];
    char *separator;

    if (directory_exists(path))
    {
        return 1;
    }
    (void)snprintf(copy, sizeof(copy), "%s", path);
    separator = strrchr(copy, '/');
    if (separator == NULL)
    {
        separator = strrchr(copy, '\\');
    }
    if (separator != NULL)
    {
        *separator = '\0';
        if (copy[0] != '\0' && !ensure_directory(copy))
        {
            return 0;
        }
    }
    return CreateDirectoryA(path, NULL) ||
           GetLastError() == ERROR_ALREADY_EXISTS;
}

static int remove_tree(const char *path)
{
    char pattern[TEST_PATH_MAX];
    WIN32_FIND_DATAA found;
    HANDLE search;

    if (!directory_exists(path))
    {
        return DeleteFileA(path) || GetLastError() == ERROR_FILE_NOT_FOUND;
    }
    join_path(path, "*", pattern, sizeof(pattern));
    search = FindFirstFileA(pattern, &found);
    if (search != INVALID_HANDLE_VALUE)
    {
        do
        {
            char child[TEST_PATH_MAX];

            if (strcmp(found.cFileName, ".") == 0 ||
                strcmp(found.cFileName, "..") == 0)
            {
                continue;
            }
            join_path(path, found.cFileName, child, sizeof(child));
            if (!remove_tree(child))
            {
                FindClose(search);
                return 0;
            }
        } while (FindNextFileA(search, &found));
        FindClose(search);
    }
    return RemoveDirectoryA(path) || GetLastError() == ERROR_FILE_NOT_FOUND;
}

static int write_file(const char *path, const unsigned char *data,
                      size_t size)
{
    FILE *file = fopen(path, "wb");
    size_t written;

    if (file == NULL)
    {
        return 0;
    }
    written = fwrite(data, 1, size, file);
    if (fclose(file) != 0)
    {
        return 0;
    }
    return written == size;
}

static int read_file(const char *path, ByteBuffer *buffer)
{
    FILE *file;
    long length;
    size_t count;

    memset(buffer, 0, sizeof(*buffer));
    file = fopen(path, "rb");
    if (file == NULL)
    {
        return 0;
    }
    if (fseek(file, 0, SEEK_END) != 0 ||
        (length = ftell(file)) < 0 ||
        fseek(file, 0, SEEK_SET) != 0)
    {
        fclose(file);
        return 0;
    }
    buffer->data = (unsigned char *)malloc((size_t)length + 1);
    if (buffer->data == NULL)
    {
        fclose(file);
        return 0;
    }
    count = fread(buffer->data, 1, (size_t)length, file);
    if (fclose(file) != 0 || count != (size_t)length)
    {
        free(buffer->data);
        memset(buffer, 0, sizeof(*buffer));
        return 0;
    }
    buffer->size = count;
    return 1;
}

static int file_equals(const char *path, const unsigned char *data,
                       size_t size)
{
    ByteBuffer actual;
    int equal;

    if (!read_file(path, &actual))
    {
        return 0;
    }
    equal = actual.size == size &&
            memcmp(actual.data, data, size) == 0;
    free(actual.data);
    return equal;
}

static int file_missing(const char *path)
{
    return GetFileAttributesA(path) == INVALID_FILE_ATTRIBUTES &&
           GetLastError() == ERROR_FILE_NOT_FOUND;
}

static int count_named_entries(const char *directory, const char *needle)
{
    char pattern[TEST_PATH_MAX];
    WIN32_FIND_DATAA found;
    HANDLE search;
    int count = 0;

    join_path(directory, "*", pattern, sizeof(pattern));
    search = FindFirstFileA(pattern, &found);
    if (search == INVALID_HANDLE_VALUE)
    {
        return 0;
    }
    do
    {
        if (strcmp(found.cFileName, ".") != 0 &&
            strcmp(found.cFileName, "..") != 0 &&
            strstr(found.cFileName, needle) != NULL)
        {
            count++;
        }
    } while (FindNextFileA(search, &found));
    FindClose(search);
    return count;
}

static void reset_fixture(void)
{
    char env_path[TEST_PATH_MAX];
    char envarc_path[TEST_PATH_MAX];
    char sys_path[TEST_PATH_MAX];
    char archive_path[TEST_PATH_MAX];
    char user_path[TEST_PATH_MAX];
    int removed;

    (void)remove_tree(TEST_ROOT);
    removed = ensure_directory(TEST_ROOT);
    if (!removed)
    {
        abort();
    }
    join_path(TEST_ROOT, "ENV", env_path, sizeof(env_path));
    join_path(TEST_ROOT, "ENVARC", envarc_path, sizeof(envarc_path));
    join_path(TEST_ROOT, "SYS", sys_path, sizeof(sys_path));
    join_path(sys_path, "Prefs/Env-Archive",
              archive_path, sizeof(archive_path));
    join_path(TEST_ROOT, "User", user_path, sizeof(user_path));
    if (!ensure_directory(env_path) ||
        !ensure_directory(envarc_path) ||
        !ensure_directory(archive_path) ||
        !ensure_directory(user_path))
    {
        abort();
    }
    host_dos_configure(env_path, envarc_path, sys_path);
    host_dos_reset_faults();
    host_dos_reset_activity();
    memset(diagnostics, 0, sizeof(diagnostics));
    diagnostic_size = 0;
}

static void path_env(char *result, size_t result_size)
{
    join_path(TEST_ROOT, "ENV/deficons.prefs", result, result_size);
}

static void path_envarc(char *result, size_t result_size)
{
    join_path(TEST_ROOT, "ENVARC/deficons.prefs", result, result_size);
}

static void path_user(const char *name, char *result, size_t result_size)
{
    char component[TEST_PATH_MAX];

    (void)snprintf(component, sizeof(component), "User/%s", name);
    join_path(TEST_ROOT, component, result, result_size);
}

static int assert_clean_temp(const char *directory)
{
    CHECK(count_named_entries(directory, "DBK") == 0);
    return 1;
}

static int put_source(char *path, size_t path_size)
{
    path_user("source.prefs", path, path_size);
    return write_file(path, valid.data, valid.size);
}

static int put_backup(char *path, size_t path_size)
{
    path_user("backup.prefs", path, path_size);
    return write_file(path, valid.data, valid.size);
}

static int assert_protected_backup_refused(const char *backup,
                                           const char *source,
                                           const char *destination_path,
                                           const char *parent_path)
{
    CHECK(deficons_backup_run(backup, source) == DEFICONS_BACKUP_ERROR);
    CHECK(destination_path == NULL || file_missing(destination_path));
    CHECK(file_equals(source, valid.data, valid.size));
    CHECK(host_dos_create_dir_count() == 0);
    CHECK(host_dos_live_lock_count() == 0);
    CHECK(strstr(diagnostics, "protected") != NULL ||
          strstr(diagnostics, "cannot inspect protected") != NULL);
    if (parent_path != NULL)
    {
        CHECK(assert_clean_temp(parent_path));
    }
    return 1;
}

static int test_backup_success(void)
{
    char source[TEST_PATH_MAX];
    char backup[TEST_PATH_MAX];
    char user[TEST_PATH_MAX];

    reset_fixture();
    CHECK(put_source(source, sizeof(source)));
    path_user("created.prefs", backup, sizeof(backup));
    CHECK(deficons_backup_run(backup, source) == DEFICONS_BACKUP_OK);
    CHECK(file_equals(backup, valid.data, valid.size));
    CHECK(file_equals(source, valid.data, valid.size));
    path_user("", user, sizeof(user));
    CHECK(assert_clean_temp(user));
    return 1;
}

static int test_backup_protected_logical_paths(void)
{
    char source[TEST_PATH_MAX];
    char env_path[TEST_PATH_MAX];
    char envarc_path[TEST_PATH_MAX];
    char archive_path[TEST_PATH_MAX];

    reset_fixture();
    CHECK(put_source(source, sizeof(source)));
    path_env(env_path, sizeof(env_path));
    CHECK(assert_protected_backup_refused(
              "ENV:deficons.prefs", source, env_path,
              TEST_ROOT "/ENV"));

    reset_fixture();
    CHECK(put_source(source, sizeof(source)));
    path_envarc(envarc_path, sizeof(envarc_path));
    CHECK(assert_protected_backup_refused(
              "EnVaRc:DeFiCoNs.PrEfS", source, envarc_path,
              TEST_ROOT "/ENVARC"));

    reset_fixture();
    CHECK(put_source(source, sizeof(source)));
    join_path(TEST_ROOT, "SYS/Prefs/Env-Archive/deficons.prefs",
              archive_path, sizeof(archive_path));
    CHECK(assert_protected_backup_refused(
              "sYs:Prefs/Env-Archive/DEFICONS.PREFS", source,
              archive_path, TEST_ROOT "/SYS/Prefs/Env-Archive"));
    return 1;
}

static int test_backup_protected_logical_any_filename(void)
{
    char source[TEST_PATH_MAX];
    char destination[TEST_PATH_MAX];

    reset_fixture();
    CHECK(put_source(source, sizeof(source)));
    join_path(TEST_ROOT, "ENV/recovery-other.prefs",
              destination, sizeof(destination));
    CHECK(assert_protected_backup_refused(
              "ENV:recovery-other.prefs", source, destination,
              TEST_ROOT "/ENV"));

    reset_fixture();
    CHECK(put_source(source, sizeof(source)));
    join_path(TEST_ROOT, "ENVARC/recovery-other.prefs",
              destination, sizeof(destination));
    CHECK(assert_protected_backup_refused(
              "envarc:RECOVERY-OTHER.PREFS", source, destination,
              TEST_ROOT "/ENVARC"));
    return 1;
}

static int test_backup_protected_existing_file(void)
{
    static const unsigned char installed[] = "existing installed database";
    char source[TEST_PATH_MAX];
    char env_path[TEST_PATH_MAX];

    reset_fixture();
    CHECK(put_source(source, sizeof(source)));
    path_env(env_path, sizeof(env_path));
    CHECK(write_file(env_path, installed, sizeof(installed) - 1));
    CHECK(deficons_backup_run("ENV:deficons.prefs", source) ==
          DEFICONS_BACKUP_ERROR);
    CHECK(file_equals(env_path, installed, sizeof(installed) - 1));
    CHECK(file_equals(source, valid.data, valid.size));
    CHECK(strstr(diagnostics, "protected") != NULL);
    CHECK(host_dos_create_dir_count() == 0);
    CHECK(host_dos_live_lock_count() == 0);
    return 1;
}

static int test_backup_protected_physical_parents(void)
{
    char source[TEST_PATH_MAX];
    char destination[TEST_PATH_MAX];
    char env_parent[TEST_PATH_MAX];
    char envarc_parent[TEST_PATH_MAX];

    reset_fixture();
    CHECK(put_source(source, sizeof(source)));
    join_path(TEST_ROOT, "ENV", env_parent, sizeof(env_parent));
    join_path(env_parent, "physical-copy.prefs",
              destination, sizeof(destination));
    CHECK(assert_protected_backup_refused(
              destination, source, destination, env_parent));

    reset_fixture();
    CHECK(put_source(source, sizeof(source)));
    join_path(TEST_ROOT, "ENVARC", envarc_parent,
              sizeof(envarc_parent));
    join_path(envarc_parent, "physical-copy.prefs",
              destination, sizeof(destination));
    CHECK(assert_protected_backup_refused(
              destination, source, destination, envarc_parent));
    return 1;
}

static int test_backup_protected_assignment_aliases(void)
{
    char source[TEST_PATH_MAX];
    char env_parent[TEST_PATH_MAX];
    char destination[TEST_PATH_MAX];

    reset_fixture();
    CHECK(put_source(source, sizeof(source)));
    join_path(TEST_ROOT, "ENV", env_parent, sizeof(env_parent));
    join_path(env_parent, "alias-copy.prefs",
              destination, sizeof(destination));
    CHECK(host_dos_add_assignment("ACTIVE-COPY", env_parent));
    CHECK(host_dos_add_assignment("NESTED-ACTIVE", env_parent));
    CHECK(assert_protected_backup_refused(
              "ACTIVE-COPY:alias-copy.prefs", source,
              destination, env_parent));

    reset_fixture();
    CHECK(put_source(source, sizeof(source)));
    join_path(TEST_ROOT, "ENVARC", env_parent, sizeof(env_parent));
    join_path(env_parent, "nested-copy.prefs",
              destination, sizeof(destination));
    CHECK(host_dos_add_assignment("NESTED-ACTIVE", env_parent));
    CHECK(assert_protected_backup_refused(
              "NESTED-ACTIVE:nested-copy.prefs", source,
              destination, env_parent));
    return 1;
}

static int test_backup_shared_protected_roots(void)
{
    char shared[TEST_PATH_MAX];
    char source[TEST_PATH_MAX];
    char destination[TEST_PATH_MAX];

    reset_fixture();
    join_path(TEST_ROOT, "SHARED", shared, sizeof(shared));
    CHECK(ensure_directory(shared));
    host_dos_configure(shared, shared, TEST_ROOT "/SYS");
    CHECK(put_source(source, sizeof(source)));
    join_path(shared, "another-name.prefs",
              destination, sizeof(destination));
    CHECK(assert_protected_backup_refused(
              "ENV:another-name.prefs", source, destination, shared));
    return 1;
}

static int test_backup_protected_sys_alias(void)
{
    char source[TEST_PATH_MAX];
    char archive_parent[TEST_PATH_MAX];
    char destination[TEST_PATH_MAX];

    reset_fixture();
    CHECK(put_source(source, sizeof(source)));
    join_path(TEST_ROOT, "SYS/Prefs/Env-Archive",
              archive_parent, sizeof(archive_parent));
    join_path(archive_parent, "DefIcons.prefs",
              destination, sizeof(destination));
    CHECK(assert_protected_backup_refused(
              destination, source, destination, archive_parent));
    return 1;
}

static int test_backup_unrelated_destinations(void)
{
    char source[TEST_PATH_MAX];
    char backup[TEST_PATH_MAX];
    char archive_backup[TEST_PATH_MAX];

    reset_fixture();
    CHECK(put_source(source, sizeof(source)));
    path_user("DefIcons.prefs", backup, sizeof(backup));
    CHECK(deficons_backup_run(backup, source) == DEFICONS_BACKUP_OK);
    CHECK(file_equals(backup, valid.data, valid.size));

    reset_fixture();
    CHECK(put_source(source, sizeof(source)));
    join_path(TEST_ROOT, "SYS/Prefs/Env-Archive/recovery.prefs",
              archive_backup, sizeof(archive_backup));
    CHECK(deficons_backup_run(archive_backup, source) ==
          DEFICONS_BACKUP_OK);
    CHECK(file_equals(archive_backup, valid.data, valid.size));
    CHECK(file_equals(source, valid.data, valid.size));
    return 1;
}

static int test_backup_missing_protected_parent(void)
{
    char source[TEST_PATH_MAX];
    char backup[TEST_PATH_MAX];
    char missing_env[TEST_PATH_MAX];
    char missing_envarc[TEST_PATH_MAX];
    char missing_sys[TEST_PATH_MAX];

    reset_fixture();
    CHECK(put_source(source, sizeof(source)));
    path_user("ordinary-copy.prefs", backup, sizeof(backup));
    join_path(TEST_ROOT, "MissingENV", missing_env,
              sizeof(missing_env));
    join_path(TEST_ROOT, "MissingENVARC", missing_envarc,
              sizeof(missing_envarc));
    join_path(TEST_ROOT, "MissingSYS", missing_sys,
              sizeof(missing_sys));
    host_dos_configure(missing_env, missing_envarc, missing_sys);
    CHECK(deficons_backup_run(backup, source) == DEFICONS_BACKUP_OK);
    CHECK(file_equals(backup, valid.data, valid.size));
    CHECK(file_equals(source, valid.data, valid.size));
    return 1;
}

static int test_backup_uninspectable_protected_parent(void)
{
    char source[TEST_PATH_MAX];
    char backup[TEST_PATH_MAX];
    char env_parent[TEST_PATH_MAX];
    int fault;

    reset_fixture();
    CHECK(put_source(source, sizeof(source)));
    path_user("ordinary-copy.prefs", backup, sizeof(backup));
    join_path(TEST_ROOT, "ENV", env_parent, sizeof(env_parent));
    fault = host_dos_add_fault(HOST_DOS_FAULT_LOCK, "ENV:", NULL,
                               1, 1, HOST_DOS_FAULT_FAIL);
    CHECK(fault >= 0);
    CHECK(assert_protected_backup_refused(
              backup, source, backup, TEST_ROOT "/User"));
    CHECK(host_dos_fault_was_triggered(fault));
    (void)env_parent;
    return 1;
}

static int test_backup_existing(void)
{
    const unsigned char original[] = "keep existing backup";
    char source[TEST_PATH_MAX];
    char backup[TEST_PATH_MAX];

    reset_fixture();
    CHECK(put_source(source, sizeof(source)));
    path_user("existing.prefs", backup, sizeof(backup));
    CHECK(write_file(backup, original, sizeof(original) - 1));
    CHECK(deficons_backup_run(backup, source) == DEFICONS_BACKUP_ERROR);
    CHECK(file_equals(backup, original, sizeof(original) - 1));
    CHECK(file_equals(source, valid.data, valid.size));
    return 1;
}

static int test_backup_missing_source(void)
{
    char source[TEST_PATH_MAX];
    char backup[TEST_PATH_MAX];

    reset_fixture();
    path_user("missing.prefs", source, sizeof(source));
    path_user("backup.prefs", backup, sizeof(backup));
    CHECK(deficons_backup_run(backup, source) == DEFICONS_BACKUP_ERROR);
    CHECK(file_missing(backup));
    return 1;
}

static int test_backup_corrupt_source(void)
{
    const unsigned char corrupt[] = { 0x01, 0x02, 0x03, 0x04 };
    char source[TEST_PATH_MAX];
    char backup[TEST_PATH_MAX];

    reset_fixture();
    path_user("corrupt.prefs", source, sizeof(source));
    path_user("backup.prefs", backup, sizeof(backup));
    CHECK(write_file(source, corrupt, sizeof(corrupt)));
    CHECK(deficons_backup_run(backup, source) == DEFICONS_BACKUP_ERROR);
    CHECK(file_equals(source, corrupt, sizeof(corrupt)));
    CHECK(file_missing(backup));
    return 1;
}

static int test_backup_inaccessible_destination(void)
{
    char source[TEST_PATH_MAX];
    char backup[TEST_PATH_MAX];
    char parent[TEST_PATH_MAX];

    reset_fixture();
    CHECK(put_source(source, sizeof(source)));
    path_user("blocked.prefs", backup, sizeof(backup));
    path_user("", parent, sizeof(parent));
    CHECK(host_dos_add_fault(HOST_DOS_FAULT_LOCK, parent, NULL,
                             1, 1, HOST_DOS_FAULT_FAIL) >= 0);
    CHECK(deficons_backup_run(backup, source) == DEFICONS_BACKUP_ERROR);
    CHECK(file_missing(backup));
    CHECK(file_equals(source, valid.data, valid.size));
    return 1;
}

static int test_backup_alias(void)
{
    char source[TEST_PATH_MAX];

    reset_fixture();
    CHECK(put_source(source, sizeof(source)));
    CHECK(deficons_backup_run(source, source) == DEFICONS_BACKUP_ERROR);
    CHECK(file_equals(source, valid.data, valid.size));
    return 1;
}

static int test_backup_partial_write(void)
{
    char source[TEST_PATH_MAX];
    char backup[TEST_PATH_MAX];
    char user[TEST_PATH_MAX];
    int fault;

    reset_fixture();
    CHECK(put_source(source, sizeof(source)));
    path_user("partial.prefs", backup, sizeof(backup));
    fault = host_dos_add_fault(HOST_DOS_FAULT_WRITE, "DBK", NULL,
                               0, 1, HOST_DOS_FAULT_PARTIAL);
    CHECK(fault >= 0);
    CHECK(deficons_backup_run(backup, source) == DEFICONS_BACKUP_ERROR);
    CHECK(host_dos_fault_was_triggered(fault));
    CHECK(file_missing(backup));
    CHECK(file_equals(source, valid.data, valid.size));
    path_user("", user, sizeof(user));
    CHECK(assert_clean_temp(user));
    return 1;
}

static int test_backup_failed_stage_verification(void)
{
    char source[TEST_PATH_MAX];
    char backup[TEST_PATH_MAX];
    char user[TEST_PATH_MAX];
    int fault;

    reset_fixture();
    CHECK(put_source(source, sizeof(source)));
    path_user("verify.prefs", backup, sizeof(backup));
    fault = host_dos_add_fault(HOST_DOS_FAULT_READ, "DBK", NULL,
                               0, 1, HOST_DOS_FAULT_FAIL);
    CHECK(fault >= 0);
    CHECK(deficons_backup_run(backup, source) == DEFICONS_BACKUP_ERROR);
    CHECK(host_dos_fault_was_triggered(fault));
    CHECK(file_missing(backup));
    path_user("", user, sizeof(user));
    CHECK(assert_clean_temp(user));
    return 1;
}

static int test_backup_failed_rename(void)
{
    char source[TEST_PATH_MAX];
    char backup[TEST_PATH_MAX];
    char user[TEST_PATH_MAX];
    int fault;

    reset_fixture();
    CHECK(put_source(source, sizeof(source)));
    path_user("rename.prefs", backup, sizeof(backup));
    fault = host_dos_add_fault(HOST_DOS_FAULT_RENAME, "DBK",
                               backup, 0, 1, HOST_DOS_FAULT_FAIL);
    CHECK(fault >= 0);
    CHECK(deficons_backup_run(backup, source) == DEFICONS_BACKUP_ERROR);
    CHECK(host_dos_fault_was_triggered(fault));
    CHECK(file_missing(backup));
    path_user("", user, sizeof(user));
    CHECK(assert_clean_temp(user));
    return 1;
}

static int test_backup_failed_final_verification(void)
{
    char source[TEST_PATH_MAX];
    char backup[TEST_PATH_MAX];
    char user[TEST_PATH_MAX];
    int fault;

    reset_fixture();
    CHECK(put_source(source, sizeof(source)));
    path_user("final.prefs", backup, sizeof(backup));
    fault = host_dos_add_fault(HOST_DOS_FAULT_OPEN, backup, NULL,
                               1, 1, HOST_DOS_FAULT_FAIL);
    CHECK(fault >= 0);
    CHECK(deficons_backup_run(backup, source) == DEFICONS_BACKUP_ERROR);
    CHECK(host_dos_fault_was_triggered(fault));
    CHECK(file_missing(backup));
    CHECK(file_equals(source, valid.data, valid.size));
    path_user("", user, sizeof(user));
    CHECK(assert_clean_temp(user));
    return 1;
}

static int restore_once_existing(const unsigned char *original,
                                 size_t original_size)
{
    char backup[TEST_PATH_MAX];
    char destination[TEST_PATH_MAX];

    reset_fixture();
    CHECK(put_backup(backup, sizeof(backup)));
    path_user("destination.prefs", destination, sizeof(destination));
    CHECK(write_file(destination, original, original_size));
    CHECK(deficons_restore_run(backup, destination) == DEFICONS_BACKUP_OK);
    CHECK(file_equals(destination, valid.data, valid.size));
    CHECK(file_equals(backup, valid.data, valid.size));
    return 1;
}

static int test_restore_existing(void)
{
    return restore_once_existing(alternate.data, alternate.size);
}

static int test_restore_missing(void)
{
    char backup[TEST_PATH_MAX];
    char destination[TEST_PATH_MAX];

    reset_fixture();
    CHECK(put_backup(backup, sizeof(backup)));
    path_user("missing-destination.prefs", destination,
              sizeof(destination));
    CHECK(deficons_restore_run(backup, destination) == DEFICONS_BACKUP_OK);
    CHECK(file_equals(destination, valid.data, valid.size));
    CHECK(file_equals(backup, valid.data, valid.size));
    return 1;
}

static int test_restore_corrupt(void)
{
    const unsigned char corrupt[] = { 1, 2, 3, 4, 5 };
    return restore_once_existing(corrupt, sizeof(corrupt));
}

static int test_restore_truncated(void)
{
    return restore_once_existing(valid.data, valid.size / 3);
}

static int test_restore_repeated(void)
{
    char backup[TEST_PATH_MAX];
    char destination[TEST_PATH_MAX];

    reset_fixture();
    CHECK(put_backup(backup, sizeof(backup)));
    path_user("repeated.prefs", destination, sizeof(destination));
    CHECK(write_file(destination, alternate.data, alternate.size));
    CHECK(deficons_restore_run(backup, destination) == DEFICONS_BACKUP_OK);
    CHECK(deficons_restore_run(backup, destination) == DEFICONS_BACKUP_OK);
    CHECK(file_equals(destination, valid.data, valid.size));
    CHECK(file_equals(backup, valid.data, valid.size));
    return 1;
}

static int test_restore_corrupt_backup(void)
{
    const unsigned char corrupt[] = "not a database";
    const unsigned char original[] = "original destination";
    char backup[TEST_PATH_MAX];
    char destination[TEST_PATH_MAX];

    reset_fixture();
    path_user("corrupt-backup.prefs", backup, sizeof(backup));
    path_user("destination.prefs", destination, sizeof(destination));
    CHECK(write_file(backup, corrupt, sizeof(corrupt) - 1));
    CHECK(write_file(destination, original, sizeof(original) - 1));
    CHECK(deficons_restore_run(backup, destination) == DEFICONS_BACKUP_ERROR);
    CHECK(file_equals(backup, corrupt, sizeof(corrupt) - 1));
    CHECK(file_equals(destination, original, sizeof(original) - 1));
    return 1;
}

static int test_restore_explicit_alias(void)
{
    char backup[TEST_PATH_MAX];

    reset_fixture();
    CHECK(put_backup(backup, sizeof(backup)));
    CHECK(deficons_restore_run(backup, backup) == DEFICONS_BACKUP_ERROR);
    CHECK(file_equals(backup, valid.data, valid.size));
    return 1;
}

static int test_restore_implicit_alias(void)
{
    char env_path[TEST_PATH_MAX];
    char envarc_path[TEST_PATH_MAX];

    reset_fixture();
    path_env(env_path, sizeof(env_path));
    path_envarc(envarc_path, sizeof(envarc_path));
    CHECK(write_file(env_path, valid.data, valid.size));
    CHECK(deficons_restore_run("ENV:deficons.prefs", NULL) ==
          DEFICONS_BACKUP_ERROR);
    CHECK(file_equals(env_path, valid.data, valid.size));
    CHECK(file_missing(envarc_path));
    return 1;
}

static int test_restore_cleanup(void)
{
    char backup[TEST_PATH_MAX];
    char destination[TEST_PATH_MAX];
    char user[TEST_PATH_MAX];

    reset_fixture();
    CHECK(put_backup(backup, sizeof(backup)));
    path_user("cleanup.prefs", destination, sizeof(destination));
    CHECK(deficons_restore_run(backup, destination) == DEFICONS_BACKUP_OK);
    path_user("", user, sizeof(user));
    CHECK(assert_clean_temp(user));
    CHECK(strstr(diagnostics, "Cannot remove held original") == NULL);
    CHECK(file_equals(backup, valid.data, valid.size));
    return 1;
}

static int prepare_default_restore(int active_present, int persistent_present,
                                   const ByteBuffer *active_original,
                                   const ByteBuffer *persistent_original,
                                   char *backup, size_t backup_size)
{
    char env_path[TEST_PATH_MAX];
    char envarc_path[TEST_PATH_MAX];

    reset_fixture();
    CHECK(put_backup(backup, backup_size));
    path_env(env_path, sizeof(env_path));
    path_envarc(envarc_path, sizeof(envarc_path));
    if (active_present)
    {
        CHECK(write_file(env_path, active_original->data,
                         active_original->size));
    }
    if (persistent_present)
    {
        CHECK(write_file(envarc_path, persistent_original->data,
                         persistent_original->size));
    }
    return 1;
}

static int verify_default_restored(const char *backup)
{
    char env_path[TEST_PATH_MAX];
    char envarc_path[TEST_PATH_MAX];
    char user[TEST_PATH_MAX];

    path_env(env_path, sizeof(env_path));
    path_envarc(envarc_path, sizeof(envarc_path));
    path_user("", user, sizeof(user));
    CHECK(file_equals(env_path, valid.data, valid.size));
    CHECK(file_equals(envarc_path, valid.data, valid.size));
    CHECK(file_equals(backup, valid.data, valid.size));
    CHECK(assert_clean_temp(TEST_ROOT "/ENV"));
    CHECK(assert_clean_temp(TEST_ROOT "/ENVARC"));
    CHECK(assert_clean_temp(user));
    return 1;
}

static int test_default_identical(void)
{
    char backup[TEST_PATH_MAX];

    CHECK(prepare_default_restore(1, 1, &alternate, &alternate,
                                  backup, sizeof(backup)));
    CHECK(deficons_restore_run(backup, NULL) == DEFICONS_BACKUP_OK);
    CHECK(verify_default_restored(backup));
    return 1;
}

static int test_default_different_and_order(void)
{
    static const unsigned char active_bytes[] = "active original";
    ByteBuffer active_original = {
        (unsigned char *)active_bytes, sizeof(active_bytes) - 1
    };
    ByteBuffer persistent_original = alternate;
    char backup[TEST_PATH_MAX];
    int persistent_rank;
    int active_rank;

    CHECK(prepare_default_restore(1, 1, &active_original,
                                  &persistent_original,
                                  backup, sizeof(backup)));
    CHECK(deficons_restore_run(backup, NULL) == DEFICONS_BACKUP_OK);
    CHECK(verify_default_restored(backup));
    persistent_rank = host_dos_rename_rank("ENVARC:deficons.prefs");
    active_rank = host_dos_rename_rank("ENV:deficons.prefs");
    CHECK(persistent_rank > 0);
    CHECK(active_rank > persistent_rank);
    return 1;
}

static int test_default_missing_active(void)
{
    char backup[TEST_PATH_MAX];

    CHECK(prepare_default_restore(0, 1, &alternate, &alternate,
                                  backup, sizeof(backup)));
    CHECK(deficons_restore_run(backup, NULL) == DEFICONS_BACKUP_OK);
    CHECK(verify_default_restored(backup));
    return 1;
}

static int test_default_missing_persistent(void)
{
    char backup[TEST_PATH_MAX];

    CHECK(prepare_default_restore(1, 0, &alternate, &alternate,
                                  backup, sizeof(backup)));
    CHECK(deficons_restore_run(backup, NULL) == DEFICONS_BACKUP_OK);
    CHECK(verify_default_restored(backup));
    return 1;
}

static int test_default_corrupt_active(void)
{
    static const unsigned char bytes[] = "corrupt active";
    ByteBuffer corrupt = {
        (unsigned char *)bytes, sizeof(bytes) - 1
    };
    char backup[TEST_PATH_MAX];

    CHECK(prepare_default_restore(1, 1, &corrupt, &alternate,
                                  backup, sizeof(backup)));
    CHECK(deficons_restore_run(backup, NULL) == DEFICONS_BACKUP_OK);
    CHECK(verify_default_restored(backup));
    return 1;
}

static int test_default_corrupt_persistent(void)
{
    static const unsigned char bytes[] = "corrupt persistent";
    ByteBuffer corrupt = {
        (unsigned char *)bytes, sizeof(bytes) - 1
    };
    char backup[TEST_PATH_MAX];

    CHECK(prepare_default_restore(1, 1, &alternate, &corrupt,
                                  backup, sizeof(backup)));
    CHECK(deficons_restore_run(backup, NULL) == DEFICONS_BACKUP_OK);
    CHECK(verify_default_restored(backup));
    return 1;
}

static int test_default_aliased_destinations(void)
{
    char shared_root[TEST_PATH_MAX];
    char backup[TEST_PATH_MAX];
    char database[TEST_PATH_MAX];

    reset_fixture();
    join_path(TEST_ROOT, "SHARED", shared_root, sizeof(shared_root));
    CHECK(ensure_directory(shared_root));
    host_dos_configure(shared_root, shared_root, TEST_ROOT "/SYS");
    CHECK(put_backup(backup, sizeof(backup)));
    join_path(shared_root, "deficons.prefs", database, sizeof(database));
    CHECK(deficons_restore_run(backup, NULL) == DEFICONS_BACKUP_OK);
    CHECK(file_equals(database, valid.data, valid.size));
    CHECK(file_equals(backup, valid.data, valid.size));
    CHECK(assert_clean_temp(shared_root));
    return 1;
}

static int test_explicit_destination_only(void)
{
    char backup[TEST_PATH_MAX];
    char explicit[TEST_PATH_MAX];
    char env_path[TEST_PATH_MAX];
    char envarc_path[TEST_PATH_MAX];
    static const unsigned char active_bytes[] = "active remains";
    static const unsigned char persistent_bytes[] = "persistent remains";

    reset_fixture();
    CHECK(put_backup(backup, sizeof(backup)));
    path_user("explicit.prefs", explicit, sizeof(explicit));
    path_env(env_path, sizeof(env_path));
    path_envarc(envarc_path, sizeof(envarc_path));
    CHECK(write_file(env_path, active_bytes, sizeof(active_bytes) - 1));
    CHECK(write_file(envarc_path, persistent_bytes,
                     sizeof(persistent_bytes) - 1));
    CHECK(write_file(explicit, alternate.data, alternate.size));
    CHECK(deficons_restore_run(backup, explicit) ==
          DEFICONS_BACKUP_OK);
    CHECK(file_equals(explicit, valid.data, valid.size));
    CHECK(file_equals(env_path, active_bytes,
                      sizeof(active_bytes) - 1));
    CHECK(file_equals(envarc_path, persistent_bytes,
                      sizeof(persistent_bytes) - 1));
    CHECK(strstr(diagnostics, explicit) != NULL);
    CHECK(strstr(diagnostics, "Restored and verified") != NULL);
    CHECK(strstr(diagnostics, "ENV:deficons.prefs: Restored") == NULL);
    CHECK(strstr(diagnostics, "ENVARC:deficons.prefs: Restored") == NULL);
    return 1;
}

static int test_explicit_active_destination(void)
{
    char backup[TEST_PATH_MAX];
    char env_path[TEST_PATH_MAX];
    char envarc_path[TEST_PATH_MAX];
    static const unsigned char active_bytes[] = "active original";
    static const unsigned char persistent_bytes[] = "persistent original";

    reset_fixture();
    CHECK(put_backup(backup, sizeof(backup)));
    path_env(env_path, sizeof(env_path));
    path_envarc(envarc_path, sizeof(envarc_path));
    CHECK(write_file(env_path, active_bytes, sizeof(active_bytes) - 1));
    CHECK(write_file(envarc_path, persistent_bytes,
                     sizeof(persistent_bytes) - 1));
    CHECK(deficons_restore_run(backup, "ENV:deficons.prefs") ==
          DEFICONS_BACKUP_OK);
    CHECK(file_equals(env_path, valid.data, valid.size));
    CHECK(file_equals(envarc_path, persistent_bytes,
                      sizeof(persistent_bytes) - 1));
    CHECK(strstr(diagnostics, "ENV:deficons.prefs") != NULL);
    CHECK(strstr(diagnostics, "Restored and verified") != NULL);
    return 1;
}

static int fault_prepare_test(HostDosFaultOperation operation,
                              const char *match,
                              HostDosFaultBehavior behavior)
{
    char backup[TEST_PATH_MAX];
    char destination[TEST_PATH_MAX];
    char user[TEST_PATH_MAX];
    int fault;

    reset_fixture();
    CHECK(put_backup(backup, sizeof(backup)));
    path_user("fault-destination.prefs", destination,
              sizeof(destination));
    CHECK(write_file(destination, alternate.data, alternate.size));
    fault = host_dos_add_fault(operation, match, NULL, 0, 1, behavior);
    CHECK(fault >= 0);
    CHECK(deficons_restore_run(backup, destination) ==
          DEFICONS_BACKUP_ERROR);
    CHECK(host_dos_fault_was_triggered(fault));
    CHECK(file_equals(destination, alternate.data, alternate.size));
    CHECK(file_equals(backup, valid.data, valid.size));
    CHECK(strstr(diagnostics, "Status: Failed") != NULL);
    CHECK(strstr(diagnostics, "Not changed") != NULL);
    path_user("", user, sizeof(user));
    CHECK(assert_clean_temp(user));
    return 1;
}

static int test_fault_recovery_create(void)
{
    return fault_prepare_test(HOST_DOS_FAULT_OPEN,
                              "recovery.prefs", HOST_DOS_FAULT_FAIL);
}

static int test_fault_recovery_verify(void)
{
    return fault_prepare_test(HOST_DOS_FAULT_READ,
                              "recovery.prefs", HOST_DOS_FAULT_FAIL);
}

static int test_fault_stage_create(void)
{
    return fault_prepare_test(HOST_DOS_FAULT_OPEN,
                              "stage.prefs", HOST_DOS_FAULT_FAIL);
}

static int test_fault_stage_write(void)
{
    return fault_prepare_test(HOST_DOS_FAULT_WRITE,
                              "stage.prefs", HOST_DOS_FAULT_PARTIAL);
}

static int test_fault_stage_verify(void)
{
    return fault_prepare_test(HOST_DOS_FAULT_READ,
                              "stage.prefs", HOST_DOS_FAULT_FAIL);
}

static int test_fault_replace_original(void)
{
    char backup[TEST_PATH_MAX];
    char destination[TEST_PATH_MAX];
    int fault;

    reset_fixture();
    CHECK(put_backup(backup, sizeof(backup)));
    path_user("replace-fault.prefs", destination, sizeof(destination));
    CHECK(write_file(destination, alternate.data, alternate.size));
    fault = host_dos_add_fault(HOST_DOS_FAULT_RENAME,
                               "stage.prefs", destination, 0, 1,
                               HOST_DOS_FAULT_FAIL);
    CHECK(fault >= 0);
    CHECK(deficons_restore_run(backup, destination) ==
          DEFICONS_BACKUP_ERROR);
    CHECK(host_dos_fault_was_triggered(fault));
    CHECK(file_equals(destination, alternate.data, alternate.size));
    CHECK(file_equals(backup, valid.data, valid.size));
    return 1;
}

static int test_fault_final_verify(void)
{
    char backup[TEST_PATH_MAX];
    char destination[TEST_PATH_MAX];
    int fault;

    reset_fixture();
    CHECK(put_backup(backup, sizeof(backup)));
    path_user("final-fault.prefs", destination, sizeof(destination));
    CHECK(write_file(destination, alternate.data, alternate.size));
    fault = host_dos_add_fault(HOST_DOS_FAULT_OPEN, destination, NULL,
                               1, 3, HOST_DOS_FAULT_FAIL);
    CHECK(fault >= 0);
    CHECK(deficons_restore_run(backup, destination) ==
          DEFICONS_BACKUP_ERROR);
    CHECK(host_dos_fault_was_triggered(fault));
    CHECK(file_equals(destination, alternate.data, alternate.size));
    CHECK(file_equals(backup, valid.data, valid.size));
    CHECK(strstr(diagnostics, "Original restored") != NULL);
    CHECK(strstr(diagnostics, "Rollback completed") != NULL);
    return 1;
}

static int test_fault_env_after_envarc(void)
{
    static const unsigned char active_bytes[] = "different active original";
    static const unsigned char persistent_bytes[] =
        "different persistent original";
    ByteBuffer active_original = {
        (unsigned char *)active_bytes, sizeof(active_bytes) - 1
    };
    ByteBuffer persistent_original = {
        (unsigned char *)persistent_bytes, sizeof(persistent_bytes) - 1
    };
    char backup[TEST_PATH_MAX];
    char env_path[TEST_PATH_MAX];
    char envarc_path[TEST_PATH_MAX];
    int fault;

    CHECK(prepare_default_restore(1, 1, &active_original,
                                  &persistent_original,
                                  backup, sizeof(backup)));
    fault = host_dos_add_fault(HOST_DOS_FAULT_RENAME, "stage.prefs",
                               "ENV:deficons.prefs", 0, 1,
                               HOST_DOS_FAULT_FAIL);
    CHECK(fault >= 0);
    CHECK(deficons_restore_run(backup, NULL) == DEFICONS_BACKUP_ERROR);
    CHECK(host_dos_fault_was_triggered(fault));
    path_env(env_path, sizeof(env_path));
    path_envarc(envarc_path, sizeof(envarc_path));
    CHECK(file_equals(env_path, active_bytes, sizeof(active_bytes) - 1));
    CHECK(file_equals(envarc_path, persistent_bytes,
                      sizeof(persistent_bytes) - 1));
    CHECK(file_equals(backup, valid.data, valid.size));
    return 1;
}

static int test_rollback_existing_success(void)
{
    return test_fault_final_verify();
}

static int test_rollback_new_success(void)
{
    char backup[TEST_PATH_MAX];
    char destination[TEST_PATH_MAX];
    char user[TEST_PATH_MAX];
    int fault;

    reset_fixture();
    CHECK(put_backup(backup, sizeof(backup)));
    path_user("new-rollback.prefs", destination, sizeof(destination));
    fault = host_dos_add_fault(HOST_DOS_FAULT_OPEN, destination, NULL,
                               1, 1, HOST_DOS_FAULT_FAIL);
    CHECK(fault >= 0);
    CHECK(deficons_restore_run(backup, destination) ==
          DEFICONS_BACKUP_ERROR);
    CHECK(host_dos_fault_was_triggered(fault));
    CHECK(file_missing(destination));
    CHECK(file_equals(backup, valid.data, valid.size));
    path_user("", user, sizeof(user));
    CHECK(assert_clean_temp(user));
    return 1;
}

static int test_rollback_existing_failure(void)
{
    char backup[TEST_PATH_MAX];
    char destination[TEST_PATH_MAX];
    int verify_fault;
    int rollback_fault;
    char pattern[TEST_PATH_MAX];
    WIN32_FIND_DATAA found;
    HANDLE search;
    char held[TEST_PATH_MAX];
    char recovery[TEST_PATH_MAX];
    size_t held_length;

    reset_fixture();
    CHECK(put_backup(backup, sizeof(backup)));
    path_user("rollback-failure.prefs", destination,
              sizeof(destination));
    CHECK(write_file(destination, alternate.data, alternate.size));
    verify_fault = host_dos_add_fault(
        HOST_DOS_FAULT_OPEN, destination, NULL, 1, 3,
        HOST_DOS_FAULT_FAIL);
    rollback_fault = host_dos_add_fault(
        HOST_DOS_FAULT_RENAME, "held.prefs", destination, 0, 1,
        HOST_DOS_FAULT_FAIL);
    CHECK(verify_fault >= 0 && rollback_fault >= 0);
    CHECK(deficons_restore_run(backup, destination) ==
          DEFICONS_BACKUP_ERROR);
    CHECK(host_dos_fault_was_triggered(verify_fault));
    CHECK(host_dos_fault_was_triggered(rollback_fault));
    CHECK(file_missing(destination));
    CHECK(file_equals(backup, valid.data, valid.size));
    CHECK(strstr(diagnostics, "Rollback failed") != NULL);
    CHECK(strstr(diagnostics, "Manual recovery is required") != NULL);
    CHECK(strstr(diagnostics, "Recovery required") != NULL);
    CHECK(strstr(diagnostics, "Held original:") != NULL);
    join_path(TEST_ROOT "/User", "DBK*-held.prefs", pattern,
              sizeof(pattern));
    search = FindFirstFileA(pattern, &found);
    CHECK(search != INVALID_HANDLE_VALUE);
    join_path(TEST_ROOT "/User", found.cFileName, held, sizeof(held));
    FindClose(search);
    CHECK(strlen(held) < sizeof(recovery));
    strcpy(recovery, held);
    held_length = strlen(recovery);
    CHECK(held_length >= 10);
    strcpy(recovery + held_length - 10, "recovery.prefs");
    CHECK(file_equals(held, alternate.data, alternate.size));
    CHECK(file_equals(recovery, alternate.data, alternate.size));
    CHECK(strstr(diagnostics, recovery) != NULL);
    return 1;
}

static int test_rollback_new_failure(void)
{
    char backup[TEST_PATH_MAX];
    char destination[TEST_PATH_MAX];
    int verify_fault;
    int rollback_fault;

    reset_fixture();
    CHECK(put_backup(backup, sizeof(backup)));
    path_user("new-rollback-failure.prefs", destination,
              sizeof(destination));
    verify_fault = host_dos_add_fault(
        HOST_DOS_FAULT_OPEN, destination, NULL, 1, 1,
        HOST_DOS_FAULT_FAIL);
    rollback_fault = host_dos_add_fault(
        HOST_DOS_FAULT_DELETE, destination, NULL, 1, 1,
        HOST_DOS_FAULT_FAIL);
    CHECK(verify_fault >= 0 && rollback_fault >= 0);
    CHECK(deficons_restore_run(backup, destination) ==
          DEFICONS_BACKUP_ERROR);
    CHECK(host_dos_fault_was_triggered(verify_fault));
    CHECK(host_dos_fault_was_triggered(rollback_fault));
    CHECK(file_equals(destination, valid.data, valid.size));
    CHECK(file_equals(backup, valid.data, valid.size));
    CHECK(strstr(diagnostics, "Rollback failed") != NULL);
    CHECK(strstr(diagnostics, "newly created file") != NULL);
    return 1;
}

static void run_test(const char *name, int (*test)(void))
{
    tests_run++;
    current_test = name;
    if (test())
    {
        tests_passed++;
        printf("PASS %s\n", name);
    }
}

int main(int argc, char **argv)
{
    const char *valid_path =
        argc > 1 ? argv[1] : "tests\\DefIconsSetting";
    const char *alternate_path =
        argc > 2 ? argv[2] :
        "tests\\fixtures\\68000\\deficons-125-flac-corrected.prefs";

    if (!read_file(valid_path, &valid) ||
        !read_file(alternate_path, &alternate))
    {
        fprintf(stderr, "Cannot load BACKUP and RESTORE fixtures\n");
        return 1;
    }

    run_test("BACKUP success, equality and source preservation",
             test_backup_success);
    run_test("BACKUP protects absent logical installed paths",
             test_backup_protected_logical_paths);
    run_test("BACKUP protects every logical ENV and ENVARC filename",
             test_backup_protected_logical_any_filename);
    run_test("BACKUP preserves existing protected preferences",
             test_backup_protected_existing_file);
    run_test("BACKUP protects physical ENV and ENVARC parents",
             test_backup_protected_physical_parents);
    run_test("BACKUP protects alternative assignment aliases",
             test_backup_protected_assignment_aliases);
    run_test("BACKUP protects shared ENV and ENVARC roots",
             test_backup_shared_protected_roots);
    run_test("BACKUP protects physical SYS archive preference",
             test_backup_protected_sys_alias);
    run_test("BACKUP permits unrelated recovery destinations",
             test_backup_unrelated_destinations);
    run_test("BACKUP permits ordinary output with missing protected roots",
             test_backup_missing_protected_parent);
    run_test("BACKUP refuses uninspectable protected parents",
             test_backup_uninspectable_protected_parent);
    run_test("BACKUP rejects existing destination",
             test_backup_existing);
    run_test("BACKUP rejects missing source",
             test_backup_missing_source);
    run_test("BACKUP rejects corrupted source",
             test_backup_corrupt_source);
    run_test("BACKUP rejects inaccessible destination",
             test_backup_inaccessible_destination);
    run_test("BACKUP rejects source destination alias",
             test_backup_alias);
    run_test("BACKUP cleans partial write",
             test_backup_partial_write);
    run_test("BACKUP handles failed staged verification",
             test_backup_failed_stage_verification);
    run_test("BACKUP handles failed final rename",
             test_backup_failed_rename);
    run_test("BACKUP handles failed final verification",
             test_backup_failed_final_verification);

    run_test("RESTORE over existing database",
             test_restore_existing);
    run_test("RESTORE to missing database",
             test_restore_missing);
    run_test("RESTORE over corrupted database",
             test_restore_corrupt);
    run_test("RESTORE over truncated database",
             test_restore_truncated);
    run_test("RESTORE repeats from immutable backup",
             test_restore_repeated);
    run_test("RESTORE rejects corrupted backup",
             test_restore_corrupt_backup);
    run_test("RESTORE rejects explicit alias",
             test_restore_explicit_alias);
    run_test("RESTORE rejects implicit alias",
             test_restore_implicit_alias);
    run_test("RESTORE cleans temporary files",
             test_restore_cleanup);

    run_test("RESTORE identical ENV and ENVARC originals",
             test_default_identical);
    run_test("RESTORE different ENV and ENVARC originals in order",
             test_default_different_and_order);
    run_test("RESTORE missing active database",
             test_default_missing_active);
    run_test("RESTORE missing persistent database",
             test_default_missing_persistent);
    run_test("RESTORE corrupted active database",
             test_default_corrupt_active);
    run_test("RESTORE corrupted persistent database",
             test_default_corrupt_persistent);
    run_test("RESTORE aliased active and persistent destinations",
             test_default_aliased_destinations);
    run_test("RESTORE explicit DATABASE affects only target",
             test_explicit_destination_only);
    run_test("RESTORE explicit ENV destination affects active only",
             test_explicit_active_destination);

    run_test("FAULT recovery copy creation",
             test_fault_recovery_create);
    run_test("FAULT recovery copy verification",
             test_fault_recovery_verify);
    run_test("FAULT staged replacement creation",
             test_fault_stage_create);
    run_test("FAULT staged replacement write",
             test_fault_stage_write);
    run_test("FAULT staged replacement verification",
             test_fault_stage_verify);
    run_test("FAULT destination replacement",
             test_fault_replace_original);
    run_test("FAULT final destination verification",
             test_fault_final_verify);
    run_test("FAULT ENV after successful ENVARC replacement",
             test_fault_env_after_envarc);
    run_test("ROLLBACK existing destination succeeds",
             test_rollback_existing_success);
    run_test("ROLLBACK new destination succeeds",
             test_rollback_new_success);
    run_test("ROLLBACK existing destination failure retains recovery",
             test_rollback_existing_failure);
    run_test("ROLLBACK new destination failure is not success",
             test_rollback_new_failure);

    free(valid.data);
    free(alternate.data);
    (void)remove_tree(TEST_ROOT);
    printf("%d of %d BACKUP and RESTORE filesystem tests passed\n",
           tests_passed, tests_run);
    return tests_passed == tests_run ? 0 : 1;
}
