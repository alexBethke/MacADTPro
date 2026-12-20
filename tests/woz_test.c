#include "woz.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int failRead;
static int readFile(void *context, long offset, long count, unsigned char *data)
{
    FILE *f = context;
    if (failRead) return -39;
    if (fseek(f, offset, SEEK_SET) || fread(data, 1, count, f) != (size_t)count) return -39;
    return 0;
}
int main(int argc, char **argv)
{
    static WozImage image;
    unsigned char track[4096], expected[4096];
    FILE *input, *reference;
    long length;
    unsigned t;
    int result;
    assert(argc == 4);
    input = fopen(argv[1], "rb"); assert(input);
    assert(!fseek(input, 0, SEEK_END)); length = ftell(input);
    failRead = !strcmp(argv[3], "io");
    result = wozOpen(&image, readFile, input, length, track);
    if (!strcmp(argv[3], "invalid")) { assert(result == 1); }
    else if (!strcmp(argv[3], "io")) { assert(result == -39); }
    else {
        assert(!result);
        reference = fopen(argv[2], "rb"); assert(reference);
        /* Read backwards as well as across every track to exercise the index. */
        for (t = WOZ_TRACKS; t-- > 0;) {
            assert(!wozReadTrack(&image, readFile, input, t, track));
            assert(!fseek(reference, t * 4096L, SEEK_SET));
            assert(fread(expected, 1, sizeof(expected), reference) == sizeof(expected));
            assert(!memcmp(track, expected, sizeof(track)));
        }
        assert(wozReadTrack(&image, readFile, input, 35, track) == 1);
        fclose(reference);
    }
    fclose(input);
    return 0;
}
