## About

[SuperTux]{.idx} is a side-scrolling platform game with a world map and a level editor. The program is
`supertux2`.

## Flags

- `-DINSTALL_SUBDIR_BIN=bin` — install into `/usr/bin`; upstream's default is `/usr/games`.
- `-DIS_SUPERTUX_RELEASE=ON` — use the release logo and icon, `supertux2` and not `supertux-nightly`.
- `-DENABLE_NETWORKING=OFF` — leave out the add-on downloader, and with it [curl](#port-curl).
- `-DUSE_SYSTEM_SDL2_TTF=ON` — use the [sdl2-ttf](#port-sdl2-ttf) port; right-to-left scripts then do
  not display properly.
- `-DUSE_STATIC_SIMPLESQUIRREL=ON` — link the script library, which nothing else uses, into the
  program.
- `-DSUPERTUX_PCH=OFF` — build without precompiled headers.

## Patches

- `musl-execinfo.patch` — leaves out the stack trace where `<execinfo.h>` is missing, as on musl.

## Notes

`build.sh` deletes the `.po` files under `/usr/share/games/supertux2`. The game reads them at run
time, and kpkg removes only compiled catalogues.
