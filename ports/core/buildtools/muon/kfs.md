## About
muon is an implementation of the Meson build system in C99, an older and widely supported version
of the C language. It reads the same `meson.build` files that Meson does. The same binary also
contains samurai, an implementation of Ninja, the tool that runs the compile steps.

KDOS builds exactly one port with muon: [pkgconf](#port-pkgconf). Every other Meson port is built
with [meson](#port-meson), which is written in Python. muon bootstraps with a C compiler alone:
it builds itself from its source with no other build system. It can therefore be installed before
any `pkg-config` exists, and for that reason `30_foundation`'s opening run installs it ahead of
pkgconf.

The build bootstraps itself in two stages:

1. `./bootstrap.sh stage1` compiles the whole of muon from one amalgamated C file,
   `src/amalgam.c`, with the C compiler alone. The result is `stage1/muon-bootstrap`.
2. That binary configures the real build as a Meson project and builds it with its own built-in
   samurai (`samu`). The result, `build/muon`, installs itself.

## Flags
- `-Dlibcurl=disabled`, `-Dlibarchive=disabled` — Build without the two libraries muon uses to
  download and unpack wraps. A wrap is Meson's mechanism for fetching a missing dependency's
  source. The build has no network and passes `-Dwrap_mode=nodownload`, so wraps are never
  downloaded. Both libraries are built later in the same phase, so `auto` would decide
  differently on a rebuild.
- `-Dlibpkgconf=disabled` — Find pkg-config dependencies by running a `pkg-config` program rather
  than by linking libpkgconf. libpkgconf is pkgconf's library, and pkgconf is built with muon, so
  muon is built before it.
- `-Dtracy=disabled` — Build without the Tracy profiler, a tool for measuring where a program
  spends its time. Tracy is not a port in the tree.
- `-Dmeson-docs=disabled` — Do not embed the Meson project's reference documentation in the
  binary. That documentation comes from the bundled `meson-docs` subproject, and building it runs
  `python3`. With `auto` the option turns on whenever `python3` is found. python3 is built later
  in the same run, so a muon rebuilt after it would differ. The manual pages, `muon(1)`,
  `meson.build(5)` and `meson-reference(3)`, are built and installed either way. Without the
  subproject, `meson-reference(3)` lists each function's signature with only the descriptions
  muon's own source carries.
- `-Dmeson-tests=disabled` — Leave out the bundled `meson-tests` subproject. It holds the Meson
  project's test cases, which muon's own test suite runs. The recipe runs no tests.
- `-Dwebsite=disabled` — Do not build muon's website. Off is upstream's default.

## Notes
`meson.build(5)` is written in scdoc, a small language for writing manual pages. That is why the
recipe depends on [scdoc](#port-scdoc), the program that turns it into a manual page.
