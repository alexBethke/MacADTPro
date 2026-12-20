/* SPDX-License-Identifier: GPL-2.0-or-later */
#include "convert.h"
#include "image.h"
#include <Files.h>
#include <Errors.h>
#include <Script.h>
#include <string.h>
#include <ctype.h>

static int wozName(const unsigned char *name, unsigned char destination[32])
{
    unsigned length = name[0], i;
    if (length < 5 || length > 31 || name[length - 3] != '.') return 0;
    for (i = 0; i < 3; ++i)
        if (toupper(name[length - 2 + i]) != "WOZ"[i]) return 0;
    length -= 4;
    if (length > 27) length = 27;
    destination[0] = length + 4;
    memcpy(destination + 1, name + 1, length);
    memcpy(destination + 1 + length, ".dsk", 4);
    return 1;
}

int convertWozToDsk(const ImageFolder *folder, const unsigned char *sourceName,
                    unsigned char destinationName[32], OSErr *macError)
{
    static const unsigned char first[] = {0,13,11,9,7,5,3,1};
    static const unsigned char second[] = {14,12,10,8,6,4,2,15};
    static const unsigned char tempName[] = {20,'M','a','c','A','D','T','P','r','o',' ','C','o','n','v','e','r','t','i','n','g'};
    static DiskImage image;
    FSSpec destination, temporary;
    short ref = 0;
    static unsigned char prodos[4096], dos[4096];
    unsigned track, block;
    OSErr error = noErr, cleanup;
    int result = 3, created = 0;
    *macError = noErr;
    if (!wozName(sourceName, destinationName)) return 1;
    memset(&image, 0, sizeof(image));
    result = imageOpen(folder, sourceName, &image);
    if (result) {
        if (result == 2) { *macError = image.openError; return 3; }
        return 1;
    }
    error = FSMakeFSSpec(folder->volume, folder->directory, destinationName, &destination);
    if (error != fnfErr) {
        result = error == noErr ? 2 : 3;
        if (result == 3) *macError = error;
        goto done;
    }
    error = FSMakeFSSpec(folder->volume, folder->directory, tempName, &temporary);
    if (error != fnfErr) { result = error == noErr ? 2 : 3; goto done; }
    error = FSpCreate(&temporary, FOUR_CHAR_CODE('MADP'), FOUR_CHAR_CODE('dImg'), smSystemScript);
    if (error) goto done;
    created = 1;
    error = FSpOpenDF(&temporary, fsRdWrPerm, &ref);
    if (error) goto done;
    for (track = 0; track < WOZ_TRACKS; ++track) {
        long count = sizeof(dos);
        error = imageRead(&image, track * 8, 8, prodos);
        if (error) goto done;
        for (block = 0; block < 8; ++block) {
            memcpy(dos + first[block] * 256, prodos + block * 512, 256);
            memcpy(dos + second[block] * 256, prodos + block * 512 + 256, 256);
        }
        error = FSWrite(ref, &count, dos);
        if (error) goto done;
        if (count != sizeof(dos)) { error = dskFulErr; goto done; }
    }
    error = FSClose(ref); ref = 0;
    if (error) goto done;
    error = FSpRename(&temporary, destination.name);
    if (error) goto done;
    created = 0;
    result = 0;
done:
    if (ref) { cleanup = FSClose(ref); if (!error) error = cleanup; }
    if (created) { cleanup = FSpDelete(&temporary); if (!error) error = cleanup; }
    cleanup = imageClose(&image); if (!error) error = cleanup;
    if (error) { *macError = error; result = 3; }
    return result;
}
