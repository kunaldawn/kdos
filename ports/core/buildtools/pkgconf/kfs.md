## About
pkgconf is the tree's [pkg-config]{.idx}, the tool a build asks when it needs to know how to use
an installed library. It reads the `.pc` files libraries install and prints the compiler and
linker flags a program needs to use them.

Build systems call it on a port's behalf. A configure script reaches it through
`PKG_CHECK_MODULES`, and Meson and CMake call it to find dependencies. Most ports that link a
library therefore run it, whether or not the recipe names pkgconf in `depends`. That is why it is
in the opening run of `30_foundation`.

The package lint, the check run over a finished package, runs it too, resolving every `.pc` file
a package ships (see
[The package lint](../../../../docs/kdos/03-architecture/packaging.md#the-package-lint)).
pkgconf is built with [muon](#port-muon).

## Flags
- `-Ddefault_library=both` — Build `libpkgconf` as a static archive as well as a shared library.
  A static archive is copied into the program that links it, and a shared library is loaded when
  the program runs. Meson's default is shared only.
- `-Dwith-pkg-config-dir` — Set the search path compiled in for `.pc` files, used when
  `PKG_CONFIG_LIBDIR` is unset: `/usr/lib/pkgconfig` and `/usr/share/pkgconfig`. Upstream derives
  the same two from the prefix, `libdir` and `datadir`. Naming them keeps the path independent of
  the `libdir` muon picks. The compiled-in path names nothing under `/usr/local`.
- `-Dwith-system-libdir` — Name the library directories whose `-L` pkgconf leaves out of `--libs`
  output, because the linker searches them anyway. `-L` is the linker option that adds a
  directory to search. The directories are `/lib` and `/usr/lib`, the two names of the one
  directory on KDOS's merged layout. Upstream's default is `{prefix}/{libdir}` alone.
- `-Dwith-system-includedir` — Name the header directory whose `-I` pkgconf leaves out of
  `--cflags` output, `/usr/include`. `-I` is the compiler option that adds a directory to search
  for headers.

## Notes
Upstream installs no program named `pkg-config`. Configure scripts and build systems run
`pkg-config` by that name, so the two `ln` lines add `/usr/bin/pkg-config`, a link to `pkgconf`,
and its manual page.
