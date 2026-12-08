## About
Mupen64Plus-Next is a Nintendo 64 emulator: a program that imitates the console so that its games
run on a PC. It is packaged as a [libretro]{.idx} core, which is an emulator built as a library
for a separate frontend program to load. The core is one shared object,
`mupen64plus_next_libretro.so`, that [retroarch](#port-retroarch) loads from `/usr/lib/libretro`.

It joins the Mupen64Plus core to the GLideN64 renderer, the part that draws the console's
graphics. The renderer draws through desktop OpenGL from [mesa](#port-mesa) by way of
[libglvnd](#port-libglvnd).

## Flags
- `platform=unix` — selects the Linux branch of upstream's `Makefile`. That branch names the
  target `mupen64plus_next_libretro.so`, links it with `-shared` and the core's version script (a
  linker file that lists the symbols a library exports), links desktop GL (`-lGL`), and assembles
  with `nasm -f elf64` on x86-64.
- `WITH_DYNAREC=x86_64` — compiles the dynamic recompiler for x86-64 (`NEW_DYNAREC=2`). The
  recompiler translates the console's MIPS code to host code, and its assembly linkage file is
  built by [nasm](#port-nasm). Upstream derives the value from `uname -m`, the command that
  prints the machine type. Naming the value keeps the recompiler in the build whatever the build
  host reports.
- `SYSTEM_ZLIB=1` — together with `SYSTEM_LIBPNG=1`, `SYSTEM_MINIZIP=1` and `SYSTEM_XXHASH=1`,
  links the tree's [zlib](#port-zlib), [libpng](#port-libpng), [minizip](#port-minizip) and
  [xxhash](#port-xxhash) instead of the copies the source carries. The build finds the tree's
  libraries through `pkg-config`, the tool that reports the compiler and linker flags a library
  needs. The carried copies are libpng and zlib under `custom/dependencies/`, minizip under
  `mupen64plus-core/subprojects/minizip/`, and the xxHash headers under `xxHash/`. Each upstream
  default is `0`.

## Patches
- `gcc15.patch` — adds `#include <cstdint>` at the top of `GLideN64/src/GLideNHQ/TxHiResLoader.h`, ahead of its include guard, so that the `uint32_t` and `uint8_t` in its declarations are defined. The header in this snapshot already includes `<cstdint>` after the guard, so the added line repeats an include the compiler has seen.

## Notes
The `CFLAGS` line in `build.sh` adds the `minizip/` include directory by hand. The save-state
code (`mupen64plus-core/src/main/savestates.c`) includes `<unzip.h>` and `<zip.h>` by bare name.
The minizip port's `minizip.pc` gives only `-I/usr/include`, which is the directory above
`minizip/`, so the compiler would not find those two headers. The makefile appends its own flags
to the exported `CFLAGS`, so the added directory reaches every compile.

`gcc14.patch` carries three upstream commits, each with its own description. Only the `EmuThread`
change touches this build. The other two add defines to the branches of `Makefile.common` that
compile the bundled minizip and zlib, and `SYSTEM_MINIZIP=1` and `SYSTEM_ZLIB=1` leave those
branches unused.
