## About

xa (xa65) is a cross-assembler for the 6502 family of processors. An assembler turns a program
written as the names of a processor's instructions into the bytes that processor runs, and a
cross-assembler does this on one kind of machine for another. xa covers the NMOS 6502, the 65C02 and
R65C02, and the 16-bit 65816. It has a C-like preprocessor, local labels and segments.

xa writes plain binaries or relocatable `o65` objects, which are files that can still be placed at a
different address afterwards. The package carries the `o65` tools beside the assembler:

- `ldo65` links `o65` objects.
- `reloc65` relocates one.
- `file65` describes one.
- `printcbm` lists a Commodore BASIC file.
- `uncpk` manages C64 `cpk` archives.

In KDOS, [vice](#port-vice) and [libsidplayfp](#port-libsidplayfp) look for xa when they are
configured, to assemble the 6502 code in their sources.

## Flags

- `-j1` — Makes `make` run one job at a time, for the build and for the install, which remakes
  `all`. The `all` target lists `killxa`, which deletes `./xa`, beside the `xa` target that links
  it. Under a parallel make the delete can land after the link.
- `CFLAGS="$CFLAGS $LDFLAGS"` — Gives the compiler the tree's flags on the command line, because the
  makefile's own `CFLAGS` is only `-O2 -g`. The link flags are added to the same variable for the
  programs in `misc/`. The top-level makefile hands its sub-makes `CC="${CC} ${CFLAGS}"`, and those
  programs are compiled and linked in one command from that, reading no `LDFLAGS`. The link flags
  reach them only inside `CFLAGS`.
- `LDFLAGS="$LDFLAGS"` — Replaces the makefile's `LDFLAGS = -lc` with the tree's link flags. This is
  what `src/Makefile` links `xa` with.
- `DESTDIR="$PKG/usr"` — Sets where the files are installed. In this makefile `DESTDIR` is the
  installation prefix, `/usr/local` by default, not a staging root: `BINDIR` and `MANDIR` are built
  from it. Pointing it at `$PKG/usr` stages the programs in `/usr/bin` and the manual pages in
  `/usr/share/man/man1`.

## Patches

- `binfnam-bound.patch` — Keeps a long file name inside its buffer in `src/xat.c`. Three places there, one for `.include` and two for the passes of `.bin`, copy the directive's file name into a 255-byte buffer and stop with an error only once the index passes 255, so a long name writes the byte at index 255 and the terminator past the end. The patch makes each buffer 256 bytes and stops at 255, which leaves room for the terminator.
