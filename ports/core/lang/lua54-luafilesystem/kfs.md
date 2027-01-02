## About
LuaFileSystem is the `lfs` module: directories, file attributes and locks for Lua.
[prosody](#port-prosody) does not start without it. It is built for [lua54](#port-lua54) only.

## Flags
- `CFLAGS` — Replaces the project's own, so it must name the Lua headers.
- `LIB_OPTION` — Adds the tree's `LDFLAGS`.
- `PREFIX=/usr` — The default is `/usr/local`.

## Notes
The headers in `CFLAGS` and the `LUA_VERSION` of the install must name one Lua version. Otherwise the
module is built for one Lua and put where another looks.
