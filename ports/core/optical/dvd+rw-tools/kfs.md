## About
dvd+rw-tools writes, formats and inspects DVD and Blu-ray discs. [k3b](#port-k3b) and
[brasero](#port-brasero) run its `growisofs`, which runs the `mkisofs` of
[libisoburn](#port-libisoburn).

## Patches
- `fix-sysmacros-header.patch` — includes `<sys/sysmacros.h>`, the only header in which musl declares `major()` and `minor()`.
- `transport.hxx.patch` — sizes a buffer for the C library's longest character, not four bytes.

## Notes
The `install` target has no `DESTDIR` and would write to the live system, so `build.sh` installs each
program by name.

The makefile sets `gcc` and `g++` itself and ignores `CC`.
