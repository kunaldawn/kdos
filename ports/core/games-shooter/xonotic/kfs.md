## About

[Xonotic]{.idx} is a fast arena shooter on the DarkPlaces engine. The port builds the client, the
server `xonotic-dedicated` and d0_blind_id, the library behind its player IDs. The game data is
[xonotic-data](#port-xonotic-data).

## Flags

- `CPUOPTIMIZATIONS` — the tree's compiler and linker flags; the makefile ignores the exported ones
  and adds only this variable.
- `SDL_CONFIG='pkg-config sdl2'` — the default, `sdl2-config`, is not in
  [sdl2-compat](#port-sdl2-compat).
- `SDLCONFIG_UNIXLIBS_X11=` — do not link `libX11`, which the SDL client never calls.
- `DP_FS_BASEDIR=/usr/share/xonotic` — where the engine looks for the game data.

## Patches

- `gcc-15.patch` — Renames the members of DarkPlaces' `qboolean` and removes its `bool` typedef, because `bool`, `true` and `false` are keywords in C23, GCC's default.

## Notes

- The patched source needs C23, so `build.sh` takes `-std=gnu11` out of the flags.
- kpkg does not unpack a `.zip`; `build.sh` does.
- DarkPlaces loads d0_blind_id, libpng, libogg, libvorbis, libtheora and libcurl at run time. They
  must stay in `depends`, although nothing links them.
- The engine picks its game from the name of its executable, which must be `xonotic`.
