#include "icon_clone_amiga.h"
#include "icon_mutation.h"
#include "icon_resolver_amiga.h"

#include <dos/dos.h>
#include <dos/dosextens.h>
#include <exec/libraries.h>
#include <proto/dos.h>
#include <proto/icon.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <workbench/icon.h>

#define TEST_ROOT "RAM:DefIconsCLI-v040-20261118/CloneRoots"
#define ACTIVE_ROOT TEST_ROOT "/Active/Sys"
#define PERSISTENT_ROOT TEST_ROOT "/Persistent/Sys"
#define ACTIVE_CLONE ACTIVE_ROOT "/def_cloneprobe.info"
#define ACTIVE_SAVE ACTIVE_ROOT "/def_saveprobe.info"
#define ACTIVE_SETTOOL ACTIVE_ROOT "/def_settoolprobe.info"
#define ACTIVE_ICONLIBRARY ACTIVE_ROOT "/def_iconlibraryprobe.info"
#define ACTIVE_SETTOOL_SNAPSHOT ACTIVE_ROOT "/settool-before.info"
#define ACTIVE_SOURCE_SNAPSHOT ACTIVE_ROOT "/source-before.info"
#define PERSISTENT_SAVE PERSISTENT_ROOT "/def_saveprobe.info"
#define PERSISTENT_SETTOOL PERSISTENT_ROOT "/def_settoolprobe.info"
#define TEST_SOURCE "ENVARC:Sys/def_archive.info"
#define TEST_TOOL "Work:Test Player With Space/Player"
#define TEST_TOOL_SAVE "Work:Saved Player With Space/Player"
#define FORMAT_FILE_MAX (256UL * 1024UL)

static const IconCloneRoots test_roots = {
    ACTIVE_ROOT,
    PERSISTENT_ROOT
};

static const IconMutationRoots test_mutation_roots = {
    ACTIVE_ROOT,
    PERSISTENT_ROOT
};

typedef struct FormatProbeContext {
    const char *source_path;
    const char *active_root;
    const char *persistent_root;
} FormatProbeContext;

static int copy_string(char *destination,
                       size_t destination_size,
                       const char *source)
{
    size_t source_size = strlen(source);

    if (source_size >= destination_size)
    {
        return 0;
    }
    memcpy(destination, source, source_size + 1);
    return 1;
}

static char *duplicate_string(const char *source)
{
    size_t size = strlen(source) + 1;
    char *copy = (char *)malloc(size);

    if (copy != NULL)
    {
        memcpy(copy, source, size);
    }
    return copy;
}

static int append_path(const char *root,
                       const char *suffix,
                       char *path,
                       size_t path_size)
{
    size_t root_size = strlen(root);
    size_t suffix_size = strlen(suffix);

    if (root_size + suffix_size + 1 > path_size)
    {
        return 0;
    }
    memcpy(path, root, root_size);
    memcpy(path + root_size, suffix, suffix_size + 1);
    return 1;
}

static int icon_base_path(const char *info_path,
                          char *base_path,
                          size_t base_path_size)
{
    size_t path_size = strlen(info_path);

    if (path_size <= 5 || path_size >= base_path_size ||
        strcmp(info_path + path_size - 5, ".info") != 0)
    {
        return 0;
    }
    memcpy(base_path, info_path, path_size + 1);
    base_path[path_size - 5] = '\0';
    return 1;
}

static IconProbeStatus format_probe(const char *icon_path_without_info,
                                    int *icon_type_out,
                                    IconScope *source_scope_out,
                                    int *used_fallback_out,
                                    char **resolved_path_out,
                                    char **default_tool_out,
                                    char ***tooltypes_out,
                                    size_t *tooltype_count_out,
                                    size_t *empty_tooltype_count_out,
                                    int *tooltypes_readable_out,
                                    long *error_code_out,
                                    void *context)
{
    FormatProbeContext *probe_context = (FormatProbeContext *)context;
    const char *name = strrchr(icon_path_without_info, '/');
    struct DiskObject *disk_object;
    char base_path[DEFICONS_ICON_PATH_MAX];

    name = name == NULL ? icon_path_without_info : name + 1;
    *error_code_out = 0;
    *resolved_path_out = NULL;
    *default_tool_out = NULL;
    *tooltypes_out = NULL;
    *tooltype_count_out = 0;
    *empty_tooltype_count_out = 0;
    *tooltypes_readable_out = 1;
    *used_fallback_out = 0;
    if (strcmp(name, "def_source") != 0)
    {
        char requested_file[DEFICONS_ICON_PATH_MAX];
        size_t requested_size = strlen(icon_path_without_info);
        int had_default_tool;
        const char *root = strstr(icon_path_without_info, "ENV:")
            != NULL ? probe_context->active_root
                    : probe_context->persistent_root;
        const char *candidate_name = strrchr(
            icon_path_without_info, '/');
        if (candidate_name == NULL || root == NULL ||
            strlen(root) + strlen(candidate_name) + 6 >
                sizeof(requested_file))
        {
            return ICON_PROBE_ERROR;
        }
        strcpy(requested_file, root);
        strcat(requested_file, candidate_name);
        disk_object = GetDiskObject((STRPTR)requested_file);
        if (disk_object == NULL)
        {
            long error = (long)IoErr();
            return error == ERROR_OBJECT_NOT_FOUND ||
                   error == ERROR_DIR_NOT_FOUND
                       ? ICON_PROBE_MISSING : ICON_PROBE_ERROR;
        }
        *icon_type_out = disk_object->do_Type;
        *source_scope_out =
            root == probe_context->active_root
                ? ICON_SCOPE_ACTIVE : ICON_SCOPE_PERSISTENT;
        had_default_tool = disk_object->do_DefaultTool != NULL;
        if (had_default_tool)
        {
            *default_tool_out =
                duplicate_string(disk_object->do_DefaultTool);
        }
        requested_size = strlen(requested_file);
        memcpy(requested_file + requested_size, ".info", 6);
        *resolved_path_out = duplicate_string(requested_file);
        FreeDiskObject(disk_object);
        if (*resolved_path_out == NULL ||
            (had_default_tool &&
             *default_tool_out == NULL))
        {
            return ICON_PROBE_OUT_OF_MEMORY;
        }
        return ICON_PROBE_FOUND;
    }
    if (!icon_base_path(probe_context->source_path, base_path,
                        sizeof(base_path)))
    {
        *error_code_out = ERROR_INVALID_COMPONENT_NAME;
        return ICON_PROBE_ERROR;
    }
    disk_object = GetDiskObject((STRPTR)base_path);
    if (disk_object == NULL)
    {
        *error_code_out = (long)IoErr();
        return ICON_PROBE_MISSING;
    }
    *icon_type_out = disk_object->do_Type;
    *source_scope_out = ICON_SCOPE_PERSISTENT;
    if (disk_object->do_DefaultTool != NULL)
    {
        *default_tool_out = duplicate_string(disk_object->do_DefaultTool);
        if (*default_tool_out == NULL)
        {
            FreeDiskObject(disk_object);
            return ICON_PROBE_OUT_OF_MEMORY;
        }
    }
    *resolved_path_out = duplicate_string(probe_context->source_path);
    FreeDiskObject(disk_object);
    if (*resolved_path_out == NULL)
    {
        free(*default_tool_out);
        *default_tool_out = NULL;
        return ICON_PROBE_OUT_OF_MEMORY;
    }
    return ICON_PROBE_FOUND;
}

static int same_optional_string(const char *left, const char *right)
{
    if (left == NULL || right == NULL)
    {
        return left == right;
    }
    return strcmp(left, right) == 0;
}

static int same_tool_types(STRPTR *left, STRPTR *right)
{
    if (left == NULL || right == NULL)
    {
        return left == right;
    }
    while (*left != NULL && *right != NULL)
    {
        if (strcmp(*left++, *right++) != 0)
        {
            return 0;
        }
    }
    return *left == NULL && *right == NULL;
}

