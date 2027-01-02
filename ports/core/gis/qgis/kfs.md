## About

QGIS is the desktop geographic information system. The port builds QGIS on Qt 6, its Python bindings
and `qgis_process`, which runs a Processing algorithm from the command line.

## Flags

- `-DQGIS_MANUAL_SUBDIR=share/man` — Upstream's default is `/usr/man`.
- `-DBINDINGS_GLOBAL_INSTALL=TRUE` — Any Python can `import qgis`.
- `-DWITH_CRASH_HANDLER=FALSE` — Sends no crash reports.
- `-DWITH_QSPATIALITE=TRUE` — Builds the SpatiaLite driver for Qt SQL.
- `-DWITH_INTERNAL_MESHOPTIMIZER=FALSE`, `-DWITH_INTERNAL_NLOHMANN_JSON=FALSE` — Uses the ports.
- `-DCMAKE_REQUIRE_FIND_PACKAGE_OpenCL=ON` — With the four like it, stops on a missing library,
  which QGIS would leave out in silence.

## Patches

- `offline-defaults.patch` — Turns off the version check, the news feed and the plugin update check at start.

## Notes

`10-libspatialindex_2_1.patch` is right only while [libspatialindex](#port-libspatialindex) carries
its nearest-neighbour fix. `system-meshoptimizer.patch` belongs to
`-DWITH_INTERNAL_MESHOPTIMIZER=FALSE`: without it a simplified mesh keeps almost every triangle.

The `grep` after the configure stops a build that did not find [opencl-clhpp](#port-opencl-clhpp)
and would use an old bundled header.

The app id is `org.qgis.qgis`, where upstream's entry says `QGIS4`. `build.sh` installs the MIME
types from upstream's RPM files, because its CMake install leaves them out.
