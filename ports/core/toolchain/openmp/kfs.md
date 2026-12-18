## About
[OpenMP]{.idx} is a standard way to mark parts of a C, C++ or Fortran program to run on several
processor cores at once. The compiler turns those marks into calls to a runtime library, which
manages the threads. This port is `libomp`, LLVM's OpenMP runtime: the library `clang -fopenmp`
links. It comes with:

- `omp.h` and the headers of OMPT, OpenMP's interface for tools;
- `libompd`, with its gdb plug-in, for debugging OpenMP programs.

[clang](#port-clang) depends on it, because clang's driver uses `libomp` for `-fopenmp` by default.

GCC keeps its own OpenMP runtime, `libgomp`, which clang's driver cannot use in its place. GCC
also keeps its own `omp.h` in its private include directory, which it searches before
`/usr/include`. The two runtimes therefore sit side by side: this port's `omp.h` in
`/usr/include` is the one clang finds, and GCC never sees it.

The port configures LLVM's `runtimes` directory and names itself in `LLVM_ENABLE_RUNTIMES`. That
is the build upstream supports for its runtimes; `openmp`'s own directory refuses to configure on
its own (see
[A second version beside the first](../../../../docs/kdos/05-developer/writing-ports.md#a-second-version-beside-the-first)).
It is compiled by GCC, the system compiler, because this port builds before clang, which depends
on it.

## Flags
- `CMAKE_C_FLAGS_RELEASE` — Sets the compiler flags of a Release build. It replaces CMake's own
  Release flags, `-O3 -DNDEBUG`, with the tree's `CFLAGS` and `-DNDEBUG`.
- `CMAKE_CXX_FLAGS_RELEASE` — Does the same for C++.
- `LLVM_ENABLE_RUNTIMES="openmp"` — Names the runtime the `runtimes` directory builds: this one.
- `LLVM_ENABLE_PER_TARGET_RUNTIME_DIR=OFF` — Installs into `/usr/lib` rather than a directory per
  target triple, the short name for a processor and operating system. That puts `libomp.so` on
  the default library path.
- `LIBOMP_ENABLE_SHARED=ON` — Builds `libomp` as a shared library. This is upstream's default,
  named in the recipe.
- `LIBOMP_INSTALL_ALIASES=OFF` — Installs none of the alias links upstream adds by default:
  `libgomp.so`, `libgomp.so.1` and `libiomp5.so`, each pointing at `libomp`. The two `libgomp`
  names are GCC's library. With the aliases, a program linked with `-lgomp`, or one already
  linked against GCC's `libgomp.so.1`, would get LLVM's runtime instead.
- `LIBOMP_ARCHER_SUPPORT=OFF` — Builds no Archer, the OMPT tool that reports data races in
  OpenMP programs through ThreadSanitizer. [compiler-rt](#port-compiler-rt) builds no
  ThreadSanitizer, which does not support musl, so Archer would have nothing to report through.
- `OPENMP_ENABLE_LIBOMPTARGET=OFF` — Builds no `libomptarget`, the runtime that offloads OpenMP
  regions to a GPU.
