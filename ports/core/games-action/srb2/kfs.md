## About

[Sonic Robo Blast 2]{.idx} is a 3D Sonic fan game on a modified Doom Legacy engine. The engine is
built from source, and the game data comes from upstream's Windows release archive.

## Flags

- `-DSRB2_SDL2_EXE_NAME=srb2` — name the program; upstream makes the name from the git branch.
- `-DSRB2_CONFIG_SYSTEM_LIBRARIES=ON` — use the [libgme](#port-libgme) port's headers; the bundled
  path is never set in this release.
- `-DSRB2_CONFIG_EXECINFO=OFF` — leave out the crash handler's stack trace; musl has no `backtrace()`.
- `-DSRB2_CONFIG_USE_GME=ON` — play chiptune formats, which are off upstream.
- `-DCMAKE_REQUIRE_FIND_PACKAGE_libopenmpt=ON` — with the same for `libgme` and `miniupnpc`, stop when
  the library is missing; upstream builds without it and says nothing.
- `-DCMAKE_DISABLE_FIND_PACKAGE_SDL2_mixer_ext=ON` — use [sdl2-mixer](#port-sdl2-mixer), not the fork
  upstream prefers.

## Notes

Build in `build/`, not in the source directory, which upstream's configure refuses.

`build.sh` names each file it takes from the release archive, so that no Windows program or library
comes along. A data file added in a new release must be added to that list.

The window's app id is `srb2`, the name of the executable, and `StartupWMClass` follows it.
