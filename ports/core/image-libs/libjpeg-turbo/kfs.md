## About
libjpeg-turbo is the [JPEG]{.idx} library, `libjpeg`, which nearly every program that reads or
writes a JPEG links, and `libturbojpeg`, its own simpler API. It also installs `cjpeg`, `djpeg` and
`jpegtran`.

## Flags
- `-DWITH_JPEG8=ON` — Build the v8 ABI, `libjpeg.so.8`. The default is v6b, `libjpeg.so.62`.
- `-DREQUIRE_SIMD=ON` — Stop when the fast code cannot be built. Without it, a missing
  [nasm](#port-nasm) is only a warning.
- `-DWITH_SYSTEM_SPNG=ON` — Use the [libspng](#port-libspng) port, not the copy in the source.

## Notes
Do not change `-DWITH_JPEG8`. It changes the soname, and every program that links the library would
need a rebuild.

libtiff finds this library through the CMake files in `/usr/lib/cmake/libjpeg-turbo`. Keep them.
