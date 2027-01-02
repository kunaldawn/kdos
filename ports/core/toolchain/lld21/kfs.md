## About
LLD 21, in `/usr/lib/llvm21`, for [zig](#port-zig), which links its static libraries. See
[A second version beside the first](../../../../docs/kdos/05-developer/writing-ports.md#a-second-version-beside-the-first).

## Flags
- `LLVM_DIR=$_prefix/lib/cmake/llvm` — Build against [llvm21](#port-llvm21).

## Notes
- The libunwind source is there for `mach-o/compact_unwind_encoding.h`, which `-I` in `CXXFLAGS` finds. lld's own
  path to it does not exist outside LLVM's tree.
- The `mv` renames the second source to `cmake`, because lld reads `../cmake`.
- Rebuild zig after a change here.
