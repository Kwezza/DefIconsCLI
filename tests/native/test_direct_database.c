#include "deficons_import_amiga.h"

#include <dos/dos.h>
#include <proto/dos.h>
#include "native_dos_faults.h"

#include <stdio.h>
#include <string.h>

#define ACTIVE "RAM:DefIconsDirect-Phase2/active.prefs"
#define PERSISTENT "RAM:DefIconsDirect-Phase2/persistent.prefs"
#define BUFFER_SIZE 512

static int copy_file(const char *source, const char *destination)
{
    unsigned char buffer[BUFFER_SIZE];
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
    if (count < 0 || !Flush(output) || !Close(output))
    {
        Close(input);
        return 0;
    }
    return Close(input) != 0;
}

static int files_equal(const char *left, const char *right)
{
    unsigned char left_buffer[BUFFER_SIZE];
    unsigned char right_buffer[BUFFER_SIZE];
    BPTR left_file = Open((STRPTR)left, MODE_OLDFILE);
    BPTR right_file;
    LONG left_count;
    LONG right_count;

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
        right_count = Read(right_file, right_buffer, sizeof(right_buffer));
        if (left_count < 0 || right_count < 0 ||
            left_count != right_count ||
            memcmp(left_buffer, right_buffer, (size_t)left_count) != 0)
        {
            Close(right_file);
            Close(left_file);
            return 0;
        }
    } while (left_count != 0);
    return Close(right_file) && Close(left_file);
}

static int expect(int condition, const char *name)
{
    if (!condition)
    {
        fprintf(stderr, "FAIL %s\n", name);
        return 0;
    }
    printf("PASS %s\n", name);
    return 1;
}

static int reset_databases(const char *original, const char *active_source)
{
    /* Each injected failure starts from verified, disposable originals. */
    return copy_file(active_source, ACTIVE) &&
           copy_file(original, PERSISTENT);
}

static int run_active_fault(const char *name,
                            const char *original,
                            const char *definition,
                            NativeDosFaultOperation operation,
                            const char *source_match,
                            size_t occurrence)
{
    int fault;
    DeficonsImportAmigaStatus result;

    if (!reset_databases(original, original))
    {
        return expect(0, name);
    }
    native_dos_fault_reset();
    fault = native_dos_fault_add(operation, source_match, NULL, occurrence);
    result = deficons_import_amiga_run_mode(
        definition, ACTIVE, NULL, DEFICONS_DATABASE_EDIT_APPLY,
        DEFICONS_MERGE_LAST_CHILD, NULL, 0);
    return expect(fault >= 0 && native_dos_fault_triggered(fault) &&
                      result != DEFICONS_IMPORT_AMIGA_OK &&
                      files_equal(ACTIVE, original) &&
                      files_equal(PERSISTENT, original),
                  name);
}

static int run_failed_rollback(const char *original, const char *definition,
                                const char *merged)
{
    int commit_fault;
    int rollback_fault;
    DeficonsImportAmigaStatus result;

    if (!reset_databases(original, original))
    {
        return 0;
    }
    native_dos_fault_reset();
    commit_fault = native_dos_fault_add(NATIVE_DOS_FAULT_WRITE,
                                       ACTIVE, NULL, 1);
    rollback_fault = native_dos_fault_add(NATIVE_DOS_FAULT_WRITE,
                                          ACTIVE, NULL, 2);
    result = deficons_import_amiga_run_mode(
        definition, ACTIVE, NULL, DEFICONS_DATABASE_EDIT_APPLY,
        DEFICONS_MERGE_LAST_CHILD, NULL, 0);
    return expect(commit_fault >= 0 && rollback_fault >= 0 &&
                      native_dos_fault_triggered(commit_fault) &&
                      native_dos_fault_triggered(rollback_fault) &&
                      result != DEFICONS_IMPORT_AMIGA_OK &&
                      !files_equal(ACTIVE, original) &&
                      files_equal(PERSISTENT, original) &&
                      !files_equal(ACTIVE, merged),
                  "failed active rollback is reported and recovery is retained");
}

static int run_hierarchy_active_fault(const char *original)
{
    int fault;
    DeficonsImportAmigaStatus result;

    if (!reset_databases(original, original))
    {
        return 0;
    }
    native_dos_fault_reset();
    fault = native_dos_fault_add(
        NATIVE_DOS_FAULT_WRITE, ACTIVE, NULL, 1);
    result = deficons_move_amiga_run_mode(
        "mp3", NULL, ACTIVE, NULL,
        DEFICONS_DATABASE_EDIT_APPLY,
        DEFICONS_MERGE_FIRST_CHILD, NULL);
    return expect(
        fault >= 0 && native_dos_fault_triggered(fault) &&
        result != DEFICONS_IMPORT_AMIGA_OK &&
        files_equal(ACTIVE, original) &&
        files_equal(PERSISTENT, original),
        "MOVE active write failure rolls back");
}

