## About

[Netpbm]{.idx} is several hundred small converters and filters for the PBM, PGM, PPM and PAM image
formats (`pngtopnm`, `pnmscale`, `ppmtojpeg`, `pamcut` and so on) and the `libnetpbm` library they
share. The programs are built to be chained in a pipeline, where each one passes its output to the
next. groff and gts depend on it.

The source is a release of the `netpbm-make-dist` project, whose tarball carries Netpbm's HTML user
guide beside the code.

## Flags

Netpbm has no configure script that a recipe can drive. Its settings live in a file, `config.mk`.
`build.sh` copies `config.mk.in` to `config.mk` and passes every setting the build relies on,
defaults among them, on the `make` command line.

- `DEFAULT_TARGET=nonmerge` — Build each program as its own executable, rather than one merged
  binary that every program name links to. With `NETPBMLIBTYPE=unixshared`, `NETPBMLIBSUFFIX=so`,
  `STATICLIB_TOO=Y` and `LINKERISCOMPILER=Y`, this is `config.mk.in`'s own default, named so the
  build does not depend on it. Those four settings say that `libnetpbm` is a Unix shared library,
  that a static `libnetpbm.a` is built beside it, and that linker options are passed in the `-Wl,`
  form a compiler driver takes.
- `CC=gcc` — Compile and link with `gcc`. The default is `cc`.
- `LDRELOC="ld --reloc"` — The command that combines relocatable objects into one. The default,
  `NONE`, says the system has none.
- `LINKER_CAN_DO_EXPLICIT_LIBRARY=Y` — Let the linker take a library as a file name on its command
  line, rather than only through `-l`.
- `CFLAGS_SHLIB=-fPIC` — Compile the library's objects as position-independent code, which a
  shared library needs so that it can be loaded at any address. The default is empty.
- `STRIPFLAG=` — Install the programs unstripped, that is, with their symbol tables left in.
  Netpbm's installer strips by default. A port keeps an upstream's stripping switched off so the
  package carries the symbols its flags compiled; see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy).
- `WANT_SSE=Y` — Use the SSE intrinsics where Netpbm's code has them.
- `TIFFLIB=-ltiff` — With `JPEGLIB=-ljpeg`, `PNGLIB=-lpng`, `ZLIB=-lz` and `JASPERLIB=-ljasper`,
  build the converters for TIFF, JPEG, PNG and JPEG 2000 against those libraries. The first four
  default to `NONE`, which leaves their converters out. JasPer defaults to the copy of libjasper in
  `converter/other/jpeg2000/libjasper`, so the setting links the [jasper](#port-jasper) port
  instead of that copy. The empty `*HDR_DIR` settings say the headers are in the compiler's default
  path.
- `X11LIB=NONE` — Build no `pamx`, the program that displays an image on an X server.
  `config.mk.in`'s default, named. The setting alone is not enough: `other/pamx/Makefile` ignores
  it once pkg-config knows `x11`, and [libX11](#port-libX11) comes in a later phase than this port.
  `no-pamx.patch` therefore takes the directory out of the build as well, and the package then does
  not vary with what the tree holds.
- `LINUXSVGALIB=NONE` — Build no `ppmsvgalib`, which needs Svgalib. `config.mk.in`'s default,
  named.
- `RGB_DB_PATH=/usr/share/netpbm/rgb.txt` — Look up colour names in the one colour database the
  package installs. The default list also names `/etc/X11/rgb.txt` and other X11 paths, and
  `/etc/X11` must never exist on KDOS; see
  [No Xorg server](../../../../docs/kdos/01-philosophy/principles.md#no-xorg-server-and-one-carve-out).

## Notes

**Installing by hand.** `make package` assembles the build in `$SRC_ROOT/netpbm-pkg`, and
`build.sh` copies its parts into `$PKG` by hand:

- `bin` and the libraries;
- the `sharedlink` and `staticlink` development links;
- the headers;
- `misc` (with `rgb.txt`), into `/usr/share/netpbm`.

The package directory holds only a `pkgconfig_template`, which Netpbm's interactive `installnetpbm`
script fills in. `build.sh` does not run that script, so it writes `netpbm.pc` itself.

**Licence texts.** Netpbm's licence texts are not at the top of the source, where kpkg collects
them, so `build.sh` installs them into `/usr/share/licenses/netpbm`. The IJG, GPL and LGPL texts
come from `doc/`. The BSD-3-Clause text is only in source headers, so `build.sh` installs the
copyright comment of each BSD-licensed source file as `BSD-<file>`.

**Manual pages.** The manual pages are generated from the HTML user guide with Netpbm's own
`buildtools/makeman`, which is why `python3` is a build dependency. Every page is converted except
these:

- the guide's directory and error pages (`directory.html`, `liberror.html`, `libnetpbm_dir.html`);
- the pages of programs this build does not provide: `hpcdtoppm` (the package carries only a
  stand-in script that says the real program is distributed separately), `ppmsvgalib` (no Svgalib)
  and `vidtoppm`, which Netpbm never builds.

The list also names `error.html`, which this release's guide does not carry. The converted
`index.html` becomes `netpbm(1)`.

**JBIG.** `JBIGLIB` is left at its default, so `jbigtopnm` and `pnmtojbig` are linked against the
copy of libjbig in `converter/other/jbig/libjbig`, not the [jbigkit](#port-jbigkit) port.