static struct DiskObject *get_disk_object_for_info(const char *info_path)
{
    char icon_path[DEFICONS_ICON_PATH_MAX];
    size_t path_size = strlen(info_path);

    if (path_size <= 5 || path_size >= sizeof(icon_path) ||
        strcmp(info_path + path_size - 5, ".info") != 0)
    {
        return NULL;
    }
    memcpy(icon_path, info_path, path_size + 1);
    icon_path[path_size - 5] = '\0';
    return GetDiskObject((STRPTR)icon_path);
}

static int icon_metadata_equal(const char *left_path,
                               const char *right_path)
{
    struct DiskObject *left = get_disk_object_for_info(left_path);
    struct DiskObject *right = get_disk_object_for_info(right_path);
    int equal;

    if (left == NULL || right == NULL)
    {
        if (left != NULL)
        {
            FreeDiskObject(left);
        }
        if (right != NULL)
        {
            FreeDiskObject(right);
        }
        return 0;
    }

    equal = same_optional_string(left->do_DefaultTool,
                                 right->do_DefaultTool) &&
            same_tool_types(left->do_ToolTypes, right->do_ToolTypes);
    FreeDiskObject(left);
    FreeDiskObject(right);
    return equal;
}

static int image_equal(const struct Image *left, const struct Image *right)
{
    size_t row_bytes;
    size_t image_bytes;

    if (left == NULL || right == NULL)
    {
        return left == right;
    }
    if (left->LeftEdge != right->LeftEdge ||
        left->TopEdge != right->TopEdge ||
        left->Width != right->Width ||
        left->Height != right->Height ||
        left->Depth != right->Depth ||
        left->PlanePick != right->PlanePick ||
        left->PlaneOnOff != right->PlaneOnOff)
    {
        return 0;
    }
    if (left->ImageData == NULL || right->ImageData == NULL)
    {
        return left->ImageData == right->ImageData;
    }
    row_bytes = (((size_t)left->Width + 15U) >> 4) << 1;
    image_bytes = row_bytes * (size_t)left->Height * (size_t)left->Depth;
    return memcmp(left->ImageData, right->ImageData, image_bytes) == 0;
}

static int icon_semantics_equal(const struct DiskObject *left,
                                const struct DiskObject *right,
                                int compare_default_tool)
{
    int type_equal;
    int stack_applicable;
    int stack_equal;
    int flags_equal;
    int gadget_type_equal;
    int position_equal;
    int size_equal;
    int tool_equal;
    int tool_types_equal;
    int normal_equal;
    int selected_equal;

    if (left == NULL || right == NULL)
    {
        return 0;
    }
    type_equal = left->do_Type == right->do_Type;
    stack_applicable = left->do_Type != 1 && left->do_Type != 2;
    stack_equal = !stack_applicable ||
                  left->do_StackSize == right->do_StackSize;
    flags_equal = left->do_Gadget.Flags == right->do_Gadget.Flags;
    gadget_type_equal = left->do_Gadget.GadgetType ==
                        right->do_Gadget.GadgetType;
    position_equal = left->do_Gadget.LeftEdge == right->do_Gadget.LeftEdge &&
                     left->do_Gadget.TopEdge == right->do_Gadget.TopEdge;
    size_equal = left->do_Gadget.Width == right->do_Gadget.Width &&
                 left->do_Gadget.Height == right->do_Gadget.Height;
    tool_equal = !compare_default_tool ||
        same_optional_string(left->do_DefaultTool, right->do_DefaultTool);
    tool_types_equal = same_tool_types(left->do_ToolTypes, right->do_ToolTypes);
    normal_equal = image_equal(
        (const struct Image *)left->do_Gadget.GadgetRender,
        (const struct Image *)right->do_Gadget.GadgetRender);
    selected_equal = image_equal(
        (const struct Image *)left->do_Gadget.SelectRender,
        (const struct Image *)right->do_Gadget.SelectRender);
    if (!type_equal || !stack_equal || !flags_equal || !gadget_type_equal ||
        !position_equal || !size_equal || !tool_equal ||
        !tool_types_equal || !normal_equal || !selected_equal)
    {
         printf("SEMANTIC_FIELDS TYPE=%d STACK_APPLICABLE=%d STACK_EQUAL=%d FLAGS=%d GTYPE=%d POSITION=%d SIZE=%d TOOL=%d TOOL_TYPES=%d NORMAL=%d SELECTED=%d\n",
             type_equal, stack_applicable, stack_equal, flags_equal,
             gadget_type_equal, position_equal, size_equal, tool_equal,
             tool_types_equal, normal_equal, selected_equal);
    }
    return type_equal && stack_equal && flags_equal && gadget_type_equal &&
           position_equal && size_equal && tool_equal && tool_types_equal &&
           normal_equal && selected_equal;
}

static int icon_semantics_equal_paths(const char *left_path,
                                      const char *right_path,
                                      int compare_default_tool)
{
    struct DiskObject *left = get_disk_object_for_info(left_path);
    struct DiskObject *right = get_disk_object_for_info(right_path);
    int equal;

    if (left == NULL || right == NULL)
    {
        if (left != NULL)
        {
            FreeDiskObject(left);
        }
        if (right != NULL)
        {
            FreeDiskObject(right);
        }
        return 0;
    }
    equal = icon_semantics_equal(left, right, compare_default_tool);
    FreeDiskObject(left);
    FreeDiskObject(right);
    return equal;
}

static int read_file_bytes(const char *path,
                           unsigned char **data_out,
                           size_t *size_out,
                           long *error_code_out)
{
    BPTR file;
    LONG size;
    LONG bytes_read = 0;
    unsigned char *data;

    *data_out = NULL;
    *size_out = 0;
    file = Open((STRPTR)path, MODE_OLDFILE);
    if (file == 0)
    {
        *error_code_out = (long)IoErr();
        return 0;
    }
    if (Seek(file, 0, OFFSET_END) < 0)
    {
        *error_code_out = (long)IoErr();
        Close(file);
        return 0;
    }
    size = Seek(file, 0, OFFSET_BEGINNING);
    if (size < 0 || (unsigned long)size > FORMAT_FILE_MAX)
    {
        *error_code_out = (long)IoErr();
        Close(file);
        return 0;
    }
    data = (unsigned char *)malloc((size_t)size);
    if (data == NULL && size != 0)
    {
        *error_code_out = ERROR_NO_FREE_STORE;
        Close(file);
        return 0;
    }
    while (bytes_read < size)
    {
        LONG chunk = Read(file, data + bytes_read, size - bytes_read);
        if (chunk <= 0)
        {
            *error_code_out = chunk < 0 ? (long)IoErr()
                                        : ERROR_OBJECT_WRONG_TYPE;
            free(data);
            Close(file);
            return 0;
        }
        bytes_read += chunk;
    }
    Close(file);
    *data_out = data;
    *size_out = (size_t)size;
    return 1;
}

static size_t find_icon_iff_payload(const unsigned char *data, size_t size)
{
    size_t offset;

    for (offset = 0; offset + 12 <= size; offset++)
    {
        unsigned long form_size;

        if (data[offset] != 'F' || data[offset + 1] != 'O' ||
            data[offset + 2] != 'R' || data[offset + 3] != 'M' ||
            data[offset + 8] != 'I' || data[offset + 9] != 'C' ||
            data[offset + 10] != 'O' || data[offset + 11] != 'N')
        {
            continue;
        }
        form_size = ((unsigned long)data[offset + 4] << 24) |
                    ((unsigned long)data[offset + 5] << 16) |
                    ((unsigned long)data[offset + 6] << 8) |
                    (unsigned long)data[offset + 7];
        if ((size_t)form_size + (size_t)(form_size & 1UL) <=
            size - offset - 8)
        {
            return offset;
        }
    }
    return size;
}

