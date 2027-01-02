## About

[Gmsh]{.idx} generates finite-element meshes from its own `.geo` scripts or CAD files, and shows a
solver's results. The port builds the FLTK window, `libgmsh` and the Python module `gmsh`.

## Flags

- `CXXFLAGS="$CXXFLAGS $(pkg-config --cflags cairo)"` — [fltk](#port-fltk)'s headers include
  `<cairo.h>` with no directory.
- `-DENABLE_BUILD_SHARED=ON` — The Python module loads the shared library; off by default.
- `-DENABLE_CAIRO=ON` — Draws the interface's text through Cairo.
- `-DENABLE_SYSTEM_CONTRIB=ON` — Uses [eigen](#port-eigen) and [tinyxml2](#port-tinyxml2); the other
  bundled libraries are not ports.
- `-DENABLE_CGNS=OFF` — With `ENABLE_MMG`, leaves out a library that is not a port.
- `-DENABLE_RPATH=OFF` — Writes no RPATH.
- `-DCMAKE_REQUIRE_FIND_PACKAGE_HDF5=ON` — Stops when [hdf5](#port-hdf5) is missing; upstream only
  drops MED.

## Notes

- The two `grep` lines after the configure stop the build when MED support or the system tinyxml2
  has dropped out. Upstream says nothing.
- `build.sh` moves `gmsh.py` into `site-packages`. The module looks for `libgmsh.so.<major>.<minor>`
  beside itself and two directories up, so `/usr/lib` is still found. Do not move it deeper.
