## About

libimagequant reduces a 24- or 32-bit image to at most 256 colours with alpha (transparency), so
that it can be saved as a small 8-bit PNG or GIF. Choosing that small set of colours is called
palette quantisation, and libimagequant is the quantiser behind `pngquant`.

It is written in Rust and also provides a C library: `libimagequant.so` with the header
`libimagequant.h` and the `pkg-config` file `imagequant.pc`. That C library is what pngquant,
libgd, libvips, Pillow and Tux Paint link.

## Flags

- `cargo cinstall` — Build and install the crate (a Rust package) as a C library. The command comes
  from [cargo-c](#port-cargo-c), which writes the shared library, the header and the `pkg-config`
  file in the layout a C program that uses the library expects. `--prefix`, `--libdir` and
  `--destdir` say where those files go, as a configure script's equivalents would.
- `--manifest-path imagequant-sys/Cargo.toml` — Build `imagequant-sys`, the member of the Cargo
  workspace that holds the C API. The top of the tree is the Rust crate alone.
- `--no-default-features` — With `--features threads`, build with the multithreaded quantiser
  (rayon) and nothing else. `threads` is what the default features amount to. Naming it keeps the
  feature set in the recipe.
- `--library-type cdylib` — Build only the shared library, which Rust calls a `cdylib`. The crate
  also declares a static one.
- `-C target-feature=-crt-static` — Link against
  [musl](../../../../docs/kdos/06-reference/glossary.md#musl), the C library of KDOS, dynamically.
  Rust's musl target links the C library statically by default, and a `cdylib` cannot be built that
  way.

## Notes

libimagequant depends on other Rust crates, and the build has no network to download them. They
come from the
[vendor bundle](../../../../docs/kfs/17-appendices/glossary.md#vendor-bundle),
`libimagequant-vendor-<version>.tar.xz`. `ports/fetch` writes that bundle with `cargo vendor` and
pins it with its own `sha256 =` line (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).

`build.sh` unpacks the bundle at the top of the tree and runs cargo from there. Cargo finds the
bundle's configuration by walking up from the current directory. It must therefore stand where the
bundle was unpacked and reach the C crate through `--manifest-path`, or every crate resolves as
missing (see
[Where the bundle goes](../../../../docs/kdos/05-developer/writing-ports.md#where-the-bundle-goes)).

The C library carries its own version, `[package.metadata.capi.library]` in
`imagequant-sys/Cargo.toml`. Its soname, the versioned name that each program linked against the
library looks for when it starts, comes from that version and not from the release number. cargo-c
names a `0.x` library by its major and minor numbers (`libimagequant.so.0.<minor>`), so a change of
that minor number needs every program that links the library rebuilt.
