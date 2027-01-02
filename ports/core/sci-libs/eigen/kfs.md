## About
Eigen is a C++ library for matrices and vectors, in headers only. Blender, FreeCAD, Krita, OpenCV,
VTK and others compile it in, so a change to it reaches them only when they are rebuilt.

## Flags
- `-DEIGEN_BUILD_BLAS=OFF`, `-DEIGEN_BUILD_LAPACK=OFF` — Build no BLAS and LAPACK. The tree's are
  [openblas](#port-openblas)'s.
- `-DEIGEN_BUILD_DOC=OFF`, `-DEIGEN_BUILD_DEMOS=OFF` — Build no reference pages or demo programs.
