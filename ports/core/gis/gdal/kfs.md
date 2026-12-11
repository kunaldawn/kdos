## About

[GDAL]{.idx} (the Geospatial Data Abstraction Library) is a library that reads and writes map
data files. It handles raster data, which is a grid of cells such as a satellite image, and
vector data, which is points, lines and polygons. One API (programming interface) covers every
format: GeoTIFF, shapefiles, GeoPackage, NetCDF, HDF5, PostGIS and many more. GDAL converts
coordinates from one coordinate system to another through [proj](#port-proj) and does geometry
operations through [geos](#port-geos).

The port installs the `gdal` command, the classic tools such as `gdalinfo`, `gdal_translate`
and `ogr2ogr`, and the `osgeo` Python module. [qgis](#port-qgis), [qmapshack](#port-qmapshack)
and [pdal](#port-pdal) are built on it.

## Flags

- `-DGDAL_USE_EXTERNAL_LIBS=OFF` — Turns every optional library off unless it is named with its
  own `GDAL_USE_<NAME>=ON`. If GDAL finds a library that is not named, it reports it as "disabled
  due to GDAL_USE_EXTERNAL_LIBS=OFF". If a library named `ON` is missing, the configure step
  stops ("Configured to use ..., but not found"). A driver is the part of GDAL that handles one
  format. With this flag, the drivers that are built follow `build.sh` and the `depends` line,
  and never whatever else the build root happens to hold. For a library that is not named, GDAL
  falls back to the copy it carries in its own source where it carries one (libgeotiff, LERC and
  shapelib among them). Otherwise that library is absent.
- `-DGDAL_USE_CURL=OFF` — Builds no HTTP client into the library. With curl, `/vsicurl/` and the
  network drivers (WCS, WFS, OGC API Features and the HTTP driver among them) turn a dataset path
  into a download. Without it GDAL opens only what is on the disk. [proj](#port-proj) is built
  with `ENABLE_CURL=OFF` for the same reason, so neither library fetches anything on its own.
- `-DGDAL_USE_POPPLER=ON` — Builds the read side of the PDF driver, which opens geospatial PDFs
  through [poppler](#port-poppler). The driver includes poppler's core headers (`PDFDoc.h`,
  `GlobalParams.h`). The poppler port installs them because it is built with
  `ENABLE_UNSTABLE_API_ABI_HEADERS=ON`.
- `-DGDAL_USE_PDFIUM=OFF` — Builds the PDF driver without its PDFium backend, so poppler is the
  only library it reads with.
- `-DBUILD_PYTHON_BINDINGS=ON` — Builds the `osgeo` Python module, which lets a Python program
  call GDAL, and the Python utilities that ship with it, such as `gdal_calc.py`, `gdal_merge.py`
  and `ogrmerge.py`. [swig](#port-swig) generates the wrapper code and
  [python3-setuptools](#port-python3-setuptools) installs it.
- `-DBUILD_JAVA_BINDINGS=OFF`, `-DBUILD_CSHARP_BINDINGS=OFF` — Builds no Java or C# bindings.
- `-DGDAL_USE_ZLIB=ON` through `-DGDAL_USE_BLOSC=ON` — Names each library GDAL is to use. Each
  one has its port in `depends`. Among them:
  - [geos](#port-geos) for geometry operations;
  - [sqlite](#port-sqlite) and [libspatialite](#port-libspatialite) for GeoPackage and
    SpatiaLite;
  - [postgresql](#port-postgresql) for PostGIS;
  - [netcdf-c](#port-netcdf-c), [hdf5](#port-hdf5) and [libaec](#port-libaec) for scientific
    data;
  - [cfitsio](#port-cfitsio) for FITS;
  - the image codecs (TIFF, JPEG, PNG, GIF, WebP, JPEG 2000, HEIF, AVIF, JPEG XL, OpenEXR);
  - the compressors (zstd, libdeflate, LZ4, LZMA, Blosc);
  - [libarchive](#port-libarchive) for `/vsi7z/` and `/vsirar/`;
  - [freexl](#port-freexl) for the XLS driver, which reads an old Excel workbook's sheets as
    vector layers;
  - [xerces-c](#port-xerces-c) for the GMLAS and ILI drivers;
  - [qhull](#port-qhull), and OpenMP.

## Notes

`gdal_calc.py` and most raster scripts import the `osgeo.gdal_array` module. GDAL builds that
module only when CMake finds [numpy](#port-numpy). When it does not, GDAL leaves the module out
and reports no error. `build.sh` therefore checks that `_gdal_array*.so` is in the package, and
fails the build when it is not.

[libgeotiff](#port-libgeotiff) is a port, but `build.sh` does not name `GDAL_USE_GEOTIFF`. Under
`GDAL_USE_EXTERNAL_LIBS=OFF` GDAL therefore builds its own copy of libgeotiff into the library.
