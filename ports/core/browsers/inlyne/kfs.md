## About
[Inlyne]{.idx} is a viewer for Markdown and HTML documents. It draws the document itself on the
GPU through wgpu, a graphics library, with no browser engine underneath, and it reloads the
document when the file changes on disk.

Inlyne is a Rust program. Cargo, Rust's build tool, builds it from its vendor bundle, the archive
of its dependencies that the second `sha256 =` line names (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).

`build.sh` writes the desktop entry, which opens a file with `inlyne view`. The entry claims
`text/markdown` and is `NoDisplay=true`, the key that keeps an entry out of the application menu.
With no file `inlyne view` prints its usage and exits, so Inlyne is offered under Open With and
has no Start row. Kate stays the type's default in `kde-mimeapps.list`.

## Flags
- `-p inlyne` — Build the `inlyne` package alone. The source is a cargo workspace, a set of
  packages built together, and its other member, `xtask`, is a helper that regenerates the shell
  completions (`cargo xtask gen`). The completions it writes are already in the release under
  `completions/`, and `build.sh` installs those as they are.

## Notes
Inlyne highlights syntax through the `syntect` crate, which uses the Oniguruma regular-expression
library by way of the `onig_sys` crate. From `40_lang` on the tree exports
`RUSTONIG_SYSTEM_LIBONIG`, which makes that crate link the [oniguruma](#port-oniguruma) port
instead of compiling the copy it carries (see
[rust](../../../../docs/kdos/05-developer/writing-ports.md#rust)). The `readelf` line after
`cargo build` checks that the binary needs `libonig.so.5`. A build that falls back to the bundled
copy therefore stops instead of shipping it.

`inlyne.default.toml`, upstream's example configuration, is installed as documentation under
`/usr/share/doc/inlyne`. Inlyne reads its settings from `~/.config/inlyne/inlyne.toml`, so you
copy the example there to change them. Nothing is installed under `/etc`.
