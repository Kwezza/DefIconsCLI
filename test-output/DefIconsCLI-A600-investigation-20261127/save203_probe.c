#include "icon_clone_amiga.h"
#include "icon_mutation.h"
#include "icon_resolver_amiga.h"

#include <dos/dos.h>
#include <proto/dos.h>
#include <proto/icon.h>
#include <stdio.h>
#include <string.h>
#include <workbench/icon.h>

static void print_icon(const char *label, const char *info_path)
{
    char base[DEFICONS_ICON_PATH_MAX];
    struct DiskObject *object;
    size_t length = strlen(info_path);

    if (length < 5 || length >= sizeof(base))
    {
        printf("%s=INVALID_PATH\n", label);
        return;
    }
    memcpy(base, info_path, length - 5);
    base[length - 5] = '\0';
    object = GetDiskObject((STRPTR)base);
    if (object == NULL)
    {
        printf("%s=MISSING DOS=%ld\n", label, (long)IoErr());
        return;
    }
    /* Read-only inspection distinguishes a materialized linked view from a failed write. */
    printf("%s=OK TOOL=%s\n", label,
           object->do_DefaultTool != NULL ? object->do_DefaultTool : "<unset>");
    FreeDiskObject(object);
}

static void seed_name_collision(const char *info_path)
{
    char parent[DEFICONS_ICON_PATH_MAX];
    char directory[DEFICONS_ICON_PATH_MAX];
    char component[32];
    const char *separator = strrchr(info_path, '/');
    struct DateStamp stamp;
    unsigned long offset;
    size_t parent_length;

    if (separator == NULL)
    {
        return;
    }
    parent_length = (size_t)(separator - info_path);
    if (parent_length >= sizeof(parent))
    {
        return;
    }
    memcpy(parent, info_path, parent_length);
    parent[parent_length] = '\0';
    DateStamp(&stamp);

    /* Seed the nearby future names crossed by icon inspection and staging. */
    for (offset = 1; offset < 5; offset++)
    {
        BPTR lock;

        sprintf(component, "DIC%04lx%06lx%04lx00",
                (unsigned long)stamp.ds_Days,
                (unsigned long)stamp.ds_Minute,
                (unsigned long)(stamp.ds_Tick + offset));
        sprintf(directory, "%s/%s", parent, component);
        lock = CreateDir((STRPTR)directory);
        if (lock != 0)
        {
            UnLock(lock);
        }
    }
}

int main(int argument_count, char **arguments)
{
    IconMutationInstallStatus persistent_status;
    IconMutationInstallStatus active_status;
    char persistent_backup[DEFICONS_ICON_PATH_MAX];
    char active_backup[DEFICONS_ICON_PATH_MAX];
    const char *default_tool;
    long persistent_error = 0;
    long active_error = 0;

    if ((argument_count != 5 && argument_count != 6) ||
        !icon_resolver_open_library())
    {
        fprintf(stderr,
                "Usage: Save203Probe source.info persistent.info active.info tool\n");
        return RETURN_ERROR;
    }
    default_tool = strcmp(arguments[4], "CLEAR") == 0 ? "" : arguments[4];

    if (argument_count == 6 && strcmp(arguments[5], "COLLIDE") == 0)
    {
        seed_name_collision(arguments[2]);
    }
    persistent_status = icon_clone_amiga_install_icon(
        arguments[1], arguments[2], 1, default_tool, 1,
        persistent_backup, sizeof(persistent_backup),
        &persistent_error, NULL);
    printf("PERSISTENT_STATUS=%d DOS=%ld BACKUP=%s\n",
           (int)persistent_status, persistent_error, persistent_backup);
    print_icon("PERSISTENT_ICON", arguments[2]);
    print_icon("ACTIVE_AFTER_PERSISTENT", arguments[3]);

    if (argument_count == 6 && strcmp(arguments[5], "COLLIDE") == 0)
    {
        seed_name_collision(arguments[3]);
    }
    active_status = icon_clone_amiga_install_icon(
        arguments[1], arguments[3], 1, default_tool, 1,
        active_backup, sizeof(active_backup),
        &active_error, NULL);
    printf("ACTIVE_STATUS=%d DOS=%ld BACKUP=%s\n",
           (int)active_status, active_error, active_backup);
    print_icon("PERSISTENT_FINAL", arguments[2]);
    print_icon("ACTIVE_FINAL", arguments[3]);

    icon_resolver_close_library();
    return persistent_status == ICON_MUTATION_INSTALL_SUCCESS &&
           active_status == ICON_MUTATION_INSTALL_SUCCESS
        ? RETURN_OK : RETURN_ERROR;
}
