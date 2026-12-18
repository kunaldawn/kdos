## About

MED-file is the library for the MED format. MED is the file format the Salome platform uses for
meshes and fields, and it is stored inside HDF5 files. In KDOS, [freecad](#port-freecad) reads and
writes FEM meshes through it, and [gmsh](#port-gmsh) imports and exports `.med` meshes.

The package holds the libraries `libmedC`, `libmed`, `libmedfwrap` and `libmedimport`, and these
tools:

- `mdump2`, `mdump3` and `mdump4` print the meshes and fields of a file; `mdump` is a link to
  `mdump4`.
- `xmdump2`, `xmdump3` and `xmdump4` are Tk front ends to them; `xmdump` is a link to `xmdump4`.
  They run under `wish`, from [tk](#port-tk), which this port does not depend on.
- `medconforme` reports whether the library can read a file's HDF5 format and MED version.
- `medimport` converts a file written by an older MED version.

The source is the GitHub repository `chennes/med`. It carries MED-file's sources with two build
systems, autotools and CMake. The recipe uses CMake.

## Flags

- `-DCMAKE_SKIP_RPATH=ON` — Give no binary an `RPATH`, in the build tree or installed. An `RPATH`
  is a list of directories, stored inside a program, where the loader looks for its shared
  libraries. None is needed here: every library the tools need is in `/usr/lib`, where the loader
  looks anyway.
- `-DMEDFILE_BUILD_SHARED_LIBS=ON`, `-DMEDFILE_BUILD_STATIC_LIBS=OFF` — Build the shared libraries
  only. Both values are upstream's defaults.
- `-DMEDFILE_BUILD_TESTS=OFF` — Build none of the test programs, which upstream builds by default.
- `-DMEDFILE_BUILD_PYTHON=OFF` — Build no Python bindings. They need SWIG, a tool that generates
  such bindings. This is upstream's default.
- `-DMEDFILE_BUILD_DOC=OFF`, `-DMEDFILE_INSTALL_DOC=OFF` — Neither generate the API documentation
  with Doxygen nor install the pre-built HTML documentation the source carries, which upstream
  installs by default.
- `-DDESTDIR="$PKG"` — Pass the staging directory, where the package's files are collected, as a
  CMake variable. `tools/mdump/CMakeLists.txt` makes the `mdump` and `xmdump` links with
  `install(CODE …)` in `${DESTDIR}/usr/bin`. That `${DESTDIR}` is a variable expanded when CMake
  configures, not the `DESTDIR` environment variable the install reads. Without this flag both
  links are written into the build root's `/usr/bin` and the package has none. `build.sh` checks
  for both links after the install.

## Patches

- `cmake-config-dir.patch` — Installs the CMake package files (`MEDFileConfig.cmake` and the rest) under `lib/cmake/medfile-<version>/` instead of `share/cmake/medfile-<version>/`, beside the other ports' CMake package files.

## Notes

The sources contain `#if H5_VERS_MINOR > 14` guards, which stop the compile with `#error`. They
compare only `H5_VERS_MINOR` and ignore the major version. Against an [hdf5](#port-hdf5) whose
major version is above 1, as the tree's is, they pass on its small minor number.

What keeps the file format fixed is in the library itself:

- It creates files with `H5Pset_libver_bounds(…, H5F_LIBVER_V114, H5F_LIBVER_V114)`.
- On opening a file, it sets the bounds to `H5F_LIBVER_V18` for a file from before MED 5.0, to
  `H5F_LIBVER_V112` for a MED 5 file and to `H5F_LIBVER_V114` otherwise.

So a `.med` file it writes keeps the HDF5 file format of its MED version, whatever HDF5 the
library is linked against.
