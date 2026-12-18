## About
[helix]{.idx}, the `hx` command, is a text editor for the terminal, in the line of vi and
Kakoune. It is modal: the same keys type text in one mode and give commands in another. It
highlights and selects by syntax with tree-sitter grammars, which describe the structure of each
language, and it talks to language servers, the separate programs that supply completion and error
checking for a language. Both work with no plugins to install.

KDOS builds it as a [host](../../../../docs/kdos/06-reference/glossary.md#host) program, beside
micro and neovim: it is installed on the system itself, not inside a
[box](../../../../docs/kdos/06-reference/glossary.md#box). It is not on the installation image,
and `sudo kdos update install helix` adds it. The theme generators (`kdos theme`) write
`~/.config/helix/themes/kdos.toml` for it. helix uses that theme only once `theme = "kdos"` is set
in its `config.toml` (see [Theming](../../../../docs/kdos/02-user-guide/theming.md)).

helix is a Rust program. The recipe builds it with cargo, Rust's build tool, from its
[vendor bundle](../../../../docs/kdos/06-reference/glossary.md#vendor-bundle), which is the second
`sha256 =` line (see [Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).
The port installs three things:

- `hx` itself;
- its runtime directory (grammars, queries, themes and the tutor) at `/usr/lib/helix/runtime`;
- a desktop entry with `Terminal=true`, since upstream ships none for a terminal program (see
  [Desktop entries belong to the port](../../../../docs/kdos/05-developer/writing-ports.md#desktop-entries-belong-to-the-port)).

## Flags
- `HELIX_DEFAULT_RUNTIME=/usr/lib/helix/runtime` — read by `helix-loader` at compile time and built
  into `hx` as the last runtime directory it searches, after `~/.config/helix/runtime` and
  `$HELIX_RUNTIME`. Without it, the one system directory `hx` searches is `runtime` beside its own
  binary, which is `/usr/bin/runtime`. It would then start with no grammars or themes unless a
  wrapper or a global variable pointed it elsewhere.
- `HELIX_DISABLE_AUTO_GRAMMAR_BUILD=1` — stops `helix-term`'s build script from fetching the
  grammars with git and compiling them during `cargo build`. The fetch needs the network, which
  the build does not have. The grammars are compiled in a separate step instead.
- `-C target-feature=-crt-static` — links `hx` dynamically against `libc.so`, the shared C library
  of [musl](../../../../docs/kdos/06-reference/glossary.md#musl). Rust's musl target links
  statically otherwise, and a static musl program cannot `dlopen`, that is, load a library while
  it runs. `hx` loads every grammar that way. `RUSTFLAGS` replaces the `rustflags` of a
  `.cargo/config.toml` rather than adding to them, so the flag has to be given here (see
  [rust](../../../../docs/kdos/05-developer/writing-ports.md#rust)).
- `--grammar build` — compiles every grammar `languages.toml` names into a `.so` under
  `runtime/grammars`. It uses the C compiler the tree's `CC` names. The grammar sources come from
  the release's source tarball, which carries them under `runtime/grammars/sources`.

## Notes
`hx --grammar build` writes into the first runtime directory in its search order. That is the
user's `~/.config/helix/runtime` unless `CARGO_MANIFEST_DIR` is set, in which case it is the
`runtime` directory beside the named crate's parent. The build sets it to `helix-term` in the
source tree, so the grammars land in the tree's own `runtime/` before it is copied into `$PKG`.

The `test -f runtime/grammars/rust.so` after it fails the build at once if the grammars went
anywhere else. The package would otherwise ship a runtime with no grammars.

Building the grammars also checks that a `git` program is on the `PATH` before it compiles
anything, even though it fetches nothing. That is why [git](#port-git) is in `depends`.

The grammar sources are removed from `$PKG` after the copy. Only the compiled grammars and the
queries ship.

The vendor bundle carries a `.cargo/config.toml` of its own, which replaces the one in the source
tree when it is unpacked. Upstream's sets `--cfg tokio_unstable`, which only helix's tests use, so
dropping it changes nothing in the editor.
