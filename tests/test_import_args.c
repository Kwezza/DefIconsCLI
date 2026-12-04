#include "deficons_import_args.h"

#include <stdio.h>
#include <string.h>

static int expect(DeficonsImportArgs *arguments,
                  DeficonsImportArgsStatus expected,
                  const char *label)
{
    DeficonsImportArgsStatus actual =
        deficons_import_validate_args(arguments);
    if (actual != expected)
    {
        fprintf(stderr, "FAIL %s: %s\n", label,
                deficons_import_args_status_message(actual));
        return 0;
    }
    printf("PASS %s\n", label);
    return 1;
}

static int expect_delete(DeficonsDeleteArgs *arguments,
                         DeficonsDeleteArgsStatus expected,
                         const char *label)
{
    DeficonsDeleteArgsStatus actual =
        deficons_delete_validate_args(arguments);
    if (actual != expected)
    {
        fprintf(stderr, "FAIL %s: %s\n", label,
                deficons_delete_args_status_message(actual));
        return 0;
    }
    printf("PASS %s\n", label);
    return 1;
}

int main(void)
{
    DeficonsImportArgs arguments;
    DeficonsDeleteArgs delete_arguments;
    DeficonsMoveArgs move_arguments;
    DeficonsRenameArgs rename_arguments;
    int success = 1;

    memset(&arguments, 0, sizeof(arguments));
    arguments.mode = "INI";
    arguments.file = "RAM:flac.ini";
    arguments.output = "RAM:merged.prefs";
    arguments.raw_command_line =
        "IMPORT INI FILE=RAM:flac.ini OUTPUT=RAM:merged.prefs";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_OK,
                      "minimum IMPORT INI arguments");

    arguments.database = "RAM:DefIconsSetting";
    arguments.raw_command_line =
        "IMPORT INI FILE=RAM:flac.ini DATABASE=RAM:DefIconsSetting "
        "OUTPUT=RAM:merged.prefs";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_OK,
                      "explicit source database");

    arguments.database = NULL;
    arguments.raw_command_line =
        "IMPORT INI FILE=RAM:flac.ini OUTPUT=RAM:merged.prefs UNSAFE";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_OK,
                      "IMPORT accepts invocation-local UNSAFE");

    arguments.first = 1;
    arguments.raw_command_line =
        "IMPORT INI FILE=flac.ini FIRST OUTPUT=out.prefs";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_OK,
                      "FIRST positioning");
    arguments.first = 0;
    arguments.last = 1;
    arguments.raw_command_line =
        "IMPORT INI FILE=flac.ini LAST OUTPUT=out.prefs";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_OK,
                      "LAST positioning");
    arguments.last = 0;
    arguments.before = "wav";
    arguments.raw_command_line =
        "IMPORT INI FILE=flac.ini BEFORE=wav OUTPUT=out.prefs";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_OK,
                      "BEFORE positioning");
    arguments.before = NULL;
    arguments.after = "wav";
    arguments.raw_command_line =
        "IMPORT INI FILE=flac.ini AFTER=wav OUTPUT=out.prefs";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_OK,
                      "AFTER positioning");
    arguments.after = NULL;
    arguments.replace = 1;
    arguments.raw_command_line =
        "IMPORT INI FILE=flac.ini REPLACE OUTPUT=out.prefs";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_OK,
                      "REPLACE operation");
    arguments.first = 1;
    arguments.raw_command_line =
        "IMPORT INI FILE=flac.ini REPLACE FIRST OUTPUT=out.prefs";
    success &= expect(&arguments,
                      DEFICONS_IMPORT_ARGS_REPLACE_POSITION_CONFLICT,
                      "REPLACE positioning conflict");
    arguments.first = 0;
    arguments.raw_command_line =
        "IMPORT INI FILE=flac.ini REPLACE REPLACE OUTPUT=out.prefs";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_DUPLICATE,
                      "duplicate REPLACE");
    arguments.raw_command_line =
        "IMPORT INI FILE=flac.ini REPLACE=value OUTPUT=out.prefs";
    success &= expect(&arguments,
                      DEFICONS_IMPORT_ARGS_REPLACE_SWITCH_VALUE,
                      "REPLACE rejects value");
    arguments.replace = 0;
    arguments.first = 1;
    arguments.last = 1;
    arguments.raw_command_line =
        "IMPORT INI FILE=flac.ini FIRST LAST OUTPUT=out.prefs";
    success &= expect(&arguments,
                      DEFICONS_IMPORT_ARGS_CONFLICTING_POSITION,
                      "conflicting positioning modes");
    arguments.last = 0;
    arguments.before = "wav";
    arguments.raw_command_line =
        "IMPORT INI FILE=flac.ini FIRST BEFORE=wav OUTPUT=out.prefs";
    success &= expect(&arguments,
                      DEFICONS_IMPORT_ARGS_CONFLICTING_POSITION,
                      "switch and reference conflict");
    arguments.first = 0;
    arguments.before = NULL;
    arguments.raw_command_line =
        "IMPORT INI FILE=flac.ini FIRST FIRST OUTPUT=out.prefs";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_DUPLICATE,
                      "duplicate positioning switch");
    arguments.raw_command_line =
        "IMPORT INI FILE=flac.ini FIRST=value OUTPUT=out.prefs";
    success &= expect(&arguments,
                      DEFICONS_IMPORT_ARGS_POSITION_SWITCH_VALUE,
                      "switch rejects value");
    arguments.raw_command_line =
        "IMPORT INI FILE=flac.ini BEFORE OUTPUT=out.prefs";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_MISSING_BEFORE,
                      "missing BEFORE value");
    arguments.raw_command_line =
        "IMPORT INI FILE=flac.ini AFTER= OUTPUT=out.prefs";
    arguments.after = "";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_MISSING_AFTER,
                      "empty AFTER value");
    arguments.after = NULL;

    arguments.raw_command_line =
        "IMPORT INI FILE=one.ini FILE=two.ini OUTPUT=out.prefs";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_DUPLICATE,
                      "duplicate FILE");
    arguments.raw_command_line =
        "IMPORT INI FILE=one.ini OUTPUT=one.prefs OUTPUT=two.prefs";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_DUPLICATE,
                      "duplicate OUTPUT");
    arguments.raw_command_line =
        "IMPORT INI FILE=one.ini DATABASE=a.prefs DATABASE=b.prefs "
        "OUTPUT=out.prefs";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_DUPLICATE,
                      "duplicate DATABASE");
    arguments.raw_command_line =
        "IMPORT INI FILE=\"Work:My INI/flac.ini\" OUTPUT=out.prefs";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_OK,
                      "quoted path is not parsed as duplicate keywords");

    arguments.database = NULL;
    arguments.file = NULL;
    arguments.raw_command_line = "IMPORT INI OUTPUT=out.prefs";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_MISSING_FILE,
                      "missing FILE");
    arguments.file = "";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_EMPTY_FILE,
                      "empty FILE");
    arguments.file = "flac.ini";
    arguments.output = NULL;
    arguments.raw_command_line = "IMPORT INI FILE=flac.ini";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_OK,
                      "missing OUTPUT defaults to DRYRUN");
    arguments.output = "";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_EMPTY_OUTPUT,
                      "empty OUTPUT");
    arguments.output = "out.prefs";
    arguments.mode = "BINARY";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_MISSING_MODE,
                      "wrong import mode");
    arguments.mode = "INI";
    arguments.output = NULL;
    arguments.dryrun = 1;
    arguments.raw_command_line = "IMPORT INI FILE=flac.ini DRYRUN";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_OK,
                      "IMPORT explicit DRYRUN");
    arguments.database = "RAM:source.prefs";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_OK,
                      "IMPORT DRYRUN accepts DATABASE");
    arguments.database = NULL;
    arguments.dryrun = 0;
    arguments.apply = 1;
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_OK,
                      "IMPORT APPLY");
    arguments.database = "RAM:source.prefs";
    success &= expect(&arguments,
                      DEFICONS_IMPORT_ARGS_DATABASE_WITH_DIRECT_MODE,
                      "IMPORT rejects DATABASE with APPLY");
    arguments.database = NULL;
    arguments.output = "out.prefs";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_MODE_CONFLICT,
                      "IMPORT rejects OUTPUT with APPLY");
    arguments.output = NULL;
    arguments.save = 1;
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_MODE_CONFLICT,
                      "IMPORT direct modes are exclusive");
    arguments.apply = 0;
    arguments.save = 0;
    arguments.output = "out.prefs";
    arguments.type = "flac";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_UNKNOWN_ARGUMENTS,
                      "unknown TYPE argument");
    arguments.type = NULL;
    arguments.database = "";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_EMPTY_DATABASE,
                      "empty DATABASE");

    memset(&delete_arguments, 0, sizeof(delete_arguments));
    delete_arguments.type = "flac";
    delete_arguments.database = "RAM:with-flac.prefs";
    delete_arguments.output = "RAM:without-flac.prefs";
    delete_arguments.raw_command_line =
        "DELETE TYPE=flac DATABASE=RAM:with-flac.prefs "
        "OUTPUT=RAM:without-flac.prefs";
    success &= expect_delete(&delete_arguments, DEFICONS_DELETE_ARGS_OK,
                             "valid DELETE arguments");
    delete_arguments.raw_command_line =
        "DELETE TYPE=flac DATABASE=RAM:with-flac.prefs "
        "OUTPUT=RAM:without-flac.prefs UNSAFE";
    success &= expect_delete(&delete_arguments, DEFICONS_DELETE_ARGS_OK,
                             "DELETE accepts invocation-local UNSAFE");
    delete_arguments.database = NULL;
    delete_arguments.raw_command_line =
        "DELETE TYPE=flac OUTPUT=RAM:without-flac.prefs";
    success &= expect_delete(&delete_arguments, DEFICONS_DELETE_ARGS_OK,
                             "default database selection");
    delete_arguments.type = NULL;
    success &= expect_delete(&delete_arguments,
                             DEFICONS_DELETE_ARGS_MISSING_TYPE,
                             "DELETE missing TYPE");
    delete_arguments.type = "";
    success &= expect_delete(&delete_arguments,
                             DEFICONS_DELETE_ARGS_EMPTY_TYPE,
                             "DELETE empty TYPE");
    delete_arguments.type = "flac";
    delete_arguments.output = NULL;
    delete_arguments.raw_command_line = "DELETE TYPE=flac";
    success &= expect_delete(&delete_arguments,
                             DEFICONS_DELETE_ARGS_OK,
                             "DELETE missing OUTPUT defaults to DRYRUN");
    delete_arguments.output = "";
    success &= expect_delete(&delete_arguments,
                             DEFICONS_DELETE_ARGS_EMPTY_OUTPUT,
                             "DELETE empty OUTPUT");
    delete_arguments.output = "out.prefs";
    delete_arguments.raw_command_line =
        "DELETE TYPE=one TYPE=two OUTPUT=out.prefs";
    success &= expect_delete(&delete_arguments,
                             DEFICONS_DELETE_ARGS_DUPLICATE,
                             "DELETE duplicate TYPE");
    delete_arguments.raw_command_line =
        "DELETE TYPE=flac OUTPUT=one.prefs OUTPUT=two.prefs";
    success &= expect_delete(&delete_arguments,
                             DEFICONS_DELETE_ARGS_DUPLICATE,
                             "DELETE duplicate OUTPUT");
    delete_arguments.raw_command_line =
        "DELETE TYPE=flac DATABASE=a.prefs DATABASE=b.prefs "
        "OUTPUT=out.prefs";
    success &= expect_delete(&delete_arguments,
                             DEFICONS_DELETE_ARGS_DUPLICATE,
                             "DELETE duplicate DATABASE");
    delete_arguments.raw_command_line =
        "DELETE TYPE=\"flac\" OUTPUT=\"RAM:my output.prefs\"";
    success &= expect_delete(&delete_arguments, DEFICONS_DELETE_ARGS_OK,
                             "quoted DELETE output path");
    delete_arguments.raw_command_line = "DELETE TYPE=flac OUTPUT=out.prefs";
    delete_arguments.file = "file.ini";
    success &= expect_delete(&delete_arguments,
                             DEFICONS_DELETE_ARGS_UNKNOWN_ARGUMENTS,
                             "DELETE rejects FILE");
    delete_arguments.file = NULL;
    delete_arguments.before = "wav";
    success &= expect_delete(&delete_arguments,
                                    DEFICONS_DELETE_ARGS_UNKNOWN_ARGUMENTS,
                                    "DELETE rejects positioning");
    delete_arguments.before = NULL;
    delete_arguments.output = NULL;
    delete_arguments.save = 1;
    delete_arguments.raw_command_line = "DELETE TYPE=flac SAVE";
    success &= expect_delete(&delete_arguments, DEFICONS_DELETE_ARGS_OK,
                             "DELETE SAVE");
    delete_arguments.save = 0;
    delete_arguments.dryrun = 1;
    delete_arguments.database = "RAM:source.prefs";
    success &= expect_delete(&delete_arguments, DEFICONS_DELETE_ARGS_OK,
                             "DELETE DRYRUN accepts DATABASE");
    delete_arguments.dryrun = 0;
    delete_arguments.save = 1;
    delete_arguments.database = "RAM:source.prefs";
    success &= expect_delete(
        &delete_arguments,
        DEFICONS_DELETE_ARGS_DATABASE_WITH_DIRECT_MODE,
        "DELETE rejects DATABASE with SAVE");
    delete_arguments.database = NULL;
    delete_arguments.output = "out.prefs";
    success &= expect_delete(&delete_arguments,
                             DEFICONS_DELETE_ARGS_MODE_CONFLICT,
                             "DELETE rejects OUTPUT with SAVE");

    memset(&move_arguments, 0, sizeof(move_arguments));
    move_arguments.type = "bbasic";
    move_arguments.parent = "ascii";
    move_arguments.output = "RAM:moved.prefs";
    move_arguments.raw_command_line =
        "MOVE TYPE=bbasic PARENT=ascii OUTPUT=RAM:moved.prefs";
    success &= deficons_move_validate_args(&move_arguments) ==
        DEFICONS_DELETE_ARGS_OK;
    move_arguments.first = 1;
    move_arguments.last = 1;
    success &= deficons_move_validate_args(&move_arguments) ==
        DEFICONS_DELETE_ARGS_MODE_CONFLICT;
    move_arguments.first = 0;
    move_arguments.last = 0;
    move_arguments.output = NULL;
    move_arguments.parent = NULL;
    success &= deficons_move_validate_args(&move_arguments) ==
        DEFICONS_DELETE_ARGS_UNKNOWN_ARGUMENTS;

    memset(&rename_arguments, 0, sizeof(rename_arguments));
    rename_arguments.type = "basic";
    rename_arguments.new_name = "basiclang";
    rename_arguments.dryrun = 1;
    rename_arguments.raw_command_line =
        "RENAME TYPE=basic NEWNAME=basiclang DRYRUN";
    success &= deficons_rename_validate_args(&rename_arguments) ==
        DEFICONS_DELETE_ARGS_OK;
    rename_arguments.database = "RAM:source.prefs";
    rename_arguments.save = 1;
    success &= deficons_rename_validate_args(&rename_arguments) ==
        DEFICONS_DELETE_ARGS_MODE_CONFLICT;
    return success ? 0 : 1;
}
