## About
This port is `rustc`, with `cargo`, `clippy`, `rustdoc` and `rustfmt`. Much of KDOS is built with it: the
browsers, mesa, librsvg and many commands. The build starts from the release before it, the
[stage0]{.idx} compiler.

## Flags
- `link-shared = true`, `llvm-config = "/usr/bin/llvm-config"` — The [llvm](#port-llvm) port, not the copy in the
  source.
- `llvm-filecheck` — Where the llvm port keeps `FileCheck`; the build stops when it does not find it.
- `tools` — `"rust-src"` and `"rust-analyzer-proc-macro-srv"` are for [rust-analyzer](#port-rust-analyzer).
- `profiler = true` — For coverage and for profile-guided builds.
- `jemalloc = true` — musl's allocator is slow for rustc.
- `crt-static = false` — Links rustc to the shared musl. Programs still default to static; see
  [rust](../../../../docs/kdos/05-developer/writing-ports.md#rust).
- `LIBSSH2_SYS_USE_PKG_CONFIG=1`, `LIBGIT2_NO_VENDOR=1` — cargo links the ports. The environment sets the second
  only in later phases.

## Notes
- **After a bump, read `src/stage0`.** `_date` and `_rust` must be its `compiler_date` and
  `compiler_version`, or the build looks for a download and fails.
- **Spell it `rust-src`.** With `src` the build succeeds and the standard library's source is missing.
- **An older release may name an LLVM feature that is gone**; see
  [A Rust release older than the system LLVM](../../../../docs/kdos/05-developer/build-troubleshooting.md#a-rust-release-older-than-the-system-llvm).
- **`rustc-dev` is installed from its own archive**, for crubit, which Chromium needs. Its copies of the
  compiler's libraries become links, so that they cannot differ.
- **`targets` has no effect**, because no LLVM is built here.
