## About

yazi is a file manager that runs in a terminal. It is written in Rust, does its I/O
asynchronously, and shows a preview of the file under the cursor, pictures among them. KDOS
installs it for those pictures. [Konsole](#port-konsole) draws sixel and kitty graphics, two
protocols a program uses to send a picture to a terminal. In Konsole, yazi therefore shows real
thumbnails in a window that is otherwise characters. The package installs `yazi`, its command-line
helper `ya`, and their shell completions.

## Flags

- `VERGEN_GIT_SHA="$version"` — Supplies the commit identifier that yazi's version string shows.
  yazi's build script stamps the binary with the commit it came from through vergen, a Rust
  library that records build details, and the version string reads `env!("VERGEN_GIT_SHA")`. A
  release tarball has no `.git`. vergen takes the value from this environment variable when it is
  set, so the release tag stands in for the commit the tarball was cut from.
- `VERGEN_IDEMPOTENT=1` — vergen writes the fixed string `VERGEN_IDEMPOTENT_OUTPUT` instead of the
  build date and other values that change from one build to the next. Two builds of the same
  source then give the same binary.
- `YAZI_GEN_COMPLETIONS=1` — Makes the build scripts of `yazi-boot` and `yazi-cli` write shell
  completions for `yazi` and `ya` into each crate's `completions/` directory. Without it they
  write none. They write them for bash, zsh, fish, Elvish, PowerShell, Nushell and Fig, and
  `build.sh` installs the bash, zsh and fish ones.

## Notes

The crates, which are the Rust libraries yazi depends on, are vendored: they are downloaded in
advance, because the build has no network. `ports/fetch` runs `cargo vendor` over the source and
packs the result into `yazi-vendor-<version>.tar.xz`, pinned by its `sha256` in `kpkgbuild`. The
build runs `--frozen --offline` (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).

The `readelf` line in `build.sh` stops the build unless `yazi` links `libonig.so.5` from the
[oniguruma](#port-oniguruma) port. The `onig_sys` crate compiles its own copy of oniguruma, with
no message, unless `RUSTONIG_SYSTEM_LIBONIG` is set. The tree's build environment exports that
variable from `40_lang` on (see
[rust](../../../../docs/kdos/05-developer/writing-ports.md#rust)). The check catches the private
copy if that export is ever lost.

yazi does not make its previews itself. It runs other programs, which is why `depends` names
them:

- `file` for MIME types
- ffmpeg for video
- `pdftoppm` from [poppler](#port-poppler) for PDF
- [resvg](#port-resvg) for SVG
- ImageMagick's `magick` for other images
- `jq` for JSON
- `fd`, `rg`, `fzf` and `zoxide` for search and jumping
- `7zz` from [7zip](#port-7zip) for archives and disk images
- [chafa](#port-chafa) where the terminal has no image protocol

A missing one is a blank preview, not an error.

The desktop entry is `Terminal=true`, so the launcher opens yazi in the session's terminal,
Konsole, which speaks sixel and the kitty graphics protocol.
