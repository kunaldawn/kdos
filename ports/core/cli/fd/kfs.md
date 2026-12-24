## About
fd finds files by name. It is a simpler and faster `find` for the common case: you give it a
regular expression or a glob to match against the name, it walks the directory tree in parallel,
and by default it honours `.gitignore` rules and hidden files. The port installs `fd`, its manual
page and completions for bash, zsh and fish.

## Flags
- `--features use-jemalloc` — Make jemalloc the program's allocator, the code that hands out
  memory when the program asks for it. jemalloc is compiled from the vendored `tikv-jemalloc-sys`
  crate and takes the place of musl's `malloc`. musl is the C library KDOS uses, and its `malloc`
  takes one global lock for every allocation, while fd's parallel walker allocates from many
  threads. The feature is added to upstream's defaults, which build the completion generator.

## Notes
fd is a Rust program. Its crates, the Rust libraries it depends on, come from a vendor bundle,
`fd-vendor-<version>.tar.xz`, an archive made in advance so that the build needs no network.
`ports/fetch` makes it with `cargo vendor`; see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring).

The jemalloc inside the binary is that crate's copy, not the [jemalloc](#port-jemalloc) port's
library.
