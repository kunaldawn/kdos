## About

Abseil is Google's collection of C++ libraries. [protobuf](#port-protobuf) and [re2](#port-re2) are
built on it, and [pipewire](#port-pipewire), [blender](#port-blender) and [kicad](#port-kicad) link
it too.

## Flags

- `-DCMAKE_CXX_STANDARD=17` — The install writes the build's standard into `absl/base/options.h`.
  C++17 gives every consumer, C++17 or later, the same types as the library.

## Notes

Every release has new sonames (`libabsl_base.so.2608.0.0` for 20260817.0), so a bump rebuilds every
port linked against Abseil.
