/* SPDX-License-Identifier: GPL-2.0-or-later
 * WOZ container layout: John K. Morris, WOZ references 1.0 and 2.1,
 * https://applesaucefdc.com/woz/reference1/ and /woz/reference2/.
 * Standard Disk II 4-and-4 address and 6-and-2 data decoding.
 */
#include "woz.h"
#include <string.h>

static uint32_t le32(const unsigned char *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
        ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static unsigned le16(const unsigned char *p) { return p[0] | ((unsigned)p[1] << 8); }

/* Circular bitstream, MSB first. Stop after two revolutions, allowing a
 * sector split by the file's arbitrary track origin to be read in full. */
typedef struct {
    const unsigned char *data;
    uint32_t bits, position, consumed;
} Bits;
static int nibble(Bits *b)
{
    unsigned value = 0;
    while (b->consumed < b->bits * 2) {
        value = ((value << 1) | ((b->data[b->position >> 3] >>
            (7 - (b->position & 7))) & 1)) & 255;
        if (++b->position == b->bits) b->position = 0;
        ++b->consumed;
        if (value & 128) return (int)value;
    }
    return -1;
}
static int addressByte(Bits *b)
{
    int a = nibble(b), c = nibble(b);
    if (a < 0 || c < 0 || (a & 0xaa) != 0xaa || (c & 0xaa) != 0xaa) return -1;
    return ((a << 1) | 1) & c;
}
static int epilog(Bits *b)
{
    return nibble(b) == 0xde && nibble(b) == 0xaa;
}
static int sectorData(Bits *b, const unsigned char *inverse, unsigned char *out)
{
    unsigned char aux[86];
    unsigned i, previous = 0;
    int n;
    for (i = 0; i < 342; ++i) {
        n = nibble(b);
        if (n < 0 || inverse[n] == 255) return 0;
        previous ^= inverse[n];
        if (i < 86) aux[i] = previous;
        else {
            unsigned j = i - 86;
            unsigned low = (aux[j % 86] >> (2 * (j / 86))) & 3;
            out[j] = (previous << 2) | ((low & 1) << 1) | (low >> 1);
        }
    }
    n = nibble(b);
    return n >= 0 && inverse[n] == previous && epilog(b);
}
static int decode(const unsigned char *raw, uint32_t count, unsigned track,
                  unsigned char *out)
{
    static const unsigned char gcr[64] = {
        0x96,0x97,0x9a,0x9b,0x9d,0x9e,0x9f,0xa6,
        0xa7,0xab,0xac,0xad,0xae,0xaf,0xb2,0xb3,
        0xb4,0xb5,0xb6,0xb7,0xb9,0xba,0xbb,0xbc,
        0xbd,0xbe,0xbf,0xcb,0xcd,0xce,0xcf,0xd3,
        0xd6,0xd7,0xd9,0xda,0xdb,0xdc,0xdd,0xde,
        0xdf,0xe5,0xe6,0xe7,0xe9,0xea,0xeb,0xec,
        0xed,0xee,0xef,0xf2,0xf3,0xf4,0xf5,0xf6,
        0xf7,0xf9,0xfa,0xfb,0xfc,0xfd,0xfe,0xff
    };
    unsigned char inverse[256], data[256];
    Bits b;
    unsigned seen = 0, i, history = 0, gap = 0;
    int pending = -1, n;
    memset(inverse, 255, sizeof(inverse));
    for (i = 0; i < 64; ++i) inverse[gcr[i]] = i;
    b.data = raw; b.bits = count; b.position = b.consumed = 0;
    while ((n = nibble(&b)) >= 0) {
        history = ((history << 8) | (unsigned)n) & 0xffffff;
        if (++gap > 64) pending = -1;
        if (history == 0xd5aa96) {
            int volume = addressByte(&b), t = addressByte(&b);
            int s = addressByte(&b), check = addressByte(&b);
            if (volume < 0 || t != (int)track || s < 0 || s > 15 ||
                check != (volume ^ t ^ s) || !epilog(&b)) return 1;
            pending = s; gap = history = 0;
        } else if (history == 0xd5aaad && pending >= 0) {
            unsigned position = ((pending & 1) * 8 + (pending >> 1)) * 256;
            if (!sectorData(&b, inverse, data)) return 1;
            if ((seen & (1U << pending)) && memcmp(out + position, data, 256)) return 1;
            memcpy(out + position, data, 256);
            seen |= 1U << pending;
            pending = -1; history = 0;
            /* Stop after a full revolution of complete fields. Repeated
             * fields across the origin are checked too, when available. */
            if (seen == 0xffff && b.consumed >= count) return 0;
        }
    }
    return seen == 0xffff ? 0 : 1;
}
int wozReadTrack(WozImage *w, WozReader read, void *context, unsigned track,
                 unsigned char out[4096])
{
    int error;
    if (track >= WOZ_TRACKS || !w->bits[track] || w->bits[track] > WOZ_TRACK_BYTES * 8UL) return 1;
    error = read(context, (long)w->offset[track], (long)((w->bits[track] + 7) / 8), w->raw);
    return error ? error : decode(w->raw, w->bits[track], track, out);
}

int wozOpen(WozImage *w, WozReader read, void *context, long length,
            unsigned char out[4096])
{
    unsigned char header[12], info[60], map[160], entry[8];
    uint32_t position, size, trks = 0, trksSize = 0, expected, crc;
    unsigned flags = 0, version, t, i;
    int error;
    memset(w, 0, sizeof(*w));
    if (length < 256) return 1;
    error = read(context, 0, 12, header);
    if (error) return error;
    if (memcmp(header, "WOZ", 3) || (header[3] != '1' && header[3] != '2') ||
        memcmp(header + 4, "\xff\x0a\x0d\x0a", 4)) return 1;
    version = header[3] - '0';
    expected = le32(header + 8);
    if (expected) {
        crc = 0xffffffffUL;
        for (position = 12; position < (uint32_t)length; position += size) {
            size = (uint32_t)length - position;
            if (size > sizeof(w->raw)) size = sizeof(w->raw);
            error = read(context, (long)position, (long)size, w->raw);
            if (error) return error;
            for (i = 0; i < size; ++i) {
                unsigned bit;
                crc ^= w->raw[i];
                for (bit = 0; bit < 8; ++bit)
                    crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320UL : 0);
            }
        }
        if ((crc ^ 0xffffffffUL) != expected) return 1;
    }
    position = 12;
    while (position < (uint32_t)length) {
        if ((uint32_t)length - position < 8) return 1;
        error = read(context, (long)position, 8, header);
        if (error) return error;
        size = le32(header + 4); position += 8;
        if (size > (uint32_t)length - position) return 1;
        if (!memcmp(header, "INFO", 4)) {
            if ((flags & 1) || size != 60 || position != 20) return 1;
            error = read(context, (long)position, 60, info);
            if (error) return error;
            if (!info[0] || info[0] > 3 || info[1] != 1 ||
                (version == 1 && info[0] != 1) ||
                (version == 2 && (info[0] < 2 || info[37] != 1)) ||
                (info[0] >= 3 && (le16(info + 46) || le16(info + 48)))) return 1;
            flags |= 1;
        } else if (!memcmp(header, "TMAP", 4)) {
            if ((flags & 2) || size != 160) return 1;
            error = read(context, (long)position, 160, map);
            if (error) return error;
            flags |= 2;
        } else if (!memcmp(header, "TRKS", 4)) {
            if (flags & 4) return 1;
            trks = position; trksSize = size; flags |= 4;
        } else if (!memcmp(header, "FLUX", 4)) return 1;
        position += size;
    }
    if (flags != 7 || (version == 1 && (trksSize % 6656 || trksSize / 6656 > 160)) ||
        (version == 2 && trksSize < 1280)) return 1;
    /* Do not silently truncate extended disks to 140K. */
    for (t = WOZ_TRACKS; t < 40; ++t)
        if (map[t * 4] != 255) return 1;
    for (t = 0; t < WOZ_TRACKS; ++t) {
        uint32_t offset, bytes, bits;
        unsigned index = map[t * 4];
        if (index >= 160) return 1;
        if (version == 1) {
            if (index >= trksSize / 6656) return 1;
            offset = trks + (uint32_t)index * 6656;
            error = read(context, (long)(offset + 6646), 4, entry);
            if (error) return error;
            bytes = le16(entry); bits = le16(entry + 2);
            if (bytes > 6646) return 1;
        } else {
            error = read(context, (long)(trks + index * 8), 8, entry);
            if (error) return error;
            offset = (uint32_t)le16(entry) * 512;
            bytes = (uint32_t)le16(entry + 2) * 512; bits = le32(entry + 4);
            if (offset < trks + 1280 || offset > trks + trksSize ||
                bytes > trks + trksSize - offset) return 1;
        }
        if (!bits || bits > bytes * 8 || (bits + 7) / 8 > sizeof(w->raw)) return 1;
        w->offset[t] = offset; w->bits[t] = bits;
    }
    for (t = 0; t < WOZ_TRACKS; ++t) {
        error = wozReadTrack(w, read, context, t, out);
        if (error) return error;
    }
    return 0;
}
