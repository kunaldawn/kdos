## About

libexif reads, edits and writes EXIF data, the block of metadata a camera stores inside a JPEG
file: the camera's make and model, the exposure, the date the picture was taken and often a
thumbnail. Image viewers and photo managers link it to show that information and to turn a picture
the right way up.

## Flags

- `-g0` — Tells the compiler to write no debugging information. `build.sh` appends it to `CFLAGS`
  to cancel the `-g` that `configure.ac` adds to `AM_CPPFLAGS` whenever the compiler is GCC.
  automake places `AM_CPPFLAGS` ahead of `CFLAGS` on the compile line, so `-g0` comes last and
  wins, and `libexif.so` carries no DWARF, the format debugging information is stored in (see
  [Debug information](../../../../docs/kdos/05-developer/writing-ports.md#debug-information)).
