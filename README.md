# MacADTPro

MacADTPro 0.2 is a native classic Macintosh host for transferring Apple II disk
images with the ADTPro 2.1.0 Wide protocol. It is built with Retro68 and targets
68020-or-newer Macs running System 7.0 or later.

The application currently provides:

- modem- and printer-port serial connections at 300, 1200, 2400, 9600, or
  19200 baud;
- standard serial-cable and ImageWriter II cable profiles;
- a browser for disk images stored beside the application;
- ADTPro directory, image-size, Mac-to-Apple-II download, and Apple-II-to-Mac
  upload commands;
- ProDOS-order `.po` images, DOS-order `.dsk`/`.do` images, and standard
  140 KB `.woz` downloads;
- a File-menu command to convert a selected standard `.woz` image to `.dsk`;
- an in-memory serial bootstrap for the bundled ADTPro 2.1.0 Apple II client;
- persistent serial preferences; and
- transfer status, retry details, and serial diagnostics.

## Build

Configure with the Retro68 68k toolchain and build with CMake:

```sh
cmake -S . -B build \
  -DCMAKE_TOOLCHAIN_FILE=/path/to/Retro68-build/toolchain/m68k-apple-macos/cmake/retro68.toolchain.cmake
cmake --build build
```

The build produces:

- `build/MacADTPro.dsk`: development emulator/transfer disk image;
- `build/MacADTPro-0.2.dsk`: versioned release disk with the application and a
  Read Me; and
- `build/disks/ADTPRO-2.1.0.DSK`: the bundled ADTPro boot-disk image.

`scripts/build.sh` can also regenerate the embedded rainbow PICT and run the
configured build. See `scripts/README.md` for details.

The versioned release disk is software-locked in its HFS volume metadata,
so Classic Mac OS treats it as a locked master without requiring a read-only
host file.

The application requests 768 KB of preferred memory and 512 KB minimum.

