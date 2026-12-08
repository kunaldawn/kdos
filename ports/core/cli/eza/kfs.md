## About
eza lists files, as `ls` does. It adds colours by file type, a long view with headers, a tree
view, icons, extended attributes, and each file's Git status in the long view. The port installs
`eza`, its manual pages and completions for bash, zsh and fish. Completions are the scripts that
let a shell finish a command's options when you press Tab.

## Flags
- `-M source=v$version` — Set the `source` field of each manual page's header, where `man` shows
  the version. The manual pages are written in Markdown and carry the placeholder `$version` in
  their title line. Upstream's `justfile` replaces it with `sed` before converting with pandoc.
  The recipe converts with [lowdown](#port-lowdown) (`-s -Tman`) and gives it the version as
  metadata instead.

## Notes
eza is a Rust program. Its crates, the Rust libraries it depends on, come from a vendor bundle,
`eza-vendor-<version>.tar.xz`, an archive made in advance so that the build needs no network.
`ports/fetch` makes it with `cargo vendor`; see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring).

The Git status comes from upstream's default `git` feature through the `git2` crate, which the
tree's environment links against the system [libgit2](#port-libgit2). `build.sh` checks the binary
NEEDs `libgit2`, which means the program lists it as a shared library to load when it starts. A
crate that compiles its bundled copy instead fails that check and stops the build.
