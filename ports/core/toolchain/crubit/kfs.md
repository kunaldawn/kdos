## About
Google's `cc_bindings_from_rs`, which writes C++ headers for a Rust crate, and the support library those
headers include. [chromium](#port-chromium) is its one user.

## Flags
- `RUSTC_BOOTSTRAP=1` — Let the stable compiler accept unstable features.
- `--manifest-path` — The top `Cargo.toml` is only a workspace; the program has its own.

## Notes
- Rebuild it after every new [rust](#port-rust). It links `librustc_driver-<hash>.so`, and the hash belongs
  to one build of the compiler.
- `_commit` must be the `CRUBIT_REVISION` in Chromium's `tools/rust/update_rust.py`. Move the two together.
- Before you move `_commit`, build it with the tree's Rust and its `rustc-dev` component. The compiler's
  internal crates change with every release.
- For a check with rustup, set `RUSTUP_TOOLCHAIN` to the tree's version. The source asks for `nightly`.
