## About
ncurses draws full-screen text programs and installs the terminfo database with its tools, `tic`,
`infocmp` and `tput`. [readline](#port-readline), [bash](#port-bash) and the text programs of the
tree link it. KDOS builds only the wide-character library.

## Flags
- `--with-shared`, `--with-cxx-shared` — Shared libraries, which are not the default, for C and C++.
- `--without-debug` — No `_g` variant of each library.
- `--enable-pc-files` — Installs the pkg-config files.
- `--disable-pkg-ldflags` — Otherwise those files hand this build's `LDFLAGS` to every program that links ncurses.
- `--with-pkg-config-libdir=/usr/lib/pkgconfig` — Otherwise configure takes the first directory of
  `PKG_CONFIG_PATH` that exists, such as one in `/usr/local`.

## Notes
- **The loop after the install** links `libncurses.so`, `libform.so`, `libmenu.so`, `libpanel.so`,
  `libcurses.so` and the `.pc` files to the wide libraries. Without it `-lncurses` finds nothing.
- **There is no `ncursesw/` directory.** For a port that includes `<ncursesw/ncurses.h>`, see
  [The wide curses API](../../../../docs/kdos/05-developer/build-troubleshooting.md#the-wide-curses-api).
