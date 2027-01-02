## About

A Nintendo 64 emulator as a [libretro]{.idx} core for [retroarch](#port-retroarch).

## Flags

- `WITH_DYNAREC=x86_64` — Upstream asks `uname -m`, so the recompiler would depend on the build
  machine.
- `SYSTEM_ZLIB=1`, `SYSTEM_LIBPNG=1`, `SYSTEM_MINIZIP=1`, `SYSTEM_XXHASH=1` — Link the ports, not
  the bundled copies.

## Patches

- `gcc15.patch` — Includes `<cstdint>` before the include guard of `TxHiResLoader.h`.

## Notes

`build.sh` adds the `minizip/` directory to `CFLAGS`, because the source includes `<unzip.h>` by its
bare name and `minizip.pc` names only the directory above.
