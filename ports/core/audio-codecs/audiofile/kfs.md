## About

The [Audio File Library]{.idx} lets a program read and write sound files in several formats
through one C API (a set of functions the program calls), `libaudiofile`. The formats are AIFF,
AIFF-C, WAVE, NeXT/Sun, IRCAM, AVR, CAF and FLAC. The port also installs the `sfconvert` and
`sfinfo` commands. In KDOS, [kwave](#port-kwave) links it.

The patches beside the recipe are Debian's series for this release. They add overflow,
division-by-zero and out-of-bounds checks to the decoders and to `sfconvert` and `sfinfo`, and one
change lets the source compile with GCC 6 and later.

## Flags

- `--enable-flac` — Build the FLAC reader and writer against `libFLAC`, which is why `flac` is a
  dependency. This is upstream's default. The switch does not make a missing `libFLAC` fatal:
  when `pkg-config`, the tool that tells a build where a library is installed, cannot find
  `flac >= 1.2.1`, configure turns FLAC off without an error.
- `--disable-examples` — Leave out the example programs that play sound on each platform. On
  Linux these are `linuxtest`, which opens the OSS device through `<linux/soundcard.h>`, and
  `alsaplay`, which links ALSA. Upstream's build compiles them but never installs them, and
  `alsa-lib` is not a dependency of this port.
- `--disable-werror` — Do not add `-Werror`, the compiler option that turns every warning into an
  error, to the compile. This is upstream's default as well, so the switch only states the
  choice.
- `--disable-coverage`, `--disable-valgrind` — Leave out the `gcov` instrumentation, which
  records the lines of code the tests reach, and the run of the test suite under Valgrind, a
  tool that finds memory errors. Both are off by default upstream and both are off here.

## Patches

- `01_gcc6.patch` — Lets the source compile with GCC 6 and later: it writes the shifted minimum values in `SimpleModule.h` and three tests as `0-(1U<<n)` instead of `-1 << n`, which is undefined for a signed left shift, and it declares the NeXT test data as `signed char`.
- `03_CVE-2015-7747.patch` — Fixes a buffer overflow (CVE-2015-7747) in a conversion that changes both the sample format and the channel count, by passing the output format to the channel-matrix module where the source passes the input format. It also adds the `sixteen-stereo-to-eight-mono` test for the fix.

## Notes

- **None of the patches is optional.** The library parses whatever file an editor or a converter
  is handed, and most of the patches are bounds and overflow checks in its decoders.
- **The patches are a list, applied in Debian's order.** `build.sh` names each one in a `for`
  loop. A glob, which is a shell wildcard that matches file names, would sort `0013` before
  `01`. A patch file dropped into the directory without a line in that loop is never applied.
- **`autoreconf -fi` runs before `configure`.** `autoreconf` rebuilds `configure` and the
  `Makefile.in` files from their sources. It is needed because `03_CVE-2015-7747.patch` adds a
  test to `test/Makefile.am`, which makes the `Makefile.in` generated for the release stale. Without
  regenerating up front, `make` would call the automake version the tarball was made with.
- The manual pages ship prebuilt in the tarball and are installed as they are, so the
  documentation tools are not dependencies.
- **Every advisory repology matches against 0.3.6 is fixed by the series.** Repology is a
  service that tracks package versions and flags the vulnerable ones. The series is Debian's
  0.3.6-6, and it fixes what Debian's tracker lists as fixed there: CVE-2017-6827 to
  CVE-2017-6839 and CVE-2020-18781 by `04` to `10`, CVE-2018-13440 by `11`, CVE-2018-17095 by
  `12`, CVE-2022-24599 by `0013` and CVE-2019-13147 by `0014` and `0015`. Upstream has made no
  release since 0.3.6, so repology sees only the version.
