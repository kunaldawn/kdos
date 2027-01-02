## About
libimagequant reduces an image to at most 256 colours, for a small PNG or GIF. It is written in Rust
and gives a C library, which pngquant, libgd, libvips, Pillow and Tux Paint link.

## Flags
- `cargo cinstall` — Build and install it as a C library, with [cargo-c](#port-cargo-c).
- `--manifest-path imagequant-sys/Cargo.toml` — Build the part that holds the C API.
- `--no-default-features` — With `--features threads`, build the multithreaded quantiser and nothing
  else.
- `--library-type cdylib` — Build only the shared library.

## Notes
Run cargo from the top of the tree, and reach the C part with `--manifest-path`. Cargo looks for the
vendor bundle's configuration upwards from the current directory, and from elsewhere every crate is
missing; see
[Where the bundle goes](../../../../docs/kdos/05-developer/writing-ports.md#where-the-bundle-goes).

The soname comes from `[package.metadata.capi.library]` in `imagequant-sys/Cargo.toml`, not from the
release number. When its minor number changes, rebuild every program that links the library.
