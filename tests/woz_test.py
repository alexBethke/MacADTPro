#!/usr/bin/env python3
"""Generate bit-level WOZ fixtures and compare all sectors with a .po image.
Usage: python3 tests/woz_test.py build/tests/woz_test [build/tests/image_test]
Uses only the Python standard library; fixture files live in a temporary folder.
"""
import pathlib
import random
import struct
import subprocess
import sys
import tempfile
import zlib

GCR = bytes.fromhex('96 97 9a 9b 9d 9e 9f a6 a7 ab ac ad ae af b2 b3 '
                    'b4 b5 b6 b7 b9 ba bb bc bd be bf cb cd ce cf d3 '
                    'd6 d7 d9 da db dc dd de df e5 e6 e7 e9 ea eb ec '
                    'ed ee ef f2 f3 f4 f5 f6 f7 f9 fa fb fc fd fe ff')

def track_bits(track, source, missing=False, bad_address=False, bad_data=False):
    bits = []
    def octet(value):
        bits.extend((value >> i) & 1 for i in range(7, -1, -1))
    def sync(count):
        for _ in range(count):
            octet(255)
            bits.extend([0, 0])  # Disk II sync bytes are ten bits long.
    sync(20)
    # Non-sequential physical sectors, independent of output block ordering.
    for sector in [(i * 7) % 16 for i in range(16)]:
        if missing and sector == 15:
            continue
        for v in [0xd5, 0xaa, 0x96]:
            octet(v)
        fields = [254, track, sector, 254 ^ track ^ sector]
        if bad_address and sector == 0:
            fields[-1] ^= 1
        for v in fields:
            octet((v >> 1) | 0xaa)
            octet(v | 0xaa)
        for v in [0xde, 0xaa, 0xeb]:
            octet(v)
        sync(8)
        for v in [0xd5, 0xaa, 0xad]:
            octet(v)
        pos = (15 if sector == 15 else (sector * 8) % 15) * 256
        data = source[pos:pos + 256]
        twos = [0] * 86
        for i, v in enumerate(data):
            twos[i % 86] |= (((v & 1) << 1) | ((v & 2) >> 1)) << ((i // 86) * 2)
        previous = 0
        for v in twos + [v >> 2 for v in data]:
            octet(GCR[v ^ previous])
            previous = v
        octet(GCR[previous ^ (1 if bad_data and sector == 0 else 0)])
        for v in [0xde, 0xaa, 0xeb]:
            octet(v)
        sync(16)
    # Cut inside a data field, away from a byte boundary. Valid data wraps
    # through the exact bit count rather than the padded storage length.
    cut = 1793 + track * 17
    bits = bits[cut:] + bits[:cut]
    packed = bytearray((len(bits) + 7) // 8)
    for i, bit in enumerate(bits):
        packed[i // 8] |= bit << (7 - i % 8)
    return packed, len(bits)

def chunk(name, data):
    return name + struct.pack('<I', len(data)) + data

def make(version, reference, **kw):
    info = bytearray(60)
    info[0:2] = bytes([version, 1])
    if version == 2:
        info[37:40] = bytes([1, 1, 32])
        info[44:46] = struct.pack('<H', 13)
    mapping = bytearray([255] * 160)
    tracks = []
    # Reverse track storage so that the TMAP must be followed.
    for t in reversed(range(35)):
        mapping[t * 4] = len(tracks)
        tracks.append(track_bits(t, reference[t*4096:(t+1)*4096], **(kw if t == 34 else {})))
    trks = bytearray()
    if version == 1:
        for raw, bits in tracks:
            trks += raw + bytes(6646 - len(raw)) + struct.pack('<HHHBBH', len(raw), bits, 0xffff, 0, 0, 0)
    else:
        descriptors = bytearray(1280)
        for i, (raw, bits) in enumerate(tracks):
            blocks = (len(raw) + 511) // 512
            struct.pack_into('<HHI', descriptors, i*8, 3 + len(trks)//512, blocks, bits)
            trks += raw + bytes(blocks * 512 - len(raw))
        trks = descriptors + trks
    body = chunk(b'INFO', info) + chunk(b'TMAP', mapping) + chunk(b'TRKS', trks) + chunk(b'META', b'title\tTest\n')
    return bytearray(b'WOZ' + str(version).encode() + b'\xff\x0a\x0d\x0a' + struct.pack('<I', zlib.crc32(body)) + body)

def main():
    executable = str(pathlib.Path(sys.argv[1]).resolve())
    rng = random.Random(68020)
    reference = bytes(rng.randrange(256) for _ in range(35 * 4096))
    cases = 0
    with tempfile.TemporaryDirectory() as folder:
        folder = pathlib.Path(folder)
        po = folder / 'reference.po'
        po.write_bytes(reference)
        def run(data, expected='valid'):
            nonlocal cases
            path = folder / 'test.woz'
            path.write_bytes(data)
            subprocess.run([executable, str(path), str(po), expected], check=True)
            cases += 1
        def no_crc(data):
            data = bytearray(data)
            data[8:12] = bytes(4)
            return data
        for version in [1, 2]:
            valid = make(version, reference)
            run(valid)
            if len(sys.argv) > 2:
                subprocess.run([str(pathlib.Path(sys.argv[2]).resolve()), str(folder / 'test.woz'), str(po)], check=True)
            run(valid, 'io')
            run(no_crc(valid))
            broken = bytearray(valid); broken[-1] ^= 1
            run(broken, 'invalid')
            for size in [0, 11, 255, len(valid)-1]:
                run(valid[:size], 'invalid')
            for option in ['missing', 'bad_address', 'bad_data']:
                run(make(version, reference, **{option: True}), 'invalid')
            for offset, value in [(21, 2), (88, 255), (88, 160), (228, 0)]:
                broken = no_crc(valid); broken[offset] = value
                run(broken, 'invalid')
            broken = no_crc(valid); struct.pack_into('<I', broken, 252, 0xffffffff)
            run(broken, 'invalid')
        valid = no_crc(make(2, reference))
        for offset, fmt, value in [(256, '<H', 1), (258, '<H', 65535), (260, '<I', 0), (260, '<I', 0xffffffff)]:
            broken = bytearray(valid); struct.pack_into(fmt, broken, offset, value)
            run(broken, 'invalid')
        broken = bytearray(valid); broken[20] = 3; broken[66] = 1
        run(broken, 'invalid')
        run(valid + b'FLUX' + struct.pack('<I', 0), 'invalid')
    print(f'WOZ: {cases} cases passed (all 280 blocks, both versions, wraparound and malformed inputs)')

if __name__ == '__main__':
    main()
