## About

HDF5 is a file format for large, structured scientific data, and the C library that reads and
writes it. One file holds groups of datasets. Each dataset is an n-dimensional array with a
type, stored in chunks and optionally compressed.

In KDOS it is the storage layer under [netcdf-c](#port-netcdf-c), [libmed](#port-libmed),
[matio](#port-matio) and [python3-h5py](#port-python3-h5py). [octave](#port-octave),
[gdal](#port-gdal), [qgis](#port-qgis), [freecad](#port-freecad), [gmsh](#port-gmsh),
[labplot](#port-labplot) and [satdump](#port-satdump) read and write it.

The package also carries the command-line tools, `h5dump`, `h5ls`, `h5repack` and the rest.

## Flags

- `-DHDF5_INSTALL_DATA_DIR=share/hdf5` — Set where HDF5 installs its loose data files, its
  `LICENSE` among them. Upstream's default on Linux is `share`, which would put them straight into
  `/usr/share`. With this flag they land in `/usr/share/hdf5/`.
- `-DBUILD_SHARED_LIBS=ON`, `-DBUILD_STATIC_LIBS=OFF` — Build only the shared libraries, the kind
  a program loads when it starts. By default HDF5 also builds static ones, which are copied into
  each program at link time.
- `-DHDF5_BUILD_CPP_LIB=ON` — Also build the C++ wrapper interface, `libhdf5_cpp`, which upstream
  leaves off.
- `-DHDF5_BUILD_FORTRAN=ON` — Also build the Fortran wrapper interface, `libhdf5_fortran` and its
  `.mod` files, which upstream leaves off. A `.mod` file is what a Fortran compiler reads to learn
  what a library offers. Much of the code that writes HDF5 files is Fortran, and without the
  interface such code cannot be built here. The Fortran compiler, gfortran, comes with
  [gcc](#port-gcc).
- `-DHDF5_BUILD_HL_LIB=ON` — Build the high-level library, `libhdf5_hl`, on top of the core one.
  It handles images, tables, packet tables and dimension scales. This is upstream's default.
- `-DHDF5_BUILD_TOOLS=ON` — Build the tool programs. This is upstream's default.
- `-DHDF5_BUILD_EXAMPLES=OFF` — Build none of the C example programs, which upstream builds by
  default.
- `-DHDF5_ENABLE_ZLIB_SUPPORT=ON` — Build the deflate filter against [zlib](#port-zlib), so that
  files with gzip-compressed datasets can be read and written. A filter is a step, such as
  compression, that HDF5 applies to a dataset's chunks. Upstream leaves this off. With it on,
  configure fails if zlib is not found.
- `-DHDF5_ENABLE_SZIP_SUPPORT=ON` — Build the szip filter, another compression method. HDF5 links
  [libaec](#port-libaec), whose `libsz` is a free replacement for the SZIP library, and fails at
  configure time if it is not found. Satellite and climate data files are often written with the
  szip filter, and a library without it cannot read those datasets.

## Notes

The release tarball's entries start with `./hdf5-<version>/`. kpkg, the KDOS package tool, strips
one leading path component when it unpacks a source, and here that component is the `.`. The
source therefore lands one level down, which is why `build.sh` begins with
`cd "$name-$version"`. See
[Sources, and what each one becomes](../../../../docs/kdos/05-developer/writing-ports.md#sources-and-what-each-one-becomes).

The Fortran `.mod` files are installed twice:

- in `/usr/include/mod/shared`, which the exported CMake targets in `/usr/lib/cmake/hdf5` put on
  a consumer's include path;
- in `/usr/include` itself.

The second copy comes from upstream's `HDF5_INSTALL_MOD_FORTRAN` option. Its default, `SHARED`,
copies the shared library's modules into the include directory. With it set, `hdf5_fortran.pc`
gives `moddir=${prefix}/include`, and `h5fc`, HDF5's wrapper around the Fortran compiler, takes
its flags from that file. As a result, a Fortran program compiled through CMake, `h5fc` or
`pkg-config hdf5_fortran` finds the modules without a flag of its own.
