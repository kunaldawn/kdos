## About
[IfcOpenShell]{.idx} reads and writes IFC, the open file format of building information modelling
(BIM). The port builds its C++ parser (`IfcParse`), its geometry library (`IfcGeom`, on
[OpenCASCADE](#port-opencascade)), the `IfcConvert` command, which turns an IFC model into OBJ,
glTF, STEP, IGES, SVG, XML or another IFC, and the `ifcopenshell` Python module.
[FreeCAD](#port-freecad)'s BIM workbench imports that module to open and edit IFC files natively.

## Flags
- `-S cmake` — IfcOpenShell keeps its top-level `CMakeLists.txt` in the `cmake/` directory, not at
  the root of the source.
- `-DCMAKE_INSTALL_INCLUDEDIR:PATH=include/ifcopenshell` — Install the headers under
  `include/ifcopenshell`. Upstream installs top-level directories named `ifcparse`, `ifcgeom` and
  `serializers`, which would otherwise sit directly in `/usr/include`.
- `-DBUILD_SHARED_LIBS=ON` — Build `IfcParse` and `IfcGeom` as shared libraries, upstream's
  default and the only build it supports, named.
- `-DADD_COMMIT_SHA=OFF` — Do not append the git commit and branch to the version, which is read
  from the `VERSION` file at the root of the source; it needs a git checkout the tarball is not.
- `-DUSE_CCACHE=OFF` — Do not launch the compiler through ccache, which upstream does by default
  whenever it is on `PATH`.
- `-DBUILD_ONLY_COMMON_SCHEMAS=ON` — Compile only the schemas upstream calls common, IFC2X3,
  IFC4 and IFC4X3_ADD2, instead of every schema in its default list. Each schema is several
  megabytes of generated C++ source and header to compile.
- `-DBUILD_IFCGEOM=ON`, `-DBUILD_IFCPYTHON=ON`, `-DBUILD_CONVERT=ON`, `-DWITH_OPENCASCADE=ON` —
  Build the geometry library, the Python module and `IfcConvert`, with OpenCASCADE as the
  geometry kernel. These are upstream's defaults, stated.
- `-DBUILD_GEOMSERVER=OFF` — Build no `IfcGeomServer`, a program that exposes the IfcOpenShell
  API through a command interface on its standard input; no port here runs it.
- `-DBUILD_EXAMPLES=OFF`, `-DBUILD_DOCUMENTATION=OFF` — Build neither the examples nor the
  documentation.
- `-DWITH_CGAL=OFF` — Do not build the CGAL geometry kernel. With CGAL and the Python module both
  on, the build also compiles `svgfill`, which needs the `svgpp` library from a git submodule
  that the release tarball carries empty. [cgal](#port-cgal) is in the tree; OpenCASCADE is the
  one kernel.
- `-DCOLLADA_SUPPORT=OFF`, `-DUSD_SUPPORT=OFF`, `-DWITH_ROCKSDB=OFF` — Build `IfcConvert`
  without COLLADA output (OpenCOLLADA) or USD output (Pixar's USD), and the parser without a
  RocksDB file backend. None of the three libraries is a port.
- `-DGLTF_SUPPORT=ON` — Build `IfcConvert`'s glTF output, which uses
  [nlohmann-json](#port-nlohmann-json). It is off by default.
- `-DIFCXML_SUPPORT=ON` — Read ifcXML, IFC's XML encoding, through [libxml2](#port-libxml2).
- `-DWITH_PROJ=OFF` — Build without [PROJ](#port-proj), which adds only Earth-Centered,
  Earth-Fixed glTF output.
- `-DUSE_MMAP=OFF` — Build without the command-line option to parse IFC files from
  memory-mapped files through Boost.Iostreams.
- `-DPYTHON_EXECUTABLE=/usr/bin/python3`, `-DPython_EXECUTABLE=/usr/bin/python3` — The
  interpreter the Python module is built for and the schema generator runs on. The project's
  CMake files read `PYTHON_EXECUTABLE`, and the wrapper's copies it into `Python_EXECUTABLE`, the
  variable `find_package(Python)` reads; both are given.

## Notes
`python-version.patch` names the release version literally in `ifcopenshell/__init__.py`, in
place of the `0.0.0` that upstream's release script rewrites, so a version bump edits the patch.
FreeCAD's BIM workbench reads `ifcopenshell.version` and, below 0.7, offers to download
IfcOpenShell from the network instead of using this one.
