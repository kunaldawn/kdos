## About
[compiler-rt]{.idx} is clang's runtime library set: support code that clang links into the
programs it compiles. This port builds three parts of it:

- the builtins with `crtbegin` and `crtend`, which `--rtlib=compiler-rt` links in place of GCC's
  `libgcc`;
- the profile runtime, which `-fprofile-instr-generate` links for source-based code coverage;
- UndefinedBehaviorSanitizer, which `-fsanitize=undefined` links.

Every file goes into clang's resource directory, `/usr/lib/clang/<major>`, where the driver
looks for `libclang_rt.*`. [chromium](#port-chromium) depends on it.

A sanitizer is a set of checks compiled into a program to catch one kind of bug while it runs.
Of the sanitizers UBSan is built, and the build installs the standalone LeakSanitizer library,
`libclang_rt.lsan`, beside it. AddressSanitizer, ThreadSanitizer and MemorySanitizer are not
built. They intercept glibc internals and do not support
[musl](../../../../docs/kdos/06-reference/glossary.md#musl), the C library KDOS uses.

## Flags
- `CMAKE_C_COMPILER=clang` — Compiles the runtimes with clang, the compiler that links them,
  rather than the system's GCC. The recipe depends on [clang](#port-clang) for this.
- `CMAKE_CXX_COMPILER=clang++` — The same for C++.
- `CMAKE_C_COMPILER_TARGET="$_triple"` — Sets the target the runtimes are compiled for. It is
  gcc's own triple from `cc -dumpmachine`, which is also the default target of the llvm port. A
  triple is the name that identifies the machine and system code is built for. The C++ and
  assembler forms (`CMAKE_CXX_COMPILER_TARGET`, `CMAKE_ASM_COMPILER_TARGET`) are set to the same.
- `LLVM_DEFAULT_TARGET_TRIPLE="$_triple"` — Sets the triple the runtimes build is configured
  for, the same one.
- `CMAKE_C_FLAGS_RELEASE` — Replaces CMake's Release flags, `-O3 -DNDEBUG`, with the tree's
  `CFLAGS` and `-DNDEBUG`.
- `CMAKE_CXX_FLAGS_RELEASE` — The same for C++.
- `LLVM_ENABLE_RUNTIMES="compiler-rt"` — Configures LLVM's `runtimes` directory for this one
  runtime, the build upstream supports for it.
- `LLVM_ENABLE_PER_TARGET_RUNTIME_DIR=OFF` — Installs the libraries as
  `lib/linux/libclang_rt.<name>-x86_64.a`, with the architecture in the file name, rather than in
  a directory per target triple. clang's driver looks in both places.
- `COMPILER_RT_INSTALL_PATH="$_resdir"` — Installs everything under clang's resource directory,
  `/usr/lib/clang/<major>`. The recipe's `_resdir` helper derives that path from the version, so
  it moves with a major-version bump of the LLVM ports.
- `COMPILER_RT_DEFAULT_TARGET_ONLY=ON` — Builds for this machine's triple alone, rather than for
  every target the build could compile for.
- `COMPILER_RT_BUILD_BUILTINS=ON` — Builds `libclang_rt.builtins`, the low-level arithmetic and
  support routines `--rtlib=compiler-rt` links.
- `COMPILER_RT_BUILD_CRT=ON` — Builds `clang_rt.crtbegin` and `clang_rt.crtend`, the start-up and
  shutdown objects that go with the builtins.
- `COMPILER_RT_BUILD_PROFILE=ON` — Builds the profile runtime, which clang's
  instrumentation-based profiling and source-based coverage link (`llvm-profdata` and `llvm-cov`
  read what it writes).
- `COMPILER_RT_BUILD_SANITIZERS=ON` — Builds the sanitizer runtimes, limited by the next switch.
- `COMPILER_RT_SANITIZERS_TO_BUILD="ubsan_minimal"` — Of the sanitizers listed by name, builds
  only the minimal UBSan runtime, which `-fsanitize-minimal-runtime` links. The full UBSan
  runtime, `ubsan_standalone`, is not in that list and is built with the sanitizer support
  whatever it says.
- `COMPILER_RT_BUILD_XRAY=OFF` — Builds no XRay function-call tracing runtime.
- `COMPILER_RT_BUILD_LIBFUZZER=OFF` — Builds no libFuzzer, the in-process fuzzing engine
  `-fsanitize=fuzzer` links.
- `COMPILER_RT_BUILD_MEMPROF=OFF` — Builds no heap profiling runtime.
- `COMPILER_RT_BUILD_ORC=OFF` — Builds no ORC runtime, the support library of LLVM's ORC JIT.
- `COMPILER_RT_BUILD_CTX_PROFILE=OFF` — Builds no contextual profiling runtime.
- `COMPILER_RT_BUILD_GWP_ASAN=OFF` — Builds no GWP-ASan, the sampling allocator that is linked
  into Scudo.

## Notes
This is what the sanitizer switches leave installed, measured on the built tree:
`ubsan_standalone` and `ubsan_standalone_cxx` (`-fsanitize=undefined`), `ubsan_minimal`,
`ubsan_loop_detect`, `lsan`, `stats` and `stats_client`, all under
`/usr/lib/clang/<major>/lib/linux`.

The headers of every sanitizer are installed whatever was built. `<sanitizer/asan_interface.h>`
therefore exists although no AddressSanitizer runtime does, and a `-fsanitize=address` link
fails because `libclang_rt.asan` is missing.

The resource directory belongs to clang's major version. A clang and a compiler-rt of different
major versions do not see each other, because clang looks under its own number only.
