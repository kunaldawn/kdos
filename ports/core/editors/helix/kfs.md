## About
`hx`, a modal text editor for the terminal, with tree-sitter grammars and language servers built in.
It is not on the installation image; `sudo kdos update install helix` adds it. `kdos theme` writes its
`kdos` theme.

## Flags
- `HELIX_DEFAULT_RUNTIME=/usr/lib/helix/runtime` — Compiled into `hx`. Without it, `hx` looks in
  `/usr/bin/runtime` and starts with no grammars and no themes.
- `HELIX_DISABLE_AUTO_GRAMMAR_BUILD=1` — Stop `cargo build` from fetching the grammars with git.
- `-C target-feature=-crt-static` — A static musl program cannot `dlopen()`, and `hx` loads every
  grammar that way.
- `--grammar build` — Compile the grammars that the release carries.

## Notes
- `CARGO_MANIFEST_DIR` sends the grammars to the source's own `runtime/`. Without it they go to
  `~/.config/helix/runtime`, and the package has none. `test -f runtime/grammars/rust.so` catches
  that.
- `hx --grammar build` stops if there is no `git` program, though it fetches nothing. That is why
  [git](#port-git) is in `depends`.
