## About

Lua is a small scripting language made to be embedded: a program links the Lua library and can
then run scripts written in Lua. This port is the system Lua. It installs the `lua` interpreter,
the `luac` compiler, and the library `liblua.so`, with its headers directly in `/usr/include`.

Several programs in KDOS use it:

- [wireplumber](#port-wireplumber), PipeWire's session manager, is on the desktop's own path and
  runs its policy scripts in Lua (see
  [Audio](../../../../docs/kdos/03-architecture/session.md#audio)).
- wireshark, weechat, gnuplot, sc-im, tio, lxi-tools and celestia embed it too.

Software that cannot move to this series uses [lua54](#port-lua54), which is installed beside
this port under versioned names.

Upstream's makefile builds only a static library, `liblua.a`, which is an archive of compiled
objects that gets copied into each program linked with it. It also installs no pkg-config file,
the small text file that tells other builds which compiler and linker flags a library needs. The
recipe fills both gaps itself: it links a shared library from that archive, and it writes
`lua.pc`.

## Flags

- `CC=cc` — Sets the compiler command. It replaces upstream's `CC= gcc -std=gnu99`, so the
  language standard comes from the tree's `CFLAGS` instead, which name `-std=gnu11`.
- `MYCFLAGS="$CFLAGS -DLUA_COMPAT_5_2 -DLUA_COMPAT_5_1 -fPIC"` — `MYCFLAGS` is the variable
  upstream's makefile leaves for the builder. The makefile assigns its own `CFLAGS`, so the
  tree's flags reach the compiler only through here. `-fPIC` makes the compiler produce
  position-independent code, which a shared library requires. It is needed because the shared
  library is linked from the objects of `liblua.a`; the tree's `CFLAGS` carry it as well. The two
  `LUA_COMPAT_` macros change nothing in the build: none of this release's sources test them. Its
  compatibility switches are `LUA_COMPAT_GLOBAL`, `LUA_COMPAT_MATHLIB` and
  `LUA_COMPAT_APIINTCASTS`.
- `MYLDFLAGS="$LDFLAGS"` — Passes the tree's linker flags into the link lines of `lua` and
  `luac`.
- `linux-readline` — The make target. It builds for Linux with `LUA_USE_LINUX` and
  `LUA_USE_READLINE`, and links readline into the `lua` interpreter, which gives its prompt line
  editing and history. `liblua.so` is linked from `liblua.a` and does not link readline.
- `-Wl,-soname,liblua.so.${_majorver}` — Gives the shared library the soname
  `liblua.so.<series>`. The soname is the name a program records when it is linked against a
  library, so the program records the series, not the full version.
- `-Wl,-whole-archive` — Puts every object of `liblua.a` into the shared library. Without it the
  linker would take only the objects that something references.
- `INSTALL_TOP=$PKG/usr` — Installs under `/usr` in the package, rather than upstream's
  `/usr/local`.
- `TO_LIB="liblua.so liblua.so.$_majorver liblua.so.$version"` — Lists the library files that
  `make install` installs. Here they are the shared library and its two links, in place of
  `liblua.a`, so the static archive is not installed.
- `INSTALL_DATA="cp -d"` — Sets the command `make install` uses to copy the headers, the
  libraries and the manual pages. `cp -d` copies the two links as links; upstream's
  `install -m 0644` would copy the library three times.
- `INSTALL_MAN=$PKG/usr/share/man/man1` — Puts the manual pages `lua.1` and `luac.1` where `man`
  looks, rather than upstream's `$(INSTALL_TOP)/man/man1`.

## Patches

- `lua-root-usr.patch` — Changes `LUA_ROOT` in `src/luaconf.h` from `/usr/local/` to `/usr/`, so the default `package.path` and `package.cpath` search `/usr/share/lua/<version>` and `/usr/lib/lua/<version>`, where this tree installs Lua modules.

## Notes

`build.sh` writes `lua.pc` with two here-documents, and the split matters. A here-document is
shell syntax that feeds the lines following a command to it as input. The shell expands variables
in an unquoted one and leaves a quoted one untouched.

- The first is unquoted and expands only `V` and `R`, the version series and the full version.
- The second is quoted, so every `${prefix}`, `${libdir}` and `${V}` in it reaches the file
  literally, as the pkg-config variables they are.

Written as one quoted here-document, the `V=` and `R=` lines would hold the literal text
`$_majorver` and `$version`, and `Version:` would expand to `$version`. Every consumer that asks
for a minimum version would then be told Lua is absent. tio is one of them: it asks meson for
`lua` with `version: '>=5.1'`.

`lua$_majorver.pc` is a link to `lua.pc`. lua54 installs `lua5.4.pc`, and a consumer that names
its Lua by version finds this port only through the link. wireplumber is one: it is built with
`-Dsystem-lua-version` set to this series, and asks pkg-config for `lua-X.Y`, then `luaX.Y`.
Without the link, a consumer that tries versioned names before plain `lua` would settle on 5.4.

The Lua headers in `/usr/include` belong to this series. A program that bundles its own Lua, or
a module built for 5.4, has to put its own include directory first, or the compiler picks up
these headers instead; see
[A bundled header shadowed by the system's](../../../../docs/kdos/05-developer/build-troubleshooting.md#a-bundled-header-shadowed-by-the-systems).
