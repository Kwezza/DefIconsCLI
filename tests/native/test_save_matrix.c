#include "icon_clone_amiga.h"
#include "icon_mutation.h"
#include "icon_resolver_amiga.h"

#include <dos/dos.h>
#include <proto/dos.h>
#include <proto/icon.h>
#include <stdio.h>
#include <string.h>
#include <workbench/icon.h>

static const char *state_name(IconCloneTargetState state)
{
    switch (state)
    {
        case ICON_CLONE_TARGET_NOT_PRESENT: return "MISSING";
        case ICON_CLONE_TARGET_PRESENT: return "PRESENT";
        case ICON_CLONE_TARGET_CREATED: return "CREATED";
        case ICON_CLONE_TARGET_ERROR: return "ERROR";
        default: return "UNKNOWN";
    }
}

static const char *transaction_name(IconMutationTransactionState state)
{
    switch (state)
    {
        case ICON_MUTATION_TRANSACTION_SUCCESS: return "SUCCESS";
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
        default: return "UNKNOWN";
    }
}

static void print_icon(const char *label, const char *info_path)
{
    char base[DEFICONS_ICON_PATH_MAX];
    size_t length = strlen(info_path);
    struct DiskObject *object;

    /* The icon API accepts the base path, while reports use the .info path. */
    if (length <= 5 || length >= sizeof(base) ||
        strcmp(info_path + length - 5, ".info") != 0)
    {
        printf("%s=MISSING DOS=%ld\n", label, (long)ERROR_INVALID_COMPONENT_NAME);
        return;
    }
    memcpy(base, info_path, length + 1);
    base[length - 5] = '\0';
    object = GetDiskObject((STRPTR)base);
    if (object == NULL)
    {
        printf("%s=MISSING DOS=%ld\n", label, (long)IoErr());
        return;
    }
    printf("%s=OK TOOL=%s\n", label,
           object->do_DefaultTool == NULL || object->do_DefaultTool[0] == '\0'
               ? "<unset>" : object->do_DefaultTool);
    FreeDiskObject(object);
}

int main(int argument_count, char **arguments)
{
    static DeficonType type;
    static IconResolver resolver;
    IconMutationRoots roots;
    IconMutationRequest request;
    IconMutationReport report;
    IconMutationStatus status;
    char active_path[DEFICONS_ICON_PATH_MAX];
    char persistent_path[DEFICONS_ICON_PATH_MAX];

    if (argument_count != 7)
    {
        fprintf(stderr,
                "Usage: TestSaveMatrix CASE APPLY|SAVE|DRYRUN REPLACE|NO_REPLACE "
                "source.info active-root persistent-root\n");
        return RETURN_ERROR;
    }
    if (!icon_resolver_open_library())
    {
        return RETURN_ERROR;
    }
    memset(&type, 0, sizeof(type));
    strcpy(type.type_name, "probe");
    type.parent_index = -1;
    type.generation = 1;
    memset(&resolver, 0, sizeof(resolver));
    memset(&request, 0, sizeof(request));
    roots.active = arguments[5];
    roots.persistent = arguments[6];
    request.kind = ICON_MUTATION_SETICON;
    request.policy = ICON_MUTATION_USE_SOURCE;
    request.type_name = type.type_name;
    request.icon_path = arguments[4];
    request.replace = strcmp(arguments[3], "REPLACE") == 0;
    if (strcmp(arguments[2], "APPLY") == 0)
    {
        request.mode = ICON_MUTATION_APPLY;
    }
    else if (strcmp(arguments[2], "SAVE") == 0)
    {
        request.mode = ICON_MUTATION_SAVE;
    }
    else
    {
        request.mode = ICON_MUTATION_DRYRUN;
    }
    sprintf(active_path, "%s/def_probe.info", roots.active);
    sprintf(persistent_path, "%s/def_probe.info", roots.persistent);
    printf("CASE=%s MODE=%s REPLACE=%d\n", arguments[1], arguments[2],
           request.replace);
    print_icon("INITIAL_PERSISTENT", persistent_path);
    print_icon("INITIAL_ACTIVE", active_path);
    status = icon_mutation_run(
        &resolver, &type, 1, 0, &request, &roots,
        icon_clone_amiga_mutation_file_ops(), NULL, &report);
    printf("MUTATION=%s DOS=%ld ACTIVE_STATE=%s PERSISTENT_STATE=%s\n",
           icon_mutation_status_name(status), report.error_code,
           state_name(report.active_state), state_name(report.persistent_state));
    printf("ACTIVE_TX=%s PRIMARY=%ld CLEANUP=%ld ROLLBACK=%ld VERIFIED=%d\n",
           transaction_name(report.active_transaction.state),
           report.active_transaction.primary_error,
           report.active_transaction.cleanup_error,
           report.active_transaction.rollback_error,
           report.active_transaction.destination_verified);
    printf("PERSISTENT_TX=%s PRIMARY=%ld CLEANUP=%ld ROLLBACK=%ld VERIFIED=%d\n",
           transaction_name(report.persistent_transaction.state),
           report.persistent_transaction.primary_error,
           report.persistent_transaction.cleanup_error,
           report.persistent_transaction.rollback_error,
           report.persistent_transaction.destination_verified);
    printf("ACTIVE_BACKUP=%s PERSISTENT_BACKUP=%s\n",
           report.active_backup, report.persistent_backup);
    print_icon("FINAL_PERSISTENT", persistent_path);
    print_icon("FINAL_ACTIVE", active_path);
    icon_resolver_close_library();
    return status == ICON_MUTATION_SUCCESS ? RETURN_OK : RETURN_ERROR;
}
