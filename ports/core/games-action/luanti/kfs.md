## About

[Luanti]{.idx} is a voxel game engine. It carries only a test game, so the port adds Minetest Game
from a second source.

## Flags

- `-DUSE_SDL3=ON` — use [sdl3](#port-sdl3), which upstream calls experimental, not SDL 2.
- `-DENABLE_CURL=OFF` — no server list, content browser or update check.
- `-DREQUIRE_LUAJIT=ON` — stop without [luajit](#port-luajit); upstream falls back to slower Lua.
- `-DENABLE_LEVELDB=OFF` — with PostgreSQL and Redis, built whenever found; maps stay in SQLite.

## Notes

Minetest Game's version is the `_mtg` helper.

`build.sh` deletes its `.tr` translations, which kpkg leaves.
