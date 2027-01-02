## About
clang's runtime libraries: the builtins, the profiling runtime and UndefinedBehaviorSanitizer.
[chromium](#port-chromium) needs it. AddressSanitizer, ThreadSanitizer and MemorySanitizer do not support
musl.

## Flags
- `CMAKE_C_COMPILER=clang`, `CMAKE_CXX_COMPILER=clang++` — Compile with the compiler that will link them.
- `LLVM_ENABLE_PER_TARGET_RUNTIME_DIR=OFF` — Put the architecture in the file name, not in a directory.
- `COMPILER_RT_INSTALL_PATH="$_resdir"` — clang's own directory, `/usr/lib/clang/<major>`.
- `COMPILER_RT_DEFAULT_TARGET_ONLY=ON` — Build for this machine only.
- `COMPILER_RT_SANITIZERS_TO_BUILD="ubsan_minimal"` — The full UBSan runtime is built whatever this says.
- `COMPILER_RT_BUILD_XRAY=OFF` — With the five `OFF` switches after it, leaves out runtimes that nothing
  here uses.

## Notes
- clang looks only under its own major version. Bump this port together with [clang](#port-clang).
- The headers of every sanitizer are installed. That `<sanitizer/asan_interface.h>` exists does not mean
  `-fsanitize=address` links.
