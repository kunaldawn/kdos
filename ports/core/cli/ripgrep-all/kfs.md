## About
[ripgrep-all]{.idx} (`rga`) searches inside files [ripgrep](#port-ripgrep) cannot read as text: PDFs,
e-books, office documents, archives, SQLite databases and the subtitles of media files. `rga-fzf` is
an interactive search through [fzf](#port-fzf).

## Flags
- `ZSTD_SYS_USE_PKG_CONFIG=1` — link the [zstd](#port-zstd) port, not the crate's own copy.
- `LIBSQLITE3_SYS_USE_PKG_CONFIG=1` — link the [sqlite](#port-sqlite) port, although `Cargo.toml`
  asks for the bundled one.

## Notes
Nothing checks that both libraries are linked. After a version bump, look for them with
`readelf -d /usr/bin/rga-preproc`.

[poppler](#port-poppler), [pandoc](#port-pandoc) and [ffmpeg](#port-ffmpeg) are in `depends` although
nothing links them: rga runs their programs, and without one it reports `Could not find executable`
for every file of that type.
