## About
libUvula works out how a picture wraps around a 3D model. [Cura](#port-cura)'s paint tool uses it through
the Python module that this port builds.

## Flags
- `-Dstandardprojectsettings_DIR` — points at a small CMake file that `build.sh` writes, which loads the
  settings from the recipe's second source. Upstream gets them from Conan.
- `-Dclipper_DIR` — points at another one, which gives [polyclipping](#port-polyclipping) the name that
  Conan uses.
- `-DCMAKE_CXX_STANDARD=20` — Conan sets it upstream.
- `-DUVULA_VERSION` — configure stops without it. `-DPYUVULA_VERSION` is the module's, and would be
  `1.0.0`.
- `-DWITH_CLI=OFF` — the command needs cxxopts, which nothing else here does.
- `-DEXTENSIVE_WARNINGS=OFF` — turns off upstream's long list of warnings.

## Notes
The project has no install step, because Conan copies the files. `build.sh` copies the module itself.
