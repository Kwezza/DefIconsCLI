#ifndef DEFICONS_COMMANDS_H
#define DEFICONS_COMMANDS_H

#include <stddef.h>
#include "deficons_types.h"
#include "icon_resolver.h"
#include "icon_clone.h"
#include "icon_mutation.h"
#include "deficons_check.h"
#include "deficons_test.h"

typedef enum DeficonsListMode {
    DEFICONS_LIST_TREE = 0,
    DEFICONS_LIST_FLAT,
    DEFICONS_LIST_VERBOSE,
    DEFICONS_LIST_ICONS,
    DEFICONS_LIST_INHERITED
} DeficonsListMode;

#define COMMAND_OUTPUT_ERROR 0
#define COMMAND_SUCCESS 1
#define COMMAND_RESOLUTION_ERROR 2
#define COMMAND_OUT_OF_MEMORY -1
#define COMMAND_UNSUPPORTED -2
#define COMMAND_WARNINGS 3

int command_list(const DeficonType *types,
                 size_t count,
                 DeficonsListMode mode,
                 const char *database_source);
int command_list_icons(IconResolver *resolver,
                       const DeficonType *types,
                       size_t count,
                       const char *database_source);
int command_list_inherited(IconResolver *resolver,
                           const DeficonType *types,
                           size_t count,
                           const char *database_source);
int command_info(IconResolver *resolver,
                 const DeficonType *types,
                 size_t count,
                 size_t type_index,
                 const char *database_source);
int command_cloneicon(const IconCloneReport *report,
                      const char *database_source);
int command_icon_mutation(const IconMutationReport *report,
                          const char *database_source);
int command_check(const DeficonsDatabase *database,
                  IconResolver *resolver,
                  size_t selected_type_index,
                  int check_selected_type,
                  int verbose,
                  DeficonsCheckToolProbeFn tool_probe,
                  void *tool_probe_context,
                  const char *database_source);
int command_check_all(const DeficonsDatabase *database,
                      IconResolver *resolver,
                      int verbose,
                      int quiet,
                      DeficonsCheckToolProbeFn tool_probe,
                      void *tool_probe_context,
                      DeficonsCheckRecoveryProbeFn recovery_probe,
                      const DeficonsCheckDatabaseScope *active_database,
                      const DeficonsCheckDatabaseScope *persistent_database,
                      const char *database_source);
int command_test(const DeficonsTestReport *report,
                 const char *expected_type,
                 const DeficonType *types,
                 size_t type_count,
                 const IconResolution *active_resolution,
                 const IconResolution *persistent_resolution,
                 const char *database_source);

#endif
