## About
Embree is Intel's library of ray-tracing kernels for the processor. [Blender](#port-blender)'s Cycles
renderer uses it. The library holds kernels from SSE2 to AVX-512 and picks the widest set the running
processor has.

## Flags
- `-DEMBREE_STATIC_LIB=OFF` — builds the shared library.
- `-DEMBREE_ZIP_MODE=OFF` — installs in the system layout, not that of upstream's binary archive.
- `-DEMBREE_INSTALL_DEPENDENCIES=OFF` — keeps a copy of [onetbb](#port-onetbb)'s libraries out of the
  package.
- `-DEMBREE_TUTORIALS=OFF` — leaves out the tutorial programs.
- `-DEMBREE_ISPC_SUPPORT=ON` — installs the headers for programs written in ISPC, with the
  [ispc](#port-ispc) port.
- `-DEMBREE_ISA_SSE2=ON` — this and the other `EMBREE_ISA_` switches name every kernel set, because
  upstream drops an AVX set when its compiler test fails.
- `-DEMBREE_STACK_PROTECTOR=ON` — compiles with stack protection.
