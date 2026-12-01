#include <dos/dos.h>
#include <proto/dos.h>
#include <proto/exec.h>
#include <proto/icon.h>
#include <stdio.h>
#include <string.h>
#include <workbench/icon.h>

static char *icon_base(const char *info_path, char *base, size_t base_size)
{
    size_t length = strlen(info_path);

    if (length <= 5 || length >= base_size ||
        strcmp(info_path + length - 5, ".info") != 0)
    {
        return NULL;
    }
    memcpy(base, info_path, length - 5);
    base[length - 5] = '\0';
    return base;
}

static const char *read_tool(const char *info_path, long *error_out)
{
    static char text[512];
    char base[512];
    struct DiskObject *object;

    if (icon_base(info_path, base, sizeof(base)) == NULL)
    {
        *error_out = ERROR_INVALID_COMPONENT_NAME;
        return NULL;
    }
    object = GetDiskObject((STRPTR)base);
    if (object == NULL)
    {
        *error_out = (long)IoErr();
        return NULL;
    }
    if (object->do_DefaultTool == NULL)
    {
        strcpy(text, "<unset>");
    }
    else
    {
        strncpy(text, object->do_DefaultTool, sizeof(text) - 1);
        text[sizeof(text) - 1] = '\0';
    }
    FreeDiskObject(object);
    *error_out = 0;
    return text;
}

int main(int argument_count, char **arguments)
{
    struct Library *icon_library;
    struct DiskObject *source;
    struct TagItem tags[] = {
        { ICONPUTA_PreserveOldIconImages, TRUE },
        { TAG_DONE, 0 }
    };
    char source_base[512];
    char active_base[512];
    STRPTR old_tool;
    const char *archive_tool;
    const char *active_tool;
    int archive_changed;
    long error = 0;

    if (argument_count != 4)
    {
        fprintf(stderr,
                "Usage: TestExternalLinkIconWrite source.info active.info archive.info\n");
        return RETURN_ERROR;
    }
    icon_library = OpenLibrary((STRPTR)"icon.library", 44);
    if (icon_library == NULL)
    {
        fprintf(stderr, "Cannot open icon.library V44\n");
        return RETURN_ERROR;
    }
    source = GetDiskObject(
        (STRPTR)(icon_base(arguments[1], source_base, sizeof(source_base))));
    if (source == NULL)
    {
        error = (long)IoErr();
        fprintf(stderr, "Cannot load source: %ld\n", error);
        CloseLibrary(icon_library);
        return RETURN_ERROR;
    }
    if (icon_base(arguments[2], active_base, sizeof(active_base)) == NULL)
    {
        FreeDiskObject(source);
        CloseLibrary(icon_library);
        return RETURN_ERROR;
    }

    old_tool = source->do_DefaultTool;
    source->do_DefaultTool = (STRPTR)"C:List";
    if (!PutIconTagList((STRPTR)active_base, source, tags))
    {
        error = (long)IoErr();
        source->do_DefaultTool = old_tool;
        FreeDiskObject(source);
        CloseLibrary(icon_library);
        fprintf(stderr, "PUT_ACTIVE_FAILED DOS=%ld\n", error);
        return RETURN_ERROR;
    }
    source->do_DefaultTool = old_tool;
    FreeDiskObject(source);
    CloseLibrary(icon_library);

    archive_tool = read_tool(arguments[3], &error);
    printf("ARCHIVE=%s DOS=%ld\n", archive_tool != NULL
               ? archive_tool : "<missing>", error);
    archive_changed = archive_tool != NULL &&
                     strcmp(archive_tool, "C:List") == 0;
    active_tool = read_tool(arguments[2], &error);
    printf("ACTIVE=%s DOS=%ld\n", active_tool != NULL
               ? active_tool : "<missing>", error);
    return archive_tool != NULL && active_tool != NULL &&
           strcmp(active_tool, "C:List") == 0 &&
           !archive_changed
        ? RETURN_OK : RETURN_ERROR;
}