If you would like to support the continued development of MacADT Pro,
voluntary contributions are welcome via [PayPal](https://paypal.me/Bethke918).

## Using MacADTPro

Place supported images in a folder named `disks` beside the application. The
folder is created on startup if it does not exist. Existing files are never
removed or replaced. A file named `disks`, a read-only volume, or another folder
error disables Connect and displays the corresponding Mac OS error.

Open **File > Preferences...** (Command-.) and choose:

- the Modem or Printer port;
- the same transfer speed configured in the Apple II client; and
- whether an ImageWriter II cable is in use.

The default is the Modem port at 19200 baud with the ImageWriter II option off.
Clicking OK saves these settings in the versioned, checksummed `MacADTPro Prefs`
file in the System Preferences folder. Missing, corrupt, or unsupported
preference files fall back to the defaults. Cancel and the Preferences close box
discard changes.

If the Printer port is selected, disable AppleTalk when it owns that port.
Preferences are locked while connected.

Click **Connect**, then choose Receive in the Apple II ADTPro client. Select an
image from the client directory or enter its name and choose the destination
disk. A completed Mac-to-Apple-II transfer leaves the serial connection open
for the next operation, and the button continues to say Disconnect. A
cancelled, timed-out, or failed transfer releases the serial port and returns
the button to Connect. The button says Disconnect only while a connection is active.
Clicking or interacting elsewhere in the main window does not disconnect the
session.

To copy a disk from the Apple II to the Macintosh, choose Send in the Apple II
client, enter a destination name, and select the source disk. MacADTPro refuses
to overwrite an existing image. Incoming data is written to a preallocated
temporary file and renamed to the requested destination only after every block,
CRC, and acknowledgement have succeeded. Cancellation, timeout, an
I/O error, or a failed transfer removes the temporary file. Uploads time out
after five minutes without serial activity.

The main window is fixed at 380 by 304 pixels so it fits a 512 by 384 display.
Its image list is scrollable and shows up to 128 HFS catalog entries. The Apple
II client receives directory pages of 18 files with wildcard filtering.
Subdirectories are omitted. Click the circled-arrow button beside the list
heading to rescan the `disks` folder after adding or removing files.

## Image formats

`.po` files are read in ProDOS block order. `.dsk` and `.do` files are converted
from DOS sector order to ProDOS block order while being sent; the source file is
not modified. Extensions describe the byte ordering, not the filesystem inside
the image, so do not rename a DOS-order `.dsk` file to `.po`.

Uploads use the same convention. A 280-block upload is saved in DOS sector order
with a `.dsk` extension unless the requested name already ends in `.dsk` or
`.do`. Other sizes are saved in ProDOS block order with a `.po` extension.

Download source images are opened read-only. `.po` files must contain complete
512-byte blocks. DOS-order images must contain complete 4096-byte tracks. A
conventional 35-track floppy image is 143360 bytes, although other complete-track
sizes are accepted.

`.woz` files in WOZ1 or WOZ2 format can be sent to the Apple II when they
contain a standard 35-track, 16-sector, 5.25-inch disk. MacADTPro decodes the
Disk II bitstream into 280 ProDOS blocks without modifying the source. It checks
the file CRC32 when present, address checksums, data checksums, and all 560
sectors before starting a transfer. This initial validation can take longer than
opening a sector image. Track data is then decoded and cached one track at a time.

WOZ support transfers sector contents only. It cannot preserve copy protection,
weak bits, track timing, or quarter-track data. Protected images may fail
validation or produce a disk that does not run. 13-sector, 3.5-inch, extended-track,
flux-based WOZ images, and tracks larger than 8192 bytes of bitstream are not
supported. Apple-II-to-Mac uploads continue to produce `.dsk`/`.do` or `.po`
files; WOZ creation is not supported.

To make a DOS-order sector image, select a `.woz` file in the MacADTPro disk
list, disconnect if necessary, and choose **File > Convert selected WOZ to
DSK...**. The result is saved beside the source in `disks` with a `.dsk`
extension. MacADTPro refuses to overwrite an existing destination and removes
an incomplete conversion. Conversion requires the same complete 35-track,
16-sector input as WOZ download; it cannot turn a protected recording into a
working `.dsk` file.

2IMG, raw `.nib` images, partial-track DOS images, and directory changes are not
supported. The WOZ reader follows the [WOZ1](https://applesaucefdc.com/woz/reference1/)
and [WOZ2](https://applesaucefdc.com/woz/reference2/) specifications.

## Transfer behavior

The transfer engine streams data rather than loading an entire image into
memory. It honors the Apple II client's requested packet size up to 40 blocks,
splits packets at 40-block boundaries, and sends a smaller final packet when
needed. DOS-order conversion and WOZ decoding are also performed one track at a time.

Wide envelopes, payload XOR checksums, compressed packets, and CRC-CCITT values
are validated or generated with bounded buffers. The Apple II's ACK for the
actual final block reports completion.

Malformed or unexpected acknowledgements and checksum failures retry the current
packet up to ten times. Retry delay increases from 250 ms to one second, and a
burst of damaged input consumes only one retry when the packet is actually
resent. Duplicate ACKs are ignored. Ordinary packet ACKs allow 120 seconds;
ACKs that follow a 40-block boundary or the final packet allow five minutes for
physical disk writes. Serial writes allow the estimated wire time plus two
minutes for handshaking delays. Explicit client cancellation stops immediately.

Serial I/O is asynchronous so the event loop remains responsive. Disconnect and
Quit cancel pending output, detach the application-owned receive buffer, close
both serial channels, and close any open image. Cleanup failures are displayed
and can be retried. Status and diagnostics are drawn through monochrome
offscreen bitmaps to reduce flicker on classic QuickDraw systems.

The ImageWriter II profile enables CTS output gating and DTR receive flow control
through Serial Driver control code 14. The host asserts DTR/HSKo on connection.
Actual compatibility still depends on the cable and Apple II serial interface.

## Serial bootstrap

The **Bootstrap** menu loads the bundled ADTPro 2.1.0 client directly into Apple
II memory in three stages: monitor loader, ProDOS MLI, and ADTPro client. The
monitor stage starts at 9600 baud and both computers automatically switch to
19200 baud for the remaining stages. This is independent of the normal transfer
speed preference.

1. Connect the Apple II and Macintosh serial ports. Select the correct Macintosh
   port and cable profile in Preferences.
2. Start the Apple II without loading an operating system and press Control-Reset
   to reach the Applesoft `]` prompt.
3. Type `IN#2` and press Return. Replace `2` with the Super Serial Card slot; the
   IIc and IIgs modem port use virtual slot 2.
4. Press Control-A. At `APPLE SSC:` or the blinking `?`, type `14B`. Press Return
   for a Super Serial Card; doing so is harmless on a IIc or IIgs.
5. Choose **Bootstrap > Load ADTPro 2.1.0 into memory...**, review the instructions,
   and click **Send**.
6. Wait for all three stages to finish. Do not reset the Apple II or change baud
   rates during the sequence.
7. To create a permanent boot disk, format a floppy in ADTPro and receive
   `ADTPRO-2.1.0.DSK` from the Macintosh.

If the Apple II reports a syntax error before loading begins, press Return a few
times and repeat the setup commands. A Franklin ACE 500 instead needs `PR#2`,
Control-A `14B`, `PR#0`, and `IN#2`, pressing Return after each command.

The bootstrap assets come from ADTPro tag `v_2_1_0`, commit
`31227fe4c88494f722f5a342d13ad2ff998e0017`. The application changes the
upstream bootstrap's 115200-baud stages to 19200 because the supported classic
Mac Serial Manager path does not provide 115200 baud.

Unmodified upstream asset SHA-256 checksums:

- `grub2.dmp`: `0c4e4d125ca70811f6c39f974fae262cf91e12c9a2b8ee054fb2382ca025e186`
- `PDSpeed.raw`: `4c8d617c4d0b9d00aa7bbbd3f47e860ccbaa1a0ec0fb77f274598f93f4fac47f`
- `adtpro.raw`: `c676b85df88e5c2115227640123ed7eb54993eded69c667806b5d94e1875ae03`
- `ADTPRO-2.1.0.DSK`: `e63776271c8025033e0dcfb0b137b21e6597810c4886688fb21180e02bd10048`

## Tests

Portable tests cover Wide parsing and encoding, comparison against code derived
from ADTPro 2.1.0, DOS/ProDOS sector ordering, image sizing, transfer state and
retry behavior, upload packet decoding and CRC validation, and the
preferences-file format. WOZ tests cover both container versions, all 280 blocks,
bitstream wraparound, checksums, malformed input, and image-reader integration.
Example commands:

```sh
mkdir -p build/tests

cc -std=c99 -Wall -Wextra -Isrc \
  tests/wide_test.c src/wide.c -o build/tests/wide_test
./build/tests/wide_test

cc -std=c99 -Wall -Wextra -Itests/mac_stubs -Isrc \
  tests/transfer_test.c src/transfer.c src/wide.c -o build/tests/transfer_test
./build/tests/transfer_test

cc -std=c99 -Wall -Wextra -Itests/mac_stubs -Isrc \
  tests/preferences_test.c src/preferences_format.c \
  -o build/tests/preferences_test
./build/tests/preferences_test

cc -std=c99 -Wall -Wextra -Isrc \
  tests/upload_packet_test.c src/upload_packet.c src/wide.c \
  -o build/tests/upload_packet_test
./build/tests/upload_packet_test
```

The transfer regression suite includes a complete 280-block image with a
client-requested packet size of ten blocks. Wide encoder fixtures cover zero,
mixed, and trailing-zero data at packet sizes 1, 2, 10, 17, and 40 blocks.

Run the WOZ parser and image-reader tests with generated fixtures:

```sh
cc -std=c99 -Wall -Wextra -Isrc \
  tests/woz_test.c src/woz.c -o build/tests/woz_test
cc -std=c99 -Wall -Wextra -Itests/image_stubs -Itests/mac_stubs -Isrc \
  tests/image_test.c src/image.c src/image_size.c src/disk_order.c src/woz.c \
  -o build/tests/image_test
python3 tests/woz_test.py build/tests/woz_test build/tests/image_test

cc -std=c99 -Wall -Wextra -Itests/convert_stubs -Itests/mac_stubs -Isrc \
  tests/convert_test.c src/convert.c -o build/tests/convert_test
./build/tests/convert_test

cc -std=c99 -Wall -Wextra -Itests/directory_stubs -Itests/mac_stubs -Isrc \
  tests/directory_test.c src/directory.c -o build/tests/directory_test
./build/tests/directory_test
```

## Current limitations and validation

The implementation and portable regression tests pass, and the application
cross-builds with Retro68. Release validation still requires end-to-end testing
on physical Macintosh and Apple II hardware across the supported speeds, ports,
and cable profiles, including byte-for-byte disk comparisons and the complete
bootstrap sequence.

The following are intentionally outside the current feature set:

- upload overwrite confirmation (existing files are currently always refused);
- 2IMG, raw nibble images, and WOZ layouts outside the standard 140 KB format;
- custom image folders and subdirectory navigation;
- arbitrary serial framing or speeds above 19200; and
- file-based diagnostic logging.

## Protocol and licensing

MacADTPro implements the ADTPro 2.x Wide protocol introduced in ADTPro 2.0.0
and targets the pinned 2.1.0 client. Protocol code adapted from ADTPro is
GPL-2.0-or-later; see `LICENSE` and the source-file attribution.

References:

- [ADTPro releases and Wide introduction](https://github.com/ADTPro/adtpro/releases)
- [ADTPro 2.1.0 serial transport](https://github.com/ADTPro/adtpro/blob/v_2_1_0/src/org/adtpro/transport/SerialTransport.java)
- [Retro68](https://github.com/autc04/Retro68)
