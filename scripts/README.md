# Project scripts

## Generate the rainbow resource

The application embeds `src/rainbow.pict` as a native QuickDraw `PICT`
resource. The original standalone image, including its conventional 512-byte
file header, is kept as `src/rainbow_source.pict`. Generate the headerless
resource payload with:

```sh
./scripts/generate_rainbow_pict_resource.sh
```

The script accepts either a standalone PICT with the conventional 512-byte file
header or an already headerless PICT resource. It validates the picture-size
word and writes the resource payload to `src/rainbow.pict`. To use different
paths, pass the input and output filenames:

```sh
./scripts/generate_rainbow_pict_resource.sh input.pict output.pict
```

`./scripts/build.sh` runs the generator before configuring and building the
application, so rebuilding after replacing `src/rainbow_source.pict` is
sufficient.

## Prepare a release

The project version in `CMakeLists.txt` generates the application version
resources, the bundled Read Me, and the release disk filename. Update it along
with `README.md` and `RELEASE_NOTES.md` when preparing a new release.

Build with `./scripts/build.sh`. For a clean release build after configuration:

```sh
cmake --build build --clean-first
```

Run the portable regression tests documented in the project README. Before
publishing, validate serial transfers and bootstrap on physical Macintosh and
Apple II hardware as described there.

For 0.2, distribute `build/MacADTPro-0.2.dsk`, the locked HFS image containing
the application and Read Me. Keep this disk image intact to preserve the
application's resource fork and Finder metadata. Create a checksum alongside it:

```sh
(cd build && shasum -a 256 MacADTPro-0.2.dsk > MacADTPro-0.2.dsk.sha256)
```

Use `RELEASE_NOTES.md` as the release description. After committing and completing
hardware validation, use the tag `release-0.2` to follow the `release-0.1`
convention, and attach the versioned disk image and checksum to the release.
