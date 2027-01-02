## About
LuaExpat lets a Lua program read XML through [expat](#port-expat). [prosody](#port-prosody) does not start
without it. It is built for [lua54](#port-lua54) only.

## Flags
- `CFLAGS="$CFLAGS -g0"` — Cancels the makefile's `-g`.
- `LUA_INC="-I/usr/include/lua$_lv"`, `EXPAT_INC="-I/usr/include"` — Written with their `-I`, because the makefile
  adds none.

## Notes
Pass `LUA_LDIR` and `LUA_CDIR` to `make install` too, or the files go where the makefile's own Lua
version looks.
