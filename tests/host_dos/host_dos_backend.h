#ifndef DEFICONS_TEST_HOST_DOS_BACKEND_H
#define DEFICONS_TEST_HOST_DOS_BACKEND_H

#include <stddef.h>

typedef enum HostDosFaultOperation {
    HOST_DOS_FAULT_NONE = 0,
    HOST_DOS_FAULT_OPEN,
    HOST_DOS_FAULT_READ,
    HOST_DOS_FAULT_WRITE,
    HOST_DOS_FAULT_FLUSH,
    HOST_DOS_FAULT_CLOSE,
    HOST_DOS_FAULT_LOCK,
    HOST_DOS_FAULT_CREATE_DIR,
    HOST_DOS_FAULT_DELETE,
    HOST_DOS_FAULT_RENAME
} HostDosFaultOperation;

typedef enum HostDosFaultBehavior {
    HOST_DOS_FAULT_FAIL = 0,
    HOST_DOS_FAULT_PARTIAL
} HostDosFaultBehavior;

void host_dos_configure(const char *env_root,
                        const char *envarc_root,
                        const char *sys_root);
int host_dos_add_assignment(const char *name, const char *root);
void host_dos_reset_faults(void);
void host_dos_reset_activity(void);
int host_dos_add_fault(HostDosFaultOperation operation,
                       const char *source_match,
                       const char *destination_match,
                       int exact_match,
                       size_t occurrence,
                       HostDosFaultBehavior behavior);
int host_dos_fault_was_triggered(int fault_id);
int host_dos_rename_rank(const char *destination);
size_t host_dos_create_dir_count(void);
size_t host_dos_live_lock_count(void);
void host_dos_resolve_path(const char *path,
                           char *resolved,
                           size_t resolved_size);

#endif
