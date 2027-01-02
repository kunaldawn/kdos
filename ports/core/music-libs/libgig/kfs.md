## About

libgig reads and writes the sample files of hardware and software samplers: Gigasampler, DLS,
SoundFont 2 and KORG, and Akai disks through `libakai`. LMMS loads Gigasampler instruments with it.

## Flags

- `pkglibdir=/usr/lib` — the default, `/usr/lib/libgig`, is not on musl's library path, and programs
  could not load the library.

## Patches

- `pc-libdir.patch` — Makes `gig.pc` and `akai.pc` name `/usr/lib`, where `pkglibdir` puts the libraries.

## Notes

Give `pkglibdir` to both `make` calls. `build.sh` checks the place of the libraries and `gig.pc`.
