## About
MED-file is the library for the MED mesh format, which is stored inside HDF5 files.
[freecad](#port-freecad) and [gmsh](#port-gmsh) read and write meshes with it. It also has tools
such as `mdump` and `medimport`.

## Flags
- `-DMEDFILE_BUILD_TESTS=OFF` — Build no tests, which are on by default.
- `-DMEDFILE_INSTALL_DOC=OFF` — Leave out the ready-made HTML, which is installed by default.
- `-DDESTDIR="$PKG"` — Make the links `mdump` and `xmdump` inside the package.

## Patches
- `cmake-config-dir.patch` — Installs the CMake files under `lib/cmake`, beside the other ports'.

## Notes
Keep `-DDESTDIR` beside the `DESTDIR` of the install. Upstream's script reads it as a CMake
variable, and without it writes both links into the build root's `/usr/bin`. The `test` at the end
checks.

The source is the repository `chennes/med`, which adds the CMake build.

The `H5_VERS_MINOR > 14` checks ignore HDF5's major version, so they pass with HDF5 2. The library
fixes the file format itself, so `.med` files stay readable by other programs.

`xmdump` needs `wish`, from [tk](#port-tk), which is not in `depends`.
