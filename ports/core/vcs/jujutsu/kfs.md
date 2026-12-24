## About
[Jujutsu]{.idx}, the `jj` command, is a version control system whose repositories are ordinary git
repositories, so git keeps working on the same tree. Every operation on the repository is recorded
in an operation log, and `jj op restore` puts the whole repository back to any recorded moment.
For fetch and push it runs the `git` command, so
[git](#port-git) is in `depends`.

It is a Rust program built with cargo, Rust's build tool. Its Rust dependencies come from its
[vendor bundle](../../../../docs/kfs/17-appendices/glossary.md#vendor-bundle), the second
`sha256 =` line of the recipe (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)). It is built with its
default features, `git` and `watchman`.

## Flags
- `OPENSSL_NO_VENDOR=1` — tell the `openssl-sys` crate (a crate is a Rust package) never to
  compile its own OpenSSL and to link the system's. The present bundle holds no `openssl-sys`, so
  the variable changes nothing in this build. A version whose dependencies bring the crate in links
  the [openssl](#port-openssl) port rather than a private copy (see
  [rust](../../../../docs/kdos/05-developer/writing-ports.md#rust)).
- `-C target-feature=-crt-static` — link `jj` dynamically against musl's `libc.so`, so the program
  loads the C library when it starts instead of carrying a copy inside itself. Rust's musl target
  links statically otherwise (see
  [rust](../../../../docs/kdos/05-developer/writing-ports.md#rust)).
- `--bin jj` — build only the `jj` program. Run at the top of the workspace without it, cargo
  builds every member package, the `lib/gen-protos` generator among them. The `fake-*` test
  programs the `cli` package declares need the `test-fakes` feature and are skipped either way.

## Notes
The manual pages and the shell completions are written by the program just built, with
`jj util install-man-pages` and `jj util completion bash`, `zsh` and `fish`. A `jj` that cannot run
in the build root fails the build at that step, after `cargo build` has succeeded.
