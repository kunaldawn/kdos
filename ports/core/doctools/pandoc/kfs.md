## About
pandoc converts documents between Markdown, HTML, LaTeX, DOCX, EPUB, man pages and many other formats.
[kdos-kfs](#port-kdos-kfs) renders this book with it, and [openjdk](#port-openjdk) needs it too. The
source is `pandoc-cli`; every other Haskell package is in the vendor bundle.

## Flags
- `--constraint="pandoc +embed_data_files"` — compiles the templates into the program. Otherwise they
  are read from the build's work directory, and every DOCX, ODT and EPUB conversion fails.
- `--enable-split-sections` — lets the linker drop unused code.
- `--enable-executable-stripping` — leaves debug information out.
- `--install-method=copy` — the default is a link into the work directory.

## Notes
`cabal.project.freeze` is pinned by hand. A plain `cabal freeze` may turn Lua, the server and the
embedded files off to find a solution. `--flags` and `--constraint` repeat the pins, so such a freeze
fails the build.

To bump the version, make the freeze first, in the new source, and then run `ports/fetch pandoc`:

```sh
cabal freeze --constraint="pandoc-cli +lua +server" --constraint="pandoc +embed_data_files"
```

`pandoc-server` and `pandoc-lua` are links to `pandoc`, which looks at the name it was started under.
See [The Haskell bundle](../../../../docs/kdos/05-developer/writing-ports.md#the-haskell-bundle).
