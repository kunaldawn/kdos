## About

`kdos-bb` is the demo that ships with KDOS: animation and music in a terminal. It is a hard fork of
`bb`, drawn through [aalib](#port-aalib) and played through [libmikmod](#port-libmikmod). See
[its chapter](../../../docs/kdos/04-programs/kdos-bb.md). `KDOS-FORK` lists every change.

## Flags

- `-DSOUNDDIR='"/usr/share/kdos-bb"'` — The directory `main.c` loads the music from, where
  `build.sh` installs it.
- `-Wno-implicit-function-declaration`, `-Wno-implicit-int`, `-Wno-int-conversion`,
  `-Wno-incompatible-pointer-types`, `-Wno-return-mismatch`,
  `-Wno-declaration-missing-parameter-type` — The code is older than standard C, and GCC 14 makes
  these warnings errors.
- `-lncurses` — aalib draws through it, and no build system adds it.

## Notes

- **The source list in `build.sh` is the build.** A new `.c` file is not compiled until you add it,
  and nothing tells you before the link fails.
- **There is no configure step.** Upstream's script fails under GCC 14. `src/aconfig.h` holds the
  answers for musl on x86-64, so check it by hand for another C library or processor.
- **The mascot** in `src/kdostux.c` is the output of `genimg.py`. To change the picture, run the
  script on a development host with Pillow and a C compiler, and commit the result. It must use the
  fork's own `minilzo.c`; another compressor may write what the demo cannot read.