static int extended_image_payloads_equal(const char *left_path,
                                         const char *right_path)
{
    unsigned char *left = NULL;
    unsigned char *right = NULL;
    size_t left_size = 0;
    size_t right_size = 0;
    size_t left_payload;
    size_t right_payload;
    long error_code = 0;
    int equal;

    if (!read_file_bytes(left_path, &left, &left_size, &error_code) ||
        !read_file_bytes(right_path, &right, &right_size, &error_code))
    {
        free(left);
        free(right);
        return 0;
    }
    left_payload = find_icon_iff_payload(left, left_size);
    right_payload = find_icon_iff_payload(right, right_size);
    if (left_payload == left_size || right_payload == right_size)
    {
        equal = left_payload == left_size && right_payload == right_size;
    }
    else
    {
        equal = left_size - left_payload == right_size - right_payload &&
                memcmp(left + left_payload, right + right_payload,
                       left_size - left_payload) == 0;
    }
    free(left);
    free(right);
    return equal;
}

static void print_icon_semantics_comparison(const char *label,
                                            const char *left_path,
                                            const char *right_path)
{
    struct DiskObject *left = get_disk_object_for_info(left_path);
    struct DiskObject *right = get_disk_object_for_info(right_path);

    if (left == NULL || right == NULL)
    {
        printf("%s_COMPARE LOAD=FAIL\n", label);
    }
    else
    {
         printf("%s_COMPARE SEMANTICS=%d TYPE=%d STACK_EQUAL=%d STACK_VALUES=%lu/%lu GFLAGS=%u/%u ACTIVATION=%u/%u GTYPE=%u/%u POSITION=%d,%d/%d,%d SIZE=%d,%d/%d,%d DEFAULT_TOOL=%d TOOL_TYPES=%d NORMAL=%d SELECTED=%d\n",
               label,
             icon_semantics_equal(left, right, 0),
               left->do_Type == right->do_Type,
               left->do_StackSize == right->do_StackSize,
             (unsigned long)left->do_StackSize,
             (unsigned long)right->do_StackSize,
             (unsigned int)left->do_Gadget.Flags,
             (unsigned int)right->do_Gadget.Flags,
             (unsigned int)left->do_Gadget.Activation,
             (unsigned int)right->do_Gadget.Activation,
             (unsigned int)left->do_Gadget.GadgetType,
             (unsigned int)right->do_Gadget.GadgetType,
             (int)left->do_Gadget.LeftEdge,
             (int)left->do_Gadget.TopEdge,
             (int)right->do_Gadget.LeftEdge,
             (int)right->do_Gadget.TopEdge,
             (int)left->do_Gadget.Width,
             (int)left->do_Gadget.Height,
             (int)right->do_Gadget.Width,
             (int)right->do_Gadget.Height,
               same_optional_string(left->do_DefaultTool,
                                    right->do_DefaultTool),
               same_tool_types(left->do_ToolTypes, right->do_ToolTypes),
               image_equal((const struct Image *)left->do_Gadget.GadgetRender,
                           (const struct Image *)right->do_Gadget.GadgetRender),
               image_equal((const struct Image *)left->do_Gadget.SelectRender,
                           (const struct Image *)right->do_Gadget.SelectRender));
            printf("%s_DEFAULT_TOOL SOURCE=%s RESULT=%s\n", label,
                   left->do_DefaultTool == NULL ? "<unset>" : left->do_DefaultTool,
                   right->do_DefaultTool == NULL ? "<unset>" : right->do_DefaultTool);
    }
    if (left != NULL)
    {
        FreeDiskObject(left);
    }
    if (right != NULL)
    {
        FreeDiskObject(right);
    }
}

static int icon_default_tool_is(const char *path, const char *expected_tool)
{
    struct DiskObject *disk_object = get_disk_object_for_info(path);
    int matches;

    if (disk_object == NULL)
    {
        return 0;
    }
    matches = disk_object->do_DefaultTool != NULL &&
              strcmp(disk_object->do_DefaultTool, expected_tool) == 0;
    FreeDiskObject(disk_object);
    return matches;
}

static int icon_tooltype_is(const char *path, const char *expected)
{
    struct DiskObject *disk_object = get_disk_object_for_info(path);
    STRPTR *tooltype;
    int found = 0;

    if (disk_object == NULL)
    {
        return 0;
    }
    tooltype = disk_object->do_ToolTypes;
    while (tooltype != NULL && *tooltype != NULL)
    {
        if (strcmp((const char *)*tooltype++, expected) == 0)
        {
            found = 1;
            break;
        }
    }
    FreeDiskObject(disk_object);
    return found;
}

static int settool_roundtrip_preserves_icon(const char *source_path,
                                            const char *target_path,
                                            int *target_created_out)
{
    static const char replacement_tool[] = "Work:Player With Space/Player";
    struct TagItem put_tags[] = {
        { ICONPUTA_PreserveOldIconImages, TRUE },
        { TAG_DONE, 0 }
    };
    struct DiskObject *source;
    struct DiskObject *result;
    STRPTR original_tool;
    char source_base[DEFICONS_ICON_PATH_MAX];
    char target_base[DEFICONS_ICON_PATH_MAX];
    size_t source_size = strlen(source_path);
    size_t target_size = strlen(target_path);
    int success = 0;

    *target_created_out = 0;
    if (source_size <= 5 || source_size >= sizeof(source_base) ||
        target_size <= 5 || target_size >= sizeof(target_base) ||
        strcmp(source_path + source_size - 5, ".info") != 0 ||
        strcmp(target_path + target_size - 5, ".info") != 0)
    {
        return 0;
    }
    memcpy(source_base, source_path, source_size + 1);
    source_base[source_size - 5] = '\0';
    memcpy(target_base, target_path, target_size + 1);
    target_base[target_size - 5] = '\0';

    source = GetDiskObject((STRPTR)source_base);
    if (source == NULL)
    {
        return 0;
    }
    original_tool = source->do_DefaultTool;
    source->do_DefaultTool = (STRPTR)replacement_tool;
    if (PutIconTagList((STRPTR)target_base, source, put_tags))
    {
        success = 1;
        *target_created_out = 1;
    }
    source->do_DefaultTool = original_tool;
    FreeDiskObject(source);
    if (!success)
    {
        return 0;
    }

    result = GetDiskObject((STRPTR)target_base);
    if (result == NULL)
    {
        return 0;
    }
    source = GetDiskObject((STRPTR)source_base);
    if (source == NULL)
    {
        FreeDiskObject(result);
        return 0;
    }
    success = result->do_DefaultTool != NULL &&
              strcmp(result->do_DefaultTool, replacement_tool) == 0 &&
              icon_semantics_equal(source, result, 0);
    FreeDiskObject(source);
    FreeDiskObject(result);
    return success;
}

static int files_equal(const char *left_path,
                       const char *right_path,
                       long *error_code_out)
{
    unsigned char left_buffer[512];
    unsigned char right_buffer[512];
    BPTR left;
    BPTR right;
    int equal = 0;

    left = Open((STRPTR)left_path, MODE_OLDFILE);
    if (left == 0)
    {
        *error_code_out = (long)IoErr();
        return 0;
    }
    right = Open((STRPTR)right_path, MODE_OLDFILE);
    if (right == 0)
    {
        *error_code_out = (long)IoErr();
        Close(left);
        return 0;
    }

    for (;;)
    {
        LONG left_size = 0;
        LONG right_size = 0;

        while (left_size < (LONG)sizeof(left_buffer))
        {
            LONG bytes_read = Read(left, left_buffer + left_size,
                                   (LONG)sizeof(left_buffer) - left_size);
            if (bytes_read < 0)
            {
                *error_code_out = (long)IoErr();
                goto cleanup;
            }
            if (bytes_read == 0)
            {
                break;
            }
            left_size += bytes_read;
        }
        while (right_size < (LONG)sizeof(right_buffer))
        {
            LONG bytes_read = Read(right, right_buffer + right_size,
                                   (LONG)sizeof(right_buffer) - right_size);
            if (bytes_read < 0)
            {
                *error_code_out = (long)IoErr();
                goto cleanup;
            }
            if (bytes_read == 0)
            {
                break;
            }
            right_size += bytes_read;
        }

        if (left_size != right_size ||
            (left_size > 0 &&
             memcmp(left_buffer, right_buffer, (size_t)left_size) != 0))
        {
            *error_code_out = ERROR_OBJECT_WRONG_TYPE;
            goto cleanup;
        }
        if (left_size == 0)
        {
            equal = 1;
            break;
        }
    }

cleanup:
    if (DOSBase != NULL && DOSBase->dl_lib.lib_Version >= 36)
    {
        LONG left_closed = Close(left);
        LONG right_closed = Close(right);

        if (!left_closed || !right_closed)
        {
            *error_code_out = (long)IoErr();
            equal = 0;
        }
    }
    else
    {
        Close(left);
        Close(right);
    }
    return equal;
}

