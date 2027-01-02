## About
OpenBLAS is KDOS's BLAS and LAPACK: the matrix routines under NumPy, Octave, R and GSL.

## Flags
- `DYNAMIC_ARCH=1` — Build code for each processor family and choose at run time.
- `TARGET=CORE2` — Build the rest for an old processor, not the build machine's.
- `NUM_THREADS=64` — The thread limit.
- `FC=gfortran` — Without it LAPACK is built from a C translation.

## Notes
Give both `make` lines the same variables, or the install differs from the build.

Keep the `libblas` and `liblapack` links: programs look for those names. No other port may install
them.
