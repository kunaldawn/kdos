## About

[Netgen]{.idx} generates volume and surface meshes from CSG, STL and
[OpenCASCADE](#port-opencascade) shapes. KDOS builds its library and Python module for
[FreeCAD](#port-freecad)'s FEM workbench, without its own window.

## Flags

- `-DNETGEN_VERSION_GIT=v$version-0-g$_commit` — Without git, Netgen calls itself 6.2.0; `_commit`
  is the release tag's commit.
- `-DUSE_SUPERBUILD=OFF` — The default build runs `git submodule update`.
- `-DUSE_NATIVE_ARCH=OFF` — The default is `-march=native`, for Netgen and for every program that
  links it.
- `-DUSE_GUI=OFF` — No Tcl/Tk window.
- `-DPREFER_SYSTEM_PYBIND11=ON` — The bundled pybind11 is an empty submodule.
- `-DNG_INSTALL_DIR_INCLUDE=include/netgen` — Keeps directories named `core` and `general` out of
  `/usr/include`.

## Patches

- `version-git.patch` — Passes the version to the build-time step, which would otherwise ask git again.
- `config-no-source-dir.patch` — Keeps the build directory's path out of the installed CMake file.

## Notes

**Do not bump past 6.2.2604 alone.** FreeCAD 1.1.4 compiles its own NETGENPlugin, which uses
`netgen::Point3d` and fields that 6.2.2608 removes or makes private. The port is listed in
`ports/holds-v0.3`.
