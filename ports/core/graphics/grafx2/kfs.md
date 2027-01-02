## About

GrafX2 is a pixel-art paint program in the tradition of Deluxe Paint, with palettes, animation
frames and Lua scripts. It reads many retro picture formats.

## Flags

- `API=sdl2` — Builds on [sdl2-compat](#port-sdl2-compat); the default is SDL 1.2.
- `NO_X11=1` — Otherwise the makefile links libX11, which is not in `depends`.
- `LUAPKG=lua5.4` — The makefile tries plain `lua` first, which is newer than GrafX2's scripts.

## Notes

- **At a bump, set `_recoil` to the `RECOILVER` in `3rdparty/Makefile`.** RECOIL and the 6502 core
  are sources of their own. When the makefile does not find them it tries to download them.
- [sdl2-compat](#port-sdl2-compat) has no `sdl2-config`, so a shim on `PATH` answers from
  `pkg-config`.
- Keep `-g0`: the makefile always passes `-g`.
- The program is renamed to `grafx2`, its app id. It must stay beside `../share/grafx2`.
- `build.sh` replaces upstream's desktop entry, which claims PNG, GIF and BMP.
