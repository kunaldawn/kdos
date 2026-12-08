## About

qrupdate is a Fortran library of fast updates to QR, Cholesky and LU factorisations. A
factorisation splits a matrix into simpler factors that are quicker to compute with. After a
rank-one change to the matrix, or a row or column inserted or deleted, qrupdate recomputes the
factors from the old ones instead of from scratch.

In KDOS, [octave](#port-octave) links it for its `qrupdate`, `cholupdate`, `qrinsert`,
`qrdelete` and related functions.

The source is `qrupdate-ng`, a maintained fork of Jaroslav Hajek's original library with a CMake
build. It installs the same `libqrupdate`, so Octave's configure finds it as `-lqrupdate`. It
calls BLAS and LAPACK, the standard linear algebra routines, which here are
[openblas](#port-openblas).

## Flags

- `-DBLA_VENDOR=OpenBLAS` — Tell CMake's `FindBLAS` and `FindLAPACK` to look for OpenBLAS only.
  Without it they try each vendor they know in turn.
- `-DINTEGER8=OFF` — Build with Fortran's default 4-byte integers. `ON` would ask for a BLAS with
  8-byte integers (`BLA_SIZEOF_INTEGER 8`). [openblas](#port-openblas) is built with the default
  32-bit interface, and the two must agree on the integer size.
- `-DCMAKE_DISABLE_FIND_PACKAGE_Doxygen=ON` — Make CMake's `find_package(Doxygen)` fail, so no
  API reference is set up. Without it the build would pick doxygen up whenever another port has
  put it in the build root, and the package would differ by what happened to be installed.
- `-DBUILD_SHARED_LIBS=ON` — Build `libqrupdate.so`, the shared library. This is upstream's
  default.
- `-DBUILD_STATIC_LIBS=OFF` — Build no `libqrupdate.a`, the static library, and install no
  `qrupdate-static.pc`. `BUILD_STATIC_LIBS` is an option of its own in `qrupdate-ng`, and it is on
  by default. `qrupdate-static.pc` names `blas` and `lapack` as requirements, modules nothing in
  KDOS provides, so the package lint refuses it.

## Patches

- `pc-openblas.patch` — In `qrupdate.pc.in`, the template for the file pkg-config reads, replaces `Requires: blas, lapack` with `Requires.private: openblas`. The tree has no `blas.pc` or `lapack.pc`, only OpenBLAS's `openblas.pc`, so with upstream's line `pkg-config qrupdate` fails for want of two packages that do not exist. As a private requirement it is read only for static linking, and a consumer of the shared library is not given `-lopenblas` it does not call directly.
