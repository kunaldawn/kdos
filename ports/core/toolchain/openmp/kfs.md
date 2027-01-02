## About
LLVM's OpenMP runtime, `libomp`, which `clang -fopenmp` links. [clang](#port-clang) depends on it, so GCC
compiles it. GCC keeps its own, `libgomp`.

## Flags
- `LLVM_ENABLE_RUNTIMES="openmp"` — Build from `runtimes`; the `openmp` directory refuses to configure alone.
- `LLVM_ENABLE_PER_TARGET_RUNTIME_DIR=OFF` — Install in `/usr/lib`, where the loader looks.
- `LIBOMP_INSTALL_ALIASES=OFF` — The aliases include `libgomp.so.1`, which is GCC's.
- `LIBOMP_ARCHER_SUPPORT=OFF` — Archer needs ThreadSanitizer, which does not support musl.
- `OPENMP_ENABLE_LIBOMPTARGET=OFF` — No offload to a GPU.
