#ifndef DEFICONS_TEST_DIAGNOSTIC_COMMON_H
#define DEFICONS_TEST_DIAGNOSTIC_COMMON_H

#include <dos/dos.h>
#include <stddef.h>

#define DIAG_PATH_MAX 512
#define DIAG_BLOCK_SIZE 512
#define DIAG_GUARD_SIZE 16

int diagnostic_iterations(const char *text, unsigned long *value);
void diagnostic_join_path(const char *parent, const char *name,
                          char *path, size_t path_size);
int diagnostic_ensure_directory(const char *path);
int diagnostic_remove_file(const char *path);
void diagnostic_fill(unsigned char *data, size_t size,
                    unsigned long salt);
int diagnostic_guards_ok(const unsigned char *buffer);
void diagnostic_guard_buffer(unsigned char *buffer, size_t payload_size);
int diagnostic_write_file(const char *path, const unsigned char *data,
                          size_t size);
int diagnostic_file_equals(const char *path, const unsigned char *data,
                           size_t size);
int diagnostic_create_pattern_file(const char *path, size_t size,
                                   unsigned long salt);
int diagnostic_progress_open(const char *path);
int diagnostic_progress(const char *format, ...);
void diagnostic_progress_close(void);

#endif
