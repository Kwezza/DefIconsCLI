#include "icon_clone_amiga.h"
#include "icon_resolver_amiga.h"

#include <dos/dos.h>
#include <proto/dos.h>
#include <proto/icon.h>
#include <stdio.h>
#include <string.h>
#include <workbench/icon.h>

static int failures;

static const char *transaction_name(IconMutationTransactionState state)
{
    switch (state)
    {
        case ICON_MUTATION_TRANSACTION_SUCCESS:
            return "SUCCESS";
        case ICON_MUTATION_TRANSACTION_COMMITTED_WITH_CLEANUP_ERROR:
            return "COMMITTED_WITH_CLEANUP_ERROR";
        case ICON_MUTATION_TRANSACTION_FAILED_WITHOUT_CHANGE:
            return "FAILED_WITHOUT_CHANGE";
        case ICON_MUTATION_TRANSACTION_FAILED_ROLLED_BACK:
            return "FAILED_ROLLED_BACK";
        case ICON_MUTATION_TRANSACTION_FAILED_ROLLBACK:
            return "FAILED_ROLLBACK";
        case ICON_MUTATION_TRANSACTION_DESTINATION_UNVERIFIED:
            return "DESTINATION_UNVERIFIED";
        default:
            return "OTHER";
    }
}

static int expect(int condition, const char *label)
{
    printf("%s %s\n", condition ? "PASS" : "FAIL", label);
    if (!condition)
    {
        failures++;
    }
    return condition;
}

static int make_directory(const char *path)
{
    BPTR lock = CreateDir((STRPTR)path);

    if (lock == 0)
    {
        return IoErr() == ERROR_OBJECT_EXISTS;
    }
    UnLock(lock);
    return 1;
}

static int write_icon(const char *source, const char *destination)
{
    char source_base[DEFICONS_ICON_PATH_MAX];
    char destination_base[DEFICONS_ICON_PATH_MAX];
    size_t source_size = strlen(source);
    size_t destination_size = strlen(destination);
    struct DiskObject *object;
    struct TagItem tags[] = {
        { ICONPUTA_PreserveOldIconImages, TRUE },
        { TAG_DONE, 0 }
    };
    int success;

    if (source_size <= 5 || destination_size <= 5)
    {
        return 0;
    }
    strcpy(source_base, source);
    strcpy(destination_base, destination);
    source_base[source_size - 5] = '\0';
    destination_base[destination_size - 5] = '\0';
    object = GetDiskObject((STRPTR)source_base);
    if (object == NULL)
    {
        return 0;
    }
    success = PutIconTagList((STRPTR)destination_base, object, tags);
    FreeDiskObject(object);
    return success;
}

static int icon_exists(const char *path)
{
    BPTR lock = Lock((STRPTR)path, ACCESS_READ);
    long error;

    if (lock != 0)
    {
        UnLock(lock);
        return 1;
    }
    error = (long)IoErr();
    return error != ERROR_OBJECT_NOT_FOUND && error != ERROR_DIR_NOT_FOUND;
}

static void remove_icon(const char *path)
{
    if (icon_exists(path))
    {
        DeleteFile((STRPTR)path);
    }
}

