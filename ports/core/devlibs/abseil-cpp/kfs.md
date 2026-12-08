## About
Abseil is Google's collection of C++ libraries. It sits beside the C++ standard library and adds
to it: strings and formatting (`absl::StrCat`, `absl::StrFormat`), hash containers
(`flat_hash_map`), synchronisation, time, status codes and logging.

In KDOS, [protobuf](#port-protobuf) and [re2](#port-re2) are built on Abseil, and much more
reaches it through those two. Other ports link it directly, among them
[webrtc-audio-processing](#port-webrtc-audio-processing), [pipewire](#port-pipewire),
[blender](#port-blender), [kicad](#port-kicad) and [ceres-solver](#port-ceres-solver).

The port installs each Abseil component as its own shared library, `libabsl_*.so`. Each one has a
pkg-config file, and one CMake package covers them all. pkg-config files and CMake packages are
how another build finds an installed library.

## Flags
- `-DCMAKE_CXX_STANDARD=17`, `-DCMAKE_CXX_STANDARD_REQUIRED=ON` — Compile Abseil as C++17, the
  oldest version of the C++ language it accepts. The install step rewrites `absl/base/options.h`
  to match the standard the build used. Under C++17 that file pins Abseil's own source-location
  and ordering types rather than C++20's. A consumer compiled as C++17 or as any later standard
  then sees the same types the library was built with.
- `-DABSL_PROPAGATE_CXX_STD=ON` — Make every Abseil target require C++17 of whatever links it,
  through CMake's `cxx_std_17` compile feature. A consumer then cannot build against the headers
  with an older standard. This is upstream's default, written out.
- `-DCMAKE_SKIP_INSTALL_RPATH=ON` — Install the libraries without a run path, which is a list of
  directories stored inside a library that tells the loader where to look for the libraries it
  needs. Abseil's `CMakeLists.txt` sets `CMAKE_INSTALL_RPATH` to `$ORIGIN`, and without this flag
  every installed library would carry it.
- `-DBUILD_SHARED_LIBS=ON` — Build shared libraries, one per component.
- `-DABSL_BUILD_TESTING=OFF`, `-DABSL_BUILD_TEST_HELPERS=OFF` — Build neither Abseil's tests nor
  its test-helper libraries. Both need GoogleTest.
- `-DABSL_ENABLE_INSTALL=ON` — Install the libraries, headers and package files. This is
  upstream's default when Abseil is the top-level project, written out.

## Notes
A soname is the versioned name a program records for each shared library it links. Abseil takes
each library's soname from the Abseil release: `libabsl_base.so.2608.0.0` for 20260817.0. A new
release therefore changes every soname, and every port linked against Abseil has to be rebuilt
with it.
