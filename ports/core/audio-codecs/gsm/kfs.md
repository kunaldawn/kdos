## About

`libgsm` is the TU Berlin implementation of [GSM 06.10]{.idx}, the full-rate speech codec of the
GSM mobile telephone standard. A codec is the code that compresses audio and expands it again.
The port also installs `toast`, the command that compresses a sound file with the library;
`untoast` and `tcat` are the same program under other names.

In KDOS, [sox](#port-sox) reads and writes GSM audio through it, finding the header at
`<gsm/gsm.h>`, and [gnuradio](#port-gnuradio) links it for its vocoder blocks.

## Flags

- `CC=gcc` — Sets the compiler command. It replaces upstream's `CC = gcc -ansi -pedantic`, whose
  `-ansi` asks for the 1990 C standard and would contradict the `-std=gnu11` in the tree's
  `CFLAGS`.
- `CCFLAGS="$_ccflags"` — Carries the tree's compiler flags into the build. Upstream's makefile
  builds its own `CFLAGS` out of several variables, and that assignment beats the environment's,
  so the tree's flags go in through `CCFLAGS` instead. Upstream sets that variable to
  `-c -O2 -DNeedFunctionPrototypes=1 -Wall -Wno-comment`. The value here keeps `-c`, the
  prototypes and the warnings, and takes the optimisation and hardening from the tree's
  [release flags](../../../../docs/kdos/05-developer/writing-ports.md#the-release-flags). It also
  names `-fPIC` again, though the tree's flags carry it already: the objects in `libgsm.a` must
  be position-independent, meaning they can be loaded at any memory address, to be linked into
  the shared library below.

## Patches

- `gsm-64bit.patch` — Declares `longword` and `ulongword` in `inc/private.h` as `int` and `unsigned int` instead of `long`, so on a 64-bit target they are the 32-bit integers the header's comments name, not 64-bit ones.

## Notes

- **Upstream builds only a static library.** A static library is copied into each program that
  links it; a shared library is one file that programs load when they start. `build.sh` makes
  the shared one itself, linking the whole of `lib/libgsm.a` into `libgsm.so.<version>` with the
  soname `libgsm.so.1`, the name programs record and look for when they start. It also installs
  everything by hand, because upstream's `install` target writes into `INSTALL_ROOT` with paths
  of its own and installs no shared library.
- **The header is in two places.** `gsm.h` goes to `/usr/include/gsm/gsm.h`, where `sox`'s
  `configure` looks first. A link at `/usr/include/gsm.h` serves code that includes it bare.
- The makefile's own `-DSASR` (`>>` is an arithmetic shift) and `-DWAV49` (the `GSM_OPT_WAV49`
  framing for GSM in WAVE files) are kept, because they are separate variables the build leaves
  alone.
