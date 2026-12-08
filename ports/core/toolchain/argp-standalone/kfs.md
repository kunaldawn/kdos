## About

[argp]{.idx} is a command-line parser: the code that reads the options a program is started
with. A program describes its options in a table and `argp_parse()` handles them. It also writes
the `--help` and `--usage` text for the program.

argp is part of glibc, the GNU C library.
[musl](../../../../docs/kdos/06-reference/glossary.md#musl), the C library KDOS uses, leaves it
out, so this port supplies it as a separate library. The argp-standalone project took the code
from glibc's own source.

`elfutils` is the port in this phase that needs it. `dwarves`, `bcc`, `crun`, `v4l-utils` and
`qv4l2`, `freeipmi`, `f3`, `tlf` and `ptouch-print` name it too.

The package is one header, `/usr/include/argp.h`, and one static library, `/usr/lib/libargp.a`.
A static library is copied into each program that links it. A program that uses argp therefore
carries its own copy of the code, and nothing on the installed system loads `libargp` at run
time.

## Flags

- `autoreconf -fi` — generates the `configure` script before the build runs it. The source is
  GitHub's archive of a tag. That archive holds `configure.ac` and `Makefile.am`, the files the
  build system is generated from, but no generated `configure`.
- `CFLAGS="$CFLAGS -g0"` — sets the compiler flags on the `make` command line, which replaces the
  `CFLAGS` that `configure` wrote into the Makefile. argp-standalone's `configure.ac` appends
  `-ggdb3`, which asks for debug information, and a run of warning flags to `CFLAGS` after its
  checks. Without the override the library would carry debug information. With it, the library is
  compiled with the tree's flags and `-g0` and nothing else. The tree's flags include `-fPIC`,
  which produces code that can be loaded at any address. That lets the archive be linked into a
  shared library such as elfutils' `libdw`.

## Notes

Upstream's `Makefile.am` declares `libargp.a` and `argp.h` as `noinst_`, which means they are
built but never installed. `make install` therefore installs nothing, so `build.sh` copies the
two files into `$PKG` itself. `$PKG` is the
[staging tree](../../../../docs/kfs/17-appendices/glossary.md#staging-tree), the directory the
package is made from.

The source carries no licence text. Its `README.md` only names the licence, the
LGPL-2.1-or-later. The last line of `build.sh` installs that text from gcc's
`/usr/share/licenses/gcc/COPYING.LIB`, which is in every tree that can build this port.
