## About
Clang 21, in `/usr/lib/llvm21` beside [llvm21](#port-llvm21), for [zig](#port-zig). The system compiler is
[clang](#port-clang); see
[A second version beside the first](../../../../docs/kdos/05-developer/writing-ports.md#a-second-version-beside-the-first).

## Flags
- `LLVM_DIR=$_prefix/lib/cmake/llvm` — A plain search finds the system LLVM first.
- `BUILD_SHARED_LIBS=ON` — One shared library for each part, as in llvm21.

## Notes
The `mv` renames the second source to `cmake`, because clang reads `../cmake`.