static int create_directory(const char *path)
{
    BPTR lock = Lock((STRPTR)path, ACCESS_READ);

    if (lock != 0)
    {
        UnLock(lock);
        fprintf(stderr, "Test path already exists; refusing to reuse it: %s\n",
                path);
        return 0;
    }
    if (IoErr() != ERROR_OBJECT_NOT_FOUND &&
        IoErr() != ERROR_DIR_NOT_FOUND)
    {
        fprintf(stderr, "Cannot inspect test path %s (DOS error %ld)\n",
                path, (long)IoErr());
        return 0;
    }

    lock = CreateDir((STRPTR)path);
    if (lock == 0)
    {
        fprintf(stderr, "Cannot create test path %s (DOS error %ld)\n",
                path, (long)IoErr());
        return 0;
    }
    UnLock(lock);
    return 1;
}

static void set_type(DeficonType *type,
                     const char *name,
                     int parent_index,
                     unsigned int generation)
{
    memset(type, 0, sizeof(*type));
    strcpy(type->type_name, name);
    type->parent_index = parent_index;
    type->generation = generation;
}

static int run_clone(IconResolver *resolver,
                     const DeficonType *types,
                     size_t type_index,
                     IconCloneMode mode,
                     IconCloneReport *report)
{
    return icon_clone_run_with_roots(
        resolver, types, 3, type_index, mode, &test_roots,
        icon_clone_amiga_file_ops(), NULL, report) == ICON_CLONE_SUCCESS;
}

static IconMutationStatus run_mutation(
    IconResolver *resolver,
    const DeficonType *types,
    size_t type_index,
    const IconMutationRequest *request,
    IconMutationReport *report)
{
    return icon_mutation_run(
        resolver, types, 4, type_index, request, &test_mutation_roots,
        icon_clone_amiga_mutation_file_ops(), NULL, report);
}

static int expect(int condition, const char *message)
{
    if (!condition)
    {
        fprintf(stderr, "FAIL %s\n", message);
        return 0;
    }
    printf("PASS %s\n", message);
    return 1;
}

static int remove_created_file(const char *path, int created)
{
    if (!created)
    {
        return 1;
    }
    if (DeleteFile((STRPTR)path))
    {
        return 1;
    }
    fprintf(stderr, "Cannot remove test file %s (DOS error %ld)\n",
            path, (long)IoErr());
    return 0;
}

static int remove_backup(const char *path)
{
    char directory[DEFICONS_ICON_PATH_MAX];
    const char *separator;
    size_t directory_size;

    if (path == NULL || path[0] == '\0')
    {
        return 1;
    }
    separator = strrchr(path, '/');
    if (separator == NULL)
    {
        return 0;
    }
    directory_size = (size_t)(separator - path);
    if (directory_size >= sizeof(directory))
    {
        return 0;
    }
    memcpy(directory, path, directory_size);
    directory[directory_size] = '\0';
    return DeleteFile((STRPTR)path) && DeleteFile((STRPTR)directory);
}

static int format_expect(int condition, const char *description)
{
    printf("%s %s\n", condition ? "PASS" : "FAIL", description);
    return condition;
}

