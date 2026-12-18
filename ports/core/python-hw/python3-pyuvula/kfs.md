## About
libUvula unwraps a 3D model's surface into UV coordinates, the flat 2D positions that map a
picture onto a 3D surface, and projects onto it. [Cura](#port-cura)'s paint tool uses it,
through the `pyUvula` Python module this port builds. Only the module ships: the C++ library is
built static and linked into it. [uranium](#port-uranium), Cura's framework, depends on it too.

## Flags
- `-Dstandardprojectsettings_DIR` — Tells CMake where to find `standardprojectsettings`, a
  package of compiler settings that Ultimaker's CMake files load. Only Conan's Ultimaker index
  carries it (Conan is a package manager for C and C++). `build.sh` writes a one-line config
  file in `$SRC_ROOT/shim` that includes `StandardProjectSettings.cmake` from the index tarball,
  the recipe's second source.
- `-Dclipper_DIR` — Tells CMake where to find `clipper`. The project links the
  [polyclipping](#port-polyclipping) library as `clipper::clipper`, a target name only Conan's
  recipe makes. The shim's `clipper-config.cmake` defines that target from polyclipping's
  pkg-config file. Nothing of the shim reaches the package.
- `-DCMAKE_CXX_STANDARD=20` — Sets the C++ standard the project is written in, which is also
  the lowest its Conan recipe accepts. Upstream, Conan's toolchain sets it; without the flag the
  compiler's default applies.
- `-DCMAKE_POSITION_INDEPENDENT_CODE=ON` — Compiles the static `libuvula` as
  position-independent code, which runs at whatever address it is loaded. A shared object must
  be built that way, so this lets the library be linked into the shared Python module.
- `-DUVULA_VERSION` — Sets the library's version; configure stops without it.
  `-DPYUVULA_VERSION` sets the module's, which otherwise reads `1.0.0`. Both are the port's
  version.
- `-DWITH_PYTHON_BINDINGS=ON` — Builds `pyUvula`. `-DWITH_JS_BINDINGS=OFF` builds no
  Emscripten module, and `-DWITH_CLI=OFF` builds no `uvula` command, which would need assimp and
  cxxopts.
- `-DEXTENSIVE_WARNINGS=OFF` — Compiles without upstream's long warning set, which is on by
  default.
- `-Dpybind11_DIR` — Gives CMake pybind11's CMake directory. `build.sh` asks the installed
  [python3-pybind11](#port-python3-pybind11) for it with `python3 -m pybind11 --cmakedir`.

## Notes
The project has no install rules, because upstream's Conan recipe copies the module itself. So
`build.sh` builds only the `pyUvula` target and copies `pyUvula*.so` into the interpreter's
`site-packages`, the directory Python imports installed modules from.
