/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef MACADTPRO_WOZ_H
#define MACADTPRO_WOZ_H
#include <stdint.h>
#define WOZ_TRACKS 35
#define WOZ_TRACK_BYTES 8192
/* Reader returns 0 on success or the underlying I/O error. */
typedef int (*WozReader)(void *, long, long, unsigned char *);
typedef struct {
    uint32_t offset[WOZ_TRACKS], bits[WOZ_TRACKS];
    unsigned char raw[WOZ_TRACK_BYTES];
} WozImage;
/* 0 = success, 1 = unsupported/corrupt image, negative = reader error.
 * Open validates every sector before the client may start writing a disk.
 * Output tracks contain eight consecutive ProDOS-order blocks.
 */
int wozOpen(WozImage *, WozReader, void *, long, unsigned char track[4096]);
int wozReadTrack(WozImage *, WozReader, void *, unsigned, unsigned char track[4096]);
#endif