static int run_delete_case(
    const char *label,
    const char *source,
    const char *root,
    IconCloneAmigaFault fault,
    int target_existed,
    IconMutationInstallStatus expected_status,
    IconMutationTransactionState expected_state,
    int expected_destination_present)
{
    char destination[DEFICONS_ICON_PATH_MAX];
    char backup[DEFICONS_ICON_PATH_MAX];
    IconMutationTransaction transaction;
    IconMutationInstallStatus status;
    int result;

    sprintf(destination, "%s/def_delete.info", root);
    remove_icon(destination);
    if (target_existed && !write_icon(source, destination))
    {
        return expect(0, label);
    }
    if (fault != ICON_CLONE_AMIGA_FAULT_NONE)
    {
        icon_clone_amiga_test_set_fault(
            fault, 1, ERROR_WRITE_PROTECTED);
    }
    status = icon_clone_amiga_mutation_file_ops()->delete_icon_detailed(
        destination, backup, sizeof(backup), &transaction, NULL);
    printf("DELETE=%s STATE=%s STATUS=%d PRIMARY=%ld ROLLBACK=%ld "
           "CLEANUP=%ld RECOVERY=%s HELD=%s TRIGGERED=%d\n",
           label, transaction_name(transaction.state), (int)status,
           transaction.primary_error, transaction.rollback_error,
           transaction.cleanup_error, transaction.recovery_path,
           transaction.held_original_path,
           icon_clone_amiga_test_fault_triggered());
    result = status == expected_status &&
             transaction.state == expected_state &&
             icon_exists(destination) == expected_destination_present &&
             (fault == ICON_CLONE_AMIGA_FAULT_NONE ||
              icon_clone_amiga_test_fault_triggered());
    if (expected_state == ICON_MUTATION_TRANSACTION_FAILED_ROLLBACK)
    {
        result = result && transaction.recovery_path[0] != '\0' &&
                 transaction.held_original_path[0] != '\0' &&
                 icon_exists(transaction.held_original_path);
    }
    icon_clone_amiga_test_clear_fault();
    return expect(result, label);
}

static int run_active_case(
    const char *label,
    const char *source,
    const char *root,
    IconCloneAmigaFault fault,
    int target_existed,
    IconMutationTransactionState expected_state)
{
    char destination[DEFICONS_ICON_PATH_MAX];
    char backup[DEFICONS_ICON_PATH_MAX];
    IconMutationTransaction transaction;
    IconMutationInstallStatus status;
    int exists_before;
    int result;

    sprintf(destination, "%s/def_probe.info", root);
    remove_icon(destination);
    if (target_existed && !write_icon(source, destination))
    {
        expect(0, label);
        return 0;
    }
    exists_before = icon_exists(destination);
    icon_clone_amiga_test_set_fault(fault, 1, ERROR_WRITE_PROTECTED);
    status = icon_clone_amiga_install_active_icon_detailed(
        source, destination, 0, NULL, target_existed, backup,
        sizeof(backup), &transaction, NULL);
    printf("CASE=%s STATE=%s PRIMARY=%ld ROLLBACK=%ld CLEANUP=%ld "
           "RECOVERY=%s TRIGGERED=%d\n",
           label, transaction_name(transaction.state),
           transaction.primary_error, transaction.rollback_error,
           transaction.cleanup_error, transaction.recovery_path,
           icon_clone_amiga_test_fault_triggered());
    result = status == ICON_MUTATION_INSTALL_FAILED &&
             icon_clone_amiga_test_fault_triggered() &&
             transaction.state == expected_state &&
             icon_exists(destination) == (expected_state ==
                 ICON_MUTATION_TRANSACTION_FAILED_ROLLBACK ? 1 :
                 target_existed);
    icon_clone_amiga_test_clear_fault();
    if (expected_state == ICON_MUTATION_TRANSACTION_FAILED_ROLLBACK &&
        target_existed)
    {
        result = result && transaction.recovery_path[0] != '\0';
    }
    else if (target_existed)
    {
        result = result && transaction.rollback_error == 0;
    }
    result = result && exists_before == target_existed;
    return expect(result, label);
}

