## About
OpenImageIO reads, writes and processes images for film and 3D work, with one API over many formats.
Blender loads its images through it. The port includes `oiiotool`, `iinfo`, `maketx` and the Python
module.

## Flags
- `-DINSTALL_FONTS=OFF` — Leave out the Droid fonts.
- `-DRobinmap_DIR` — Name the recipe's second source. Without it, configure clones robin-map from
  GitHub, whatever `-DOpenImageIO_BUILD_MISSING_DEPS=` says.
- `-DUSE_EXTERNAL_PUGIXML=ON` — Link the [pugixml](#port-pugixml) port, not the copy in the source.
- `-DOIIO_PYTHON_BINDINGS_BACKEND=pybind11` — The default is nanobind.
- `-Dpybind11_DIR` — Ask Python where pybind11's CMake files are.
- `-DUSE_QT=OFF`, `-DUSE_OPENCV=OFF` — Both are built in a later phase, and a rebuild would pick
  them up.
- `-DUSE_DCMTK=OFF` — [dcmtk](#port-dcmtk) is a port but not in `depends`.
- `-DUSE_PTEX=OFF`, `-DUSE_LIBUHDR=OFF`, `-DUSE_OPENJPH=OFF`, `-DUSE_R3DSDK=OFF`, `-DUSE_NUKE=OFF` —
  None is a port.
- `-DCMAKE_REQUIRE_FIND_PACKAGE_WebP=ON` — Stop when libwebp is missing. The WebP plugin would be
  left out silently.

## Notes
configure finds robin-map only through its CMake files, so `build.sh` installs it into
`robin-map-stage` first. Nothing of it reaches the package.

The manual pages need txt2man, which is not a port, so there are none.
