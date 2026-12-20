#ifndef TEST_CONVERT_FILES_H
#define TEST_CONVERT_FILES_H
#include <Types.h>
typedef struct { short vRefNum; long parID; unsigned char name[64]; } FSSpec;
#define FOUR_CHAR_CODE(x) (x)
#define fsRdWrPerm 3
OSErr FSMakeFSSpec(short,long,const unsigned char *,FSSpec *);
OSErr FSpCreate(const FSSpec *,unsigned long,unsigned long,short);
OSErr FSpOpenDF(const FSSpec *,short,short *);
OSErr FSpDelete(const FSSpec *);
OSErr FSpRename(const FSSpec *,const unsigned char *);
OSErr FSWrite(short,long *,const void *);
OSErr FSClose(short);
#endif
