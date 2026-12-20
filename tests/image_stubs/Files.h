#ifndef TEST_IMAGE_FILES_H
#define TEST_IMAGE_FILES_H
#include <Types.h>
typedef unsigned char *StringPtr;
typedef struct {
    short ioRefNum, ioPermssn, ioVRefNum, ioPosMode;
    StringPtr ioNamePtr;
    long ioDirID, ioReqCount, ioActCount, ioPosOffset;
    Ptr ioBuffer, ioMisc;
} TestIOParam;
typedef union { TestIOParam ioParam, fileParam; } ParamBlockRec;
typedef ParamBlockRec HParamBlockRec;
#define fsRdPerm 1
#define fsFromStart 1
OSErr PBCloseSync(ParamBlockRec *);
OSErr PBHOpenDFSync(HParamBlockRec *);
OSErr PBGetEOFSync(ParamBlockRec *);
OSErr PBReadSync(ParamBlockRec *);
#endif
