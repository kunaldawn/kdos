## About
The compiler libraries under [clang](#port-clang), [rust](#port-rust), [mesa](#port-mesa) and the BPF tools. It
builds one shared library for each part, and no `libLLVM.so`.

## Flags
- `LLVM_HOST_TRIPLE`, `LLVM_DEFAULT_TARGET_TRIPLE` — LLVM guesses the glibc triple, and clang then finds no C++
  headers; see
  [An LLVM that guessed its triple](../../../../docs/kdos/05-developer/build-troubleshooting.md#an-llvm-that-guessed-its-triple).
- `LLVM_BINUTILS_INCDIR=/usr/include` — Build `LLVMgold.so`. Without it the plugin is skipped.
- `CMAKE_CXX_FLAGS_RELEASE` — `-include cstdint` is for files that use `uint64_t` without its header.
- `LLVM_ENABLE_RTTI=ON` — Off by default. Programs that derive from LLVM's classes need it.
- `LLVM_ENABLE_LIBEDIT=OFF`, `LLVM_ENABLE_Z3_SOLVER=OFF`, `LLVM_ENABLE_BINDINGS=OFF` — Their ports come in later
  phases, and the probes would follow build order.
- `LLVM_INSTALL_UTILS=ON` — rust refuses an LLVM without `FileCheck`.
- `LLVM_UTILS_INSTALL_DIR=lib/llvm/utils` — Keep names such as `not` and `count` out of `/usr/bin`.
- `LLVM_TOOL_LLVM_IR2VEC_BUILD=OFF` — With shared libraries the installed tool cannot start.
- `SPHINX_WARNINGS_AS_ERRORS=OFF` — The release's own pages have warnings.

## Notes
- `MAKEFLAGS` must stay exactly `-jN`. `LLVM_PARALLEL_COMPILE_JOBS` reads the number out of it.
- Ports built on llvm take targets, RTTI and exceptions from its CMake files, whatever their own command line says.
  Rebuild [clang](#port-clang) after a change to the triple.
- Do not use `LLVM_BUILD_DOCS`. Its targets write to one directory at the same time.
