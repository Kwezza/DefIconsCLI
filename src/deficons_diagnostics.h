#ifndef DEFICONS_DIAGNOSTICS_H
#define DEFICONS_DIAGNOSTICS_H

int deficons_diagnostic_printf(const char *format, ...);
int deficons_diagnostic_dos_error(long error_code);
int deficons_dos_error_text(long error_code, char *buffer,
                            unsigned long buffer_size);

#endif
