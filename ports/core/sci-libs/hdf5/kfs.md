## About
HDF5 is a file format and library for large scientific data. [netcdf-c](#port-netcdf-c),
[gdal](#port-gdal), [octave](#port-octave) and [freecad](#port-freecad) use it.

## Flags
- `-DHDF5_INSTALL_DATA_DIR=share/hdf5` — The default puts loose files in `/usr/share`.
- `-DHDF5_BUILD_CPP_LIB=ON`, `-DHDF5_BUILD_FORTRAN=ON` — Off by default.
- `-DHDF5_ENABLE_ZLIB_SUPPORT=ON`, `-DHDF5_ENABLE_SZIP_SUPPORT=ON` — Read compressed data, and stop
  on a missing library. Satellite files often need szip, which [libaec](#port-libaec) provides.

## Notes
`build.sh` starts with `cd "$name-$version"`. The tarball's entries start with `./`, and kpkg strips
only that.