static void run_direct_tests(const char *source, const char *root)
{
    /* Each case executes staging, the active replacement and real rollback. */
    run_active_case("D02 active post-write failure leaves verified original",
                    source, root,
                    ICON_CLONE_AMIGA_FAULT_ACTIVE_AFTER_WRITE, 1,
                    ICON_MUTATION_TRANSACTION_FAILED_WITHOUT_CHANGE);
    run_active_case("D03 corrupt active write restores original",
                    source, root,
                    ICON_CLONE_AMIGA_FAULT_ACTIVE_CORRUPT_WRITE, 1,
                    ICON_MUTATION_TRANSACTION_FAILED_ROLLED_BACK);
    run_active_case("D04 write success verification failure restores original",
                    source, root,
                    ICON_CLONE_AMIGA_FAULT_ACTIVE_VERIFY, 1,
                    ICON_MUTATION_TRANSACTION_FAILED_ROLLED_BACK);
    run_active_case("D06 failed restoration retains recovery",
                    source, root,
                    ICON_CLONE_AMIGA_FAULT_RESTORE_WRITE, 1,
                    ICON_MUTATION_TRANSACTION_FAILED_ROLLBACK);
    run_active_case("D07 recovery succeeds but cleanup fails",
                    source, root,
                    ICON_CLONE_AMIGA_FAULT_RECOVERY_CLEANUP, 1,
                    ICON_MUTATION_TRANSACTION_FAILED_ROLLED_BACK);
    run_active_case("D08 absent destination write fails before creation",
                    source, root,
                    ICON_CLONE_AMIGA_FAULT_ACTIVE_BEFORE_WRITE, 0,
                    ICON_MUTATION_TRANSACTION_FAILED_WITHOUT_CHANGE);
    run_active_case("D09 absent destination corrupt partial is removed",
                    source, root,
                    ICON_CLONE_AMIGA_FAULT_ACTIVE_CORRUPT_WRITE, 0,
                    ICON_MUTATION_TRANSACTION_FAILED_ROLLED_BACK);
    run_active_case("R01 absent write creates nothing",
                    source, root,
                    ICON_CLONE_AMIGA_FAULT_ACTIVE_BEFORE_WRITE, 0,
                    ICON_MUTATION_TRANSACTION_FAILED_WITHOUT_CHANGE);
    run_active_case("R02 absent partial destination is removed",
                    source, root,
                    ICON_CLONE_AMIGA_FAULT_ACTIVE_CORRUPT_WRITE, 0,
                    ICON_MUTATION_TRANSACTION_FAILED_ROLLED_BACK);
    run_active_case("R04 failed delete leaves partial destination",
                    source, root,
                    ICON_CLONE_AMIGA_FAULT_RESTORE_DELETE, 0,
                    ICON_MUTATION_TRANSACTION_FAILED_ROLLBACK);
    run_active_case("R05-R07 failed lock is not proof of absence",
                    source, root,
                    ICON_CLONE_AMIGA_FAULT_RESTORE_LOCK, 0,
                    ICON_MUTATION_TRANSACTION_FAILED_ROLLBACK);
    run_delete_case("D21 delete recovery backup failure preserves original",
                    source, root,
                    ICON_CLONE_AMIGA_FAULT_DELETE_BACKUP, 1,
                    ICON_MUTATION_INSTALL_FAILED,
                    ICON_MUTATION_TRANSACTION_FAILED_WITHOUT_CHANGE, 1);
    run_delete_case("D22 delete rename failure preserves original",
                    source, root,
                    ICON_CLONE_AMIGA_FAULT_DELETE_RENAME, 1,
                    ICON_MUTATION_INSTALL_FAILED,
                    ICON_MUTATION_TRANSACTION_FAILED_WITHOUT_CHANGE, 1);
    run_delete_case("D23 delete verification failure rolls back original",
                    source, root,
                    ICON_CLONE_AMIGA_FAULT_DELETE_VERIFY, 1,
                    ICON_MUTATION_INSTALL_FAILED,
                    ICON_MUTATION_TRANSACTION_FAILED_ROLLED_BACK, 1);
    run_delete_case("D24 failed deletion rollback retains held recovery",
                    source, root,
                    ICON_CLONE_AMIGA_FAULT_DELETE_ROLLBACK, 1,
                    ICON_MUTATION_INSTALL_FAILED,
                    ICON_MUTATION_TRANSACTION_FAILED_ROLLBACK, 0);
    run_delete_case("D25 held-original cleanup failure remains committed",
                    source, root,
                    ICON_CLONE_AMIGA_FAULT_DELETE_HELD_CLEANUP, 1,
                    ICON_MUTATION_INSTALL_SUCCESS,
                    ICON_MUTATION_TRANSACTION_COMMITTED_WITH_CLEANUP_ERROR, 0);
    run_delete_case("D26 transaction cleanup failure remains committed",
                    source, root,
                    ICON_CLONE_AMIGA_FAULT_DELETE_DIRECTORY_CLEANUP, 1,
                    ICON_MUTATION_INSTALL_SUCCESS,
                    ICON_MUTATION_TRANSACTION_COMMITTED_WITH_CLEANUP_ERROR, 0);
    run_delete_case("D27 absent delete is a verified no-op",
                    source, root,
                    ICON_CLONE_AMIGA_FAULT_NONE, 0,
                    ICON_MUTATION_INSTALL_SUCCESS,
                    ICON_MUTATION_TRANSACTION_SUCCESS, 0);
}

