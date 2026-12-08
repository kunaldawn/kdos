## About
[Crubit]{.idx} is Google's tool set for calls between C++ and Rust. This port builds one program
from it, `cc_bindings_from_rs`. The program reads a compiled Rust crate, which is a Rust library,
and writes the C++ headers through which C++ code calls it. The port also installs the C++ support
library those headers include, with Crubit's GN rules and licence, under `/usr/share/crubit`. GN
is the build system Chromium uses.

[chromium](#port-chromium) is the one port that uses it. Chromium's `build.sh` makes two links:

- the program into `third_party/rust-toolchain/bin`;
- `/usr/share/crubit` into `third_party/rust-toolchain/lib/third_party/crubit`.

`third_party/rust-toolchain` is the Rust toolchain directory that Chromium's build reads, so the
program sits there beside `rustc` and `cargo`.

The source is a commit, not a release, and Crubit's own build system is Bazel. The `cargo/` tree
in the source holds generated `Cargo.toml` files, so cargo, Rust's build tool, can build the
program from its
[vendor bundle](../../../../docs/kfs/17-appendices/glossary.md#vendor-bundle). The bundle is an
archive of the Rust crates the build depends on, and the second `sha256 =` line of the recipe
names it. It carries `vendor/`, `Cargo.lock` and `.cargo/config.toml`. `build.sh` unpacks it at
the top of the tree and runs cargo from there, because that is where cargo finds that
configuration (see
[Where the bundle goes](../../../../docs/kdos/05-developer/writing-ports.md#where-the-bundle-goes)).

## Flags
- `-C target-feature=-crt-static` — link the program against
  [musl](../../../../docs/kdos/06-reference/glossary.md#musl), the C library KDOS uses, as a
  shared library at run time instead of copying it into the program. Every cargo build in the tree
  follows this rule (see [rust](../../../../docs/kdos/05-developer/writing-ports.md#rust)). Here a
  static link is not even possible: the program links the compiler's own
  `librustc_driver-<hash>.so`.
- `RUSTC_BOOTSTRAP=1` — let the stable compiler accept `#![feature(...)]` attributes, which
  normally only a nightly compiler allows. The program and the Crubit crates it is built from
  declare several, among them `rustc_private`, `never_type` and `cfg_accessible`. `rustc_private`
  is what gives the program the compiler's internal crates, through which it reads a crate's
  types.
- `--bin cc_bindings_from_rs` — build that one binary target and nothing else of the manifest.
- `--manifest-path` — tell cargo which manifest to build: the generated manifest of the tool,
  `cargo/cc_bindings_from_rs/cc_bindings_from_rs/Cargo.toml`. The `Cargo.toml` at the top of the
  tree is a workspace manifest with no package of its own. Cargo still reads it, as the workspace
  this manifest belongs to, for the shared dependency versions.

## Notes
`cc_bindings_from_rs` runs only with the compiler library it was linked against. Its `NEEDED`
entries, the list of shared libraries a program asks for when it starts, name
`librustc_driver-<hash>.so`, and the hash identifies one build of the [rust](#port-rust) port. A
new version of `rust` leaves the installed program unable to start until this port is rebuilt
against it.

The commit in `_commit` has to be the `CRUBIT_REVISION` that Chromium's
`tools/rust/update_rust.py` names. The headers the tool writes include the support library
installed beside it, and Chromium's build is written against that revision of both. So a version
change of the `chromium` port reads that line from the new release and moves `_commit` with it.
`version` is `0.` followed by that commit's date, so a newer commit always sorts higher.

The program uses the compiler's internal crates, which change without notice between Rust
releases. A new commit therefore has to compile against the tree's [rust](#port-rust), not only
against the nightly compiler that Chromium pins. Check that before moving `_commit`: build the
tool against that Rust version with its `rustc-dev` component.

The source's `rust-toolchain.toml` asks for `nightly`. No rustup runs in the chroot, so the build
ignores that file, and `ports/fetch` overrides it with `RUSTUP_TOOLCHAIN` set to the tree's Rust
version when it writes the vendor bundle. A check done by hand with rustup needs the same
override, or it builds with whatever nightly is current.
