## About

Hydrogen is a drum machine: kits of samples, played from patterns that you arrange into songs. Its
manual is a second source.

## Flags

- `-D DISPLAY_VERSION_PIPELINE` — the version to show; otherwise it comes from git and ends in a
  bare `-`.
- `-D WANT_QT6=ON` — the default is Qt 5, and configure falls back to it when Qt 6 is missing.
- `-D WANT_DEBUG=OFF` — the default is a debug build, without optimisation.
- `-D WANT_LIBARCHIVE=ON` — read drum kits with libarchive, not libtar.
- `-D WANT_LRDF=ON` — sort LADSPA effects into categories, with [lrdf](#port-lrdf).
- `-D WANT_RUBBERBAND=OFF` — upstream says the linked library gives wrong timing; the `rubberband`
  command is used instead.
- `-D WANT_LASH=OFF` — not a port.
- `-D WANT_CPPUNIT=OFF` — no tests.

## Patches

- `nodevel.patch` — Sets `IS_DEVEL_BUILD` to `false` without a git tag; otherwise every start shows a box about a development version.

## Notes

- The project ignores `CXXFLAGS`. Export `CMAKE_CXX_FLAGS`, or the tree's flags do not reach the
  compiler.
- `data/doc` is an empty submodule in the tarball. `build.sh` replaces it with the documentation
  source, which must have the same version.
- `build.sh` writes its own desktop entry, because upstream's claims every XML file.
