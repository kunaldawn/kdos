## About
[Zig]{.idx} is a systems programming language. Its compiler is also a C and C++ compiler and a
linker, the program that joins compiled pieces into one executable.

Three things in KDOS use it:

- [ncdu](#port-ncdu) is built with it.
- The Zig language server [zls](#port-zls) is built with it.
- [python3-maturin](#port-python3-maturin) is built with its `zig` feature, the
  `maturin build --zig` that links through Zig.

How a Zig port is written is in [zig](../../../../docs/kdos/05-developer/writing-ports.md#zig).

Zig's compiler uses LLVM, a library that turns a compiler's output into machine code. Zig is built
against exactly one major series of LLVM. Its CMake search runs `llvm-config`, the program that
reports where an LLVM installation is and how to link it, and refuses an `llvm-config` from any
other series. Zig therefore depends on the
[slot](../../../../docs/kfs/17-appendices/glossary.md#slot) ports [llvm21](#port-llvm21),
[clang21](#port-clang21) and [lld21](#port-lld21), and not on the system [llvm](#port-llvm). The
three slot ports install LLVM, clang and lld of that series under `/usr/lib/llvm21`. How the slot
is kept apart from the system LLVM is in
[A second version beside the first](../../../../docs/kdos/05-developer/writing-ports.md#a-second-version-beside-the-first).

The Zig compiler is written in Zig, so building it needs a compiler that already exists. The CMake
build is upstream's bootstrap, which solves that in four steps:

1. It translates `stage1/zig1.wasm` to C. That file is a WebAssembly build of the compiler,
   carried in the source archive.
2. It compiles that C.
3. It uses the result to build the compiler from its Zig source.
4. It installs that compiler as `/usr/bin/zig` and the standard library under `/usr/lib/zig`.

`zig1.wasm` is a [bootstrap seed]{.idx}, a prebuilt file that the build starts from, and is not
installed.

## Flags
- `CMAKE_PREFIX_PATH=/usr/lib/llvm21` — Makes Zig's `llvm-config` search look in the slot's
  prefix before `PATH`, the list of directories searched for programs. The search then finds
  `/usr/lib/llvm21/bin/llvm-config` and not the system LLVM's.
- `CMAKE_C_FLAGS_RELEASE` — Replaces CMake's Release flags, `-O3 -DNDEBUG`, with the tree's
  `CFLAGS` and `-DNDEBUG`. The C that the build compiles is then built at the tree's level with
  assertions (the code's internal self-checks) off. That C includes the bootstrap compiler
  translated from `zig1.wasm`.
- `CMAKE_CXX_FLAGS_RELEASE` — The same for C++: Zig's glue to LLVM's C++ interfaces.
- `ZIG_TARGET_TRIPLE=native` — The target the installed `zig` binary is built for: the machine it
  is built on. This is upstream's default, named.
- `ZIG_TARGET_MCPU=baseline` — The CPU the `zig` binary itself is compiled for. `baseline` is the
  architecture's base instruction set. Upstream's default is `native`, the build machine's own
  CPU, which would make the package stop with an illegal instruction on an older processor.
- `ZIG_USE_LLVM_CONFIG=ON` — Finds LLVM, clang and lld through `llvm-config`, which is upstream's
  default for a native build, named.
- `ZIG_STATIC_LLVM=OFF` — Links the slot's shared LLVM libraries, which are loaded when `zig`
  starts, instead of static archives, which would be copied into the binary. The slot does not
  install static archives for LLVM and clang. This is upstream's default, named. The `zig` binary
  records `/usr/lib/llvm21/lib` as its run path, a directory stored in the binary where its
  shared libraries are looked for, so it finds them without any search path being changed.
- `ZIG_STATIC_ZLIB=ON` — Links zlib's static archive, `libz.a`, into `zig` in place of the
  `-lz` that `llvm-config` reports, so the installed binary needs no `libz.so`.
- `ZIG_STATIC_ZSTD=ON` — The same for zstd, with `libzstd.a`.
- `ZIG_PIE=ON` — Builds `zig` as a position-independent executable, one that can be loaded at any
  memory address, as every program in the tree is (see
  [The release flags](../../../../docs/kdos/05-developer/writing-ports.md#the-release-flags)).
  Upstream's default follows `CMAKE_POSITION_INDEPENDENT_CODE`, which this build does not set.
- `CCACHE_DISABLE=1` — Keeps the compiler cache, ccache, out of this one build. ccache holds a
  file's preprocessed form in memory to hash it. The preprocessed form of the generated `zig2.c`
  is far larger than the memory the build has, so ccache fails where gcc alone compiles the file;
  see
  [The compiler cache](../../../../docs/kdos/05-developer/how-kdos-is-built.md#the-compiler-cache).

## Notes
`ZIG_STATIC_ZLIB` and `ZIG_STATIC_ZSTD` do not force a static link. Each takes whatever
`find_library`, CMake's library search, finds first among the static and shared names. They give
a static link only while the [zlib](#port-zlib) and [zstd](#port-zstd) ports install `libz.a` and
`libzstd.a`. Without those files the same build links the shared libraries and succeeds.

`readelf -d /usr/bin/zig` shows which link you have. Its `NEEDED` entries are the shared libraries
the binary loads. In a static link they list the slot's LLVM and clang libraries, `libstdc++` and
`libc`, and no `libz` or `libzstd`.

A bump of this port to a release built against another LLVM series needs a slot of that series
first. `llvm21`, `clang21` and `lld21` stay on their series (`series = 21`), and Zig's CMake
refuses any other.
