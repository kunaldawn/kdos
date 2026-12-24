## About
SpatiaLite adds spatial SQL to SQLite, so that an SQLite file can hold and query maps. It
provides geometry types, spatial indexes, coordinate transformations and the OGC Simple Features
functions.

It comes in two forms. One is a library, `libspatialite`. The other is `mod_spatialite`, a module
that any SQLite program loads with `SELECT load_extension('mod_spatialite')`.

[gdal](#port-gdal) and [qgis](#port-qgis) are built on it.

## Flags
- `--enable-mathsql`, `--enable-proj`, `--enable-iconv`, `--enable-freexl=yes`, `--enable-epsg`,
  `--enable-geos`, `--enable-gcp`, `--enable-geosadvanced`, `--enable-geosreentrant`,
  `--enable-rttopo`, `--enable-libxml2`, `--enable-minizip`, `--enable-geopackage` — Features
  that are on by upstream's default, written out. In the order of the flags they are: SQL math
  functions, coordinate transformations with [proj](#port-proj), character set conversion,
  reading spreadsheets with [freexl](#port-freexl), the full EPSG dataset of coordinate systems,
  geometry operations with [geos](#port-geos), ground control points from GRASS GIS, the advanced
  functions of geos and its thread-safe interface, topology with
  [librttopo](#port-librttopo), XML documents with [libxml2](#port-libxml2), zip archives with
  [minizip](#port-minizip), and GeoPackage support. Each library is required once its feature is
  on: configure stops when it is missing.
- `--enable-examples=no` — Build none of the example programs.

## Patches
- `libxml2-no-http.patch` — Compiles the call to `xmlNanoHTTPCleanup()` in `reset_wfs_http_connection()` only when libxml2 defines `LIBXML_HTTP_STUBS_ENABLED`. The tree's [libxml2](#port-libxml2) does not define `LIBXML_HTTP_STUBS_ENABLED`, and its `nanohttp.h` then declares none of the `xmlNanoHTTP*` functions, so the unguarded call does not compile; with the patch the function does nothing there.

## Notes
`build.sh` ends by checking that `mod_spatialite.so` is in the package. The build fails when the
file is not there, so the port never ships the library without the loadable module.
