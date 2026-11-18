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
const IconMutationFileOps *icon_clone_amiga_mutation_file_ops(void);

#endif
