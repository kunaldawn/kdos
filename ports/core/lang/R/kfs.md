## About

R is a programming language and environment for statistics and data analysis. This port installs:

- the interpreter, and `Rscript`, which runs an R script from the command line;
- the base and recommended packages (Matrix, MASS, lattice, survival, nlme, mgcv and the rest);
- the graphics devices, the parts of R that draw a plot on screen or write it to a file;
- `libR.so`, the shared library through which RKWard and Cantor embed R.

Linear algebra, the arithmetic of matrices, runs on [openblas](#port-openblas). The X11 graphics
device and the `tcltk` package run under
[Xwayland](../../../../docs/kdos/06-reference/glossary.md#xwayland). cairo and pango give the
PNG, SVG and PDF devices anti-aliased (smooth-edged) text with no display at all.

## Flags

- `CXXFLAGS="$CXXFLAGS -D__MUSL__"` — Defines the macro `__MUSL__` for C++. R records the flags
  in its `Makeconf` file, and every R package built later reads that file. Rcpp, and the
  packages built on it, choose their C library code paths by this macro.
  [musl](../../../../docs/kdos/06-reference/glossary.md#musl) is the C library KDOS builds with.
- `--sysconfdir=/etc/R` — R's build reads no `sysconfdir`, the usual name for the directory of
  configuration files. R writes its configuration files (`Renviron`, `Makeconf`,
  `repositories`) under `R_HOME/etc`, which is `/usr/lib/R/etc`, whatever this flag says.
- `rdocdir=/usr/share/doc/R`, `rincludedir=/usr/include/R`, `rsharedir=/usr/share/R` — Put R's
  documentation, C headers and shared data under `/usr/share` and `/usr/include`. Upstream's
  defaults put them inside `R_HOME`, R's own directory.
- `--enable-R-shlib` — Builds `libR.so`, the shared library that the `R` binary links and that
  an embedding program loads. Upstream's default is off.
- `--disable-R-static-lib` — Builds no `libR.a`, the static form of the same library. This is
  upstream's default.
- `--disable-java` — Skips R's Java setup. KDOS does not ship rJava, the package that connects R
  to Java. Left at its default, configure would look for a JDK (a Java development kit) and
  record its paths in `/usr/lib/R/etc/javaconf`.
- `--disable-nls` — Builds and installs no translated messages. KDOS ships English only (see
  [the size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `--enable-openmp` — Uses OpenMP, a standard way for a program to spread a loop across several
  processor cores, where R's code supports it. This is upstream's default.
- `--with-recommended-packages` — Builds and installs the recommended packages. They ship inside
  the tarball under `src/library/Recommended`, so they work with no network. Any other package
  from CRAN, R's package archive, is installed by the user.
- `--with-blas=-lopenblas`, `--with-lapack` — Takes BLAS and LAPACK, the two standard libraries
  of linear algebra routines, from OpenBLAS, which installs both. Matrix work then runs threaded
  and vectorised instead of on the reference copy that comes with R.
- `--with-readline`, `--with-pcre2`, `--with-ICU`, `--with-cairo`, `--with-libpng`,
  `--with-jpeglib`, `--with-libtiff`, `--with-libdeflate-compression` — Upstream's defaults,
  named explicitly. In order, they give: line editing in the console, regular expressions, ICU
  collation (sorting text by a language's rules), the cairo-based bitmap and vector devices,
  the image formats that `png()`, `jpeg()` and `tiff()` write, and libdeflate for compressing
  lazy-loaded R objects.
- `--with-x` — Builds the X11 graphics device and data editor, `R_X11.so`.
- `--with-tcltk`, `--with-tcl-config=/usr/lib/tclConfig.sh`,
  `--with-tk-config=/usr/lib/tkConfig.sh` — Builds the `tcltk` package against [tcl](#port-tcl)
  and [tk](#port-tk). The two paths name their configuration scripts directly.
- `LIBR_LDFLAGS=` — Empties this make variable while the `install-pc` target rewrites `libR.pc`.
  That file tells pkg-config, the tool a build asks for the flags a library needs, how to link
  `libR`. The `install` target writes the build's own `LDFLAGS` into the file's `Libs:` line,
  and every program that links `libR` through pkg-config would then take those flags too.

## Notes

`make -C src/nmath/standalone shared` and its install add `libRmath.so`. This is R's set of
distribution functions as a plain C library, which other programs can link without embedding R.
The install may also copy the static `libRmath.a`, and the recipe deletes it.

The `test -e` and `test -d` lines at the end turn a silently dropped feature into a failed
build. They check for `libR.so`, `R_X11.so`, `tcltk.so` and the six recommended packages Matrix,
MASS, lattice, survival, nlme and mgcv. The reason is that configure turns Tcl/Tk support off
with only a warning when it cannot use tcl or tk. Without these checks, a build with no
`tcltk.so` would install cleanly and the package would ship without it. With them, none of the
other checked libraries or packages can go missing without the build failing either.
