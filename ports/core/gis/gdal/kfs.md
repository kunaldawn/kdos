## About

[GDAL]{.idx} reads and writes map data: satellite images, shapefiles, GeoPackage, NetCDF, PostGIS
and many more formats. It has the `gdal` command, tools such as `gdalinfo` and `ogr2ogr`, and the
`osgeo` Python module. [qgis](#port-qgis), [qmapshack](#port-qmapshack) and [pdal](#port-pdal) are
built on it.

## Flags

- `-DGDAL_USE_EXTERNAL_LIBS=OFF` — Turns off every library that has no `GDAL_USE_<NAME>=ON` of its
  own, so the drivers follow `build.sh`. A named library that is missing stops the configure.
- `-DGDAL_USE_CURL=OFF` — GDAL opens only what is on the disk. With curl, a dataset path can be a
  download.
- `-DGDAL_USE_POPPLER=ON` — Reads geospatial PDFs. It needs [poppler](#port-poppler)'s core headers,
  which that port installs through `ENABLE_UNSTABLE_API_ABI_HEADERS=ON`.
- `-DGDAL_USE_PDFIUM=OFF` — Reads PDF with poppler alone.
- `-DBUILD_PYTHON_BINDINGS=ON` — Builds the `osgeo` module and scripts such as `gdal_merge.py`.

## Notes

Without [numpy](#port-numpy), GDAL leaves out `osgeo.gdal_array`, which most raster scripts import,
and reports nothing. `build.sh` stops when the module is missing.

GDAL builds in its own libgeotiff, although [libgeotiff](#port-libgeotiff) is a port, because
`build.sh` does not name `GDAL_USE_GEOTIFF`.
