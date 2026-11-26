#ifndef DEFICONS_TEST_AMIGA_H
#define DEFICONS_TEST_AMIGA_H

#include "deficons_test.h"

DeficonsTestIdentificationStatus deficons_test_identify_amiga(
    const char *file_path,
    DeficonsTestReport *report);

int deficons_test_load_template_amiga(const char *type_name,
                                     DeficonsTestIcon *icon);

#endif