static int run_collision_case(const char *label, const char *source,
                              const char *root,
                              unsigned long collisions)
{
    char destination[DEFICONS_ICON_PATH_MAX];
    char backup[DEFICONS_ICON_PATH_MAX];
    IconMutationTransaction transaction;
    IconMutationInstallStatus status;
    int expected_success = collisions < 32;

    sprintf(destination, "%s/def_%lu.info", root, collisions);
    remove_icon(destination);
    if (collisions != 0)
    {
        icon_clone_amiga_test_set_fault(
            ICON_CLONE_AMIGA_FAULT_TEMP_COLLISIONS,
            collisions, ERROR_OBJECT_EXISTS);
    }
    else
    {
        icon_clone_amiga_test_clear_fault();
    }
    status = icon_clone_amiga_install_active_icon_detailed(
        source, destination, 0, NULL, 0, backup,
        sizeof(backup), &transaction, NULL);
    printf("CASE=%s COLLISIONS=%lu STATUS=%d STATE=%s ERROR=%ld TRIGGERED=%d\n",
           label, collisions, (int)status,
           transaction_name(transaction.state), transaction.primary_error,
           icon_clone_amiga_test_fault_triggered());
    icon_clone_amiga_test_clear_fault();
    return expect(
        (expected_success && status == ICON_MUTATION_INSTALL_SUCCESS &&
         transaction.primary_error == 0) ||
        (!expected_success && status == ICON_MUTATION_INSTALL_FAILED &&
         transaction.primary_error == ERROR_OBJECT_EXISTS),
        label);
}

int main(int argc, char **argv)
{
    if (argc != 3)
    {
        fprintf(stderr, "Usage: TestIconTransactionFaults source.info root\n");
        return RETURN_ERROR;
    }
    if (!icon_resolver_open_library())
    {
        return RETURN_ERROR;
    }
    if (!make_directory(argv[2]))
    {
        return RETURN_ERROR;
    }
    run_direct_tests(argv[1], argv[2]);
    run_collision_case("T01 no collision", argv[1], argv[2], 0);
    run_collision_case("T02 one collision", argv[1], argv[2], 1);
    run_collision_case("T03 repeated collisions then success",
                       argv[1], argv[2], 4);
    run_collision_case("T04 retry exhaustion",
                       argv[1], argv[2], 32);
    {
        char destination[DEFICONS_ICON_PATH_MAX];
        char backup[DEFICONS_ICON_PATH_MAX];
        IconMutationTransaction transaction;
        IconMutationInstallStatus status;

        sprintf(destination, "%s/def_terminal.info", argv[2]);
        icon_clone_amiga_test_set_fault(
            ICON_CLONE_AMIGA_FAULT_TEMP_TERMINAL, 1,
            ERROR_WRITE_PROTECTED);
        status = icon_clone_amiga_install_active_icon_detailed(
            argv[1], destination, 0, NULL, 0, backup,
            sizeof(backup), &transaction, NULL);
        icon_clone_amiga_test_clear_fault();
        expect(status == ICON_MUTATION_INSTALL_FAILED &&
               transaction.primary_error == ERROR_WRITE_PROTECTED,
               "T05-S18 collision followed by terminal unwritable error");
    }
    icon_resolver_close_library();
    return failures == 0 ? RETURN_OK : RETURN_ERROR;
}
