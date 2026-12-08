## About

RTTR is a run-time reflection library for C++. Reflection lets a program inspect its own types
while it runs. A program registers its classes, their properties, methods and constructors with
`RTTR_REGISTRATION`. It can then look them up by name, read and write properties, and invoke
methods on objects it knows only as a `rttr::variant`.

The port installs:

- the shared `librttr_core`;
- its headers under `/usr/include/rttr`;
- the CMake package files under `/usr/share/rttr/cmake`, so that a program can find it with
  `find_package(rttr)` as the imported target `RTTR::Core`.

No port in the tree depends on it.

## Flags

- `-DBUILD_RTTR_DYNAMIC=ON`, `-DBUILD_STATIC=OFF` — Build the shared library, `librttr_core.so`,
  and not the static `librttr_core.a` beside it.
- `-DBUILD_WITH_STATIC_RUNTIME_LIBS=OFF` — Do not build `rttr_core_s`. When this is on,
  upstream builds it as a further variant of the library, linked against the C++ runtime
  statically. Off, the library uses the shared `libstdc++` like every other C++ library on the
  system.
- `-DBUILD_UNIT_TESTS=OFF`, `-DBUILD_BENCHMARKS=OFF`, `-DBUILD_EXAMPLES=OFF` — Build no unit
  tests, benchmarks or examples. Upstream builds the unit tests and the examples by default.
  Nothing here runs or installs them.
- `-DBUILD_DOCUMENTATION=OFF` — Do not add the `doc` directory, which generates the API reference
  with doxygen. It is on by default.
- `-DBUILD_INSTALLER=ON` — Turn on the install rules. Every `install()` rule for the library sits
  behind this switch: the libraries, the headers, the exported `rttr-config.cmake` and the licence
  and README. Without it, `ninja install` installs nothing.
- `-DBUILD_PACKAGE=OFF` — Do not include `CMake/installer.cmake`, which sets up CPack to make
  `.tar.gz` and `.tar.bz2` archives of the build. It is on by default. kpkg makes the package, so
  CPack has nothing to do.

## Patches

- `permission.patch` — Drops `PERMISSIONS OWNER_READ` from the `install(FILES …)` rule for the public headers in `CMake/utility.cmake`. The headers are then installed with CMake's default mode, readable by everyone, instead of readable by their owner alone.

## Notes

The header patch does not cover the licence and README. `CMake/config.cmake` installs those into
`/usr/share/rttr` with `PERMISSIONS OWNER_READ` as well, so only their owner could read them.

The `find … -exec chmod 644` line at the end of `build.sh` corrects that. It gives the plain files
in that directory mode 644 instead. `-maxdepth 1` keeps it to that directory and out of the
directories below it.
