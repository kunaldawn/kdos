## About
[libpano13]{.idx} is the Panorama Tools library: it maps photographs between lens and panorama
projections and finds the camera positions that make them fit. [hugin](#port-hugin) computes with
it. It also installs the `PT*` commands, which work on panoramas from a script.

## Flags
- `-DUSE_SPARSE_LEVMAR=ON` — Solves large panoramas with a sparse Levenberg-Marquardt optimiser over
  [suitesparse](#port-suitesparse). Without it the time grows steeply with the number of pictures.
- `-DSUPPORT_JAVA_PROGRAMS=OFF` — Leaves out the glue for PTEditor and PTViewer, two old Java
  programs.
