## About
LLVM's stack unwinder, in `/usr/lib/llvm-libunwind`. [libunwind-nongnu](#port-libunwind-nongnu) owns the
same file names in `/usr`.

## Flags
- `-S runtimes` — Configured from `libunwind/` itself, CMake drops the assembly sources without an error, and
  every static link fails. See
  [A CMake file with no project declaration](../../../../docs/kdos/05-developer/build-troubleshooting.md#a-cmake-file-with-no-project-declaration).
- `LIBUNWIND_ENABLE_ASSERTIONS=OFF` — A Release build leaves them on.
