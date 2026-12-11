## About
Protocol Buffers is Google's format for structured data, and it does not depend on any one
programming language. You declare a message type once in a `.proto` file, and the `protoc` compiler
generates the code that encodes and decodes it.

This port installs:

- `protoc` itself;
- the C++ runtime, `libprotobuf` and `libprotobuf-lite`;
- the compiler library `libprotoc`, which code-generator plugins link;
- the upb runtime `libupb` with its generators.

[mosh](#port-mosh), [mumble](#port-mumble), [kicad](#port-kicad),
[android-tools](#port-android-tools) and [protobuf-c](#port-protobuf-c) are among the ports that
build against it.

## Flags
- `-Dprotobuf_BUILD_TESTS=OFF` — Build no test suite. Off is upstream's default; the tests would also
  need googletest.
- `-Dprotobuf_BUILD_SHARED_LIBS=ON` — Build shared libraries, which programs load at run time
  instead of carrying a copy each. Upstream follows `BUILD_SHARED_LIBS`, which is unset, so its
  default is static archives.
- `-Dprotobuf_WITH_ZLIB=ON` — Build the gzip stream classes against [zlib](#port-zlib). On is
  upstream's default, but a missing zlib turns the support off without an error. The `depends`
  line of the recipe is what guarantees zlib is there.
- `-Dprotobuf_LOCAL_DEPENDENCIES_ONLY=ON` — Never download a dependency. Without it, CMake fetches
  Abseil from GitHub with `FetchContent` whenever it cannot find an installed one. That fails in
  the offline build, and on a networked machine it would build a private copy. With the flag, the
  installed [abseil-cpp](#port-abseil-cpp) is used, and a missing one stops configure with "Cannot
  find abseil-cpp dependency".

## Notes
A soname is the name a program records for a shared library it was linked against. Every shared
library here carries the full release in its soname (`libprotobuf.so.<version>`), so each release
is a new ABI, the binary interface between a program and the library. A program built against one
release fails to load against the next, so every port that links protobuf has to be rebuilt with a
version bump. The public headers also include Abseil's, so an [abseil-cpp](#port-abseil-cpp) bump
calls for the same.
