## About

{fmt} is a C++ library that turns values into text. It is also an implementation of C++20's
`std::format`. A program calls the type-safe `fmt::format("{}", x)` or `fmt::print` with
Python-style replacement fields, which are the `{}` markers that each value fills. The library
also has formatters for chrono types, ranges, colours and the rest of the standard library.

Many ports link it, among them [spdlog](#port-spdlog), [mpd](#port-mpd),
[mkvtoolnix](#port-mkvtoolnix) and [blender](#port-blender). spdlog carries its own copy of {fmt};
this tree builds it with `SPDLOG_FMT_EXTERNAL=ON`, so it uses this package instead. Consumers find
the library through `fmt-config.cmake` or `fmt.pc`, and this package installs both.

## Flags

- `-DBUILD_SHARED_LIBS=ON` — Build {fmt} as a shared library. Upstream's `add_library(fmt …)`
  names no library type, so CMake's default decides it, and that default is static. With the
  switch on, the package installs `libfmt.so` and its versioned links. Its CMake targets also
  carry `FMT_SHARED` to every consumer, so a program links the one shared copy instead of
  compiling the formatter in. The small C wrapper `libfmt-c.a` is declared `STATIC` by upstream
  and stays a static archive either way.
- `-DFMT_TEST=OFF` — Do not build the test suite, which is built by default when fmt is the
  top-level project. The port does not run it, so this saves compiling it.
- `-DFMT_DOC=OFF` — Do not generate the `doc` target, which is also on by default. It needs both
  doxygen and mkdocs, and the tree has no mkdocs port, so CMake would only print that the target
  is disabled.
