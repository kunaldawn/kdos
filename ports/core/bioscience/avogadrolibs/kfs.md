## About

The libraries of the molecule editor [avogadroapp](#port-avogadroapp). [kalzium](#port-kalzium)'s
molecule viewer uses them too.

## Flags

- `-DENABLE_RPATH=OFF` — Without this and `-DCMAKE_SKIP_INSTALL_RPATH=ON`, the libraries carry a run
  path to every library they link.
- `-DUSE_LIBARCHIVE=OFF` — Leave out the installer that downloads plugins at run time. Compressed
  files cannot be opened either.
- `-DUSE_SPGLIB=OFF`, `-DUSE_LIBMSYM=OFF`, `-DUSE_PLOTTER=OFF` — None of these libraries is a port,
  so space groups, symmetry and plots are left out.
- `-DUSE_EXTERNAL_NLOHMANN=ON`, `-DUSE_EXTERNAL_PUGIXML=ON`, `-DUSE_EXTERNAL_TOMLPLUSPLUS=ON` — Use
  the ports, not the bundled copies.
- `-DPython3_EXECUTABLE=/usr/bin/python3` — This path is compiled in, and runs the script plugins.
- `-DOpenGL_GL_PREFERENCE=GLVND` — Link `libOpenGL`, not the legacy `libGL`.

## Notes

The data of four plugins comes from four more sources, all tagged with the library's version. The
build looks for them beside its source as `molecules`, `crystals`, `fragments` and `avogenerators`,
so `build.sh` renames them. It tries to clone a missing one of the first three, and has no network.
A missing `avogenerators` is only reported, which is why `build.sh` tests for it.
