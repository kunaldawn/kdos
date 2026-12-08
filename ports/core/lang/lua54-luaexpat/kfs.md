## About

LuaExpat lets a Lua program read XML. It is a binding to [expat](#port-expat), an XML parser
written in C. Its `lxp` module calls Lua functions for each element as the parser reads, and
`lxp.lom` and `lxp.totable` build Lua tables from a whole document.

This port builds it for [lua54](#port-lua54) alone, and [prosody](#port-prosody) is what needs
it. XMPP, the chat protocol Prosody serves, is XML on the wire, so Prosody parses every stream
through LuaExpat. Prosody's dependency check counts a missing `lxp` as fatal, and the server does
not start without it.

Every variable the recipe passes on the `make` command line is also the makefile's own default in
this release. The recipe names them anyway, so that the build does not follow a default that
changes in a later release.

## Flags

- `CFLAGS="$CFLAGS -g0"` — Turns debugging information off. The makefile's own flags put `-g`,
  which asks for that information, before `$(CFLAGS)`. `-g0` comes last on the line and turns it
  back off.
- `LUA_V=$_lv` — The Lua series, `5.4`. Like every path, it is passed on the `make` command
  line, where it beats the makefile's `?=` default. A `?=` assignment sets a variable only when
  nothing else has set it.
- `LUA_INC="-I/usr/include/lua$_lv"` — The directory of the Lua headers, written with its own
  `-I`. The makefile pastes this variable straight into the compile line, so the compiler would
  read a bare path there as a source file.
- `EXPAT_INC="-I/usr/include"` — The directory of expat's headers, written with `-I` for the
  same reason.
- `LUA_LDIR=/usr/share/lua/$_lv` — Where the parts written in Lua go: `lxp/lom.lua`,
  `lxp/totable.lua` and `lxp/threat.lua`. It is passed to the install step as well.
- `LUA_CDIR=/usr/lib/lua/$_lv` — Where the compiled module, `lxp.so`, goes.
