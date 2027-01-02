## About

[CuraEngine]{.idx} turns a model and a printer's settings into G-code. [Cura](#port-cura) runs it as
`/usr/bin/CuraEngine`.

## Flags

- `-DENABLE_ARCUS=ON` — Build the interface that Cura talks to.
- `-DENABLE_PLUGINS=OFF`, `-DENABLE_REMOTE_PLUGINS=OFF` — They need gRPC libraries that are not
  ports.
- `-DENABLE_SENTRY=OFF` — Send no crash reports.
- `-Dprotobuf_MODULE_COMPATIBLE=ON` — Define `protobuf_generate_cpp()`, which the build calls.
- `-DCMAKE_CXX_STANDARD=20`, `-DCURA_ENGINE_VERSION="$version"` — Conan gives these in upstream's
  build.

## Patches

- `wagyu-execinfo.patch` — Includes `<execinfo.h>` in wagyu only for a debug build that has the header; musl has none.
- `include-iomanip.patch` — Includes `<iomanip>` in `src/utils/OBJ.cpp`, which uses `std::setprecision`.

## Notes

- **The Conan stand-ins.** The CMake files link each library by the name Conan gives it. `build.sh`
  writes a small file for each name, in `$SRC_ROOT/shim`. A new version with a new dependency stops
  at `find_package` and needs one more.
- **Header libraries.** Scripta, stb, wagyu, `geometry.hpp` and `variant` are sources of this port,
  at the versions in Ultimaker's Conan recipes.
- **Stay on 5.13.** 5.14 needs `cura-formulae-engine`, `foonathan-lexy` and `zeus_expected`, which
  are not ports. `series` also hides tags of 2015.
- **There are no install rules,** so `build.sh` builds one target and copies the program.
