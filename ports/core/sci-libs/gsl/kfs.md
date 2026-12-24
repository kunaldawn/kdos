## About

The GNU Scientific Library (GSL) is a C library of numerical routines. It covers the areas
outside dense linear algebra: special functions, random number distributions, integration,
interpolation, root finding, minimisation, FFTs and statistics.

In KDOS, [gnuradio](#port-gnuradio), [inkscape](#port-inkscape), [krita](#port-krita),
[labplot](#port-labplot), [qgis](#port-qgis) and [bcftools](#port-bcftools) link it.

GSL's vector and matrix operations call CBLAS, the C interface to BLAS, which is the standard set
of basic linear algebra routines. In KDOS that CBLAS is [openblas](#port-openblas).

## Patches

- `openblas-default-cblas.patch` — Changes the CBLAS library a consumer (a program that links GSL) is told to link, from GSL's own `-lgslcblas` to `-lopenblas`. It does so in both places GSL hands the name out: the `GSL_CBLAS_LIB` variable in `gsl.pc.in`, which `pkg-config --libs gsl` expands, and the default of `GSL_CBLAS_LIB` in `gsl-config --libs`, together with that script's help text. A program can still choose another CBLAS by setting `GSL_CBLAS_LIB` when it runs `gsl-config`.

## Notes

`libgsl` itself leaves the `cblas_*` symbols undefined. Every program that links it must
therefore link a CBLAS as well, and it takes the name of that library from `pkg-config` or
`gsl-config`. That is why the patch changes the name those two give out.

GSL still builds and installs `libgslcblas.so`, its own reference CBLAS. The patch only changes
what consumers are pointed at. A program that names `-lgslcblas` itself links the reference
routines, not OpenBLAS.

The loop after the install deals with text encoding. A consumer that reads a header as text fails
on upstream's headers, because some of them are not valid UTF-8. The loop re-encodes each such
installed header from ISO-8859-1 (also called Latin-1) to UTF-8, and leaves every valid one
untouched. `gsl_complex_math.h`, whose copyright line spells a name in Latin-1, is one the loop
rewrites.
