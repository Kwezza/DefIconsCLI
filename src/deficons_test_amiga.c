#include "deficons_test_amiga.h"

#include "icon_resolver_amiga.h"

#include <dos/dos.h>
#include <dos/dosextens.h>
#include <exec/libraries.h>
#include <exec/types.h>
#include <proto/dos.h>
#include <proto/icon.h>
#include <stdlib.h>
#include <string.h>
#include <utility/tagitem.h>
#include <workbench/icon.h>
#include <workbench/workbench.h>

#define DEFICONS_IDENTIFY_BUFFER_SIZE 256
#define DEFICONS_TOOLTYPE_LIMIT 512

static int copy_text(const char *source, char **destination_out)
{
    size_t size;
    char *copy;

    *destination_out = NULL;
    if (source == NULL || source[0] == '\0')
    {
        return 1;
    }
    size = strlen(source) + 1;
    copy = (char *)malloc(size);
    if (copy == NULL)
    {
        return 0;
    }
    memcpy(copy, source, size);
    *destination_out = copy;
    return 1;
}

static int copy_icon_metadata(const struct DiskObject *disk_object,
                              int generated_default,
                              DeficonsTestIcon *icon)
{
    STRPTR *tooltype;
    size_t count = 0;
    size_t index;

    icon->available = 1;
    icon->generated_default = generated_default;
    icon->workbench_type = (int)disk_object->do_Type;
    icon->stack_size = (unsigned long)disk_object->do_StackSize;
    icon->width = (unsigned int)disk_object->do_Gadget.Width;
    icon->height = (unsigned int)disk_object->do_Gadget.Height;

    if (!copy_text((const char *)disk_object->do_DefaultTool,
                   &icon->default_tool))
    {
        return 0;
    }
    tooltype = disk_object->do_ToolTypes;
    while (tooltype != NULL && *tooltype != NULL &&
           count < DEFICONS_TOOLTYPE_LIMIT)
    {
        count++;
        tooltype++;
    }
    if (tooltype != NULL && *tooltype != NULL)
    {
        return 0;
    }
    if (count != 0)
    {
        icon->tooltypes = (char **)calloc(count, sizeof(char *));
        if (icon->tooltypes == NULL)
        {
            return 0;
        }
    }
    icon->tooltype_count = count;
    for (index = 0; index < count; index++)
    {
        if (!copy_text((const char *)disk_object->do_ToolTypes[index],
                       &icon->tooltypes[index]))
        {
            return 0;
        }
    }
    return 1;
}

static int info_file_exists(const char *file_path)
{
    char info_path[512 + 5];
    size_t path_size = strlen(file_path);
    BPTR lock;

    if (path_size + 6 > sizeof(info_path))
    {
        return 0;
    }
    memcpy(info_path, file_path, path_size);
    memcpy(info_path + path_size, ".info", 6);
    lock = Lock((STRPTR)info_path, ACCESS_READ);
    if (lock == 0)
    {
        return 0;
    }
    UnLock(lock);
    return 1;
}

static int inspect_target(const char *file_path, long *error_code_out)
{
    BPTR lock = Lock((STRPTR)file_path, ACCESS_READ);
    struct FileInfoBlock fib;

    if (lock == 0)
    {
        *error_code_out = (long)IoErr();
        return 0;
    }
    if (!Examine(lock, &fib))
    {
        *error_code_out = (long)IoErr();
        UnLock(lock);
        return -1;
    }
    UnLock(lock);
    if (fib.fib_DirEntryType >= 0)
    {
        *error_code_out = (long)ERROR_OBJECT_WRONG_TYPE;
        return -1;
    }
    *error_code_out = 0;
    return 1;
}

static int query_identification_hook(DeficonsTestReport *report)
{
    struct Hook *hook = NULL;
    LONG error_code = 0;
    struct TagItem tags[] = {
        { ICONCTRLA_GetGlobalIdentifyHook, (ULONG)&hook },
        { ICONA_ErrorCode, (ULONG)&error_code },
        { TAG_DONE, 0 }
    };

    IconControlA(NULL, tags);
    report->identification_hook_available = hook != NULL;
    report->identification_error_code = (long)error_code;
    return hook != NULL;
}

static int load_file_icon(const char *file_path,
                          DeficonsTestReport *report)
{
    LONG generated_default = 0;
    LONG error_code = 0;
    struct TagItem tags[] = {
        { ICONGETA_FailIfUnavailable, FALSE },
        { ICONGETA_IsDefaultIcon, (ULONG)&generated_default },
        { ICONGETA_GetPaletteMappedIcon, FALSE },
        { ICONGETA_RemapIcon, FALSE },
        { ICONGETA_GenerateImageMasks, FALSE },
        { ICONA_ErrorCode, (ULONG)&error_code },
        { TAG_DONE, 0 }
    };
    struct DiskObject *disk_object =
        GetIconTagList((STRPTR)file_path, tags);
    int copied;

    report->file_icon.error_code = (long)error_code;
    if (disk_object == NULL)
    {
        return 0;
    }
    copied = copy_icon_metadata(disk_object,
                                generated_default != 0,
                                &report->file_icon);
    FreeDiskObject(disk_object);
    if (!copied)
    {
        deficons_test_icon_dispose(&report->file_icon);
        return -1;
    }
    return 1;
}

