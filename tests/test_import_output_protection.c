#include "deficons_import_amiga.h"
#include "host_dos_backend.h"

#include <dos/dos.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#define TEST_ROOT "test-output/import-output-protection-host"
#define TEST_PATH_MAX 2048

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

BPTR Output(void)
{
    return NULL;
}

LONG FPrintf(BPTR file, const char *format, ...)
{
    va_list arguments;
    int result;

    (void)file;
    va_start(arguments, format);
    result = vprintf(format, arguments);
    va_end(arguments);
    return (LONG)result;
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
    if (search == INVALID_HANDLE_VALUE)
    {
        return GetLastError() == ERROR_FILE_NOT_FOUND;
    }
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
    return RemoveDirectoryA(path) || GetLastError() == ERROR_FILE_NOT_FOUND;
}

static int file_exists(const char *path)
{
    DWORD attributes = GetFileAttributesA(path);
    return attributes != INVALID_FILE_ATTRIBUTES &&
           (attributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
}

static int file_equals(const char *left, const char *right)
{
    FILE *left_file = fopen(left, "rb");
    FILE *right_file = fopen(right, "rb");
    unsigned char left_buffer[512];
    unsigned char right_buffer[512];
    size_t left_count;
    size_t right_count;

    if (left_file == NULL || right_file == NULL)
    {
        if (left_file != NULL) fclose(left_file);
        if (right_file != NULL) fclose(right_file);
        return 0;
    }
    do
    {
        left_count = fread(left_buffer, 1, sizeof(left_buffer), left_file);
        right_count = fread(right_buffer, 1, sizeof(right_buffer), right_file);
        if (left_count != right_count ||
            memcmp(left_buffer, right_buffer, left_count) != 0)
        {
            fclose(left_file);
            fclose(right_file);
            return 0;
        }
    } while (left_count != 0);
    return fclose(left_file) == 0 && fclose(right_file) == 0;
}

static int write_text(const char *path, const char *text)
{
    FILE *file = fopen(path, "wb");
    size_t size = strlen(text);

    if (file == NULL)
    {
        return 0;
    }
    if (fwrite(text, 1, size, file) != size)
    {
        fclose(file);
        return 0;
    }
    return fclose(file) == 0;
}

static int file_equals_text(const char *path, const char *expected)
{
    char buffer[256];
    FILE *file = fopen(path, "rb");
    size_t size;
    size_t expected_size = strlen(expected);

    if (file == NULL || expected_size >= sizeof(buffer))
    {
        if (file != NULL)
        {
            fclose(file);
        }
        return 0;
    }
    size = fread(buffer, 1, sizeof(buffer), file);
    return fclose(file) == 0 &&
           size == expected_size &&
           memcmp(buffer, expected, expected_size) == 0;
}

static void reset_fixture(void)
{
    char env_path[TEST_PATH_MAX];
    char envarc_path[TEST_PATH_MAX];
    char sys_path[TEST_PATH_MAX];
    char archive_path[TEST_PATH_MAX];
    char user_path[TEST_PATH_MAX];

    (void)remove_tree(TEST_ROOT);
    if (!ensure_directory(TEST_ROOT))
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

static const char *database_path;
static const char *delete_database_path;
static const char *definition_path;

static int run_import(const char *output)
{
    return deficons_import_amiga_run(
        definition_path, database_path, output,
        DEFICONS_MERGE_LAST_CHILD, NULL, 0) ==
        DEFICONS_IMPORT_AMIGA_OK;
}

static int run_delete(const char *output)
{
    return deficons_delete_amiga_run(
        "flac", delete_database_path, output) ==
        DEFICONS_IMPORT_AMIGA_OK;
}

static int assert_refused(const char *output, const char *physical,
                          int import)
{
    CHECK((import ? run_import(output) : run_delete(output)) == 0);
    CHECK(!file_exists(physical));
    CHECK(host_dos_create_dir_count() == 0);
    CHECK(host_dos_live_lock_count() == 0);
    CHECK(strstr(diagnostics, "protected") != NULL);
    return 1;
}

static int test_import_delete_logical_protection(void)
{
    char destination[TEST_PATH_MAX];

    reset_fixture();
    join_path(TEST_ROOT, "ENV/new.prefs",
              destination, sizeof(destination));
    CHECK(assert_refused("eNv:new.prefs", destination, 1));

    reset_fixture();
    join_path(TEST_ROOT, "ENVARC/new.prefs",
              destination, sizeof(destination));
    CHECK(assert_refused("ENVARC:New.Prefs", destination, 0));
    return 1;
}

static int test_import_delete_physical_protection(void)
{
    char env_parent[TEST_PATH_MAX];
    char archive_parent[TEST_PATH_MAX];
    char destination[TEST_PATH_MAX];

    reset_fixture();
    join_path(TEST_ROOT, "ENV", env_parent, sizeof(env_parent));
    join_path(env_parent, "other.prefs", destination,
              sizeof(destination));
    CHECK(assert_refused(destination, destination, 1));

    reset_fixture();
    join_path(TEST_ROOT, "SYS/Prefs/Env-Archive",
              archive_parent, sizeof(archive_parent));
    join_path(archive_parent, "DEFICONS.PREFS",
              destination, sizeof(destination));
    CHECK(assert_refused(destination, destination, 0));
    return 1;
}

static int test_import_delete_assignment_aliases(void)
{
    char env_parent[TEST_PATH_MAX];
    char destination[TEST_PATH_MAX];

    reset_fixture();
    join_path(TEST_ROOT, "ENV", env_parent, sizeof(env_parent));
    CHECK(host_dos_add_assignment("ACTIVE-ALIAS", env_parent));
    join_path(env_parent, "alias.prefs", destination,
              sizeof(destination));
    CHECK(assert_refused("ACTIVE-ALIAS:alias.prefs",
                         destination, 1));

    reset_fixture();
    join_path(TEST_ROOT, "ENVARC", env_parent, sizeof(env_parent));
    CHECK(host_dos_add_assignment("PERSISTENT-ALIAS", env_parent));
    join_path(env_parent, "alias.prefs", destination,
              sizeof(destination));
    CHECK(assert_refused("PERSISTENT-ALIAS:alias.prefs",
                         destination, 0));
    return 1;
}

static int test_import_source_and_definition_aliases(void)
{
    reset_fixture();
    CHECK(!run_import(database_path));
    CHECK(strstr(diagnostics, "source database") != NULL);
    CHECK(host_dos_create_dir_count() == 0);

    reset_fixture();
    CHECK(!run_import(definition_path));
    CHECK(strstr(diagnostics, "INI definition") != NULL);
    CHECK(host_dos_create_dir_count() == 0);

    reset_fixture();
    CHECK(!run_delete(delete_database_path));
    CHECK(strstr(diagnostics, "source database") != NULL);
    CHECK(host_dos_create_dir_count() == 0);
    return 1;
}

static int test_import_delete_existing_outputs(void)
{
    char destination[TEST_PATH_MAX];

    reset_fixture();
    join_path(TEST_ROOT, "User/existing.prefs",
              destination, sizeof(destination));
    CHECK(write_text(destination, "keep"));
    CHECK(!run_import(destination));
    CHECK(strstr(diagnostics, "already exists") != NULL);
    CHECK(file_exists(destination));

    reset_fixture();
    join_path(TEST_ROOT, "User/existing.prefs",
              destination, sizeof(destination));
    CHECK(write_text(destination, "keep"));
    CHECK(!run_delete(destination));
    CHECK(strstr(diagnostics, "already exists") != NULL);
    CHECK(file_exists(destination));
    return 1;
}

static int test_import_delete_preserve_protected_file(void)
{
    static const char installed[] = "installed preferences";
    char destination[TEST_PATH_MAX];

    reset_fixture();
    join_path(TEST_ROOT, "ENV/deficons.prefs",
              destination, sizeof(destination));
    CHECK(write_text(destination, installed));
    CHECK(!run_import("ENV:deficons.prefs"));
    CHECK(file_equals_text(destination, installed));
    CHECK(strstr(diagnostics, "protected") != NULL);
    CHECK(host_dos_create_dir_count() == 0);

    reset_fixture();
    join_path(TEST_ROOT, "ENVARC/deficons.prefs",
              destination, sizeof(destination));
    CHECK(write_text(destination, installed));
    CHECK(!run_delete("ENVARC:deficons.prefs"));
    CHECK(file_equals_text(destination, installed));
    CHECK(strstr(diagnostics, "protected") != NULL);
    CHECK(host_dos_create_dir_count() == 0);
    return 1;
}

static int test_import_delete_unrelated_outputs(void)
{
    char destination[TEST_PATH_MAX];

    reset_fixture();
    join_path(TEST_ROOT, "User/DefIcons.prefs",
              destination, sizeof(destination));
    CHECK(run_import(destination));
    CHECK(file_exists(destination));

    reset_fixture();
    join_path(TEST_ROOT, "User/deleted.prefs",
              destination, sizeof(destination));
    CHECK(run_delete(destination));
    CHECK(file_exists(destination));
    CHECK(file_exists(database_path));
    CHECK(file_exists(delete_database_path));
    return 1;
}

static int test_import_delete_missing_protected_parent(void)
{
    char missing_env[TEST_PATH_MAX];
    char missing_envarc[TEST_PATH_MAX];
    char missing_sys[TEST_PATH_MAX];
    char destination[TEST_PATH_MAX];

    reset_fixture();
    join_path(TEST_ROOT, "MissingENV", missing_env,
              sizeof(missing_env));
    join_path(TEST_ROOT, "MissingENVARC", missing_envarc,
              sizeof(missing_envarc));
    join_path(TEST_ROOT, "MissingSYS", missing_sys,
              sizeof(missing_sys));
    host_dos_configure(missing_env, missing_envarc, missing_sys);
    join_path(TEST_ROOT, "User/import.prefs",
              destination, sizeof(destination));
    CHECK(run_import(destination));
    CHECK(file_exists(destination));

    reset_fixture();
    host_dos_configure(missing_env, missing_envarc, missing_sys);
    join_path(TEST_ROOT, "User/delete.prefs",
              destination, sizeof(destination));
    CHECK(run_delete(destination));
    CHECK(file_exists(destination));
    return 1;
}

static int test_import_uninspectable_protected_parent(void)
{
    char destination[TEST_PATH_MAX];
    int fault;

    reset_fixture();
    join_path(TEST_ROOT, "User/new.prefs",
              destination, sizeof(destination));
    fault = host_dos_add_fault(HOST_DOS_FAULT_LOCK, "ENVARC:", NULL,
                               1, 1, HOST_DOS_FAULT_FAIL);
    CHECK(fault >= 0);
    CHECK(!run_import(destination));
    CHECK(host_dos_fault_was_triggered(fault));
    CHECK(!file_exists(destination));
    CHECK(strstr(diagnostics, "protected directory") != NULL);
    CHECK(host_dos_create_dir_count() == 0);
    return 1;
}

static int test_direct_database_modes(void)
{
    char active[TEST_PATH_MAX];
    char persistent[TEST_PATH_MAX];

    reset_fixture();
    join_path(TEST_ROOT, "ENV/DefIcons.prefs", active,
              sizeof(active));
    join_path(TEST_ROOT, "ENVARC/DefIcons.prefs", persistent,
              sizeof(persistent));
    CHECK(CopyFileA(database_path, active, FALSE));
    CHECK(CopyFileA(database_path, persistent, FALSE));

    CHECK(deficons_import_amiga_run_mode(
              definition_path, "ENV:DefIcons.prefs", NULL,
              DEFICONS_DATABASE_EDIT_DRYRUN,
              DEFICONS_MERGE_LAST_CHILD, NULL, 0) ==
          DEFICONS_IMPORT_AMIGA_OK);
    CHECK(file_equals(active, database_path));
    CHECK(file_equals(persistent, database_path));

    CHECK(deficons_import_amiga_run_mode(
              definition_path, "ENV:DefIcons.prefs", NULL,
              DEFICONS_DATABASE_EDIT_APPLY,
              DEFICONS_MERGE_LAST_CHILD, NULL, 0) ==
          DEFICONS_IMPORT_AMIGA_OK);
    CHECK(!file_equals(active, database_path));
    CHECK(file_equals(persistent, database_path));
    CHECK(deficons_delete_amiga_run_mode(
              "flac", "ENV:DefIcons.prefs", NULL,
              DEFICONS_DATABASE_EDIT_SAVE, 0) ==
          DEFICONS_IMPORT_AMIGA_OK);
    CHECK(file_equals(active, database_path));
    CHECK(file_equals(persistent, database_path));
    return 1;
}

static int test_database_scope_requires_replace_and_modes(void)
{
    static const char database_scope_ini[] =
        "[DefIcons]\nVersion=1\nScope=Database\nTypeCount=1\n"
        "\n[Type]\nIndex=1\nName=dbroot\nParent=\n"
        "\n[Rules]\nRule1=END\n";
    char ini_path[TEST_PATH_MAX];
    char output_path[TEST_PATH_MAX];
    char active[TEST_PATH_MAX];
    char persistent[TEST_PATH_MAX];

    reset_fixture();
    join_path(TEST_ROOT, "User/database.ini", ini_path, sizeof(ini_path));
    CHECK(write_text(ini_path, database_scope_ini));
    join_path(TEST_ROOT, "ENV/DefIcons.prefs", active, sizeof(active));
    CHECK(CopyFileA(database_path, active, FALSE));
    CHECK(deficons_import_amiga_run_mode(
              ini_path, "ENV:DefIcons.prefs", NULL,
              DEFICONS_DATABASE_EDIT_DRYRUN,
              DEFICONS_MERGE_LAST_CHILD, NULL, 0) ==
          DEFICONS_IMPORT_AMIGA_ERROR);
    CHECK(strstr(diagnostics, "requires REPLACE") != NULL);

    reset_fixture();
    join_path(TEST_ROOT, "User/database.ini", ini_path, sizeof(ini_path));
    CHECK(write_text(ini_path, database_scope_ini));
    join_path(TEST_ROOT, "ENV/DefIcons.prefs", active, sizeof(active));
    CHECK(CopyFileA(database_path, active, FALSE));
    CHECK(deficons_import_amiga_run_mode(
              ini_path, "ENV:DefIcons.prefs", NULL,
              DEFICONS_DATABASE_EDIT_DRYRUN,
              DEFICONS_MERGE_FIRST_CHILD, NULL, 1) ==
          DEFICONS_IMPORT_AMIGA_ERROR);
    CHECK(strstr(diagnostics, "does not accept FIRST, LAST, BEFORE or AFTER") != NULL);

    reset_fixture();
    join_path(TEST_ROOT, "User/database.ini", ini_path, sizeof(ini_path));
    CHECK(write_text(ini_path, database_scope_ini));
    join_path(TEST_ROOT, "ENV/DefIcons.prefs", active, sizeof(active));
    join_path(TEST_ROOT, "ENVARC/DefIcons.prefs", persistent,
              sizeof(persistent));
    CHECK(CopyFileA(database_path, active, FALSE));
    CHECK(CopyFileA(database_path, persistent, FALSE));
    CHECK(deficons_import_amiga_run_mode(
              ini_path, "ENV:DefIcons.prefs", NULL,
              DEFICONS_DATABASE_EDIT_DRYRUN,
              DEFICONS_MERGE_LAST_CHILD, NULL, 1) ==
          DEFICONS_IMPORT_AMIGA_OK);
    CHECK(file_equals(active, database_path));
    CHECK(file_equals(persistent, database_path));

    CHECK(deficons_import_amiga_run_mode(
              ini_path, "ENV:DefIcons.prefs", NULL,
              DEFICONS_DATABASE_EDIT_APPLY,
              DEFICONS_MERGE_LAST_CHILD, NULL, 1) ==
          DEFICONS_IMPORT_AMIGA_OK);
    CHECK(!file_equals(active, database_path));
    CHECK(file_equals(persistent, database_path));

    CHECK(deficons_import_amiga_run_mode(
              ini_path, "ENV:DefIcons.prefs", NULL,
              DEFICONS_DATABASE_EDIT_SAVE,
              DEFICONS_MERGE_LAST_CHILD, NULL, 1) ==
          DEFICONS_IMPORT_AMIGA_OK);
    CHECK(file_equals(active, persistent));
    CHECK(!file_equals(active, database_path));

    reset_fixture();
    join_path(TEST_ROOT, "User/database.ini", ini_path, sizeof(ini_path));
    CHECK(write_text(ini_path, database_scope_ini));
    join_path(TEST_ROOT, "User/database-output.prefs",
              output_path, sizeof(output_path));
    CHECK(CopyFileA(database_path, active, FALSE));
    CHECK(deficons_import_amiga_run_mode(
              ini_path, "ENV:DefIcons.prefs", output_path,
              DEFICONS_DATABASE_EDIT_OFFLINE,
              DEFICONS_MERGE_LAST_CHILD, NULL, 1) ==
          DEFICONS_IMPORT_AMIGA_OK);
    CHECK(file_exists(output_path));
    return 1;
}

static int test_direct_apply_rolls_back(void)
{
    char active[TEST_PATH_MAX];
    int fault;

    reset_fixture();
    join_path(TEST_ROOT, "ENV/DefIcons.prefs", active,
              sizeof(active));
    CHECK(CopyFileA(database_path, active, FALSE));
    fault = host_dos_add_fault(
        HOST_DOS_FAULT_WRITE, "ENV:deficons.prefs", NULL,
        0, 1, HOST_DOS_FAULT_FAIL);
    CHECK(fault >= 0);
    CHECK(deficons_import_amiga_run_mode(
              definition_path, "ENV:DefIcons.prefs", NULL,
              DEFICONS_DATABASE_EDIT_APPLY,
              DEFICONS_MERGE_LAST_CHILD, NULL, 0) ==
          DEFICONS_IMPORT_AMIGA_ERROR);
    CHECK(host_dos_fault_was_triggered(fault));
    CHECK(file_equals(active, database_path));
    CHECK(strstr(diagnostics, "Original restored") != NULL);
    return 1;
}

static int test_direct_cleanup_warning(void)
{
    char active[TEST_PATH_MAX];
    int fault;
    int retry;

    reset_fixture();
    join_path(TEST_ROOT, "ENV/DefIcons.prefs", active,
              sizeof(active));
    CHECK(CopyFileA(database_path, active, FALSE));
    fault = -1;
    for (retry = 0; retry < 5; retry++)
    {
        fault = host_dos_add_fault(
            HOST_DOS_FAULT_DELETE, "stage.prefs", NULL,
            0, 1, HOST_DOS_FAULT_FAIL);
        CHECK(fault >= 0);
    }
    CHECK(deficons_import_amiga_run_mode(
              definition_path, "ENV:DefIcons.prefs", NULL,
              DEFICONS_DATABASE_EDIT_APPLY,
              DEFICONS_MERGE_LAST_CHILD, NULL, 0) ==
          DEFICONS_IMPORT_AMIGA_WARNING);
    CHECK(host_dos_fault_was_triggered(fault));
    CHECK(!file_equals(active, database_path));
    CHECK(strstr(diagnostics, "Cannot remove") != NULL);
    return 1;
}

static int test_identical_active_persistent_paths(void)
{
    char shared_root[TEST_PATH_MAX];
    char sys_root[TEST_PATH_MAX];
    char shared[TEST_PATH_MAX];

    reset_fixture();
    join_path(TEST_ROOT, "ENV", shared_root, sizeof(shared_root));
    join_path(TEST_ROOT, "SYS", sys_root, sizeof(sys_root));
    join_path(shared_root, "DefIcons.prefs", shared, sizeof(shared));
    CHECK(CopyFileA(database_path, shared, FALSE));
    host_dos_configure(shared_root, shared_root, sys_root);

    CHECK(deficons_move_amiga_run_mode(
              "wav", NULL, "ENV:DefIcons.prefs", NULL,
              DEFICONS_DATABASE_EDIT_APPLY,
              DEFICONS_MERGE_FIRST_CHILD, NULL) ==
          DEFICONS_IMPORT_AMIGA_ERROR);
    CHECK(file_equals(shared, database_path));
    CHECK(strstr(diagnostics, "same physical database") != NULL);
    CHECK(deficons_move_amiga_run_mode(
              "wav", NULL, "ENV:DefIcons.prefs", NULL,
              DEFICONS_DATABASE_EDIT_SAVE,
              DEFICONS_MERGE_FIRST_CHILD, NULL) ==
          DEFICONS_IMPORT_AMIGA_OK);
    CHECK(!file_equals(shared, database_path));
    host_dos_reset_activity();
    CHECK(deficons_move_amiga_run_mode(
              "wav", NULL, "ENV:DefIcons.prefs", NULL,
              DEFICONS_DATABASE_EDIT_SAVE,
              DEFICONS_MERGE_FIRST_CHILD, NULL) ==
          DEFICONS_IMPORT_AMIGA_OK);
    CHECK(host_dos_create_dir_count() == 0);
    CHECK(!file_equals(shared, database_path));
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
    database_path =
        argc > 1 ? argv[1] : "tests\\DefIconsSetting";
    definition_path =
        argc > 2 ? argv[2] : "tests\\fixtures\\flac.ini";
    delete_database_path =
        argc > 3 ? argv[3] :
        "tests\\fixtures\\68000\\deficons-125-flac-corrected.prefs";

    run_test("IMPORT and DELETE protect logical installed paths",
             test_import_delete_logical_protection);
    run_test("IMPORT and DELETE protect physical installed paths",
             test_import_delete_physical_protection);
    run_test("IMPORT and DELETE protect assignment aliases",
             test_import_delete_assignment_aliases);
    run_test("IMPORT and DELETE protect source and definition aliases",
             test_import_source_and_definition_aliases);
    run_test("IMPORT and DELETE refuse existing outputs",
             test_import_delete_existing_outputs);
    run_test("IMPORT and DELETE preserve protected files",
             test_import_delete_preserve_protected_file);
    run_test("IMPORT and DELETE permit unrelated outputs",
             test_import_delete_unrelated_outputs);
    run_test("IMPORT and DELETE tolerate missing protected roots",
             test_import_delete_missing_protected_parent);
    run_test("IMPORT refuses uninspectable protected roots",
             test_import_uninspectable_protected_parent);
    run_test("IMPORT and DELETE support direct database modes",
             test_direct_database_modes);
    run_test("Scope=Database import requires REPLACE and supports all modes",
             test_database_scope_requires_replace_and_modes);
    run_test("direct APPLY rolls back failed replacement",
             test_direct_apply_rolls_back);
    run_test("direct commit reports cleanup failure as warning",
             test_direct_cleanup_warning);
    run_test("identical active and persistent paths are safe",
             test_identical_active_persistent_paths);

    (void)remove_tree(TEST_ROOT);
    printf("%d of %d IMPORT and DELETE output-protection tests passed\n",
           tests_passed, tests_run);
    return tests_passed == tests_run ? 0 : 1;
}
