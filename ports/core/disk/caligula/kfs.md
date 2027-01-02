## About
caligula writes a disk image to a USB stick from the terminal. It offers only removable drives,
decompresses the image as it writes, and reads the drive back to check it.

## Patches
- `xz2-shared-liblzma.patch` — Drops the `static` feature of the `xz2` crate, so that the program links the
  [xz](#port-xz) port and not a copy of its own.

## Notes
The `readelf` line stops the build when liblzma was compiled in.
