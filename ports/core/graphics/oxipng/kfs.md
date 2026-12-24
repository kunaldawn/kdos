## About

oxipng is a lossless PNG optimiser written in Rust. It makes a PNG file smaller without changing
the picture: it re-encodes the same pixels with better filter choices and better deflate
compression, and the result decodes to exactly the same image. Because nothing is lost, it is
safe to point at a whole archive of screenshots or scanned pages. Nobody has to judge an
acceptable loss of quality, as they do with the lossy [pngquant](#port-pngquant) on the same
shelf.

## Flags

- `--bin oxipng` — Builds only the crate's `oxipng` binary target, the command-line program. A
  crate is a Rust package.
- `--manifest-path xtask/Cargo.toml` — Runs the `xtask` helper crate instead of the main one. Its
  `mangen` task renders the manual page, `oxipng.1`, from the same `clap` definition of the
  options that the program parses, so the page and the options cannot disagree.

## Patches

- `source-date-epoch.patch` — In `xtask/src/main.rs`, dates the manual page from `SOURCE_DATE_EPOCH` when it is set, and from the current time only when it is not. `SOURCE_DATE_EPOCH` is the standard environment variable that gives a build one fixed timestamp to use. Without the patch the page carries the day it was built, and the package's bytes differ on every rebuild.

## Notes

The crates oxipng depends on are not downloaded at build time. `ports/fetch` runs `cargo vendor`
against the release, which copies every dependency into a directory, and packs the result into
`oxipng-vendor-<version>.tar.xz`. The recipe holds that bundle by its `sha256 =` line like any
other source (see [Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).

`xtask` is a crate of its own beside the main one, and it resolves its dependencies against its
own lock file. The recipe's `vendorsync = xtask/Cargo.toml` therefore makes `ports/fetch` pass
that manifest to `cargo vendor --sync` too, and the one bundle serves both `cargo` runs. Without
it the offline `cargo run` fails on the first crate only the xtask needs. oxipng is the example
the vendoring section uses for
[`vendorsync`](../../../../docs/kdos/05-developer/writing-ports.md#where-the-bundle-goes).
