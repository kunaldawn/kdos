## About

QGIS is a desktop geographic information system (GIS), a program for working with maps and the
data behind them. It views, edits, analyses and prints vector, raster, mesh and point-cloud data
from files, databases and web services.

The port builds three things:

- QGIS Desktop, on Qt 6.
- PyQGIS, the Python bindings. The Python console, Processing, DB Manager, MetaSearch and the
  plugin manager all run on them.
- `qgis_process`, a command-line program that runs any Processing algorithm without the
  interface.

Underneath, GDAL, PROJ and GEOS do most of the format and geometry work.

## Flags

Several bullets below say a flag is upstream's default, named. That means QGIS would choose the
same value by itself, and the recipe writes it out so the choice is visible.

- `-DQGIS_MANUAL_SUBDIR=share/man` — Puts the manual page under `/usr/share/man`. Upstream's
  default on Unix is `man`, which under the prefix is `/usr/man`.
- `-DENABLE_TESTS=FALSE` — Builds no unit tests, which are on by default.
- `-DUSE_CCACHE=OFF` — Does not compile through ccache, a tool that keeps compiler output to
  reuse in a later build. Upstream uses it by default when it finds it.
- `-DWITH_CORE=TRUE`, `-DWITH_GUI=TRUE`, `-DWITH_DESKTOP=TRUE`, `-DWITH_ANALYSIS=TRUE`,
  `-DWITH_AUTH=TRUE`, `-DWITH_OAUTH2_PLUGIN=TRUE`, `-DWITH_PYTHON=TRUE`, `-DWITH_BINDINGS=TRUE`,
  `-DWITH_QSCIAPI=TRUE`, `-DWITH_QGIS_PROCESS=TRUE`, `-DWITH_3D=TRUE` — Upstream's defaults,
  named. They build the core, interface and analysis libraries, the desktop program, the
  authentication methods with OAuth2, Python and its bindings, the QScintilla API file for the
  Python console's completion, `qgis_process`, and 3D map views through
  [qt6-qt3d](#port-qt6-qt3d).
- `-DBINDINGS_GLOBAL_INSTALL=TRUE` — Installs the `qgis` Python package into the system
  `site-packages`, the directory where Python looks for installed packages, rather than QGIS's
  own directory. `import qgis` then works from any Python without setting `PYTHONPATH`. The `ls`
  after the install fails the build if `qgis._core` is not there.
- `-DWITH_QUICK=FALSE`, `-DWITH_CUSTOM_WIDGETS=FALSE`, `-DWITH_PDF4QT=FALSE` — Upstream's
  defaults, named: no QGIS Quick library for QML front ends, no Qt Designer widget plugins, and
  no embedded PDF4Qt library for PDF and HTML drawing.
- `-DWITH_SERVER=FALSE`, `-DWITH_SERVER_LANDINGPAGE_WEBAPP=FALSE` — Builds no QGIS Server, the
  map server that runs as a FastCGI service, and so no web landing page for it. Both are
  upstream's defaults.
- `-DWITH_CRASH_HANDLER=FALSE` — Leaves out the crash handler, which offers to send a report
  upstream after a crash. It is on by default on Linux.
- `-DWITH_GRASS7=FALSE`, `-DWITH_GRASS8=FALSE` — Builds no GRASS GIS plugin or Processing
  provider, because GRASS is not a port.
- `-DWITH_ORACLE=FALSE`, `-DWITH_HANA=FALSE` — Builds no Oracle Spatial or SAP HANA provider,
  because neither client library is a port.
- `-DWITH_POSTGRESQL=TRUE`, `-DWITH_SPATIALITE=TRUE` — Builds the providers that read
  PostgreSQL/PostGIS and SpatiaLite databases. Both are upstream's defaults. DB Manager reaches
  PostGIS through [python3-psycopg2](#port-python3-psycopg2).
- `-DWITH_QSPATIALITE=TRUE` — Also builds the SpatiaLite driver for Qt SQL from
  `external/qspatialite`, which is off by default. It needs Qt's private Sql headers, from
  [qt6-qtbase](#port-qt6-qtbase).
- `-DWITH_PDAL=TRUE`, `-DWITH_EPT=TRUE`, `-DWITH_COPC=TRUE`, `-DWITH_DRACO=TRUE` — Point-cloud
  support: the [pdal](#port-pdal) provider for LAS, LAZ and E57 files, Entwine and Cloud
  Optimized Point Cloud data, and Draco-compressed 3D tiles. Upstream's defaults, named.
- `-DWITH_INTERNAL_LAZPERF=TRUE`, `-DWITH_INTERNAL_MDAL=TRUE`, `-DWITH_INTERNAL_POLY2TRI=TRUE` —
  Builds the copies QGIS carries in its own source of three libraries: laz-perf (LAZ
  decompression for EPT and COPC), MDAL (mesh formats, with HDF5, NetCDF and XML support) and
  poly2tri (triangulation). None of the three is a port.
- `-DWITH_INTERNAL_MESHOPTIMIZER=FALSE` — Links the system [meshoptimizer](#port-meshoptimizer)
  rather than the copy in `external/meshOptimizer`. The system library's interface adds an error
  target to one call, and `system-meshoptimizer.patch` sets it.
- `-DWITH_INTERNAL_NLOHMANN_JSON=FALSE`, `-DWITH_INTERNAL_SPATIALINDEX=FALSE` — Uses the system
  [nlohmann-json](#port-nlohmann-json) and [libspatialindex](#port-libspatialindex). The second is
  upstream's default; the first is not.
- `-DWITH_QTWEBENGINE=TRUE` — Shows HTML in layouts and map tips through
  [qt6-qtwebengine](#port-qt6-qtwebengine). Upstream's default, named.
- `-DWITH_WAYLAND=TRUE` — Builds the Wayland support in QGIS's native-platform layer, through
  the client library of [qt6-qtwayland](#port-qt6-qtwayland). Upstream's default on Linux, named.
- `-DWITH_QTSERIALPORT=TRUE`, `-DWITH_QTGAMEPAD=FALSE` — Reads a GPS over a serial port through
  [qt6-qtserialport](#port-qt6-qtserialport), and builds without Qt Gamepad, which is not a port.
  Both are upstream's defaults.
- `-DWITH_GSL=TRUE` — Uses the GNU Scientific Library, upstream's default; [gsl](#port-gsl) is in
  `depends`.
- `-DUSE_OPENCL=ON` — Turns on OpenCL acceleration for some raster algorithms, through the
  [ocl-icd](#port-ocl-icd) loader. Upstream's default on Linux.
- `-DCMAKE_REQUIRE_FIND_PACKAGE_OpenCL=ON`, `-DCMAKE_REQUIRE_FIND_PACKAGE_Postgres=ON`,
  `-DCMAKE_REQUIRE_FIND_PACKAGE_HDF5=ON`, `-DCMAKE_REQUIRE_FIND_PACKAGE_NetCDF=ON`,
  `-DCMAKE_REQUIRE_FIND_PACKAGE_LibXml2=ON` — Turn five optional library searches into required
  ones. A missing library then stops configure, the step where CMake checks the system and
  prepares the build. Otherwise the build would carry on and produce a QGIS without OpenCL,
  PostgreSQL, or the HDF5, NetCDF and XML mesh formats the MDAL provider reads (see
  [A graphical application](../../../../docs/kdos/05-developer/writing-ports.md#a-graphical-application)).

## Patches

- `offline-defaults.patch` — Changes the global defaults in `resources/qgis_global_settings.ini` so that QGIS makes no network request at every start, which fails on a machine with no network: the version check is off and its checkbox is hidden from the options dialog, the welcome page's news feed from `feed.qgis.org` is disabled, and the plugin manager does not check the online repository for updates at start. Plugins can still be installed from a ZIP file.

## Notes

`20-qgstyle-infinite-loop.patch` changes `QgsStyle::importXml()`, the function that reads a style
from an XML file. The patch touches six places in it that skip an entry the style already holds:
a symbol, a colour ramp, a text format, label settings, a legend patch shape or a 3D symbol. It
makes each of them move to the next sibling element, the next entry in the file, before
`continue`.

In this release each of those six is a `for` loop that already moves to the next sibling in its
increment. With the patch, a skipped entry therefore also skips the entry after it. The skip runs
only when QGIS updates a style it already holds, such as its default style after an upgrade.
There, the entry that follows each one the style already has is not added.

The `grep` after configure checks that the OpenCL C++ header was found in `/usr/include`, where
[opencl-clhpp](#port-opencl-clhpp) installs it. Without it QGIS falls back to the `cl2.hpp` it
carries in `external/opencl-clhpp` and says so only in the configure log.

QGIS defines its own project and layer file types. Their definitions are in upstream's RPM
packaging, `rpm/sources/qgis-mime.xml`, and not in its CMake install, so `build.sh` installs that
file into the shared MIME database, the place where the desktop looks up file types.

`build.sh` also replaces upstream's desktop entry, the file that puts a program in the
application menu:

- The new entry names `StartupWMClass=org.qgis.qgis`. That is the Wayland app_id, the name a
  window reports for its application, which Qt builds from the organisation domain `qgis.org` and
  the executable's name. Upstream's entry names `QGIS4`, the application name.
- It claims only the five QGIS types that `qgis-mime.xml` defines. It drops the image, raster
  and vector formats upstream's entry also claims, among them TIFF, JPEG, JPEG 2000, shapefiles,
  KML and GeoPackage.
