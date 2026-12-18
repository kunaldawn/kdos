## About

libedit, also called editline, is the NetBSD [line editor]{.idx} packaged for other systems. It is
a library that gives an interactive prompt history, Emacs and vi key bindings and tab completion.
It also has a compatibility layer for the readline API, the interface of the GNU library that does
the same job.

In KDOS it is what `lldb` links for its prompt. Without it `(lldb)` has no history, arrow-key
editing or completion, and lldb has no readline fallback. `openssh`'s `sftp`, `chrony`,
`xfsprogs`, `ledger` and others link it too.

## Flags

- `--disable-examples` — Skip the example programs `tc1`, `wtc1` and `fileman`, which are
  compiled but never installed.

## Notes

- **The terminal database comes from ncurses.** libedit needs `tgetent`, the function that looks
  up what a terminal can do. `configure` takes `tgetent` from the first of `ncurses`, `curses`,
  `termcap` and `tinfo` it can link, and stops with an error when none links. The
  [ncurses](#port-ncurses) port is what provides the first two names, as links to `libncursesw`,
  so it is the one dependency, and configure settles on `-lncurses`.
- **The version is the upstream date.** Upstream names its tarballs `libedit-<date>-<api>`. The
  recipe's `version` is the date and its `_api` helper is the API version. The `source =` line
  saves the download under the port's own `$name-$version` name.