static int run_cleanup_warning(const char *original,
                               const char *definition,
                               const char *merged)
{
    int faults[5];
    int index;
    DeficonsImportAmigaStatus result;

    if (!reset_databases(original, original))
    {
        return 0;
    }
    native_dos_fault_reset();
    for (index = 0; index < 5; index++)
    {
        faults[index] = native_dos_fault_add(NATIVE_DOS_FAULT_DELETE,
                                             "recovery.prefs", NULL, 1);
    }
    result = deficons_import_amiga_run_mode(
        definition, ACTIVE, NULL, DEFICONS_DATABASE_EDIT_APPLY,
        DEFICONS_MERGE_LAST_CHILD, NULL, 0);
    return expect(
                      faults[0] >= 0 &&
                      native_dos_fault_triggered(faults[0]) &&
                      result == DEFICONS_IMPORT_AMIGA_WARNING &&
                      files_equal(ACTIVE, merged) &&
                      files_equal(PERSISTENT, original),
                  "recovery cleanup failure reports verified commit warning");
}

int main(int argc, char **argv)
{
    const char *original;
    const char *definition;
    const char *corrected;
    const char *merged;
    const char *replaced;
    int success = 1;

    if (argc != 6)
    {
        fprintf(stderr,
                "Usage: %s ORIGINAL INI CORRECTED MERGED REPLACED\n",
                argv[0]);
        return 10;
    }
    original = argv[1];
    definition = argv[2];
    corrected = argv[3];
    merged = argv[4];
    replaced = argv[5];

    success &= expect(copy_file(original, ACTIVE) &&
                          copy_file(original, PERSISTENT),
                      "initial isolated databases");
    success &= expect(
        deficons_import_amiga_run_mode(
            definition, ACTIVE, NULL, DEFICONS_DATABASE_EDIT_DRYRUN,
            DEFICONS_MERGE_LAST_CHILD, NULL, 0) ==
            DEFICONS_IMPORT_AMIGA_OK &&
        files_equal(ACTIVE, original) &&
        files_equal(PERSISTENT, original),
        "DRYRUN leaves both destinations byte-identical");
    success &= expect(
        deficons_import_amiga_run_mode(
            definition, ACTIVE, NULL, DEFICONS_DATABASE_EDIT_APPLY,
            DEFICONS_MERGE_LAST_CHILD, NULL, 0) ==
            DEFICONS_IMPORT_AMIGA_OK &&
        files_equal(ACTIVE, merged) &&
        files_equal(PERSISTENT, original),
        "APPLY changes active database only");
    success &= expect(
        deficons_import_amiga_run_mode(
            definition, ACTIVE, NULL, DEFICONS_DATABASE_EDIT_APPLY,
            DEFICONS_MERGE_LAST_CHILD, NULL, 0) !=
            DEFICONS_IMPORT_AMIGA_OK &&
        files_equal(ACTIVE, merged) &&
        files_equal(PERSISTENT, original),
        "duplicate APPLY is refused without mutation");

    success &= run_active_fault(
        "recovery-copy open failure leaves active bytes intact",
        original, definition, NATIVE_DOS_FAULT_OPEN, "recovery.prefs", 1);
    success &= run_active_fault(
        "recovery-copy verification failure leaves active bytes intact",
        original, definition, NATIVE_DOS_FAULT_READ, "recovery.prefs", 1);
    success &= run_active_fault(
        "active destination open failure restores original bytes",
        original, definition, NATIVE_DOS_FAULT_OPEN, "active.prefs", 1);
    success &= run_active_fault(
        "partial active destination write restores original bytes",
        original, definition, NATIVE_DOS_FAULT_WRITE, "active.prefs", 1);
    success &= run_active_fault(
        "active destination close failure restores original bytes",
        original, definition, NATIVE_DOS_FAULT_CLOSE, "active.prefs", 1);
    success &= run_active_fault(
        "active destination verification failure restores original bytes",
        original, definition, NATIVE_DOS_FAULT_READ, "active.prefs", 2);
    success &= run_cleanup_warning(original, definition, merged);
    success &= run_failed_rollback(original, definition, merged);
    success &= run_hierarchy_active_fault(original);

    success &= expect(copy_file(merged, ACTIVE) &&
                          copy_file(original, PERSISTENT),
                      "prepare divergent scopes for SAVE");
    success &= expect(
        deficons_delete_amiga_run_mode(
            "flac", ACTIVE, NULL, DEFICONS_DATABASE_EDIT_SAVE, 0) ==
            DEFICONS_IMPORT_AMIGA_OK &&
        files_equal(ACTIVE, original) &&
        files_equal(PERSISTENT, original),
        "SAVE reports divergence and synchronises both destinations");

    success &= expect(copy_file(merged, ACTIVE) &&
                          copy_file(merged, PERSISTENT),
                      "prepare replacement databases");
    success &= expect(
        deficons_import_amiga_run_mode(
            corrected, ACTIVE, NULL, DEFICONS_DATABASE_EDIT_SAVE,
            DEFICONS_MERGE_LAST_CHILD, NULL, 1) ==
            DEFICONS_IMPORT_AMIGA_OK &&
        files_equal(ACTIVE, replaced) &&
        files_equal(PERSISTENT, replaced),
        "REPLACE SAVE preserves hierarchy and verifies both scopes");
    success &= expect(
        deficons_delete_amiga_run_mode(
            "flac", ACTIVE, NULL, DEFICONS_DATABASE_EDIT_SAVE, 0) ==
            DEFICONS_IMPORT_AMIGA_OK &&
        files_equal(ACTIVE, original) &&
        files_equal(PERSISTENT, original),
        "import/delete SAVE round trip restores original bytes");

    success &= expect(copy_file(merged, ACTIVE) &&
                          DeleteFile((STRPTR)PERSISTENT),
                      "prepare missing persistent destination");
    success &= expect(
        deficons_delete_amiga_run_mode(
            "flac", ACTIVE, NULL, DEFICONS_DATABASE_EDIT_SAVE, 0) ==
            DEFICONS_IMPORT_AMIGA_OK &&
        files_equal(ACTIVE, original) &&
        files_equal(PERSISTENT, original),
        "SAVE creates and verifies missing persistent destination");

    success &= expect(copy_file(original, ACTIVE) &&
                          copy_file(original, PERSISTENT),
                      "prepare MOVE no-op synchronization test");
    success &= expect(
        deficons_move_amiga_run_mode(
            "mp3", NULL, ACTIVE, NULL,
            DEFICONS_DATABASE_EDIT_APPLY,
            DEFICONS_MERGE_FIRST_CHILD, NULL) ==
            DEFICONS_IMPORT_AMIGA_OK &&
        !files_equal(ACTIVE, original) &&
        files_equal(PERSISTENT, original),
        "MOVE APPLY changes active hierarchy only");
    success &= expect(
        deficons_move_amiga_run_mode(
            "mp3", NULL, ACTIVE, NULL,
            DEFICONS_DATABASE_EDIT_SAVE,
            DEFICONS_MERGE_FIRST_CHILD, NULL) ==
            DEFICONS_IMPORT_AMIGA_OK &&
        files_equal(ACTIVE, PERSISTENT) &&
        !files_equal(PERSISTENT, original),
        "MOVE SAVE synchronizes when active operation is a no-op");

    success &= expect(copy_file(original, ACTIVE) &&
                          copy_file(original, PERSISTENT),
                      "prepare RENAME no-op synchronization test");
    success &= expect(
        deficons_rename_amiga_run_mode(
            "sound", "audio", ACTIVE, NULL,
            DEFICONS_DATABASE_EDIT_APPLY) ==
            DEFICONS_IMPORT_AMIGA_OK &&
        !files_equal(ACTIVE, original) &&
        files_equal(PERSISTENT, original),
        "RENAME APPLY changes active database only");
    success &= expect(
        deficons_rename_amiga_run_mode(
            "audio", "audio", ACTIVE, NULL,
            DEFICONS_DATABASE_EDIT_SAVE) ==
            DEFICONS_IMPORT_AMIGA_OK &&
        files_equal(ACTIVE, PERSISTENT) &&
        !files_equal(PERSISTENT, original),
        "RENAME SAVE synchronizes when active name is unchanged");

    success &= expect(copy_file(original, ACTIVE) &&
                          copy_file(original, PERSISTENT),
                      "prepare recursive DELETE transaction test");
    success &= expect(
        deficons_delete_amiga_run_mode(
            "sound", ACTIVE, NULL,
            DEFICONS_DATABASE_EDIT_APPLY, 1) ==
            DEFICONS_IMPORT_AMIGA_OK &&
        !files_equal(ACTIVE, original) &&
        files_equal(PERSISTENT, original),
        "recursive DELETE APPLY leaves persistent database unchanged");
    success &= expect(
        deficons_delete_amiga_run_mode(
            "picture", ACTIVE, NULL,
            DEFICONS_DATABASE_EDIT_SAVE, 1) ==
            DEFICONS_IMPORT_AMIGA_OK &&
        files_equal(ACTIVE, PERSISTENT),
        "recursive DELETE SAVE synchronizes both scopes");

    return success ? 0 : 1;
}
