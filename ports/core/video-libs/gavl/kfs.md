## About

gavl is the Gmerlin audio and video library. It converts between pixel formats, colourspaces and
sample formats, and it scales. A pixel format is the way a video frame's colours are stored, and a
sample format is the way audio samples are stored.

In KDOS it is there for [frei0r-plugins](#port-frei0r-plugins), whose plugins that scale or
convert frames are built with it. The package installs only the library, its headers and its
pkg-config file, the small file that tells another build which compiler and linker options the
library needs.

## Flags

- `--without-doxygen` — Do not build the API reference, which is made with Doxygen, a tool that
  writes documentation from the comments in source code. Without the switch configure looks for
  `doxygen` and stops with an error when it is not installed.
- `--with-cpuflags=none` — Add no processor-specific compiler flags. The default, `auto`, runs
  `cpuinfo.sh` over `/proc/cpuinfo` and compiles for the processor of the machine that builds, so
  the library would fault on an older one. The SIMD paths (routines that use processor
  instructions working on several values at once) are chosen at run time either way.
- `LDFLAGS="$LDFLAGS"` — Give the tree's link flags again, on the first `make -C gavl` line.
  configure replaces `LDFLAGS` with its own value, which drops the tree's link flags. On the `make`
  line they override configure's value. Without this the link loses `-z now` and the package lint,
  the checks kpkg runs on a package's files, warns (see
  [What the package lint refuses](../../../../docs/kdos/05-developer/writing-ports.md#what-the-package-lint-refuses)).

## Patches

- `no-x87-fpmath.patch` — Edits the generated `configure` so that it does not add `-mfpmath=387` to `CFLAGS` when the compiler accepts the flag, as GCC does on x86-64. With the flag, the library's floating-point arithmetic is compiled for the x87 unit instead of SSE, the x86-64 default.

## Notes

`build.sh` does not run `make` over the whole tree. It builds and installs two subdirectories,
`gavl` and `include`, and then installs `gavl.pc` from the top.

The other directories hold the test and benchmark programs (`src`) and the utilities (`utils`),
which a plain `make` compiles with the library. Several of the tests, `scaletest.c` and
`blend_test.c` among them, call `memset` without including `<string.h>`. That is an implicit
declaration, which GCC 14 and later reject as an error.
