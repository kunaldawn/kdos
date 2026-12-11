## About
[rust-analyzer]{.idx} is the language server for Rust. A language server is a program that an
editor starts in the background and asks about the code you are editing. Over the Language
Server Protocol, rust-analyzer answers requests for completion, go-to-definition, type hints,
diagnostics and refactorings. The port builds only the server binary (`-p rust-analyzer`);
editors bring their own client.

At run time the server reads two things from the [rust](#port-rust) toolchain, and that port
installs both:

- the standard library's source under `lib/rustlib/src`. Without it the server resolves nothing
  in `std` or `core` and reports a sysroot error.
- `libexec/rust-analyzer-proc-macro-srv`, which expands derive and attribute macros.

## Flags
- `CARGO_PROFILE_RELEASE_DEBUG=0` — Build the release profile with no debug information. The
  workspace's own release profile already says `debug = 0`, and the tree's build environment,
  `script/env/chroot.env`, exports the same value to every build. The line restates both.
- `CFG_RELEASE=$version` — The version the server reports, compiled in by `version.rs`. Without
  it the server calls itself `0.0.0`. The server's build script also treats an unset
  `CFG_RELEASE` as a developer's build from source and compiles in `POKE_RA_DEVS`, which makes
  the server show internal errors to the editor's user as pop-up messages.
- `-p rust-analyzer` — Build only the `rust-analyzer` package of the workspace, which is the
  server binary. A workspace is one source tree that holds several Rust packages.
- `--features jemalloc` — Link the server against the jemalloc memory allocator, compiled from
  the `tikv-jemalloc-sys` crate in the vendor bundle, instead of using musl's `malloc`, the
  allocator in the C library.

## Notes
Upstream names its releases by date, and the port's version is that date written as
`YYYY.MM.DD`. The release tag itself is spelled with hyphens. The recipe's `_tag` helper writes
the hyphenated form for the download, and the source unpacks into `rust-analyzer-YYYY-MM-DD`.
