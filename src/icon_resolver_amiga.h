#ifndef DEFICONS_ICON_RESOLVER_AMIGA_H
#define DEFICONS_ICON_RESOLVER_AMIGA_H

#include "icon_resolver.h"

int icon_resolver_open_library(void);
void icon_resolver_close_library(void);
unsigned int icon_resolver_library_version(void);
void *icon_resolver_library_context(void);
IconProbeStatus icon_resolver_probe_amiga(const char *icon_path_without_info,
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
                                          void *context);

#endif
