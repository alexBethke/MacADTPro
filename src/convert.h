#ifndef MACADTPRO_CONVERT_H
#define MACADTPRO_CONVERT_H
#include "image_folder.h"
/* Returns 0 on success, 1 for unsupported WOZ, 2 for existing destination,
   or 3 for a Mac file error (written to macError). */
int convertWozToDsk(const ImageFolder *folder, const unsigned char *sourceName,
                    unsigned char destinationName[32], OSErr *macError);
#endif
