#include "icon_clone_amiga.h"

#include <dos/dos.h>
#include <dos/dosextens.h>
#include <exec/libraries.h>
#include <proto/dos.h>
#include <stdio.h>
#include <string.h>

#define TEST_DIRECTORY "RAM:DefIconsCLICloneTest"
#define TEST_SOURCE "SYS:Prefs/Env-Archive/Sys/def_archive.info"
#define TEST_DESTINATION TEST_DIRECTORY "/def_test.info"
#define TEST_BUFFER_SIZE 512

static int files_equal(const char *left_path,
                       const char *right_path,
                       long *error_code_out)
{
    unsigned char left_buffer[TEST_BUFFER_SIZE];
    unsigned char right_buffer[TEST_BUFFER_SIZE];
    BPTR left;
    BPTR right;
    int equal = 0;

    left = Open((STRPTR)left_path, MODE_OLDFILE);
    if (left == 0)
    {
        *error_code_out = (long)IoErr();
        return 0;
    }
    right = Open((STRPTR)right_path, MODE_OLDFILE);
    if (right == 0)
    {
        *error_code_out = (long)IoErr();
        Close(left);
        return 0;
    }

    for (;;)
    {
        LONG left_size = Read(left, left_buffer, TEST_BUFFER_SIZE);
        LONG right_size = Read(right, right_buffer, TEST_BUFFER_SIZE);

        if (left_size < 0 || right_size < 0)
        {
            *error_code_out = (long)IoErr();
            goto cleanup;
        }
        if (left_size != right_size ||
            (left_size > 0 &&
             memcmp(left_buffer, right_buffer, (size_t)left_size) != 0))
        {
            *error_code_out = ERROR_OBJECT_WRONG_TYPE;
            goto cleanup;
        }
        if (left_size == 0)
        {
            equal = 1;
            break;
        }
    }

cleanup:
    if (DOSBase != NULL && DOSBase->dl_lib.lib_Version >= 36)
    {
        LONG left_closed = Close(left);
        LONG right_closed = Close(right);

        if (!left_closed || !right_closed)
        {
            *error_code_out = (long)IoErr();
            equal = 0;
        }
    }
    else
    {
        Close(left);
        Close(right);
    }
    return equal;
}

int main(void)
{
    const IconCloneFileOps *file_ops = icon_clone_amiga_file_ops();
    BPTR lock;
    char canonical[DEFICONS_ICON_PATH_MAX];
    long error_code = 0;
    int destination_created = 0;
    int directory_created = 0;
    int result = 20;
    IconClonePathStatus path_status;

    lock = Lock((STRPTR)TEST_DIRECTORY, ACCESS_READ);
    if (lock != 0)
    {
        UnLock(lock);
        fprintf(stderr, "Test directory already exists; refusing to reuse it\n");
        return 20;
    }
    if (IoErr() != ERROR_OBJECT_NOT_FOUND &&
        IoErr() != ERROR_DIR_NOT_FOUND)
    {
        fprintf(stderr, "Cannot inspect test directory (DOS error %ld)\n",
                (long)IoErr());
        return 20;
    }

    lock = CreateDir((STRPTR)TEST_DIRECTORY);
    if (lock == 0)
    {
        fprintf(stderr, "Cannot create test directory (DOS error %ld)\n",
                (long)IoErr());
        return 20;
    }
    UnLock(lock);
    directory_created = 1;

    path_status = file_ops->inspect(TEST_SOURCE, canonical,
                                    sizeof(canonical), &error_code, NULL);
    if (path_status != ICON_CLONE_PATH_FOUND)
    {
        fprintf(stderr, "Source inspection failed (DOS error %ld)\n",
                error_code);
        goto cleanup;
    }
    if (file_ops->copy_verified(TEST_SOURCE, TEST_DESTINATION,
                                &destination_created, &error_code, NULL) !=
        ICON_CLONE_COPY_SUCCESS)
    {
        fprintf(stderr, "Disposable copy failed (DOS error %ld)\n",
                error_code);
        goto cleanup;
    }
    if (!files_equal(TEST_SOURCE, TEST_DESTINATION, &error_code))
    {
        fprintf(stderr, "Disposable copy differs from source\n");
        goto cleanup;
    }
    printf("PASS disposable icon copied byte-for-byte\n");

    {
        int second_destination_created = 0;
        if (file_ops->copy_verified(TEST_SOURCE, TEST_DESTINATION,
                                    &second_destination_created,
                                    &error_code, NULL) !=
                ICON_CLONE_COPY_FAILED ||
            second_destination_created)
        {
            fprintf(stderr, "Existing disposable destination was not refused\n");
            goto cleanup;
        }
    }
    if (!files_equal(TEST_SOURCE, TEST_DESTINATION, &error_code))
    {
        fprintf(stderr, "Existing disposable destination changed\n");
        goto cleanup;
    }
    printf("PASS existing destination was not overwritten\n");
    result = 0;

cleanup:
    if (destination_created && !DeleteFile((STRPTR)TEST_DESTINATION))
    {
        fprintf(stderr, "Could not remove test icon (DOS error %ld)\n",
                (long)IoErr());
        result = 20;
    }
    if (directory_created && !DeleteFile((STRPTR)TEST_DIRECTORY))
    {
        fprintf(stderr, "Could not remove test directory (DOS error %ld)\n",
                (long)IoErr());
        result = 20;
    }
    return result;
}
