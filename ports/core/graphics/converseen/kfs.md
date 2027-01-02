## About

Converseen converts, resizes, rotates and renames many images at once, through
[imagemagick](#port-imagemagick).

## Flags

- `-D USE_QT6=ON` — The default is Qt 5.
- `CXXFLAGS="$CXXFLAGS $(pkg-config --cflags-only-other Magick++)"` — Takes the pixel size and HDRI
  setting from the installed library.

## Patches

- `imagemagick-flags.patch` — Removes upstream's fixed values for those two settings.
- `no-update-check.patch` — Removes the version check at every start, which no setting stops.

## Notes

The patch and the `CXXFLAGS` line go together. When the definitions do not match the library, the
program compiles and then reads every pixel as the wrong type.
