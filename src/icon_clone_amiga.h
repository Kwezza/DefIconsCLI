#ifndef DEFICONS_ICON_CLONE_AMIGA_H
#define DEFICONS_ICON_CLONE_AMIGA_H

#include "icon_clone.h"
#include "icon_mutation.h"

const IconCloneFileOps *icon_clone_amiga_file_ops(void);
IconMutationIconStatus icon_clone_amiga_inspect_icon(
	const char *path,
	char *default_tool,
	size_t default_tool_size,
	long *error_code_out,
	void *context);
int icon_clone_amiga_program_exists(const char *path,
									long *error_code_out,
									void *context);
IconMutationInstallStatus icon_clone_amiga_install_icon(
	const char *source_path,
	const char *destination_path,
	int override_default_tool,
	const char *default_tool,
	int replace,
	char *backup_path,
	size_t backup_path_size,
	long *error_code_out,
	void *context);
IconMutationInstallStatus icon_clone_amiga_install_icon_detailed(
	const char *source_path,
	const char *destination_path,
	int override_default_tool,
	const char *default_tool,
	int replace,
	char *backup_path,
	size_t backup_path_size,
	IconMutationTransaction *transaction_out,
	void *context);
IconMutationInstallStatus icon_clone_amiga_install_active_icon_detailed(
	const char *source_path,
	const char *destination_path,
	int override_default_tool,
	const char *default_tool,
	int replace,
	char *backup_path,
	size_t backup_path_size,
	IconMutationTransaction *transaction_out,
	void *context);
const IconMutationFileOps *icon_clone_amiga_mutation_file_ops(void);

#ifdef DEFICONS_ICON_NATIVE_FAULT_TEST
typedef enum IconCloneAmigaFault {
    ICON_CLONE_AMIGA_FAULT_NONE = 0,
    ICON_CLONE_AMIGA_FAULT_ACTIVE_BEFORE_WRITE,
    ICON_CLONE_AMIGA_FAULT_ACTIVE_AFTER_WRITE,
    ICON_CLONE_AMIGA_FAULT_ACTIVE_CORRUPT_WRITE,
    ICON_CLONE_AMIGA_FAULT_ACTIVE_VERIFY,
    ICON_CLONE_AMIGA_FAULT_RESTORE_WRITE,
    ICON_CLONE_AMIGA_FAULT_RESTORE_DELETE,
    ICON_CLONE_AMIGA_FAULT_RESTORE_LOCK,
    ICON_CLONE_AMIGA_FAULT_RECOVERY_CLEANUP,
    ICON_CLONE_AMIGA_FAULT_TEMP_COLLISIONS,
    ICON_CLONE_AMIGA_FAULT_TEMP_TERMINAL,
    ICON_CLONE_AMIGA_FAULT_DELETE_BACKUP,
    ICON_CLONE_AMIGA_FAULT_DELETE_RENAME,
    ICON_CLONE_AMIGA_FAULT_DELETE_VERIFY,
    ICON_CLONE_AMIGA_FAULT_DELETE_ROLLBACK,
    ICON_CLONE_AMIGA_FAULT_DELETE_HELD_CLEANUP,
    ICON_CLONE_AMIGA_FAULT_DELETE_DIRECTORY_CLEANUP
} IconCloneAmigaFault;

void icon_clone_amiga_test_set_fault(
    IconCloneAmigaFault fault,
    unsigned long count,
    long error_code);
void icon_clone_amiga_test_clear_fault(void);
int icon_clone_amiga_test_fault_triggered(void);
#endif

#endif
