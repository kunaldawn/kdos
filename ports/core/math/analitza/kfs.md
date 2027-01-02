## About
Analitza is KDE's library for mathematical expressions: it parses, evaluates and plots them in 2D and 3D.
[kalgebra](#port-kalgebra) and [cantor](#port-cantor) are built on it.

## Flags
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Eigen3=ON` — Without [eigen](#port-eigen) the functions `eigenvalues` and
  `eigenvectors` are dropped.
