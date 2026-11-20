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

int main(void)
{
    DeficonsImportArgs arguments;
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
    return success ? 0 : 1;
}
