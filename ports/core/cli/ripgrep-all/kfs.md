## About
[ripgrep-all]{.idx} (`rga`) searches for text inside files that are not plain text. It runs
[ripgrep](#port-ripgrep), a text search tool, over files ripgrep cannot read as text: PDFs,
e-books and office documents, archives and compressed files, SQLite databases, mailboxes, and
the subtitles and metadata of media files.

The port installs four programs. `rga` is the search command. `rga-preproc` turns each file into
text and caches the result. `rga-fzf` and `rga-fzf-open` are an interactive search through
[fzf](#port-fzf).

It is a Rust program built with cargo from its vendor bundle, the second `sha256 =` line (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)). A vendor bundle is
an archive of a port's language dependencies, made in advance so that the build needs no network.

## Flags
- `ZSTD_SYS_USE_PKG_CONFIG=1` — make the `zstd-sys` crate link the [zstd](#port-zstd) port's
  library, which it finds through pkg-config, instead of compiling its own copy. A crate is a
  Rust library, and pkg-config is the tool a build asks where an installed library is.
- `LIBSQLITE3_SYS_USE_PKG_CONFIG=1` — make `libsqlite3-sys` link the [sqlite](#port-sqlite) port
  in the same way. The program's `Cargo.toml` asks `rusqlite` for its `bundled` feature, which
  would otherwise compile SQLite into the binary, and this variable overrides that. rga uses
  SQLite for its cache and for searching inside database files.

## Notes
Both variables are among those `script/env/chroot.env` exports from `40_lang` on (see
[rust](../../../../docs/kdos/05-developer/writing-ports.md#rust)); the recipe names them again for
itself.

Nothing after `cargo build` checks the binary's `NEEDED` entries, the list of shared libraries a
program loads when it starts. A crate that fell back to compiling its bundled library would
therefore not stop the build. To see whether `libzstd` and `libsqlite3` are linked, run
`readelf -d /usr/bin/rga-preproc`, which shows those entries for the program that does the
extraction and caching.

Many file types are read by running another program, not by a crate:

- `pdftotext` from [poppler](#port-poppler) for PDFs;
- [pandoc](#port-pandoc) for e-books and office documents;
- `ffprobe` and `ffmpeg` from [ffmpeg](#port-ffmpeg) for media.

With one missing, rga reports `Could not find executable` for every file of that type instead of
searching it. That is why every such program is in `depends` although none is linked.
