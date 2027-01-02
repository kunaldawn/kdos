## About

{fmt} is a C++ text formatting library, and an implementation of C++20's `std::format`.
[spdlog](#port-spdlog), [mpd](#port-mpd), [mkvtoolnix](#port-mkvtoolnix) and
[blender](#port-blender) are among the ports that link it. spdlog is built to use this package and
not its own copy.

## Flags

- `-DFMT_TEST=OFF` — Builds no test suite.
- `-DFMT_DOC=OFF` — Builds no documentation, which needs mkdocs. It is not a port.
