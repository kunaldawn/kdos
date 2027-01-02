## About

SpatiaLite adds maps to SQLite: geometry types, spatial indexes and coordinate transformations.
[gdal](#port-gdal) and [qgis](#port-qgis) are built on it.

## Patches

- `libxml2-no-http.patch` — calls `xmlNanoHTTPCleanup()` only where libxml2 declares it; the tree's [libxml2](#port-libxml2) does not.

## Notes

The `--enable-` switches are upstream's defaults, written out. configure stops when the library of one
is missing.
