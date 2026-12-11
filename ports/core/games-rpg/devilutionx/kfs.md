## About

[DevilutionX]{.idx} is an engine for Blizzard's Diablo and its expansion Hellfire: the program
that runs the game, without the game's own data. It is built on Devilution, a reconstruction of
the original game's source code, so that the game runs on current systems.

The port ships no game. The player supplies their own `DIABDAT.MPQ`, Diablo's data archive (and
Hellfire's files for the expansion), which cannot be redistributed. The engine's own assets,
`devilutionx.mpq`, come prebuilt in upstream's source release. This port installs the one
program, `devilutionx`, with a menu entry for each game.

## Flags

- `-DFETCHCONTENT_FULLY_DISCONNECTED=ON` — stops FetchContent, the part of CMake that downloads a
  project's dependencies, from downloading anything. The source is upstream's fully vendored
  distribution, which carries the sources of the FetchContent dependencies this build uses under
  `dist/`. With this switch, a dependency missing from it is a configure error rather than a
  download, which a build with no network could not make. Upstream's `dist/CMakeLists.txt` leaves
  the switch off, because its Windows and Android builds still fetch.
- `-DDISABLE_LTO=ON` — turns off link-time optimisation, an extra optimising pass the linker runs
  over the whole program. Upstream turns it on for a release build.
- `-DDISABLE_ZERO_TIER=ON` — leaves out ZeroTier multiplayer. That mode joins games through a
  public ZeroTier network, reached through ZeroTier's servers, and it builds the libzt copy in
  `dist/`.
- `-DDISABLE_TCP=OFF` — together with `-DNONET=OFF`, keeps network support, and with it
  multiplayer over TCP, where a player joins a host by its address. Both values are upstream's
  defaults; the recipe names them.
- `-DDISCORD_INTEGRATION=OFF` — leaves out Discord rich presence. This is upstream's default; the
  recipe names it.
- `-DNOSOUND=OFF` — builds with sound. This is upstream's default; the recipe names it.
- `-DBUILD_ASSETS_MPQ=OFF` — skips packaging the engine's assets into `devilutionx.mpq` at build
  time. That step needs the `smpq` tool, and the tree has no port of it. The `devilutionx.mpq` in
  `dist/` is installed instead.
- `-DDEVILUTIONX_SYSTEM_SDL2=ON` — together with `-DDEVILUTIONX_SYSTEM_SDL_IMAGE=ON`,
  `-DDEVILUTIONX_SYSTEM_ZLIB=ON`, `-DDEVILUTIONX_SYSTEM_BZIP2=ON` and
  `-DDEVILUTIONX_SYSTEM_LIBSODIUM=ON`, links the tree's SDL2, SDL_image, zlib, bzip2 and
  [libsodium](#port-libsodium) rather than bundled copies. Upstream's `dist/CMakeLists.txt` sets
  the SDL2, SDL_image, bzip2 and libsodium switches to `OFF` when they are unset, so without
  these flags the source distribution compiles its own copies from `dist/`. The zlib switch is on
  by default, and the recipe names it. On means `find_package(... REQUIRED)`, so a missing
  library fails the configure instead of falling back to the copy.
- `-DDEVILUTIONX_SYSTEM_LIBFMT=OFF` — compiles the bundled fmt 10.0 from `dist/`, the version
  this release is written against, rather than the tree's [fmt](#port-fmt). The source
  distribution sets the switch `OFF` itself when it is unset; the recipe names it.
- `-DDEVILUTIONX_SYSTEM_SDL_AUDIOLIB=OFF` — together with `-DDEVILUTIONX_SYSTEM_SIMPLEINI=OFF`,
  compiles the bundled SDL_audiolib and simpleini, neither of which is a port. The recipe names
  both switches so that a copy that appears in the build root later is not picked up instead.

## Notes

The build runs from a `build` directory inside the source. Upstream warns about a build in the
source directory itself.

Some libraries have no system form at all, such as asio, libmpq and libsmackerdec. These are
always compiled, from their sources under `dist/` through the CMake wrappers in `3rdParty/`.

`build.sh` removes upstream's two desktop entries, the files that put a program in the menu, and
writes its own:

- `devilutionx.desktop` runs `devilutionx --diablo`.
- `devilutionx-hellfire.desktop` runs `devilutionx --hellfire`.

Both add `StartupWMClass=devilutionx`. The two games run the one program, and its Wayland app
id, the name a window reports to the desktop, is SDL's default: the executable's name.
