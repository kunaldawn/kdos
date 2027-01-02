## About

`libgsm` is the [GSM 06.10]{.idx} speech codec, with its command `toast`. [sox](#port-sox) reads and
writes GSM audio through it, and [gnuradio](#port-gnuradio) links it for its vocoder blocks.

## Flags

- `CC=gcc` — Replaces upstream's `gcc -ansi -pedantic`, whose `-ansi` contradicts the tree's
  `-std=gnu11`.
- `CCFLAGS="$_ccflags"` — Carries the tree's flags; the makefile assigns its own `CFLAGS` over the
  environment's.

## Patches

- `gsm-64bit.patch` — Makes `longword` and `ulongword` 32-bit integers on a 64-bit target, as the codec expects.

## Notes

- Upstream builds a static library only. `build.sh` links the whole archive into `libgsm.so.1` and
  installs by hand, because upstream's `install` target has its own paths and no shared library.
- The header is in two places: `sox` looks for `<gsm/gsm.h>`, and other code includes `<gsm.h>`.
