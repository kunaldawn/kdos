## About
Protocol Buffers is Google's format for structured data: the compiler `protoc` and its C++ libraries.
[mosh](#port-mosh), [mumble](#port-mumble), [kicad](#port-kicad) and
[android-tools](#port-android-tools) use it.

## Flags
- `-Dprotobuf_LOCAL_DEPENDENCIES_ONLY=ON` — stops configure without [abseil-cpp](#port-abseil-cpp);
  CMake would otherwise download a copy.

## Notes
After a bump, rebuild every port that links protobuf. The soname holds the full version, so an old
program does not start. Do the same after an abseil-cpp bump, because the headers include Abseil's.
