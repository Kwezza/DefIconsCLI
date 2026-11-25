#ifndef DEFICONS_TEST_NATIVE_DOS_FAULTS_H
#define DEFICONS_TEST_NATIVE_DOS_FAULTS_H

#include <dos/dos.h>
#include <stddef.h>

typedef enum NativeDosFaultOperation {
    NATIVE_DOS_FAULT_OPEN = 0,
    NATIVE_DOS_FAULT_READ,
    NATIVE_DOS_FAULT_WRITE,
    NATIVE_DOS_FAULT_FLUSH,
    NATIVE_DOS_FAULT_CLOSE,
    NATIVE_DOS_FAULT_LOCK,
    NATIVE_DOS_FAULT_CREATE_DIR,
    NATIVE_DOS_FAULT_DELETE,
    NATIVE_DOS_FAULT_RENAME
} NativeDosFaultOperation;

void native_dos_fault_reset(void);
int native_dos_fault_add(NativeDosFaultOperation operation,
                         const char *source_match,
                         const char *destination_match,
                         size_t occurrence);
int native_dos_fault_triggered(int fault);

BPTR native_dos_open(CONST_STRPTR name, LONG mode);
LONG native_dos_read(BPTR file, APTR buffer, LONG length);
LONG native_dos_write(BPTR file, CONST_APTR buffer, LONG length);
LONG native_dos_flush(BPTR file);
LONG native_dos_close(BPTR file);
BPTR native_dos_lock(CONST_STRPTR name, LONG mode);
void native_dos_unlock(BPTR lock);
LONG native_dos_same_lock(BPTR left, BPTR right);
BPTR native_dos_create_dir(CONST_STRPTR name);
LONG native_dos_delete_file(CONST_STRPTR name);
LONG native_dos_rename(CONST_STRPTR old_name, CONST_STRPTR new_name);

#undef Open
#undef Read
#undef Write
#undef Flush
#undef Close
#undef Lock
#undef UnLock
#undef SameLock
#undef CreateDir
#undef DeleteFile
#undef Rename
#define Open native_dos_open
#define Read native_dos_read
#define Write native_dos_write
#define Flush native_dos_flush
#define Close native_dos_close
#define Lock native_dos_lock
#define UnLock native_dos_unlock
#define SameLock native_dos_same_lock
#define CreateDir native_dos_create_dir
#define DeleteFile native_dos_delete_file
#define Rename native_dos_rename

#endif
