## About

ICU, International Components for Unicode, is a library that programs call for Unicode and locale
services, the parts of handling text that differ from one language or region to the next. It
covers:

- character properties and names;
- collation, which is sorting text in a language's own order;
- text boundaries;
- number, date and time formatting;
- time zones;
- conversion between character sets.

In KDOS it is used by [harfbuzz](#port-harfbuzz), [libxml2](#port-libxml2), boost, both Qt series,
the web engines, [nodejs](#port-nodejs)'s `Intl`, and postgresql's collation, among others.

The source is upstream's archive of the release tag, which holds ICU for C, ICU for Java and the
tools beside them. The build uses `icu4c/source` alone. The tag archive carries the locale data
in source form, so configure runs python3's `icutools.databuilder` to write the data build's
rules, and the data library is compiled from those sources. That is the reason for python3 in
`depends`.

## Flags

- `CC=gcc` — Names the C compiler. configure's own search tries `cc` and `clang` before `gcc`. The
  chroot already sets the same `CC=gcc` and `CXX=g++` for every port; see
  [A configuration script preferring another compiler](../../../../docs/kdos/05-developer/build-troubleshooting.md#a-configuration-script-preferring-another-compiler).
- `CXX=g++` — Names the C++ compiler. configure's search tries `c++` and `clang++` before `g++`.
- `--disable-samples` — Builds none of the sample programs, which are not installed.
- `--disable-tests` — Builds none of the test suites, which the recipe does not run.

## Notes

The last line of `build.sh` compiles the time-zone rules `data/misc/zoneinfo64.txt` into a
separate `zoneinfo64.res` in `/usr/share/icu/$version/`. It uses the `genrb` just built, and runs
it against the libraries just built in `lib/` rather than any ICU already installed.

ICU's own data library carries the same rules. This extra file is for nodejs, whose `build.sh`
copies it over the `zoneinfo64.res` inside its vendored Rust crate, so that its `Temporal` and
ICU's `Intl` read one time-zone database (see
[Data with no other source form](../../../../docs/kdos/01-philosophy/why-kdos.md#data-with-no-other-source-form)).
nodejs finds the file by the version `pkg-config --modversion icu-uc` prints, so the directory
name must stay the ICU version.

`series = 78` keeps the port on ICU 78, because nodejs does not build against ICU 79. The cause is
in V8, the JavaScript engine inside nodejs:

- ICU 79 implements Unicode 18. Under it the case-insensitive closure of a BMP character can hold
  a supplementary code point (U+1DF95 folds to U+00DF). The closure is the set of characters that
  match one another when case is ignored. A BMP character is one in Unicode's Basic Multilingual
  Plane, up to U+FFFF, and a supplementary code point lies above it.
- V8's build-time generator `gen-regexp-special-case`, which nodejs runs, passes every member of
  that closure to a canonicaliser that accepts UTF-16 code units only. The generator
  then aborts with `Check failed: ch <= 0xffff`.
- V8's own main branch removes supplementary code points from the closure first
  (`RemoveSupplementary` in `src/regexp/gen-regexp-special-case.cc`).

The series moves once the nodejs port carries that change. The port is listed in
`ports/holds-v0.3`, the file that names the ports this release keeps below their newest stable
release.
