## About

[IfcOpenShell]{.idx} reads and writes IFC, the open format for building models: two C++ libraries,
the `IfcConvert` command and the `ifcopenshell` Python module. [FreeCAD](#port-freecad)'s BIM
workbench imports the module.

## Flags

- `-S cmake` — The top `CMakeLists.txt` is in `cmake/`.
- `-DCMAKE_INSTALL_INCLUDEDIR:PATH=include/ifcopenshell` — Keeps generic directories such as
  `serializers` out of `/usr/include`.
- `-DADD_COMMIT_SHA=OFF` — Adding the commit to the version needs a git checkout.
- `-DBUILD_ONLY_COMMON_SCHEMAS=ON` — Compiles IFC2X3, IFC4 and IFC4X3_ADD2 only; each is megabytes
  of C++.
- `-DWITH_CGAL=OFF` — CGAL brings in `svgfill`, whose `svgpp` submodule is empty in the tarball.
- `-DCOLLADA_SUPPORT=OFF`, `-DUSD_SUPPORT=OFF`, `-DWITH_ROCKSDB=OFF` — These libraries are not
  ports.
- `-DGLTF_SUPPORT=ON` — glTF output, off by default.
- `-DPython_EXECUTABLE=/usr/bin/python3` — Given with `PYTHON_EXECUTABLE`, because the project reads
  both names.

## Notes

**A bump edits `python-version.patch` too.** The release number is written in it, where upstream has
`0.0.0`. FreeCAD reads that version and, below 0.7, offers to download IfcOpenShell.
