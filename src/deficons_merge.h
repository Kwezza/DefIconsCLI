#ifndef DEFICONS_MERGE_H
#define DEFICONS_MERGE_H

#include <stddef.h>

#include "deficons_json_import.h"
#include "deficons_parser.h"

typedef enum DeficonsMergePosition {
    DEFICONS_MERGE_LAST_CHILD = 0
} DeficonsMergePosition;

typedef enum DeficonsMergeStatus {
    DEFICONS_MERGE_OK = 0,
    DEFICONS_MERGE_INVALID_ARGUMENT,
    DEFICONS_MERGE_INVALID_DATABASE,
    DEFICONS_MERGE_INVALID_IMPORTED_TYPE,
    DEFICONS_MERGE_PARENT_NOT_FOUND,
    DEFICONS_MERGE_AMBIGUOUS_PARENT,
    DEFICONS_MERGE_DUPLICATE_TYPE,
    DEFICONS_MERGE_SELF_PARENT,
    DEFICONS_MERGE_UNSUPPORTED_DEPTH,
    DEFICONS_MERGE_TYPE_LIMIT,
    DEFICONS_MERGE_SIZE_LIMIT,
    DEFICONS_MERGE_SERIALIZER_ERROR,
    DEFICONS_MERGE_VALIDATION_ERROR,
    DEFICONS_MERGE_OUT_OF_MEMORY
} DeficonsMergeStatus;

typedef struct DeficonsMergeError {
    DeficonsMergeStatus status;
    size_t offset;
    unsigned long detail;
} DeficonsMergeError;

typedef struct DeficonsMergeResult {
    DeficonsDatabase *database;
    size_t parent_index;
    size_t inserted_index;
    size_t original_type_count;
} DeficonsMergeResult;

DeficonsMergeStatus deficons_merge_insert_type(
    const DeficonsDatabase *destination,
    const DeficonsJsonImportType *imported,
    DeficonsMergePosition position,
    DeficonsMergeResult *result_out,
    DeficonsMergeError *error_out);

void deficons_merge_result_free(DeficonsMergeResult *result);
const char *deficons_merge_status_message(DeficonsMergeStatus status);

#endif
