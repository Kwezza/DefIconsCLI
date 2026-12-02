#include "deficons_backup_amiga.h"

#include <dos/dos.h>
#include <proto/dos.h>
#include "native_dos_faults.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TEST_ROOT "RAM:DefIconsBackupNative-20261125B"
#define PATH_MAX 512

static const char *valid_path;
static const char *alternate_path;
static int tests_run;
static int tests_passed;

int deficons_diagnostic_printf(const char *format, ...)
{
    va_list arguments;
    int result;

    va_start(arguments, format);
    result = vfprintf(stderr, format, arguments);
    va_end(arguments);
    return result;
}

int deficons_diagnostic_dos_error(long error_code)
{
    return fprintf(stderr, "  DOS error: %ld.\n", error_code);
}

static void join_path(const char *parent, const char *name,
                      char *path, size_t path_size)
{
    size_t parent_length = strlen(parent);

    (void)snprintf(path, path_size, "%s%s%s",
                   parent,
                   parent_length != 0 &&
                       parent[parent_length - 1] != ':' &&
                       parent[parent_length - 1] != '/'
                       ? "/" : "",
                   name);
}

static int copy_file(const char *source, const char *destination)
{
    unsigned char buffer[512];
    BPTR input = Open((STRPTR)source, MODE_OLDFILE);
    BPTR output;
    LONG count;

    if (input == 0)
    {
        return 0;
    }
    output = Open((STRPTR)destination, MODE_NEWFILE);
    if (output == 0)
    {
        Close(input);
        return 0;
    }
    while ((count = Read(input, buffer, sizeof(buffer))) > 0)
    {
        if (Write(output, buffer, count) != count)
        {
            Close(output);
            Close(input);
            return 0;
        }
    }
    if (count < 0 || !Flush(output))
    {
        Close(output);
        Close(input);
        return 0;
    }
    return Close(output) && Close(input);
}

static int files_equal(const char *left, const char *right)
{
    unsigned char left_buffer[512];
    unsigned char right_buffer[512];
    BPTR left_file = Open((STRPTR)left, MODE_OLDFILE);
    BPTR right_file;
    LONG left_count;
    LONG right_count;
    int equal = 1;

    if (left_file == 0)
    {
        return 0;
    }
    right_file = Open((STRPTR)right, MODE_OLDFILE);
    if (right_file == 0)
    {
        Close(left_file);
        return 0;
    }
    do
    {
        left_count = Read(left_file, left_buffer, sizeof(left_buffer));
        right_count = Read(right_file, right_buffer,
                           sizeof(right_buffer));
        if (left_count < 0 || right_count < 0 ||
            left_count != right_count ||
            (left_count > 0 &&
             memcmp(left_buffer, right_buffer, (size_t)left_count) != 0))
        {
            equal = 0;
            break;
        }
    }
    while (left_count > 0);
    Close(right_file);
    Close(left_file);
    return equal;
}

static int file_exists(const char *path)
{
    BPTR lock = Lock((STRPTR)path, ACCESS_READ);
    if (lock != 0)
    {
        UnLock(lock);
        return 1;
    }
    return 0;
}

static void clean_tree(void)
{
    (void)DeleteFile((STRPTR)TEST_ROOT "/User/held.prefs");
    (void)DeleteFile((STRPTR)TEST_ROOT "/User/recovery.prefs");
    (void)DeleteFile((STRPTR)TEST_ROOT "/User/stage.prefs");
    (void)DeleteFile((STRPTR)TEST_ROOT "/User/destination.prefs");
    (void)DeleteFile((STRPTR)TEST_ROOT "/User/backup.prefs");
    (void)DeleteFile((STRPTR)TEST_ROOT "/ENV/deficons.prefs");
    (void)DeleteFile((STRPTR)TEST_ROOT "/ENVARC/deficons.prefs");
    (void)DeleteFile((STRPTR)TEST_ROOT "/SYS/Prefs/Env-Archive");
    (void)DeleteFile((STRPTR)TEST_ROOT "/SYS/Prefs");
    (void)DeleteFile((STRPTR)TEST_ROOT "/SYS");
    (void)DeleteFile((STRPTR)TEST_ROOT "/User");
    (void)DeleteFile((STRPTR)TEST_ROOT "/ENV");
    (void)DeleteFile((STRPTR)TEST_ROOT "/ENVARC");
    (void)DeleteFile((STRPTR)TEST_ROOT);
}

static int prepare_fixture(void)
{
    BPTR lock;
    char path[PATH_MAX];

    native_dos_fault_reset();
    clean_tree();
    lock = CreateDir((STRPTR)TEST_ROOT);
    if (lock == 0)
    {
        return 0;
    }
    UnLock(lock);
    join_path(TEST_ROOT, "User", path, sizeof(path));
    lock = CreateDir((STRPTR)path);
    if (lock == 0)
    {
        return 0;
    }
    UnLock(lock);
    join_path(TEST_ROOT, "ENV", path, sizeof(path));
    lock = CreateDir((STRPTR)path);
    if (lock == 0)
    {
        return 0;
    }
    UnLock(lock);
    join_path(TEST_ROOT, "ENVARC", path, sizeof(path));
    lock = CreateDir((STRPTR)path);
    if (lock == 0)
    {
        return 0;
    }
    UnLock(lock);
    join_path(TEST_ROOT, "SYS", path, sizeof(path));
    lock = CreateDir((STRPTR)path);
    if (lock == 0)
    {
        return 0;
    }
    UnLock(lock);
    join_path(path, "Prefs", path, sizeof(path));
    lock = CreateDir((STRPTR)path);
    if (lock == 0)
    {
        return 0;
    }
    UnLock(lock);
    join_path(path, "Env-Archive", path, sizeof(path));
    lock = CreateDir((STRPTR)path);
    if (lock == 0)
    {
        return 0;
    }
    UnLock(lock);
    join_path(TEST_ROOT, "User/backup.prefs", path, sizeof(path));
    return copy_file(valid_path, path);
}

