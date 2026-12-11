## About

OpenBLAS is an optimised implementation of BLAS, the basic dense linear algebra routines that
numerical programs call to multiply matrices and vectors. The same library also holds LAPACK,
the higher-level routines built on top of BLAS.

It is the one BLAS and LAPACK in KDOS: there is no reference `lapack`, `blas` or `cblas` port.
[numpy](#port-numpy), [scipy](#port-scipy), [octave](#port-octave), [R](#port-R),
[gsl](#port-gsl), [qrupdate](#port-qrupdate) and the rest of the numerical ports all land their
matrix work here.

## Flags

- `DYNAMIC_ARCH=1` — Compile a kernel set for each x86-64 processor family OpenBLAS knows
  (Prescott, Core2, Nehalem, Haswell, Zen, SkylakeX, Sapphire Rapids and the rest) into the one
  library, and choose among them by `cpuid` when it is loaded. A kernel here is a routine tuned
  for one processor family, and `cpuid` is the instruction a program uses to ask the processor
  what it is. This is the run-time dispatch the tree's rule asks for wherever upstream offers it.
  A build for one processor would be a
  [machine-specific build](../../../../docs/kdos/05-developer/writing-ports.md#every-port), which
  is [`kdos march`](../../../../docs/kdos/04-programs/kdos-command.md#kdos-march)'s choice and not
  the recipe's.
- `TARGET=CORE2` — Set the processor assumed for the code outside the per-family kernels. Upstream
  advises setting it with `DYNAMIC_ARCH=1` to the oldest model expected. Left out, the common code
  is compiled for the build machine and can die with an illegal instruction on a weaker one before
  it reaches a kernel.
- `USE_THREAD=1`, `USE_OPENMP=0` — Thread the library with its own pthreads server rather than
  OpenMP. Both are ways of spreading work over several processor cores. With threading on,
  OpenBLAS also takes its own locks, so several threads of one program may call it at once.
- `NUM_THREADS=64` — Set the most threads the library will run. The number is fixed at build
  time; a program may ask for fewer at run time. Upstream warns that a large value costs memory
  for internal structures even when fewer threads are used.
- `NO_STATIC=1` — Install no `libopenblas.a`, the static form of the library.
- `NO_AFFINITY=1` — Never pin OpenBLAS's threads to cores. This is upstream's default. Upstream
  notes that pinning can lock a calling program's threads onto the same cores, and names NumPy
  and R as programs it has hurt.
- `FC=gfortran` — Name the Fortran compiler. With one, the LAPACK half is compiled from its
  Fortran sources. With none found, OpenBLAS falls back to a C translation of LAPACK. gfortran
  comes with [gcc](#port-gcc).

## Notes

`build.sh` makes five links after the install: `libblas.so`, `libblas.so.3`, `liblapack.so`,
`liblapack.so.3` and `libcblas.so`. All of them point at `libopenblas.so`.

Consumers, the programs and libraries that use BLAS, look the libraries up by those names.
Without the links, two things go wrong:

- a configure script that tests `-lblas` or `-llapack` reports no BLAS;
- a binary that asks the loader for `libblas.so.3` or `liblapack.so.3` does not start.

The links are owned by this package, so no other port may install a reference BLAS or LAPACK
under those names.

Both `make` lines carry the same variables. `make install` reads `Makefile.system` again and
decides from the variables what to copy. `NO_STATIC=1`, for example, is what keeps
`libopenblas.a` out of the package. A variable changed in one line and not the other therefore
installs something other than what was built.
