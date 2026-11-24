#ifndef DEFICONS_IMPORTED_TYPE_H
#define DEFICONS_IMPORTED_TYPE_H

#include <stddef.h>

#include "deficons_types.h"

typedef struct DeficonsImportedType {
    char type_name[DEFICONS_MAX_TYPE_NAME];
    char parent_name[DEFICONS_MAX_TYPE_NAME];
    int has_parent;
    unsigned char *record;
    size_t record_size;
    size_t action_count;
} DeficonsImportedType;

#endif
