## About
CMake reads a project's description and writes build files for Make or Ninja. Most C++ ports need
it, so it is in [the pinned run](../../../../docs/kfs/06-foundation/intro.md#the-pinned-run) of
`30_foundation`, and its own `bootstrap` script builds it.

## Flags
- `--no-backup-if-mismatch` — Leave no `.orig` in `Modules`, which is installed whole and which the
  package lint would refuse.
- `-include cstdint` — Some of its files use `uint64_t` without including the header.
- `--datadir`, `--docdir`, `--mandir` — Relative to the prefix, so each has no `/usr`. The defaults
  are `/usr/doc` and `/usr/man`, and a directory named for the version.
- `--sphinx-man` — Build the manual pages with [python3-sphinx](#port-python3-sphinx). The source
  has none ready-made.
- `--system-libs` — Link system libraries, except the four below, and stop if one is missing.
- `--no-system-curl` — curl needs [brotli](#port-brotli), which is built with CMake.
- `--no-system-jsoncpp` — [jsoncpp](#port-jsoncpp) is a later port.
- `--no-system-cppdap`, `--no-system-librhash` — Neither is a port.
- `CMake_BUILD_LTO=ON` — Build CMake with link-time optimisation.
- `BUILD_CursesDialog=ON`, `CMAKE_REQUIRE_FIND_PACKAGE_Curses=ON` — Build `ccmake`, and stop if
  ncurses is missing. The first alone only warns.

## Patches
- `gnuinstalldirs-lib.patch` — Makes `CMAKE_INSTALL_LIBDIR` default to `lib` and not `lib64`, for
  every CMake port after this one.

## Notes
Without the patch, a CMake port that sets no library directory installs in `lib64`, which
[the package lint](../../../../docs/kdos/03-architecture/packaging.md#the-package-lint) refuses.
