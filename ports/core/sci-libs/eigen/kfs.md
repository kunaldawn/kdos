## About

Eigen is a C++ library for linear algebra, the mathematics of matrices and vectors. It provides
dense and sparse matrices, vectors, decompositions and solvers.

Eigen is a template library that lives entirely in headers. Nothing is compiled for it to be
used: a consumer (a program or library that uses Eigen) includes the headers from
`/usr/include/eigen3`, and the compiler generates the code inside that consumer.

In KDOS it is built into [blender](#port-blender), [freecad](#port-freecad), [krita](#port-krita),
[opencv](#port-opencv), [vtk](#port-vtk), [cgal](#port-cgal), [ceres-solver](#port-ceres-solver)
and [nextpnr](#port-nextpnr), among others.

The build only configures the source and installs three things: the headers, the CMake package
files and the pkg-config file.

## Flags

- `-DEIGEN_BUILD_BLAS=OFF`, `-DEIGEN_BUILD_LAPACK=OFF` — Do not build Eigen's own BLAS and LAPACK
  libraries (`libeigen_blas`, `libeigen_lapack`). BLAS and LAPACK are the standard sets of linear
  algebra routines that numerical programs call. Upstream builds its own by default when Eigen is
  the top-level project. The tree's BLAS and LAPACK is [openblas](#port-openblas).
- `-DEIGEN_BUILD_DOC=OFF` — Set up no documentation targets. Those targets run Doxygen, a tool
  that generates reference pages from source code, over the headers.
- `-DEIGEN_BUILD_DEMOS=OFF` — Set up no demo programs.
- `-DEIGEN_BUILD_PKGCONFIG=ON` — Install `eigen3.pc`, so that a consumer that asks pkg-config for
  `eigen3` finds the headers. This is upstream's default for a top-level build.
