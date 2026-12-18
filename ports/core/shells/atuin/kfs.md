## About

atuin records the commands you type in a shell and lets you search them. It keeps that history in
a SQLite database, a database stored in a single file, and replaces `Ctrl+R` with a full-screen
search over it.

On KDOS the system `bash.bashrc` runs `atuin init bash --disable-up-arrow`. `Ctrl+R` is then
atuin's search, and the Up arrow stays with readline, the library bash uses to edit the command
line (see
[Shell environment](../../../../docs/kdos/06-reference/configuration.md#shell-environment)). The
package is the client alone, built without sync, so the history stays on the machine.

atuin is written in Rust. Its build tool is cargo, and a Rust library is called a crate. The
crates atuin depends on come from a vendor bundle: an archive of them made ahead of time, because
the build has no network.

## Flags

- `--exclude=vendor/axoasset` — Tells `tar` to leave the bundle's copy of the `axoasset` crate out
  when it unpacks the bundle. `axoasset` is atuin's own path crate, a crate the source tree
  carries itself, and the bundle's copy of it has no `.cargo-checksum.json`. cargo refuses a
  directory source that holds a crate without one. The build takes `axoasset` from the source
  tree's `vendor/axoasset` instead, which atuin's `Cargo.toml` names under `[patch.crates-io]`.
- `--config .kdos-vendor/.cargo/config.toml` — Points cargo at the bundle's configuration file,
  which replaces crates.io, the public crate registry, with the bundle's `vendor/` directory. The
  bundle is unpacked into `.kdos-vendor` rather than the top of the tree because the tree already
  has a `vendor/` of its own (see Notes). cargo reads the relative `directory = "vendor"` against
  the directory that holds `.cargo`, which is `.kdos-vendor`.
- `--package atuin` — Builds the `atuin` binary crate of the workspace and no other member. A
  workspace is a set of crates kept in one source tree.
- `--no-default-features` — Turns off every default feature of the `atuin` crate: `client`,
  `sync`, `clipboard`, `check-update`, `daemon`, `ai`, `pty-proxy` and `octavo`. A feature is an
  optional part of a crate that is chosen when it is compiled.
- `--features client,clipboard,pty-proxy` — Turns three of them back on. `client` is the local
  SQLite store, the search interface and the shell hooks. `clipboard` copies a history entry out
  of the search interface through the `arboard` crate. `pty-proxy` runs the shell inside a local
  pseudo-terminal so that the search can be drawn inline. `sync`, `check-update`, `daemon`, `ai`
  and `octavo` stay off; in the `atuin` crate, they are the features that gate its network code.

## Notes

The vendor bundle is unpacked beside the source tree, not over it. atuin's source tree has a
`vendor/` directory of its own, holding `axoasset` as a `[patch.crates-io]` path crate and a copy
of `bash-preexec`. That `axoasset` carries no `.cargo-checksum.json`. A cargo directory source
laid over the same `vendor/` refuses the whole registry because of it. The bundle therefore goes
into `.kdos-vendor`, and `--config` names it (see
[Where the bundle goes](../../../../docs/kdos/05-developer/writing-ports.md#where-the-bundle-goes)).

The two `readelf` lines after `cargo build` check which shared libraries the finished binary asks
for. They stop the build unless the binary needs `libsqlite3.so.0` and `libzstd.so.1`. The tree's
environment tells the `libsqlite3-sys` and `zstd-sys` crates to link the system libraries through
pkg-config. A crate that compiled its bundled copy instead would leave a private SQLite or zstd
inside the binary, out of reach of those ports' updates (see
[rust](../../../../docs/kdos/05-developer/writing-ports.md#rust)).

Feature selection stops at the `atuin` crate. The `atuin-client` library beneath it is still
compiled with its own default features, among them `sync`. Other workspace crates take
`atuin-client` with defaults on, and cargo unions the features of one crate, so every feature any
of them asks for is compiled in. That code is linked and never called by the commands built here.
