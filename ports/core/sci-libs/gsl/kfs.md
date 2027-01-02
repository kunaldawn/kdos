## About
The GNU Scientific Library is a C library of numerical routines: special functions, random numbers,
integration, root finding and statistics. Inkscape, Krita, LabPlot, QGIS and GNU Radio link it. Its
matrix work goes to [openblas](#port-openblas).

## Patches
- `openblas-default-cblas.patch` — Makes `gsl.pc` and `gsl-config` name `-lopenblas`, not GSL's own
  slow `-lgslcblas`.

## Notes
`libgsl` leaves the `cblas_*` symbols undefined. A program that links it must link a CBLAS too, and
takes its name from `gsl.pc`. One that names `-lgslcblas` itself gets the slow routines.

Some of upstream's headers are not valid UTF-8, which breaks a build that reads them as text. The
loop after the install converts them.
