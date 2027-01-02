## About
qrupdate is a Fortran library that updates QR, Cholesky and LU factors after a small change to a
matrix. [octave](#port-octave) links it. The source is the fork `qrupdate-ng`, which has a CMake
build.

## Flags
- `-DBLA_VENDOR=OpenBLAS` — Look for [openblas](#port-openblas) only.
- `-DINTEGER8=OFF` — Use 4-byte integers, as openblas does. The two must agree.

## Patches
- `pc-openblas.patch` — Makes `qrupdate.pc` ask for `openblas`. Upstream names `blas` and `lapack`,
  which no port provides, so pkg-config would fail.

## Notes
Keep `-DBUILD_STATIC_LIBS=OFF`. The static library is on by default, and its `.pc` file names `blas`
and `lapack` too, which the package lint refuses.
