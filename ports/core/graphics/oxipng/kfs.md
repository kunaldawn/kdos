## About

oxipng makes PNG files smaller without changing the picture. [pngquant](#port-pngquant) is the lossy
tool beside it.

## Flags

- `--manifest-path xtask/Cargo.toml` — Runs the helper crate that writes the manual page from the
  program's own option list.

## Patches

- `source-date-epoch.patch` — Dates the manual page from `SOURCE_DATE_EPOCH`, or the package differs on every rebuild.

## Notes

Keep `vendorsync = xtask/Cargo.toml` in the recipe. `xtask` has a lock file of its own, and without
the key the bundle lacks crates only it needs. The offline `cargo run` then fails.
