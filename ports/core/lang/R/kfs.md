## About
R is a language for statistics and data analysis. The port has the recommended packages, such as Matrix
and survival, and `libR.so`, through which RKWard and Cantor run R. Its matrix work runs on
[openblas](#port-openblas).

## Flags
- `CXXFLAGS="$CXXFLAGS -D__MUSL__"` — R records the flags for every package built later, and Rcpp picks its code
  by this name.
- `rdocdir=/usr/share/doc/R`, `rincludedir=/usr/include/R`, `rsharedir=/usr/share/R` — Otherwise they are all
  inside `/usr/lib/R`.
- `--enable-R-shlib` — Builds `libR.so`; off by default.
- `--disable-java` — rJava is not a port, and configure would record a JDK's path.
- `--with-blas=-lopenblas`, `--with-lapack` — Both from OpenBLAS, not R's slow copies.
- `LIBR_LDFLAGS=` — Keeps this build's `LDFLAGS` out of `libR.pc`, which every program that links R reads.

## Notes
- **Keep the `test` lines.** Configure drops Tcl/Tk with only a warning. The lines stop a build without
  `tcltk.so`, `R_X11.so`, `libR.so` or a recommended package.
- **`--sysconfdir=/etc/R` has no effect.** R keeps its configuration in `/usr/lib/R/etc`.
- **`src/nmath/standalone`** is built for `libRmath.so`, R's distribution functions for other programs.
