## About
mGBA emulates the Game Boy Advance, Game Boy and Game Boy Color. This port is `libmgba` and the SDL
program `mgba`. The core for RetroArch is [libretro-mgba](#port-libretro-mgba).

## Flags
- `-DBUILD_QT=OFF` — Build no Qt program, which is on by default.
- `-DUSE_FFMPEG=OFF`, `-DUSE_LUA=OFF`, `-DENABLE_SCRIPTING=OFF` — Only the Qt program uses them.
- `-DUSE_DISCORD_RPC=OFF` — Do not tell Discord which game is running.
- `-DUSE_MINIZIP=OFF` — Read zip archives through [libzip](#port-libzip). Upstream uses only one of
  the two.

## Notes
Upstream turns a renderer off without an error when its library is missing, so keep the libraries in
`depends`.

`mgba` needs a ROM on its command line, so its desktop entry is `NoDisplay=true` and only opens
files.

`group = mgba` keeps this port and libretro-mgba at one version: both build the same tarball.
