## About
LLVM's C and C++ compiler, with `clangd`, `clang-tidy` and `clang-format`. GCC stays the system compiler;
the browsers, the BPF tools and [mesa](#port-mesa) ask for clang. It is built alone, against the installed
[llvm](#port-llvm).

## Flags
- `LLVM_EXTERNAL_CLANG_TOOLS_EXTRA_SOURCE_DIR` — Without it the build succeeds and has no `clangd` or
  `clang-tidy`.
- `CMAKE_REQUIRE_FIND_PACKAGE_LibXml2=ON` — Stop when libxml2 is missing.
- `CLANG_INCLUDE_DOCS=ON`, `CLANG_TOOLS_EXTRA_INCLUDE_DOCS=ON` — Off in a build of clang alone. Without
  them the manual-page targets do not exist.
- `LIBCLANG_BUILD_STATIC=ON` — Build `libclang.a` too.

## Notes
- `LLVM_ENABLE_RTTI`, `LLVM_ENABLE_EH` and `LLVM_TARGETS_TO_BUILD` have no effect here: llvm's installed
  CMake files set them. Change them in the [llvm](#port-llvm) recipe.
- Leave `CLANG_DEFAULT_OPENMP_RUNTIME` at `libomp`, which [openmp](#port-openmp) installs. With GCC's
  `libgomp`, clang drops every OpenMP pragma without a word.
- Leave the analyzer's scripts in `/usr/libexec`. `scan-build` looks nowhere else and stops with
  `'ccc-analyzer' does not exist`.