static int format_icon_test(const char *source_path, const char *case_root)
{
    static const char test_tool[] =
        "RAM:DefIconsCLI-Formats-20261118/DummyPlayer";
    static DeficonType types[7];
    static IconResolver resolver;
    static IconCloneRoots roots;
    static IconMutationRoots mutation_roots;
    static IconCloneReport clone_report;
    static IconMutationRequest mutation_request;
    static IconMutationReport mutation_report;
    static IconMutationReport refused_report;
    static IconMutationReport replace_report;
    static IconMutationReport source_report;
    static IconMutationReport save_report;
    static IconMutationReport restore_report;
    static FormatProbeContext probe_context;
    const IconCloneFileOps *clone_ops = icon_clone_amiga_file_ops();
    static char source_base[DEFICONS_ICON_PATH_MAX];
    static char active_root[DEFICONS_ICON_PATH_MAX];
    static char persistent_root[DEFICONS_ICON_PATH_MAX];
    static char active_sys[DEFICONS_ICON_PATH_MAX];
    static char persistent_sys[DEFICONS_ICON_PATH_MAX];
    static char snapshot_path[DEFICONS_ICON_PATH_MAX];
    static char destination_snapshot[DEFICONS_ICON_PATH_MAX];
    static char raw_clone_path[DEFICONS_ICON_PATH_MAX];
    static char destination_path[DEFICONS_ICON_PATH_MAX];
    static char original_tool[DEFICONS_ICON_PATH_MAX];
    struct DiskObject *source_object = NULL;
    int resolver_initialized = 0;
    int snapshot_created = 0;
    int destination_snapshot_created = 0;
    int raw_clone_created = 0;
    int checks_passed = 1;
    int settool_passed = 1;
    int seticon_passed = 1;
    int clone_passed = 1;
    int result = RETURN_FAIL;
    long error_code = 0;

    memset(&resolver, 0, sizeof(resolver));
    memset(types, 0, sizeof(types));
    memset(&roots, 0, sizeof(roots));
    memset(&mutation_roots, 0, sizeof(mutation_roots));
    memset(&probe_context, 0, sizeof(probe_context));
    memset(&mutation_request, 0, sizeof(mutation_request));
    memset(&mutation_report, 0, sizeof(mutation_report));
    memset(&refused_report, 0, sizeof(refused_report));
    memset(&replace_report, 0, sizeof(replace_report));
    memset(&source_report, 0, sizeof(source_report));
    memset(&save_report, 0, sizeof(save_report));
    memset(&restore_report, 0, sizeof(restore_report));
    memset(&clone_report, 0, sizeof(clone_report));

    if (!icon_base_path(source_path, source_base, sizeof(source_base)))
    {
        fprintf(stderr, "Invalid source icon path: %s\n", source_path);
        return RETURN_FAIL;
    }
    if (!append_path(case_root, "/Active", active_root,
                     sizeof(active_root)) ||
        !append_path(case_root, "/Active/Sys", active_sys,
                     sizeof(active_sys)) ||
        !append_path(case_root, "/Persistent", persistent_root,
                     sizeof(persistent_root)) ||
        !append_path(case_root, "/Persistent/Sys", persistent_sys,
                     sizeof(persistent_sys)) ||
        !append_path(case_root, "/source-before.info", snapshot_path,
                     sizeof(snapshot_path)) ||
        !append_path(case_root, "/target-before.info", destination_snapshot,
                     sizeof(destination_snapshot)) ||
        !append_path(active_sys, "/def_cloneprobe.info", raw_clone_path,
                     sizeof(raw_clone_path)))
    {
        fprintf(stderr, "Test path is too long: %s\n", case_root);
        return RETURN_FAIL;
    }

    if (!create_directory(case_root))
    {
        return RETURN_FAIL;
    }
    if (!create_directory(active_root))
    {
        goto cleanup;
    }
    if (!create_directory(active_sys))
    {
        goto cleanup;
    }
    if (!create_directory(persistent_root))
    {
        goto cleanup;
    }
    if (!create_directory(persistent_sys))
    {
        goto cleanup;
    }

    roots.active = active_sys;
    roots.persistent = persistent_sys;
    mutation_roots.active = active_sys;
    mutation_roots.persistent = persistent_sys;
    probe_context.source_path = source_path;
    probe_context.active_root = active_sys;
    probe_context.persistent_root = persistent_sys;

    if (!icon_resolver_open_library())
    {
        fprintf(stderr, "Cannot open icon.library\n");
        goto cleanup;
    }
    printf("ICON_LIBRARY_VERSION=%u\n", icon_resolver_library_version());
    if (clone_ops->copy_verified(source_path, snapshot_path,
                                 &snapshot_created, &error_code, NULL) !=
        ICON_CLONE_COPY_SUCCESS)
    {
        fprintf(stderr, "Cannot snapshot source (DOS error %ld)\n",
                error_code);
        goto cleanup;
    }

    source_object = GetDiskObject((STRPTR)source_base);
    if (source_object == NULL)
    {
        int copied;

        printf("LOADABILITY=UNSUPPORTED DOS_ERROR=%ld\n", (long)IoErr());
        copied = clone_ops->copy_verified(source_path, raw_clone_path,
                                          &raw_clone_created, &error_code,
                                          NULL) == ICON_CLONE_COPY_SUCCESS &&
                 files_equal(source_path, raw_clone_path, &error_code);
        checks_passed &= format_expect(copied,
            "unloadable icon remains byte-copyable without conversion");
        checks_passed &= format_expect(
            files_equal(source_path, snapshot_path, &error_code),
            "unloadable source remains byte-for-byte unchanged");
        printf("SETTOOL=UNSUPPORTED SETICON=UNSUPPORTED CLONEICON=UNSUPPORTED\n");
        result = checks_passed ? RETURN_OK : RETURN_FAIL;
        goto cleanup;
    }

    original_tool[0] = '\0';
    if (source_object->do_DefaultTool != NULL &&
        !copy_string(original_tool, sizeof(original_tool),
                     source_object->do_DefaultTool))
    {
        FreeDiskObject(source_object);
        source_object = NULL;
        fprintf(stderr, "Default Tool exceeds test buffer\n");
        goto cleanup;
    }
    printf("LOADABILITY=PASS ICON_TYPE=%u STACK=%lu TOOL_TYPES=",
           (unsigned int)source_object->do_Type,
           (unsigned long)source_object->do_StackSize);
    {
        size_t tool_type_count = 0;
        STRPTR *tool_type = source_object->do_ToolTypes;
        size_t tool_type_index = 0;

        if (tool_type != NULL)
        {
            while (*tool_type++ != NULL)
            {
                tool_type_count++;
            }
        }
        printf("%lu DEFAULT_TOOL=%s\n", (unsigned long)tool_type_count,
               original_tool[0] == '\0' ? "<unset>" : original_tool);
        tool_type = source_object->do_ToolTypes;
        while (tool_type != NULL && *tool_type != NULL)
        {
            printf("TOOLTYPE[%lu]=%s\n",
                   (unsigned long)tool_type_index++, *tool_type++);
        }
    }
    FreeDiskObject(source_object);
    source_object = NULL;

    set_type(&types[0], "source", -1, 1);
    set_type(&types[1], "toolprobe", 0, 2);
    set_type(&types[2], "restoreprobe", 0, 2);
    set_type(&types[3], "iconprobe", 0, 2);
    set_type(&types[4], "iconsource", 0, 2);
    set_type(&types[5], "cloneprobe", 0, 2);
    set_type(&types[6], "iconsave", 0, 2);
    if (!icon_resolver_init(&resolver, types, 7, format_probe,
                            &probe_context))
    {
        fprintf(stderr, "Cannot initialize test resolver\n");
        goto cleanup;
    }
    resolver_initialized = 1;

    mutation_request.kind = ICON_MUTATION_SETTOOL;
    mutation_request.mode = ICON_MUTATION_APPLY;
    mutation_request.policy = ICON_MUTATION_PRESERVE_TOOL;
    mutation_request.type_name = types[1].type_name;
    mutation_request.tool_path = test_tool;
    IconMutationStatus mutation_status;
    mutation_status = icon_mutation_run(
        &resolver, types, 7, 1, &mutation_request, &mutation_roots,
        icon_clone_amiga_mutation_file_ops(), NULL, &mutation_report);
    printf("SETTOOL_STATUS=%s ERROR=%ld ACTIVE_ERROR=%ld SOURCE=%s DEST=%s EFFECTIVE=%s TOOL=%s\n",
           icon_mutation_status_name(mutation_status),
           mutation_report.error_code, mutation_report.active_error,
           mutation_report.source_path, mutation_report.active_destination,
           mutation_report.effective_source_type,
           mutation_report.resulting_default_tool);
    print_icon_semantics_comparison("SETTOOL", source_path,
                                    mutation_report.active_destination);
    printf("SETTOOL_CHECK TOOL_MATCH=%d SEMANTICS_MATCH=%d EXTENDED_IMAGES=%d\n",
           icon_default_tool_is(mutation_report.active_destination, test_tool),
           icon_semantics_equal_paths(source_path,
                                      mutation_report.active_destination, 0),
           extended_image_payloads_equal(
               source_path, mutation_report.active_destination));
    settool_passed &= format_expect(
        mutation_status == ICON_MUTATION_SUCCESS &&
            icon_default_tool_is(mutation_report.active_destination,
                                 test_tool) &&
            icon_semantics_equal_paths(source_path,
                                       mutation_report.active_destination, 0) &&
            extended_image_payloads_equal(
                source_path, mutation_report.active_destination),
        "SETTOOL changes Default Tool and preserves artwork including extended data");
    checks_passed &= settool_passed;

    if (!append_path(active_sys, "/def_toolprobe.info", destination_path,
                     sizeof(destination_path)) ||
        clone_ops->copy_verified(destination_path, destination_snapshot,
                                 &destination_snapshot_created, &error_code,
                                 NULL) != ICON_CLONE_COPY_SUCCESS)
    {
        fprintf(stderr, "Cannot snapshot SETTOOL output (DOS error %ld)\n",
                error_code);
        goto cleanup;
    }
    memset(&mutation_request, 0, sizeof(mutation_request));
    mutation_request.kind = ICON_MUTATION_SETTOOLTYPE;
    mutation_request.mode = ICON_MUTATION_APPLY;
    mutation_request.type_name = types[1].type_name;
    mutation_request.tooltype_change.action = ICON_TOOLTYPE_VALUE;
    mutation_request.tooltype_change.key = "PHASE2APP";
    mutation_request.tooltype_change.value = "preserved value";
    mutation_request.replace = 1;
    icon_resolver_dispose(&resolver);
    resolver_initialized = icon_resolver_init(
        &resolver, types, 7, format_probe, &probe_context);
    seticon_passed &= format_expect(
        resolver_initialized &&
        icon_mutation_run(
            &resolver, types, 7, 1, &mutation_request, &mutation_roots,
            icon_clone_amiga_mutation_file_ops(), NULL,
            &replace_report) == ICON_MUTATION_SUCCESS &&
        icon_tooltype_is(destination_path,
                         "PHASE2APP=preserved value") &&
        extended_image_payloads_equal(source_path, destination_path),
        "SETTOOLTYPE adds one application entry without artwork loss");

    mutation_request.tooltype_change.action = ICON_TOOLTYPE_DISABLE;
    mutation_request.tooltype_change.value = NULL;
    icon_resolver_dispose(&resolver);
    resolver_initialized = icon_resolver_init(
        &resolver, types, 7, format_probe, &probe_context);
    seticon_passed &= format_expect(
        resolver_initialized &&
        icon_mutation_run(
            &resolver, types, 7, 1, &mutation_request, &mutation_roots,
            icon_clone_amiga_mutation_file_ops(), NULL,
            &replace_report) == ICON_MUTATION_SUCCESS &&
        icon_tooltype_is(destination_path,
                         "(PHASE2APP=preserved value)"),
        "SETTOOLTYPE DISABLE preserves original value");

    mutation_request.tooltype_change.action = ICON_TOOLTYPE_ENABLE;
    icon_resolver_dispose(&resolver);
    resolver_initialized = icon_resolver_init(
        &resolver, types, 7, format_probe, &probe_context);
    seticon_passed &= format_expect(
        resolver_initialized &&
        icon_mutation_run(
            &resolver, types, 7, 1, &mutation_request, &mutation_roots,
            icon_clone_amiga_mutation_file_ops(), NULL,
            &replace_report) == ICON_MUTATION_SUCCESS &&
        icon_tooltype_is(destination_path,
                         "PHASE2APP=preserved value"),
        "SETTOOLTYPE ENABLE preserves original value");

    mutation_request.kind = ICON_MUTATION_DELETETOOLTYPE;
    mutation_request.tooltype_change.action = ICON_TOOLTYPE_DELETE;
    icon_resolver_dispose(&resolver);
    resolver_initialized = icon_resolver_init(
        &resolver, types, 7, format_probe, &probe_context);
    seticon_passed &= format_expect(
        resolver_initialized &&
        icon_mutation_run(
            &resolver, types, 7, 1, &mutation_request, &mutation_roots,
            icon_clone_amiga_mutation_file_ops(), NULL,
            &replace_report) == ICON_MUTATION_SUCCESS &&
        !icon_tooltype_is(destination_path,
                          "PHASE2APP=preserved value"),
        "DELETETOOLTYPE removes only the requested entry");

    mutation_request.kind = ICON_MUTATION_SETTOOLTYPE;
    mutation_request.tooltype_change.action = ICON_TOOLTYPE_FLAG;
    mutation_request.tooltype_change.key = "IM1";
    icon_resolver_dispose(&resolver);
    resolver_initialized = icon_resolver_init(
        &resolver, types, 7, format_probe, &probe_context);
    seticon_passed &= format_expect(
        resolver_initialized &&
        icon_mutation_run(
            &resolver, types, 7, 1, &mutation_request, &mutation_roots,
            icon_clone_amiga_mutation_file_ops(), NULL,
            &replace_report) == ICON_MUTATION_REFUSED,
        "SETTOOLTYPE refuses graphical metadata");
    printf("PRE_SETICON_TOOL=%d\n",
           icon_default_tool_is(
               destination_path,
               (const char *)"RAM:DefIconsCLI-Formats-20261118/DummyPlayer"));

    mutation_request.kind = ICON_MUTATION_SETICON;
    mutation_request.mode = ICON_MUTATION_APPLY;
    mutation_request.policy = ICON_MUTATION_PRESERVE_TOOL;
    mutation_request.type_name = types[1].type_name;
    mutation_request.icon_path = source_path;
    mutation_request.tool_path = NULL;
    mutation_request.replace = 0;
    icon_resolver_dispose(&resolver);
    resolver_initialized = icon_resolver_init(
        &resolver, types, 7, format_probe, &probe_context);
    seticon_passed &= format_expect(
        icon_mutation_run(&resolver, types, 7, 1, &mutation_request,
                          &mutation_roots,
                          icon_clone_amiga_mutation_file_ops(), NULL,
                          &refused_report) == ICON_MUTATION_REFUSED,
        "SETICON refuses existing destination without REPLACE");
    printf("SETICON_REFUSE_STATUS=%s ERROR=%ld ACTIVE_STATE=%d\n",
           icon_mutation_status_name(refused_report.status),
           refused_report.error_code,
           (int)refused_report.active_state);

    mutation_request.replace = 1;
    icon_resolver_dispose(&resolver);
    resolver_initialized = icon_resolver_init(
        &resolver, types, 7, format_probe, &probe_context);
    seticon_passed &= format_expect(
        icon_mutation_run(&resolver, types, 7, 1, &mutation_request,
                          &mutation_roots,
                          icon_clone_amiga_mutation_file_ops(), NULL,
                          &replace_report) == ICON_MUTATION_SUCCESS &&
            replace_report.active_backup[0] != '\0' &&
            icon_default_tool_is(destination_path, test_tool) &&
            icon_semantics_equal_paths(source_path, destination_path, 0) &&
            extended_image_payloads_equal(source_path, destination_path),
        "SETICON PRESERVETOOL replacement verifies backup and extended artwork");
    printf("SETICON_REPLACE_STATUS=%s ERROR=%ld ACTIVE_ERROR=%ld TX=%s PHASE=%s OP=%s PRIMARY=%ld ROLLBACK=%ld RESULT_TOOL=%s\n",
           icon_mutation_status_name(replace_report.status),
           replace_report.error_code, replace_report.active_error,
           icon_mutation_transaction_state_name(
               replace_report.active_transaction.state),
           replace_report.active_transaction.phase,
           replace_report.active_transaction.operation,
           replace_report.active_transaction.primary_error,
           replace_report.active_transaction.rollback_error,
           replace_report.resulting_default_tool);

    mutation_request.type_name = types[4].type_name;
    mutation_request.policy = ICON_MUTATION_USE_SOURCE;
    mutation_request.replace = 0;
    icon_resolver_dispose(&resolver);
    resolver_initialized = icon_resolver_init(
        &resolver, types, 7, format_probe, &probe_context);
    seticon_passed &= format_expect(
        icon_mutation_run(&resolver, types, 7, 4, &mutation_request,
                          &mutation_roots,
                          icon_clone_amiga_mutation_file_ops(), NULL,
                          &source_report) == ICON_MUTATION_SUCCESS &&
            icon_semantics_equal_paths(source_path,
                                       source_report.active_destination, 1) &&
            extended_image_payloads_equal(
                source_path, source_report.active_destination),
        "SETICON USESOURCE retains source Default Tool and ToolTypes");

    mutation_request.type_name = types[6].type_name;
    mutation_request.mode = ICON_MUTATION_SAVE;
    mutation_request.policy = ICON_MUTATION_PRESERVE_TOOL;
    icon_resolver_dispose(&resolver);
    resolver_initialized = icon_resolver_init(
        &resolver, types, 7, format_probe, &probe_context);
    seticon_passed &= format_expect(
        icon_mutation_run(&resolver, types, 7, 6, &mutation_request,
                          &mutation_roots,
                          icon_clone_amiga_mutation_file_ops(), NULL,
                          &save_report) == ICON_MUTATION_SUCCESS &&
            icon_semantics_equal_paths(source_path,
                                       save_report.active_destination, 1) &&
            icon_semantics_equal_paths(source_path,
                                       save_report.persistent_destination, 1) &&
            extended_image_payloads_equal(
                source_path, save_report.active_destination) &&
            extended_image_payloads_equal(
                source_path, save_report.persistent_destination),
        "SETICON SAVE writes valid metadata independently to both roots");
    printf("SETICON_SAVE_STATUS=%s ERROR=%ld PERSISTENT_ERROR=%ld ACTIVE_ERROR=%ld\n",
           icon_mutation_status_name(save_report.status),
           save_report.error_code, save_report.persistent_error,
           save_report.active_error);
    checks_passed &= seticon_passed;

    mutation_request.kind = ICON_MUTATION_DELETEICON;
    mutation_request.mode = ICON_MUTATION_APPLY;
    mutation_request.type_name = types[1].type_name;
    icon_resolver_dispose(&resolver);
    resolver_initialized = icon_resolver_init(
        &resolver, types, 7, format_probe, &probe_context);
    seticon_passed &= format_expect(
        icon_mutation_run(
            &resolver, types, 7, 1, &mutation_request, &mutation_roots,
            icon_clone_amiga_mutation_file_ops(), NULL,
            &replace_report) == ICON_MUTATION_SUCCESS,
        "DELETEICON APPLY removes a session-only dedicated icon");
    checks_passed &= seticon_passed;

    if (original_tool[0] != '\0')
    {
        mutation_request.kind = ICON_MUTATION_SETTOOL;
        mutation_request.mode = ICON_MUTATION_SAVE;
        mutation_request.policy = ICON_MUTATION_PRESERVE_TOOL;
        mutation_request.type_name = types[2].type_name;
        mutation_request.icon_path = NULL;
        mutation_request.tool_path = original_tool;
        mutation_request.replace = 0;
        settool_passed &= format_expect(
            icon_mutation_run(&resolver, types, 7, 2, &mutation_request,
                              &mutation_roots,
                              icon_clone_amiga_mutation_file_ops(), NULL,
                              &restore_report) == ICON_MUTATION_SUCCESS &&
                icon_default_tool_is(restore_report.active_destination,
                                     original_tool) &&
                icon_default_tool_is(restore_report.persistent_destination,
                                     original_tool),
            "SETTOOL SAVE restores original Default Tool in both roots");
        checks_passed &= settool_passed;
    }
    else
    {
        printf("SETTOOL_RESTORE=NOT_APPLICABLE original Default Tool is unset\n");
    }

    clone_passed &= format_expect(
        icon_clone_run_with_roots(&resolver, types, 7, 5,
                                  ICON_CLONE_APPLY, &roots, clone_ops, NULL,
                                  &clone_report) == ICON_CLONE_SUCCESS &&
            files_equal(source_path, raw_clone_path, &error_code) &&
            icon_semantics_equal_paths(source_path, raw_clone_path, 1),
        "CLONEICON output is byte-identical and loads with matching metadata");
    checks_passed &= clone_passed;
    {
        int source_unchanged =
            files_equal(source_path, snapshot_path, &error_code);

        checks_passed &= format_expect(source_unchanged,
                                       "original source remains byte-for-byte unchanged");
        if (!source_unchanged)
        {
            settool_passed = 0;
            seticon_passed = 0;
            clone_passed = 0;
        }
    }
    printf("SETTOOL=%s SETICON=%s CLONEICON=%s\n",
           settool_passed ? "PASS" : "FAIL",
           seticon_passed ? "PASS" : "FAIL",
           clone_passed ? "PASS" : "FAIL");
    result = checks_passed ? RETURN_OK : RETURN_FAIL;

cleanup:
    if (source_object != NULL)
    {
        FreeDiskObject(source_object);
    }
    if (resolver_initialized)
    {
        icon_resolver_dispose(&resolver);
    }
    icon_resolver_close_library();
    return result;
}

