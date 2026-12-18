## About

Analitza is KDE's library for mathematical expressions. It holds:

- the parser and evaluator, which are based on MathML, a standard XML format for writing
  mathematics;
- the symbolic operations;
- the 2D and 3D function plotter, with its QML module.

[kalgebra](#port-kalgebra) and [cantor](#port-cantor) are built on it.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`. KDOS passes
  it because the image is English only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Eigen3=ON` — Makes [eigen](#port-eigen) a requirement, so the
  configure stops if it is missing. Analitza's `eigenvalues` and `eigenvectors` functions are built
  on it. Upstream looks for it as optional and leaves both functions out without it.

## Notes

The 3D plotter draws with OpenGL through [libglvnd](#port-libglvnd).
