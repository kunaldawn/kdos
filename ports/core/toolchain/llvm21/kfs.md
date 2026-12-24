## About
LLVM is a set of compiler libraries and tools: the optimisers and the code generators that turn a
program into machine code. Other compilers are built on top of it. This port is LLVM of the 21
series, and it is here for one user, [zig](#port-zig). Zig is built against exactly one LLVM
series and refuses any other, so the tree carries this series beside the system
[llvm](#port-llvm).

A port that installs a second version beside the main one is called a
[slot](../../../../docs/kfs/17-appendices/glossary.md#slot). This is the first of the three slot
ports for the 21 series; [clang21](#port-clang21) and [lld21](#port-lld21) are built on it.

Everything the port installs goes under the private prefix `/usr/lib/llvm21`: the tools, the
libraries, the headers and the CMake package, which is the set of files another CMake build reads
to find LLVM. That prefix is on no default search path, so every other port still finds the system
LLVM. How the slot is kept apart from the system copy is in
[A second version beside the first](../../../../docs/kdos/05-developer/writing-ports.md#a-second-version-beside-the-first).

The configuration follows the system llvm port's, with four things left out:

- the manual pages;
- the gold plugin (`LLVM_BINUTILS_INCDIR`);
- the perf JIT listener (`LLVM_USE_PERF`);
- the separate directory for the test utilities.

The prefix comes from the recipe helper `_prefix`, which is `/usr/lib/llvm${version%%.*}`. The
line `series = 21` in the recipe keeps the update checker on the 21 line.

## Flags
- `CMAKE_INSTALL_PREFIX=$_prefix` — Installs everything under `/usr/lib/llvm21` instead of `/usr`.
- `LLVM_HOST_TRIPLE` — Names the kind of system LLVM runs on. A triple is a short name for a
  processor, an operating system and a C library. The recipe passes gcc's triple,
  `$(cc -dumpmachine)`, as the llvm port does. Left to itself, LLVM guesses the glibc triple
  `x86_64-unknown-linux-gnu`. Under that triple this series' clang would find no gcc installation
  and no C++ headers; see
  [An LLVM that guessed its triple](../../../../docs/kdos/05-developer/build-troubleshooting.md#an-llvm-that-guessed-its-triple).
- `LLVM_DEFAULT_TARGET_TRIPLE` — Names the kind of system the slot's clang compiles for when it is
  told nothing else. The recipe passes the same triple.
- `CMAKE_C_FLAGS_RELEASE` — Replaces CMake's own flags for a Release build, `-O3 -DNDEBUG`, with
  the tree's `CFLAGS` and `-DNDEBUG`.
- `CMAKE_CXX_FLAGS_RELEASE` — Does the same for C++, and adds `-include cstdint`, as the llvm port
  does. `<cstdint>` is the header that declares the fixed-width integer types. GCC's C++ library
  headers do not bring it in, and a file that uses those types without including it does not
  compile.
- `LLVM_BUILD_LLVM_DYLIB=OFF` — Builds no `libLLVM.so`, the single shared library that would hold
  all of LLVM.
- `LLVM_LINK_LLVM_DYLIB=OFF` — Makes the tools link the separate component libraries instead of
  that single library.
- `BUILD_SHARED_LIBS=ON` — Builds one shared library per component, as the system LLVM is built.
  The programs and libraries find each other through their run path, `$ORIGIN/../lib`, which is a
  search path stored in each file and measured from where the file itself is.
- `LLVM_PARALLEL_COMPILE_JOBS` — Limits how many compile jobs Ninja runs at once. The number is
  taken from the `-jN` in `MAKEFLAGS`, which `script/env/common.env` keeps in exactly that form
  for this recipe and the llvm one.
- `LLVM_INCLUDE_DOCS=OFF` — Leaves out the documentation targets. The slot installs no manual
  pages, and `man llc` shows the system LLVM's.
- `LLVM_INCLUDE_EXAMPLES=OFF` — Leaves out the examples. Together with `LLVM_INCLUDE_TESTS=OFF`
  and `LLVM_INCLUDE_BENCHMARKS=OFF`, the build has no tests and no benchmarks either.
- `LLVM_ENABLE_FFI=ON` — Lets `lli`, the tool that runs LLVM's intermediate code directly, call
  native functions through [libffi](#port-libffi).
- `LLVM_ENABLE_RTTI=ON` — Builds LLVM with C++ run-time type information, as the system LLVM is
  built.
- `LLVM_ENABLE_BINDINGS=OFF` — Builds no OCaml bindings. Without the flag, whether they are built
  follows whether an OCaml is found.
- `LLVM_ENABLE_ZLIB=FORCE_ON` — Builds zlib support, and makes a missing zlib a configure error
  instead of a feature that is left out.
- `LLVM_ENABLE_ZSTD=FORCE_ON` — Does the same for zstd.
- `LLVM_ENABLE_LIBXML2=FORCE_ON` — Does the same for libxml2, which the Windows manifest library
  uses.
- `LLVM_ENABLE_LIBEDIT=OFF` — Builds the tools without line editing. [libedit](#port-libedit) is
  a `41_system` port, and the automatic probe would make the result depend on build order.
- `LLVM_ENABLE_LIBPFM=OFF` — Builds without libpfm, which the tree does not carry.
- `LLVM_ENABLE_Z3_SOLVER=OFF` — Builds without the Z3 solver for the static analyzer.
  [z3](#port-z3) is a later phase's port.
- `LLVM_INSTALL_UTILS=ON` — Installs `FileCheck`, `not` and the other utilities that LLVM's CMake
  package exports. They go under the prefix's `bin`, where they collide with nothing.
- `LLVM_ENABLE_LIBCXX=OFF` — Builds LLVM against libstdc++, the tree's C++ library.
- `LLVM_ENABLE_LLD=OFF` — Links LLVM with binutils' `ld`.
- `LLVM_OPTIMIZED_TABLEGEN=ON` — Matters only in a debug or assertion build. In this Release
  build it changes nothing.
- `LLVM_TARGETS_TO_BUILD=all` — Builds every code generator. A code generator, which LLVM calls a
  target, produces machine code for one kind of processor. Zig's CMake refuses an LLVM that lacks
  any of the targets it lists, and `zig` links the libraries of every one of them, as its `NEEDED`
  entries show.

## Notes
The 21 series is published as one tarball per component. The LLVM tarball expects two of its
siblings beside it, under set names:

- its CMake files read `../cmake` for the shared modules;
- LLVM's support library includes the SipHash header from `../third-party/siphash`.

The two `mv` lines in `build.sh` give the unpacked `cmake-<version>.src` and
`third-party-<version>.src` those names.

Zig finds this LLVM through `CMAKE_PREFIX_PATH=/usr/lib/llvm21`, and it records
`/usr/lib/llvm21/lib` as its run path. `/usr/bin/zig` therefore loads the slot's libraries
directly. Removing the slot breaks `zig`, whatever the system LLVM's version.
