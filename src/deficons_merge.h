#ifndef DEFICONS_MERGE_H
#define DEFICONS_MERGE_H

#include <stddef.h>

#include "deficons_json_import.h"
#include "deficons_parser.h"

typedef enum DeficonsMergePosition {
    DEFICONS_MERGE_LAST_CHILD = 0,
    DEFICONS_MERGE_FIRST_CHILD,
    DEFICONS_MERGE_BEFORE_TYPE,
    DEFICONS_MERGE_AFTER_TYPE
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
    DEFICONS_MERGE_EDITOR_COMPATIBILITY,
    DEFICONS_MERGE_TYPE_LIMIT,
    DEFICONS_MERGE_SIZE_LIMIT,
    DEFICONS_MERGE_SERIALIZER_ERROR,
    DEFICONS_MERGE_VALIDATION_ERROR,
    DEFICONS_MERGE_OUT_OF_MEMORY,
    DEFICONS_MERGE_TYPE_NOT_FOUND,
    DEFICONS_MERGE_AMBIGUOUS_TYPE,
    DEFICONS_MERGE_TYPE_HAS_CHILDREN,
    DEFICONS_MERGE_EMPTY_DATABASE,
    DEFICONS_MERGE_REFERENCE_NOT_FOUND,
    DEFICONS_MERGE_AMBIGUOUS_REFERENCE,
    DEFICONS_MERGE_REFERENCE_NOT_SIBLING,
    DEFICONS_MERGE_REFERENCE_IS_IMPORTED,
    DEFICONS_MERGE_REFERENCE_IS_PARENT,
    DEFICONS_MERGE_PARENT_MISMATCH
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

typedef struct DeficonsDeleteResult {
    DeficonsDatabase *database;
    size_t deleted_index;
    size_t original_type_count;
} DeficonsDeleteResult;

typedef struct DeficonsReplaceResult {
    DeficonsDatabase *database;
    size_t replaced_index;
    size_t original_type_count;
    size_t original_record_size;
    size_t replacement_record_size;
    size_t immediate_child_count;
    size_t descendant_count;
    int name_spelling_preserved;
    int identical_record;
} DeficonsReplaceResult;

DeficonsMergeStatus deficons_merge_insert_type(
    const DeficonsDatabase *destination,
    const DeficonsJsonImportType *imported,
    DeficonsMergePosition position,
    const char *reference_type,
    DeficonsMergeResult *result_out,
    DeficonsMergeError *error_out);

DeficonsMergeStatus deficons_merge_delete_leaf(
    const DeficonsDatabase *source,
    const char *type_name,
    DeficonsDeleteResult *result_out,
    DeficonsMergeError *error_out);

DeficonsMergeStatus deficons_merge_replace_type(
    const DeficonsDatabase *source,
    const DeficonsJsonImportType *imported,
    DeficonsReplaceResult *result_out,
    DeficonsMergeError *error_out);

void deficons_merge_result_free(DeficonsMergeResult *result);
void deficons_delete_result_free(DeficonsDeleteResult *result);
void deficons_replace_result_free(DeficonsReplaceResult *result);
const char *deficons_merge_status_message(DeficonsMergeStatus status);

#endif
