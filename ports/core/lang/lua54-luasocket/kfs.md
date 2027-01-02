## About
LuaSocket gives Lua network connections. [prosody](#port-prosody) uses it, and
[lua54-luasec](#port-lua54-luasec) adds TLS. It is built for [lua54](#port-lua54) only.

## Flags
- `LUAPREFIX_linux=/usr` — The default is `/usr/local`.
- `CFLAGS_linux="$CFLAGS -I/usr/include/lua$_lv -DLUASOCKET_NODEBUG"` — Replaces upstream's whole line, which
  carries `-ggdb3`.
- `install-unix` — Also installs `socket.unix` and `socket.serial`.

## Notes
Keep these variables on the `make` line. An exported one does not override the makefile's plain
assignments, such as `CFLAGS_linux`.
