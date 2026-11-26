#ifndef DEFICONS_TEST_PRODUCTION_WRAPPERS_H
#define DEFICONS_TEST_PRODUCTION_WRAPPERS_H

#include <dos/dos.h>
#include <stddef.h>

int deficons_diagnostic_write_all(BPTR file,
                                  const unsigned char *data,
                                  size_t size,
                                  LONG *dos_error);
int deficons_diagnostic_copy_file(const char *source,
                                  const char *destination,
                                  LONG *dos_error);
int deficons_diagnostic_output_bytes_equal(const char *path,
                                           const unsigned char *data,
                                           size_t size,
                                           LONG *dos_error);

#endif
