#include "image.h"
#include <Files.h>
#include <Errors.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
static FILE *source;
static const char *sourcePath;
static unsigned reads;
static int corrupt, failRead;
OSErr PBCloseSync(ParamBlockRec *pb)
{ assert(pb->ioParam.ioRefNum == 1); assert(!fclose(source)); source = NULL; return 0; }
OSErr PBHOpenDFSync(HParamBlockRec *pb)
{ source = fopen(sourcePath, "rb"); assert(source); pb->ioParam.ioRefNum = 1; return 0; }
OSErr PBGetEOFSync(ParamBlockRec *pb)
{ assert(!fseek(source, 0, SEEK_END)); pb->ioParam.ioMisc = (Ptr)ftell(source); return 0; }
OSErr PBReadSync(ParamBlockRec *pb)
{
    ++reads;
    if (failRead) return -39;
    assert(!fseek(source, pb->ioParam.ioPosOffset, SEEK_SET));
    pb->ioParam.ioActCount = fread(pb->ioParam.ioBuffer, 1, pb->ioParam.ioReqCount, source);
    if (corrupt && pb->ioParam.ioPosOffset == 0) pb->ioParam.ioBuffer[0] = 0;
    return 0;
}
int main(int argc, char **argv)
{
    static DiskImage image;
    unsigned char actual[20480], expected[20480];
    ImageFolder folder = {0};
    FILE *reference;
    unsigned start, count, before;
    assert(argc == 3); sourcePath = argv[1];
    reference = fopen(argv[2], "rb"); assert(reference);
    assert(!imageOpen(&folder, (const unsigned char *)"\10test.WoZ", &image));
    assert(image.blocks == 280 && image.woz && !image.dosOrder);
    before = reads;
    assert(!imageRead(&image, 279, 1, actual));
    assert(reads == before); /* Last track was cached by validation. */
    for (start = 0; start < 280; start += count) {
        count = 280 - start < 17 ? 280 - start : 17;
        assert(!imageRead(&image, start, count, actual));
        assert(fread(expected, 512, count, reference) == count);
        assert(!memcmp(actual, expected, count * 512));
    }
    assert(imageRead(&image, 279, 2, actual) == paramErr);
    assert(imageRead(&image, 0, 0, actual) == paramErr);
    assert(!imageClose(&image)); assert(!image.ref && !source);
    assert(imageRead(&image, 0, 1, actual) == paramErr);
    corrupt = 1;
    assert(imageOpen(&folder, (const unsigned char *)"\10test.woz", &image) == 4);
    assert(!image.ref && !image.blocks && !source);
    corrupt = 0; failRead = 1;
    assert(imageOpen(&folder, (const unsigned char *)"\10test.woz", &image) == 2);
    assert(image.openError == -39);
    assert(!image.ref && !image.blocks && !source);
    assert(!fclose(reference));
    puts("WOZ image reader: mixed-case extension, cached reads, track boundaries and bounds passed");
    return 0;
}
