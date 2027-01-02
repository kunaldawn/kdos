## About
[Zig]{.idx} is a systems programming language. [ncdu](#port-ncdu), [zls](#port-zls) and
[python3-maturin](#port-python3-maturin) are built with it. It starts from `zig1.wasm`, a
[bootstrap seed]{.idx} in its source.

## Flags
- `ZIG_TARGET_MCPU=baseline` — The default is the build machine's processor.
- `ZIG_PIE=ON` — Off by default.
- `CCACHE_DISABLE=1` — ccache runs out of memory on the generated `zig2.c`.

## Notes
- **One LLVM series only.** A Zig for another series needs its slot first, like [llvm21](#port-llvm21),
  [clang21](#port-clang21) and [lld21](#port-lld21).
- **`ZIG_STATIC_ZLIB` and `ZIG_STATIC_ZSTD`** link the shared library when `libz.a` or `libzstd.a` is missing.
