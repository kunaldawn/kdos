## About

The [Audio File Library]{.idx} reads and writes AIFF, WAVE, NeXT/Sun, IRCAM, AVR, CAF and FLAC files
through one C API. [kwave](#port-kwave) links it. Upstream has made no release since 0.3.6; the
patches are Debian's 0.3.6-6 series.

## Patches

- `01_gcc6.patch` — Lets the source compile with GCC 6 and later, which refuses `-1 << n` and the unsigned NeXT test data.
- `03_CVE-2015-7747.patch` — Fixes a buffer overflow when a conversion changes both the sample format and the channel count.

## Notes

- **Keep every patch.** They are the bounds and overflow checks for files from strangers, and they
  fix every CVE listed against 0.3.6.
- `build.sh` names the patches in Debian's order. A glob would sort `0013` before `01`, and a patch
  with no line in that loop is never applied.
- `autoreconf -fi` must run after the patches: `03` edits `test/Makefile.am`, and `make` would
  otherwise call the automake version the tarball was made with.
- configure turns FLAC off without an error when `pkg-config` does not find `flac`.
