## About
LuaSec adds TLS to [LuaSocket](#port-lua54-luasocket) through [openssl](#port-openssl). It is built for
[lua54](#port-lua54) only. [prosody](#port-prosody) starts without it, but then no client can log in.

## Flags
- `linux` — A bare `make` builds nothing and prints a list.
- `INC_PATH="-I/usr/include/lua$_lv"` — The default finds the newer Lua's headers.
- `LUAPATH=/usr/share/lua/$_lv`, `LUACPATH=/usr/lib/lua/$_lv` — The defaults name Lua 5.1.

## Notes
`LUA_VERSION` has no effect. Do not put `CFLAGS` on the `make` line: the makefile adds its own to the
exported ones.
