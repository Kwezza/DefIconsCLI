#ifndef DEFICONS_TEST_HOST_DOS_PROTO_H
#define DEFICONS_TEST_HOST_DOS_PROTO_H

#include <dos/dos.h>

BPTR Open(STRPTR path, LONG mode);
LONG Close(BPTR file);
LONG Read(BPTR file, APTR buffer, LONG length);
LONG Write(BPTR file, APTR buffer, LONG length);
LONG Flush(BPTR file);
BPTR Lock(STRPTR path, LONG mode);
void UnLock(BPTR lock);
LONG SameLock(BPTR left, BPTR right);
BPTR CreateDir(STRPTR path);
LONG DeleteFile(STRPTR path);
LONG Rename(STRPTR source, STRPTR destination);
void DateStamp(struct DateStamp *stamp);
LONG IoErr(void);
BPTR Output(void);
LONG FPrintf(BPTR file, const char *format, ...);

#endif