static int run_fault_test(const char *name, NativeDosFaultOperation operation,
                          const char *source, const char *destination,
                          size_t occurrence, int destination_exists,
                          int implicit)
{
    char backup[PATH_MAX];
    char target[PATH_MAX];
    char active[PATH_MAX];
    char persistent[PATH_MAX];
    int fault;

    tests_run++;
    if (!prepare_fixture())
    {
        fprintf(stderr, "FAIL %s: fixture setup\n", name);
        return 0;
    }
    join_path(TEST_ROOT, "User/backup.prefs", backup, sizeof(backup));
    join_path(TEST_ROOT, "User/destination.prefs", target,
              sizeof(target));
    join_path(TEST_ROOT, "ENV/deficons.prefs", active, sizeof(active));
    join_path(TEST_ROOT, "ENVARC/deficons.prefs", persistent,
              sizeof(persistent));
    if (destination_exists &&
        (implicit
             ? !copy_file(valid_path, active) ||
                   !copy_file(alternate_path, persistent)
             : !copy_file(alternate_path, target)))
    {
        fprintf(stderr, "FAIL %s: destination setup\n", name);
        return 0;
    }
    fault = native_dos_fault_add(operation, source, destination,
                                 occurrence);
    if (fault < 0)
    {
        fprintf(stderr, "FAIL %s: fault registration\n", name);
        return 0;
    }
    if (deficons_restore_run(backup,
                             implicit ? NULL : target) !=
        DEFICONS_BACKUP_ERROR ||
        !native_dos_fault_triggered(fault))
    {
        fprintf(stderr, "FAIL %s: expected injected failure\n", name);
        return 0;
    }
    if (!files_equal(backup, valid_path) ||
        (destination_exists &&
         (implicit
               ? !files_equal(active, valid_path) ||
                    !files_equal(persistent, alternate_path)
              : !files_equal(target, alternate_path))) ||
        (!destination_exists && file_exists(target)))
    {
        fprintf(stderr, "FAIL %s: rollback state\n", name);
        return 0;
    }
    printf("PASS %s\n", name);
    tests_passed++;
    return 1;
}

static int run_failure_retention_test(void)
{
    const char *name = "rollback failure retains recovery";
    char backup[PATH_MAX];
    char target[PATH_MAX];
    int verify_fault;
    int rollback_fault;

    tests_run++;
    if (!prepare_fixture())
    {
        fprintf(stderr, "FAIL %s: fixture setup\n", name);
        return 0;
    }
    join_path(TEST_ROOT, "User/backup.prefs", backup, sizeof(backup));
    join_path(TEST_ROOT, "User/destination.prefs", target,
              sizeof(target));
    if (!copy_file(alternate_path, target))
    {
        fprintf(stderr, "FAIL %s: destination setup\n", name);
        return 0;
    }
    verify_fault = native_dos_fault_add(
        NATIVE_DOS_FAULT_OPEN, target, NULL, 3);
    rollback_fault = native_dos_fault_add(
        NATIVE_DOS_FAULT_RENAME, "held.prefs", target, 1);
    if (deficons_restore_run(backup, target) != DEFICONS_BACKUP_ERROR ||
        !native_dos_fault_triggered(verify_fault) ||
        !native_dos_fault_triggered(rollback_fault) ||
        file_exists(target))
    {
        fprintf(stderr, "FAIL %s: expected retained recovery state\n",
                name);
        return 0;
    }
    if (!files_equal(backup, valid_path))
    {
        fprintf(stderr, "FAIL %s: backup changed\n", name);
        return 0;
    }
    printf("PASS %s\n", name);
    tests_passed++;
    return 1;
}

int main(int argc, char **argv)
{
    if (argc != 3)
    {
        fprintf(stderr, "Usage: %s VALID.prefs ALTERNATE.prefs\n",
                argv[0]);
        return 1;
    }
    valid_path = argv[1];
    alternate_path = argv[2];
    if (!file_exists(valid_path) || !file_exists(alternate_path))
    {
        fprintf(stderr, "Native BACKUP/RESTORE fixtures are missing\n");
        return 1;
    }

    run_fault_test("failure preserving original",
                   NATIVE_DOS_FAULT_OPEN, "recovery.prefs", NULL,
                   1, 1, 0);
    run_fault_test("failure creating replacement stage",
                   NATIVE_DOS_FAULT_OPEN, "stage.prefs", NULL,
                   1, 1, 0);
    run_fault_test("failure verifying replacement stage",
                   NATIVE_DOS_FAULT_READ, "stage.prefs", NULL,
                   1, 1, 0);
    run_fault_test("failure replacing destination",
                   NATIVE_DOS_FAULT_RENAME, "stage.prefs",
                   "destination.prefs", 1, 1, 0);
    run_fault_test("failure verifying committed destination",
                   NATIVE_DOS_FAULT_OPEN, "destination.prefs", NULL,
                   3, 1, 0);
    run_fault_test("rollback newly-created destination",
                   NATIVE_DOS_FAULT_OPEN, "destination.prefs", NULL,
                   1, 0, 0);
    run_fault_test("failure updating ENV after ENVARC",
                   NATIVE_DOS_FAULT_RENAME, "stage.prefs",
                   "ENV/deficons.prefs", 1, 1, 1);
    run_failure_retention_test();

    clean_tree();
    printf("%d of %d native rollback tests passed\n",
           tests_passed, tests_run);
    return tests_passed == tests_run ? 0 : 1;
}
