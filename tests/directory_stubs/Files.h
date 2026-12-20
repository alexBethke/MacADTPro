#ifndef TEST_DIRECTORY_FILES_H
#define TEST_DIRECTORY_FILES_H
#include <Types.h>
typedef unsigned char *StringPtr;
typedef struct {
    StringPtr ioNamePtr;
    short ioVRefNum, ioFDirIndex;
    long ioDirID;
    unsigned char ioFlAttrib;
} TestHFileInfo;
typedef union { TestHFileInfo hFileInfo; } CInfoPBRec;
OSErr PBGetCatInfoSync(CInfoPBRec *);
#endif
