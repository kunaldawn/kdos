## About

fish is an interactive shell that suggests the rest of a command from history as you type, colours
the line as it parses it, and completes the options of most commands with no configuration. It is a
port and not on the base image: `sudo kdos update install fish` installs it, and `chsh -s
/usr/bin/fish` makes it an account's login shell. bash stays the system shell and the shell of
every account the image and the installer make; `/etc/shells` lists fish under `/bin` and
`/usr/bin` beside bash and zsh, so `chsh` accepts it once it is installed (see
[Changing a login shell](../../../../docs/kfs/16-wiki/users-and-groups.md#changing-a-login-shell)).

fish 4 is written in Rust. Its functions and completions are compiled into the `fish` binary,
which is also `fish_indent` and `fish_key_reader` through hard links, so the package is that
binary, its manual pages and the two configuration snippets below.

## Flags

- `--target all sphinx-manpages` — Build the shell and then the manual pages. The pages come from
  upstream's `cargo xtask man-pages`, which runs `sphinx-build -b man` over `doc_src` into
  `build/cargo/fish-docs/man/man1`, where `cmake --install` takes them from: `fish(1)`, the
  language, tutorial and FAQ pages in section 1 of the manual, and one page per builtin in
  `/usr/share/fish/man/man1`, which `help` and every builtin's `--help` read.
- `-DWITH_DOCS=OFF` — Leave out the HTML manual, which upstream builds together with the pages
  behind this one switch. The package lint removes HTML under `/usr/share/doc` in any case, and
  `help` opens the manual on fishshell.com when there is no local copy.
- `-DFISH_USE_SYSTEM_PCRE2=ON` — Upstream's switch for linking the system PCRE2. On its own it
  only leaves `PCRE2_SYS_STATIC` unset, which the `pcre2-sys` crate reads as "build the bundled
  copy" on any musl target; `PCRE2_SYS_STATIC=0` in the environment is what makes it use
  [pcre2](#port-pcre2)'s `libpcre2-32` through pkg-config, and the `readelf` line after the build
  stops it unless the binary needs `libpcre2-32.so.0`.
- `-DWITH_MESSAGE_LOCALIZATION=OFF` — Build without fish's message catalogs. KDOS ships English
  only (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  and with this off the build needs no `msgfmt`.
- `-DCMAKE_INSTALL_SYSCONFDIR=/etc` — The system configuration directory is `/etc/fish`, which
  fish reads before the user's `~/.config/fish`.

## Notes

The crate bundle is unpacked into `.kdos-vendor` and `CARGO_HOME` points at its `.cargo`, so cargo
reads the bundle's source replacement from `$CARGO_HOME/config.toml` and resolves its relative
`directory = "vendor"` against `.kdos-vendor`. Unpacking it at the top of the tree would replace
fish's own `.cargo/config.toml`, which defines the `xtask` alias the manual-page target runs, and
the pages would fail with `no such command: xtask`. The bundle carries three git dependencies
(fish's PCRE2 binding and two Fluent forks); `ports/fetch` vendors them like any crate.

CMake runs cargo with `--target x86_64-unknown-linux-musl`, so `RUSTFLAGS` reaches only what is
built for the target. Build scripts are built for the host without `-crt-static` and run as static
binaries, which is harmless; proc-macro crates are always linked dynamically by rustc.

`FISH_BUILD_DOCS=1` makes a missing `sphinx-build` stop the build; without it the manual-page
crate prints a warning and the package ships with no pages, which also leaves every builtin's
`--help` with nothing to show.

`/etc/fish/conf.d/kdos-profile.fish` gives a login fish the environment a login bash gets. fish
cannot read `/etc/profile`, which is POSIX shell, so for a login shell the snippet runs `/bin/sh`
to read `/etc/profile` and `/etc/profile.d`, prints the result with `env -0`, and sets each variable
in fish. `PATH` is appended to with `fish_add_path`, keeping what fish and the user's
`fish_user_paths` have already put first; `PWD`, `OLDPWD`, `SHLVL`, `_`, `LINES` and `COLUMNS`
are fish's own and are left alone. The profile's output goes nowhere, so the console banner
`/etc/profile` prints is not shown in fish. A graphical login does not depend on this: the session
wrapper reads `/etc/profile` and `~/.profile` itself for any shell but bash and zsh (see
[The session](../../../../docs/kdos/03-architecture/session.md#what-kdos-session-wrapper-does)).
A file of the same name in `~/.config/fish/conf.d` replaces it for one account.

`/etc/fish/conf.d/atuin.fish` runs `atuin init fish --disable-up-arrow` in an interactive fish
when [atuin](#port-atuin) is installed, as `/etc/zsh/zshrc` and `bash.bashrc` do for their
shells: `Ctrl+R` searches atuin's history and the Up arrow stays fish's.

fish has no completion file for `kdos`, `kpkg` or `ksvc`; fish builds completions for commands it
has none for from their manual pages, with `fish_update_completions`.
