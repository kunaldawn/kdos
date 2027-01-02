## About
FFTW computes Fourier transforms, which split a signal into its frequencies. PipeWire, Ardour, GNU
Radio, ImageMagick, Krita and Octave use it. The port builds it three times, for double
(`libfftw3`), single (`libfftw3f`) and long double (`libfftw3l`) precision.

## Flags
- `--enable-openmp` — Build `libfftw3_omp` beside `libfftw3_threads`. Programs link the one they
  were written for.
- `--enable-sse2`, `--enable-avx`, `--enable-avx2`, `--enable-avx512` — Build code for each. FFTW
  picks at run time, so it also runs on an older processor.
- `F77=gfortran` — How configure learns Fortran's symbol names. Without a compiler it only warns and
  guesses.
- `--enable-float`, `--enable-long-double` — Choose the precision of the second and third build.

## Notes
The third configure line must leave out the SIMD switches. configure stops with "SSE2 requires
single or double precision".

Keep `make clean` between the builds, or the next links objects of the precision before.
