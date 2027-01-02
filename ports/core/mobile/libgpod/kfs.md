## About
libgpod reads and writes the music database of an [iPod]{.idx}. Rhythmbox and Strawberry copy songs
to an iPod through it. Its udev programs read an iPod's identity when you plug it in.

## Flags
- `LIBGPOD_CFLAGS`, `LIBGPOD_LIBS` — configure asks pkg-config for `libplist`, and stops: the module
  is `libplist-2.0`. These replace the check.
- `--with-udev-dir=/usr/lib/udev` — Where eudev reads the rules.
- `--disable-pygobject`, `--without-python` — The Python binding needs PyGObject 2.
- `--without-hal`, `--without-mono` — HAL is not a port, and no .NET binding is built.
- `DATADIRNAME=share` — configure would put message catalogues under `lib`.

## Patches
- `gcc14.patch` — Adds two casts and a typed prototype that current GCC requires.
- `pkgconfig-requires-private.patch` — Keeps programs that link libgpod from linking glib and the
  others too.

## Notes
Keep the udev programs. They write the iPod's `SysInfoExtended` file, and without the ID in it the
iPod Classic and later nanos show their library as empty.

configure has no switch for libusb and drops the support without an error, so keep it in `depends`.
The nano 5G needs it.

The install also writes `libgpod-sharp.pc` and a `/tmp` directory. `build.sh` removes both.
