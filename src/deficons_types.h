#ifndef DEFICONS_TYPES_H
#define DEFICONS_TYPES_H

#define DEFICONS_MAX_TYPE_NAME 256
#define DEFICONS_MAX_TYPES 512
#define DEFICONS_MAX_GENERATION 128
#define DEFICONS_MAX_DATABASE_SIZE (128UL * 1024UL)

typedef struct DeficonType {
    char type_name[DEFICONS_MAX_TYPE_NAME];
    int parent_index;
    unsigned int generation;
    int has_children;
} DeficonType;

#endif
