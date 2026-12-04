#ifndef DEFICONS_ICON_TOOLTYPES_H
#define DEFICONS_ICON_TOOLTYPES_H

#include <stddef.h>

#define DEFICONS_TOOLTYPE_KEY_MAX 128
#define DEFICONS_TOOLTYPE_VALUE_MAX 1024

typedef enum IconToolTypeAction {
    ICON_TOOLTYPE_VALUE = 0,
    ICON_TOOLTYPE_FLAG,
    ICON_TOOLTYPE_ENABLE,
    ICON_TOOLTYPE_DISABLE,
    ICON_TOOLTYPE_DELETE
} IconToolTypeAction;

typedef enum IconToolTypeStatus {
    ICON_TOOLTYPE_OK = 0,
    ICON_TOOLTYPE_NO_CHANGE,
    ICON_TOOLTYPE_INVALID_KEY,
    ICON_TOOLTYPE_MALFORMED,
    ICON_TOOLTYPE_AMBIGUOUS,
    ICON_TOOLTYPE_NOT_FOUND,
    ICON_TOOLTYPE_PROTECTED,
    ICON_TOOLTYPE_TOO_LARGE,
    ICON_TOOLTYPE_OUT_OF_MEMORY
} IconToolTypeStatus;

typedef struct IconToolTypeChange {
    IconToolTypeAction action;
    const char *key;
    const char *value;
} IconToolTypeChange;

typedef struct IconToolTypeSummary {
    size_t application_count;
    size_t graphical_count;
    size_t malformed_count;
    size_t duplicate_count;
    char duplicate_key[DEFICONS_TOOLTYPE_KEY_MAX];
} IconToolTypeSummary;

int icon_tooltype_key_valid(const char *key);
int icon_tooltype_key_protected(const char *key);
int icon_tooltype_classify(const char *entry,
                           char *key,
                           size_t key_size,
                           int *disabled_out);
int icon_tooltype_summarize(char **tooltypes,
                            IconToolTypeSummary *summary);

IconToolTypeStatus icon_tooltype_transform(
    char **input,
    const IconToolTypeChange *change,
    char ***output_out);

IconToolTypeStatus icon_tooltype_merge_seticon(
    char **target,
    char **source,
    char ***output_out);

void icon_tooltype_free(char **tooltypes);
const char *icon_tooltype_status_name(IconToolTypeStatus status);

#endif
