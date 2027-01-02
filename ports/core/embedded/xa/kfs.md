## About

xa is a cross-assembler for the 6502, 65C02 and 65816. [vice](#port-vice) and
[libsidplayfp](#port-libsidplayfp) assemble their 6502 code with it.

## Flags

- `-j1` — `all` lists a target that deletes `./xa`, and in a parallel build it can run after the link.
- `CFLAGS="$CFLAGS $LDFLAGS"` — the programs in `misc/` read no `LDFLAGS`.
- `DESTDIR="$PKG/usr"` — in this makefile `DESTDIR` is the prefix, not a staging directory.

## Patches

- `binfnam-bound.patch` — keeps a file name of 255 characters or more, in `.include` or `.bin`, inside its buffer.
