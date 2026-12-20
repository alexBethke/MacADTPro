#include "directory.h"
#include <Files.h>
#include <Errors.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
static const char *names[] = { "GAME.WOZ", "BOOT.DSK" };
OSErr PBGetCatInfoSync(CInfoPBRec *pb)
{
    unsigned index = pb->hFileInfo.ioFDirIndex;
    size_t len;
    if (index < 1 || index > 20) return fnfErr;
    if (index > 2) {
        static char generated[16];
        snprintf(generated, sizeof(generated), "EXTRA%02u.DSK", index);
        len = strlen(generated);
        pb->hFileInfo.ioNamePtr[0] = len;
        memcpy(pb->hFileInfo.ioNamePtr + 1, generated, len);
        return noErr;
    }
    len = strlen(names[index - 1]);
    pb->hFileInfo.ioNamePtr[0] = len;
    memcpy(pb->hFileInfo.ioNamePtr + 1, names[index - 1], len);
    return noErr;
}
int main(void)
{
    ImageFolder folder = {0};
    unsigned char page[1024], selection[32];
    unsigned short number;
    unsigned char first[] = {0, 0};
    unsigned char retry[] = {1, 1, 3, 0, 0};
    unsigned char filter[] = {'*','.','W','O','Z',0,0};
    assert(!directoryPage(&folder, first, sizeof(first), page, &number));
    assert(strstr((char *)page, "GAME.WOZ"));
    assert(!directorySelection(1, 3, selection));
    assert(selection[0] == 8 && !memcmp(selection + 1, "GAME.WOZ", 8));
    {
        unsigned char second[] = {0, 1};
        assert(!directoryPage(&folder, second, sizeof(second), page, &number));
        assert(!directorySelection(1, 3, selection));
        assert(selection[0] == 8 && !memcmp(selection + 1, "GAME.WOZ", 8));
    }
    assert(!directoryPage(&folder, retry, sizeof(retry), page, &number));
    assert(strstr((char *)page, "GAME.WOZ"));
    assert(!directoryPage(&folder, filter, sizeof(filter), page, &number));
    assert(strstr((char *)page, "GAME.WOZ"));
    assert(!strstr((char *)page, "BOOT.DSK"));
    puts("Directory selection retry lists files and wildcard filtering remains intact");
    return 0;
}
