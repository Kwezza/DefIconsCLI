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
    int success = 1;

    memset(&arguments, 0, sizeof(arguments));
    arguments.mode = "JSON";
    arguments.file = "RAM:flac.json";
    arguments.output = "RAM:merged.prefs";
    arguments.raw_command_line =
        "IMPORT JSON FILE=RAM:flac.json OUTPUT=RAM:merged.prefs";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_OK,
                      "minimum IMPORT JSON arguments");

    arguments.database = "RAM:DefIconsSetting";
    arguments.raw_command_line =
        "IMPORT JSON FILE=RAM:flac.json DATABASE=RAM:DefIconsSetting "
        "OUTPUT=RAM:merged.prefs";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_OK,
                      "explicit source database");

    arguments.database = NULL;
    arguments.raw_command_line =
        "IMPORT JSON FILE=RAM:flac.json OUTPUT=RAM:merged.prefs UNSAFE";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_OK,
                      "IMPORT accepts invocation-local UNSAFE");

    arguments.first = 1;
    arguments.raw_command_line =
        "IMPORT JSON FILE=flac.json FIRST OUTPUT=out.prefs";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_OK,
                      "FIRST positioning");
    arguments.first = 0;
    arguments.last = 1;
    arguments.raw_command_line =
        "IMPORT JSON FILE=flac.json LAST OUTPUT=out.prefs";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_OK,
                      "LAST positioning");
    arguments.last = 0;
    arguments.before = "wav";
    arguments.raw_command_line =
        "IMPORT JSON FILE=flac.json BEFORE=wav OUTPUT=out.prefs";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_OK,
                      "BEFORE positioning");
    arguments.before = NULL;
    arguments.after = "wav";
    arguments.raw_command_line =
        "IMPORT JSON FILE=flac.json AFTER=wav OUTPUT=out.prefs";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_OK,
                      "AFTER positioning");
    arguments.after = NULL;
    arguments.replace = 1;
    arguments.raw_command_line =
        "IMPORT JSON FILE=flac.json REPLACE OUTPUT=out.prefs";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_OK,
                      "REPLACE operation");
    arguments.first = 1;
    arguments.raw_command_line =
        "IMPORT JSON FILE=flac.json REPLACE FIRST OUTPUT=out.prefs";
    success &= expect(&arguments,
                      DEFICONS_IMPORT_ARGS_REPLACE_POSITION_CONFLICT,
                      "REPLACE positioning conflict");
    arguments.first = 0;
    arguments.raw_command_line =
        "IMPORT JSON FILE=flac.json REPLACE REPLACE OUTPUT=out.prefs";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_DUPLICATE,
                      "duplicate REPLACE");
    arguments.raw_command_line =
        "IMPORT JSON FILE=flac.json REPLACE=value OUTPUT=out.prefs";
    success &= expect(&arguments,
                      DEFICONS_IMPORT_ARGS_REPLACE_SWITCH_VALUE,
                      "REPLACE rejects value");
    arguments.replace = 0;
    arguments.first = 1;
    arguments.last = 1;
    arguments.raw_command_line =
        "IMPORT JSON FILE=flac.json FIRST LAST OUTPUT=out.prefs";
    success &= expect(&arguments,
                      DEFICONS_IMPORT_ARGS_CONFLICTING_POSITION,
                      "conflicting positioning modes");
    arguments.last = 0;
    arguments.before = "wav";
    arguments.raw_command_line =
        "IMPORT JSON FILE=flac.json FIRST BEFORE=wav OUTPUT=out.prefs";
    success &= expect(&arguments,
                      DEFICONS_IMPORT_ARGS_CONFLICTING_POSITION,
                      "switch and reference conflict");
    arguments.first = 0;
    arguments.before = NULL;
    arguments.raw_command_line =
        "IMPORT JSON FILE=flac.json FIRST FIRST OUTPUT=out.prefs";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_DUPLICATE,
                      "duplicate positioning switch");
    arguments.raw_command_line =
        "IMPORT JSON FILE=flac.json FIRST=value OUTPUT=out.prefs";
    success &= expect(&arguments,
                      DEFICONS_IMPORT_ARGS_POSITION_SWITCH_VALUE,
                      "switch rejects value");
    arguments.raw_command_line =
        "IMPORT JSON FILE=flac.json BEFORE OUTPUT=out.prefs";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_MISSING_BEFORE,
                      "missing BEFORE value");
    arguments.raw_command_line =
        "IMPORT JSON FILE=flac.json AFTER= OUTPUT=out.prefs";
    arguments.after = "";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_MISSING_AFTER,
                      "empty AFTER value");
    arguments.after = NULL;

    arguments.raw_command_line =
        "IMPORT JSON FILE=one.json FILE=two.json OUTPUT=out.prefs";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_DUPLICATE,
                      "duplicate FILE");
    arguments.raw_command_line =
        "IMPORT JSON FILE=one.json OUTPUT=one.prefs OUTPUT=two.prefs";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_DUPLICATE,
                      "duplicate OUTPUT");
    arguments.raw_command_line =
        "IMPORT JSON FILE=one.json DATABASE=a.prefs DATABASE=b.prefs "
        "OUTPUT=out.prefs";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_DUPLICATE,
                      "duplicate DATABASE");
    arguments.raw_command_line =
        "IMPORT JSON FILE=\"Work:My JSON/flac.json\" OUTPUT=out.prefs";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_OK,
                      "quoted path is not parsed as duplicate keywords");

    arguments.database = NULL;
    arguments.file = NULL;
    arguments.raw_command_line = "IMPORT JSON OUTPUT=out.prefs";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_MISSING_FILE,
                      "missing FILE");
    arguments.file = "";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_EMPTY_FILE,
                      "empty FILE");
    arguments.file = "flac.json";
    arguments.output = NULL;
    arguments.raw_command_line = "IMPORT JSON FILE=flac.json";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_MISSING_OUTPUT,
                      "missing OUTPUT");
    arguments.output = "";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_EMPTY_OUTPUT,
                      "empty OUTPUT");
    arguments.output = "out.prefs";
    arguments.mode = "BINARY";
    success &= expect(&arguments, DEFICONS_IMPORT_ARGS_MISSING_MODE,
                      "wrong import mode");
    arguments.mode = "JSON";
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
    success &= expect_delete(&delete_arguments,
                             DEFICONS_DELETE_ARGS_MISSING_OUTPUT,
                             "DELETE missing OUTPUT");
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
    delete_arguments.file = "file.json";
    success &= expect_delete(&delete_arguments,
                             DEFICONS_DELETE_ARGS_UNKNOWN_ARGUMENTS,
                             "DELETE rejects FILE");
    delete_arguments.file = NULL;
    delete_arguments.before = "wav";
    success &= expect_delete(&delete_arguments,
                                    DEFICONS_DELETE_ARGS_UNKNOWN_ARGUMENTS,
                                    "DELETE rejects positioning");
    return success ? 0 : 1;
}
