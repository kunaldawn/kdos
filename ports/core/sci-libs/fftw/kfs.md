## About

FFTW computes discrete Fourier transforms of any size and dimension. A Fourier transform breaks a
signal, such as a sound or an image, into the frequencies it is made of. Its consumers (the
programs and libraries that use it) in KDOS include [pipewire](#port-pipewire),
[alsa-utils](#port-alsa-utils), [ardour](#port-ardour), [gnuradio](#port-gnuradio),
[hackrf](#port-hackrf), [imagemagick](#port-imagemagick), [krita](#port-krita) and
[octave](#port-octave).

FFTW builds one floating-point precision per configure run. A precision is how many digits a
number keeps. For that reason `build.sh` configures, builds and installs three times into the
same package:

- double precision (`libfftw3`)
- single precision (`libfftw3f`)
- long double precision (`libfftw3l`)

Each of the three comes with its threads and OpenMP companion libraries, which the flags below
describe.

## Flags

- `--enable-threads` — Also build and install the threads library (`libfftw3_threads` and its
  single and long-double siblings). It runs one transform across several threads, using pthreads,
  the standard threading interface on Linux. Upstream builds no threaded library by default.
- `--enable-openmp` — Build the same kind of library again with OpenMP, a compiler feature for
  running loops in parallel, as a separate `libfftw3_omp`. The two libraries have different
  names, so both are installed and each consumer links the one it was written for.
- `--enable-sse2`, `--enable-avx`, `--enable-avx2`, `--enable-avx512` — Compile FFTW's SIMD
  codelets for each of these instruction sets. SIMD instructions let a processor work on several
  numbers at once, and a codelet is one of FFTW's small transform routines. FFTW checks at run
  time which of the instruction sets the processor has and uses only those, so the library still
  runs on a processor with none of the newer ones. This is the run-time dispatch the tree prefers
  to a build for one processor (see
  [Every port](../../../../docs/kdos/05-developer/writing-ports.md#every-port)).
- `--enable-fortran` — Build the Fortran-callable wrapper routines into the libraries, so that
  programs written in Fortran can call FFTW. This is upstream's default. `F77=gfortran` names the
  compiler from which configure reads how Fortran names its symbols. With no Fortran compiler
  found, configure warns and builds the wrappers with default names instead.
- `--enable-float` — Select single precision. This is the second run, which builds `libfftw3f`.
- `--enable-long-double` — Select long-double precision. This is the third run, which builds
  `libfftw3l`.

## Notes

The first two configure lines are built from the `$COMMON` variable. The third is written out in
full, because it must leave out the four SIMD switches. FFTW's SIMD code exists for single and
double precision only. Configure stops with "SSE2 requires single or double precision" (and the
same for each AVX switch) when one of them is given with `--enable-long-double`.

`build.sh` runs `make clean` between the runs. That is what keeps the second and third builds
from linking objects compiled for the precision before.

All three runs install into the same `$PKG`, the directory the package is assembled in. Their
files differ in name by the `f` and `l` suffixes, so none overwrites another's library. The
headers, `fftw3.h` and the Fortran include files, do not depend on the precision and are
installed three times over.
