#include "icon_clone_amiga.h"
#include "icon_resolver_amiga.h"

#include <dos/dos.h>
#include <proto/dos.h>
#include <proto/icon.h>
#include <stdio.h>
#include <string.h>
#include <workbench/icon.h>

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
            return "UNKNOWN";
    }
}

static void print_tool(const char *label, const char *info_path)
{
    char base[DEFICONS_ICON_PATH_MAX];
    size_t length = strlen(info_path);
    struct DiskObject *object;

    if (length <= 5 || length >= sizeof(base))
    {
        printf("%s=MISSING\n", label);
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
    printf("%s=OK TOOL=%s\n", label,
           object->do_DefaultTool == NULL
               ? "<unset>" : object->do_DefaultTool);
    FreeDiskObject(object);
}

int main(int argument_count, char **arguments)
{
    IconMutationRoots roots;
    IconMutationRequest request;
    IconMutationReport report;
    IconMutationStatus status;
    IconResolver resolver;
    DeficonType type;
    char active[DEFICONS_ICON_PATH_MAX];
    char persistent[DEFICONS_ICON_PATH_MAX];

    if (argument_count != 5)
    {
        fprintf(stderr,
                "Usage: TestExternalLinkTransaction APPLY|SAVE source.info active-root archive-root\n");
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
    memset(&report, 0, sizeof(report));
    roots.active = arguments[3];
    roots.persistent = arguments[4];
    request.kind = ICON_MUTATION_SETICON;
    request.mode = strcmp(arguments[1], "SAVE") == 0
        ? ICON_MUTATION_SAVE : ICON_MUTATION_APPLY;
    request.policy = ICON_MUTATION_USE_SOURCE;
    request.type_name = type.type_name;
    request.icon_path = arguments[2];
    request.replace = 1;
    sprintf(active, "%s/def_probe.info", roots.active);
    sprintf(persistent, "%s/def_probe.info", roots.persistent);

    print_tool("INITIAL_ACTIVE", active);
    print_tool("INITIAL_PERSISTENT", persistent);
    status = icon_mutation_run(
        &resolver, &type, 1, 0, &request, &roots,
        icon_clone_amiga_mutation_file_ops(), NULL, &report);
    printf("STATUS=%s PRIMARY=%ld ACTIVE=%s DOS=%ld CLEANUP=%ld "
           "ROLLBACK=%ld VERIFIED=%d\n",
           icon_mutation_status_name(status), report.error_code,
           transaction_name(report.active_transaction.state),
           report.active_transaction.primary_error,
           report.active_transaction.cleanup_error,
           report.active_transaction.rollback_error,
           report.active_transaction.destination_verified);
    printf("PERSISTENT=%s DOS=%ld VERIFIED=%d\n",
           transaction_name(report.persistent_transaction.state),
           report.persistent_transaction.primary_error,
           report.persistent_transaction.destination_verified);
    print_tool("FINAL_ACTIVE", active);
    print_tool("FINAL_PERSISTENT", persistent);
    icon_resolver_close_library();
    return status == ICON_MUTATION_SUCCESS ? RETURN_OK : RETURN_ERROR;
}
