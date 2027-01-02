## About
LLVM 21, in `/usr/lib/llvm21`, for [zig](#port-zig), which accepts one LLVM series only.
[clang21](#port-clang21) and [lld21](#port-lld21) are built on it. See
[A second version beside the first](../../../../docs/kdos/05-developer/writing-ports.md#a-second-version-beside-the-first).

## Flags
The switches are [llvm](#port-llvm)'s, and its page explains them. Three differ:

- `LLVM_INCLUDE_DOCS=OFF` — No manual pages.
- `LLVM_TARGETS_TO_BUILD=all` — zig refuses an LLVM that lacks any target it lists.
- `LLVM_INSTALL_UTILS=ON` — They go in the slot's `bin`, where no name collides.

## Notes
- The `mv` lines rename the other two sources to `cmake` and `third-party`, where LLVM looks for them.
- `zig` loads these libraries at run time. Without the slot it does not start.
- Keep `series = 21` until zig moves. Then change the three slots together.