int main(int argc, char **argv)
{
    const IconCloneFileOps *file_ops = icon_clone_amiga_file_ops();
    DeficonType types[4];
    IconResolver resolver;
    IconCloneReport dryrun_report;
    IconCloneReport apply_report;
    IconCloneReport repeated_apply_report;
    IconCloneReport save_report;
    static IconMutationRequest mutation_request;
    static IconMutationReport settool_apply_report;
    static IconMutationReport seticon_refused_report;
    static IconMutationReport seticon_replace_report;
    static IconMutationReport seticon_source_report;
    static IconMutationReport seticon_save_report;
    static IconMutationReport settool_save_report;
    int source_snapshot_created = 0;
    int settool_snapshot_created = 0;
    long error_code = 0;
    int resolver_initialized = 0;
    int root_created = 0;
    int active_created = 0;
    int active_sys_created = 0;
    int persistent_created = 0;
    int persistent_sys_created = 0;
    int result = RETURN_FAIL;
    int checks_passed = 1;

    if (argc == 3)
    {
        return format_icon_test(argv[1], argv[2]);
    }
    if (argc != 1)
    {
        fprintf(stderr, "Usage: test_icon_formats_amiga <icon.info> <case-root>\n");
        return RETURN_FAIL;
    }

    memset(&resolver, 0, sizeof(resolver));
    memset(&dryrun_report, 0, sizeof(dryrun_report));
    memset(&apply_report, 0, sizeof(apply_report));
    memset(&repeated_apply_report, 0, sizeof(repeated_apply_report));
    memset(&save_report, 0, sizeof(save_report));
    memset(&mutation_request, 0, sizeof(mutation_request));
    memset(&settool_apply_report, 0, sizeof(settool_apply_report));
    memset(&seticon_refused_report, 0, sizeof(seticon_refused_report));
    memset(&seticon_replace_report, 0, sizeof(seticon_replace_report));
    memset(&seticon_source_report, 0, sizeof(seticon_source_report));
    memset(&seticon_save_report, 0, sizeof(seticon_save_report));
    memset(&settool_save_report, 0, sizeof(settool_save_report));
    set_type(&types[0], "archive", -1, 1);
    set_type(&types[1], "cloneprobe", 0, 2);
    set_type(&types[2], "saveprobe", 0, 2);
    set_type(&types[3], "settoolprobe", 0, 2);

    if (!create_directory(TEST_ROOT))
    {
        goto cleanup;
    }
    root_created = 1;
    if (!create_directory(TEST_ROOT "/Active"))
    {
        goto cleanup;
    }
    active_created = 1;
    if (!create_directory(ACTIVE_ROOT))
    {
        goto cleanup;
    }
    active_sys_created = 1;
    if (!create_directory(TEST_ROOT "/Persistent"))
    {
        goto cleanup;
    }
    persistent_created = 1;
    if (!create_directory(PERSISTENT_ROOT))
    {
        goto cleanup;
    }
    persistent_sys_created = 1;

    if (!icon_resolver_open_library())
    {
        fprintf(stderr, "Cannot open icon.library\n");
        goto cleanup;
    }
    if (!icon_resolver_init(&resolver, types, 4,
                            icon_resolver_probe_amiga,
                            icon_resolver_library_context()))
    {
        fprintf(stderr, "Cannot initialize icon resolver\n");
        goto cleanup;
    }
    resolver_initialized = 1;

    checks_passed &= expect(
        run_clone(&resolver, types, 1, ICON_CLONE_DRYRUN, &dryrun_report) &&
            dryrun_report.active_state == ICON_CLONE_TARGET_NOT_PRESENT &&
            dryrun_report.persistent_state ==
                ICON_CLONE_TARGET_NOT_PRESENT,
        "DRYRUN plans both disposable roots without writing");

    checks_passed &= expect(
        run_clone(&resolver, types, 1, ICON_CLONE_APPLY, &apply_report) &&
            apply_report.active_state == ICON_CLONE_TARGET_CREATED &&
            apply_report.persistent_state ==
                ICON_CLONE_TARGET_NOT_PRESENT,
        "APPLY creates only the disposable active icon");

    checks_passed &= expect(
        files_equal(apply_report.source_path, ACTIVE_CLONE, &error_code),
        "APPLY destination matches source bytes");
    checks_passed &= expect(
        icon_metadata_equal(apply_report.source_path, ACTIVE_CLONE),
        "APPLY preserves Default Tool and ToolTypes");

    checks_passed &= expect(
        icon_clone_run_with_roots(
            &resolver, types, 3, 1, ICON_CLONE_APPLY, &test_roots,
            file_ops, NULL, &repeated_apply_report) == ICON_CLONE_REFUSED &&
            files_equal(apply_report.source_path, ACTIVE_CLONE, &error_code),
        "Existing disposable destination is refused and unchanged");

    checks_passed &= expect(
        run_clone(&resolver, types, 2, ICON_CLONE_SAVE, &save_report) &&
            save_report.active_state == ICON_CLONE_TARGET_CREATED &&
            save_report.persistent_state == ICON_CLONE_TARGET_CREATED,
        "SAVE creates both disposable persistent and active icons");

    checks_passed &= expect(
        files_equal(save_report.source_path, ACTIVE_SAVE, &error_code) &&
            files_equal(save_report.source_path, PERSISTENT_SAVE,
                        &error_code),
        "SAVE destination files match source bytes");
    checks_passed &= expect(
        icon_metadata_equal(save_report.source_path, ACTIVE_SAVE) &&
            icon_metadata_equal(save_report.source_path, PERSISTENT_SAVE),
        "SAVE preserves Default Tool and ToolTypes in both roots");

    checks_passed &= expect(
        file_ops->copy_verified(TEST_SOURCE, ACTIVE_SOURCE_SNAPSHOT,
                                &source_snapshot_created, &error_code,
                                NULL) == ICON_CLONE_COPY_SUCCESS,
        "Create a private source snapshot before mutation tests");

    mutation_request.kind = ICON_MUTATION_SETTOOL;
    mutation_request.mode = ICON_MUTATION_APPLY;
    mutation_request.policy = ICON_MUTATION_PRESERVE_TOOL;
    mutation_request.type_name = types[3].type_name;
    mutation_request.tool_path = TEST_TOOL;
    checks_passed &= expect(
        run_mutation(&resolver, types, 3, &mutation_request,
                     &settool_apply_report) == ICON_MUTATION_SUCCESS &&
            strcmp(settool_apply_report.effective_source_type, "archive") == 0 &&
            settool_apply_report.active_state == ICON_CLONE_TARGET_CREATED &&
            settool_apply_report.persistent_state ==
                ICON_CLONE_TARGET_NOT_PRESENT,
        "SETTOOL APPLY clones an inherited icon into the disposable child");
    checks_passed &= expect(
        icon_default_tool_is(ACTIVE_SETTOOL, TEST_TOOL) &&
            icon_semantics_equal_paths(TEST_SOURCE, ACTIVE_SETTOOL, 0),
        "SETTOOL changes only Default Tool and preserves icon semantics");
    checks_passed &= expect(
        file_ops->copy_verified(ACTIVE_SETTOOL,
                                ACTIVE_SETTOOL_SNAPSHOT,
                                &settool_snapshot_created, &error_code,
                                NULL) == ICON_CLONE_COPY_SUCCESS,
        "Snapshot the disposable target before SETICON replacement");

    mutation_request.kind = ICON_MUTATION_SETICON;
    mutation_request.mode = ICON_MUTATION_APPLY;
    mutation_request.policy = ICON_MUTATION_PRESERVE_TOOL;
    mutation_request.type_name = types[3].type_name;
    mutation_request.icon_path = TEST_SOURCE;
    mutation_request.tool_path = NULL;
    mutation_request.replace = 0;
    checks_passed &= expect(
        run_mutation(&resolver, types, 3, &mutation_request,
                     &seticon_refused_report) == ICON_MUTATION_REFUSED &&
            files_equal(ACTIVE_SETTOOL, ACTIVE_SETTOOL_SNAPSHOT,
                        &error_code),
        "SETICON refuses a dedicated destination without REPLACE");

    mutation_request.replace = 1;
    checks_passed &= expect(
        run_mutation(&resolver, types, 3, &mutation_request,
                     &seticon_replace_report) == ICON_MUTATION_SUCCESS &&
            seticon_replace_report.active_backup[0] != '\0' &&
            icon_default_tool_is(ACTIVE_SETTOOL, TEST_TOOL) &&
            files_equal(seticon_replace_report.active_backup,
                        ACTIVE_SETTOOL_SNAPSHOT, &error_code),
        "SETICON replacement verifies backup and preserves Default Tool");

    mutation_request.type_name = types[1].type_name;
    mutation_request.policy = ICON_MUTATION_USE_SOURCE;
    mutation_request.mode = ICON_MUTATION_APPLY;
    mutation_request.replace = 1;
    checks_passed &= expect(
        run_mutation(&resolver, types, 1, &mutation_request,
                     &seticon_source_report) == ICON_MUTATION_SUCCESS &&
            icon_semantics_equal_paths(TEST_SOURCE, ACTIVE_CLONE, 1),
        "USESOURCE installs the supplied icon's Default Tool and metadata");

    mutation_request.type_name = types[2].type_name;
    mutation_request.policy = ICON_MUTATION_PRESERVE_TOOL;
    mutation_request.mode = ICON_MUTATION_SAVE;
    mutation_request.replace = 1;
    checks_passed &= expect(
        run_mutation(&resolver, types, 2, &mutation_request,
                     &seticon_save_report) == ICON_MUTATION_SUCCESS &&
            seticon_save_report.active_backup[0] != '\0' &&
            seticon_save_report.persistent_backup[0] != '\0' &&
            icon_semantics_equal_paths(TEST_SOURCE, ACTIVE_SAVE, 1) &&
            icon_semantics_equal_paths(TEST_SOURCE, PERSISTENT_SAVE, 1),
        "SETICON SAVE replaces and verifies both disposable scopes");

    mutation_request.kind = ICON_MUTATION_SETTOOL;
    mutation_request.type_name = types[3].type_name;
    mutation_request.mode = ICON_MUTATION_SAVE;
    mutation_request.tool_path = TEST_TOOL_SAVE;
    mutation_request.icon_path = NULL;
    mutation_request.replace = 1;
    checks_passed &= expect(
        run_mutation(&resolver, types, 3, &mutation_request,
                     &settool_save_report) == ICON_MUTATION_SUCCESS &&
            icon_default_tool_is(ACTIVE_SETTOOL, TEST_TOOL_SAVE) &&
            icon_default_tool_is(PERSISTENT_ROOT "/def_settoolprobe.info",
                                 TEST_TOOL_SAVE) &&
            icon_semantics_equal_paths(TEST_SOURCE, ACTIVE_SETTOOL, 0) &&
            icon_semantics_equal_paths(
                TEST_SOURCE, PERSISTENT_ROOT "/def_settoolprobe.info", 0),
        "SETTOOL SAVE updates only the dedicated child in both scopes");

    checks_passed &= expect(
        files_equal(TEST_SOURCE, ACTIVE_SOURCE_SNAPSHOT, &error_code),
        "Supplied source icon remains byte-for-byte unchanged");

    {
        int settool_created = 0;
        checks_passed &= expect(
            settool_roundtrip_preserves_icon(TEST_SOURCE, ACTIVE_ICONLIBRARY,
                                             &settool_created),
            "icon.library Default Tool roundtrip preserves ToolTypes and artwork");
        if (settool_created &&
            !remove_created_file(ACTIVE_ICONLIBRARY, settool_created))
        {
            checks_passed = 0;
        }
    }

    if (!checks_passed)
    {
        goto cleanup;
    }
    result = RETURN_OK;

cleanup:
    if (resolver_initialized)
    {
        icon_resolver_dispose(&resolver);
    }
    icon_resolver_close_library();
    if (!remove_created_file(ACTIVE_CLONE,
                             apply_report.active_state ==
                                 ICON_CLONE_TARGET_CREATED) ||
        !remove_created_file(ACTIVE_SAVE,
                             save_report.active_state ==
                                 ICON_CLONE_TARGET_CREATED) ||
        !remove_created_file(PERSISTENT_SAVE,
                             save_report.persistent_state ==
                                 ICON_CLONE_TARGET_CREATED) ||
        !remove_created_file(PERSISTENT_SETTOOL,
                             settool_save_report.persistent_state ==
                                 ICON_CLONE_TARGET_CREATED) ||
        !remove_created_file(ACTIVE_SETTOOL,
                             settool_apply_report.active_state ==
                                 ICON_CLONE_TARGET_CREATED) ||
        !remove_created_file(ACTIVE_SOURCE_SNAPSHOT,
                             source_snapshot_created) ||
        !remove_created_file(ACTIVE_SETTOOL_SNAPSHOT,
                             settool_snapshot_created))
    {
        result = RETURN_FAIL;
    }
    if (!remove_backup(seticon_replace_report.active_backup) ||
        !remove_backup(seticon_source_report.active_backup) ||
        !remove_backup(seticon_save_report.active_backup) ||
        !remove_backup(seticon_save_report.persistent_backup) ||
        !remove_backup(settool_save_report.active_backup))
    {
        result = RETURN_FAIL;
    }
    if (persistent_sys_created && !DeleteFile((STRPTR)PERSISTENT_ROOT))
    {
        result = RETURN_FAIL;
    }
    if (persistent_created && !DeleteFile((STRPTR)(TEST_ROOT "/Persistent")))
    {
        result = RETURN_FAIL;
    }
    if (active_sys_created && !DeleteFile((STRPTR)ACTIVE_ROOT))
    {
        result = RETURN_FAIL;
    }
    if (active_created && !DeleteFile((STRPTR)(TEST_ROOT "/Active")))
    {
        result = RETURN_FAIL;
    }
    if (root_created && !DeleteFile((STRPTR)TEST_ROOT))
    {
        result = RETURN_FAIL;
    }
    return result;
}