DeficonsTestIdentificationStatus deficons_test_identify_amiga(
    const char *file_path,
    DeficonsTestReport *report)
{
    char identify_buffer[DEFICONS_IDENTIFY_BUFFER_SIZE];
    LONG error_code = 0;
    struct TagItem tags[] = {
        { ICONGETA_IdentifyBuffer, (ULONG)identify_buffer },
        { ICONGETA_IdentifyOnly, TRUE },
        { ICONA_ErrorCode, (ULONG)&error_code },
        { TAG_DONE, 0 }
    };
    struct DiskObject *unexpected_icon;
    size_t path_size;
    int target_result;

    if (file_path == NULL || report == NULL)
    {
        return DEFICONS_TEST_IDENTIFICATION_FAILED;
    }
    deficons_test_report_init(report);
    report->status = DEFICONS_TEST_IDENTIFICATION_FAILED;
    path_size = strlen(file_path);
    if (path_size >= sizeof(report->file_path))
    {
        report->file_error_code = (long)ERROR_LINE_TOO_LONG;
        return report->status;
    }
    memcpy(report->file_path, file_path, path_size + 1);

    if (icon_resolver_library_version() < 47)
    {
        report->status = DEFICONS_TEST_UNSUPPORTED_LIBRARY;
        return report->status;
    }
    target_result = inspect_target(file_path, &report->file_error_code);
    if (target_result == 0)
    {
        report->status =
            report->file_error_code == (long)ERROR_OBJECT_NOT_FOUND ||
            report->file_error_code == (long)ERROR_DIR_NOT_FOUND
                ? DEFICONS_TEST_MISSING
                : DEFICONS_TEST_IDENTIFICATION_FAILED;
        return report->status;
    }
    if (target_result < 0)
    {
        report->status =
            report->file_error_code == (long)ERROR_OBJECT_WRONG_TYPE
                ? DEFICONS_TEST_NOT_FILE
                : DEFICONS_TEST_IDENTIFICATION_FAILED;
        return report->status;
    }

    report->real_info_present = info_file_exists(file_path);
    if (!query_identification_hook(report))
    {
        report->status = DEFICONS_TEST_UNSUPPORTED_PROVIDER;
        return report->status;
    }

    identify_buffer[0] = '\0';
    unexpected_icon = GetIconTagList((STRPTR)file_path, tags);
    report->identification_error_code = (long)error_code;
    if (unexpected_icon != NULL)
    {
        /* A pre-47.8 provider ignores IdentifyOnly and returns an icon. */
        FreeDiskObject(unexpected_icon);
        if (identify_buffer[0] == '\0')
        {
            report->status = DEFICONS_TEST_UNSUPPORTED_PROVIDER;
            return report->status;
        }
    }
    if (identify_buffer[0] == '\0')
    {
        report->status = DEFICONS_TEST_IDENTIFICATION_FAILED;
        return report->status;
    }

    path_size = strlen(identify_buffer);
    if (path_size >= sizeof(report->identified_type))
    {
        report->status = DEFICONS_TEST_IDENTIFICATION_FAILED;
        report->identification_error_code =
            (long)ERROR_LINE_TOO_LONG;
        return report->status;
    }
    memcpy(report->identified_type, identify_buffer, path_size + 1);
    report->status = DEFICONS_TEST_IDENTIFIED;
    if (load_file_icon(file_path, report) < 0)
    {
        report->status = DEFICONS_TEST_OUT_OF_MEMORY;
    }
    return report->status;
}

int deficons_test_load_template_amiga(const char *type_name,
                                     DeficonsTestIcon *icon)
{
    LONG error_code = 0;
    struct TagItem tags[] = {
        { ICONGETA_GetDefaultName, (ULONG)type_name },
        { ICONGETA_GetPaletteMappedIcon, FALSE },
        { ICONGETA_RemapIcon, FALSE },
        { ICONGETA_GenerateImageMasks, FALSE },
        { ICONA_ErrorCode, (ULONG)&error_code },
        { TAG_DONE, 0 }
    };
    struct DiskObject *disk_object;
    int copied;

    deficons_test_icon_dispose(icon);
    disk_object = GetIconTagList(NULL, tags);
    icon->error_code = (long)error_code;
    if (disk_object == NULL)
    {
        return 0;
    }
    copied = copy_icon_metadata(disk_object, 1, icon);
    FreeDiskObject(disk_object);
    if (!copied)
    {
        deficons_test_icon_dispose(icon);
        return -1;
    }
    return 1;
}
