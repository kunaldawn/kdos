## About

[newsboat]{.idx} is a feed reader for the terminal: it collects the RSS and Atom feeds that
websites publish and shows their new items in one place. It comes with `podboat`, its podcast
downloader. The program is C++ on top of a Rust library, `libnewsboat`. Its makefile builds that
library with cargo, Rust's build tool, and links it in statically, which means the library becomes
part of the program file.

The recipe writes a terminal desktop entry for it, named Feeds, with `NoDisplay=true`, so the
entry is kept out of the application menu. Until `~/.config/newsboat/urls` lists a feed, newsboat
exits with "no URLs configured", so you start it from a prompt.

## Flags

- `CARGO_NET_OFFLINE=true` — Keeps cargo off the network. The makefile runs cargo itself and
  passes no offline flag, so the switch reaches cargo through the environment.
- `-lintl` — Links libintl, the library that provides gettext, the functions a program uses to
  look up translated messages. The makefile adds `-liconv -lintl` only when `uname -s` is neither
  Linux nor GNU. That suits glibc, where gettext is in the C library. musl, the C library KDOS
  uses, has no gettext of its own, so without the flag the link fails on `libintl_gettext`. The
  flag goes in `LDFLAGS` because that is last on the link line, after the objects, and
  `NEWSBOAT_LIBS` and `PODBOAT_LIBS` are plain assignments the makefile would overwrite.
  `-liconv` is left out: musl has iconv in libc.
- `-g0` — Cancels the `-ggdb` in the makefile's own `BARE_CXXFLAGS`, which asks for debug
  information. No package ships debug information.
- `install-completions` — Installs the zsh and fish completions from `contrib/completions`. The
  target copies files and builds nothing.

## Notes

`build.sh` names the make goals it wants and does not run a bare `make` and `make install`. The
default target's `doc` builds the HTML manual and FAQ as well as the two manual pages, and
`install-docs` installs that HTML, the changelog and `contrib/`. `build.sh` asks only for
`doc/newsboat.1` and `doc/podboat.1`, which asciidoctor builds with upstream's `doc/man.rb`
converter, and installs them by hand.

The Rust crates (Rust's word for packages) come from the vendor bundle,
`newsboat-vendor-<version>.tar.xz`. It is pinned with its own `sha256 =` line and unpacked at the
top of the tree, where the makefile runs cargo (see
[Vendoring](../../../../docs/kdos/05-developer/writing-ports.md#vendoring)).

The recipe sets no `RUSTFLAGS`: cargo builds `libnewsboat` as a static archive, and the final link
is the C++ compiler's, not rustc's.
