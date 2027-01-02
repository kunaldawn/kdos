## About

[OpenTTD]{.idx} is a new engine for Transport Tycoon Deluxe. Its free graphics, sounds and music are
the ports [openttd-opengfx](#port-openttd-opengfx), [openttd-opensfx](#port-openttd-opensfx) and
[openttd-openmsx](#port-openttd-openmsx).

## Flags

- `-DCMAKE_INSTALL_BINDIR=bin` — Upstream's default is `/usr/games`.
- `-DCMAKE_DISABLE_FIND_PACKAGE_Allegro=ON` — Like the other three: never look for these tools, so
  that a stray one changes nothing.
- `-DCMAKE_REQUIRE_FIND_PACKAGE_SDL2=ON` — Like the other twelve: each library is optional upstream,
  and the build would leave its feature out.
- `-DCURL_NO_CURL_CMAKE=ON` — CMake would look for a `CURLConfig.cmake` that [curl](#port-curl) does
  not install, and stop.
- `-DCMAKE_EXE_LINKER_FLAGS` — Ask for a stack of 1 MiB. The game loop runs on a thread, and musl's
  128 KiB is too little.

## Patches

- `fix-segfault.patch` — Keeps the text given to ICU's line breaker in a variable; laying out a long line could crash. From upstream pull request 15962.
- `musl-getrandom.patch` — Uses `getrandom()` on any Linux; on musl the game falls back to a weak generator.
- `no-survey.patch` — Removes the usage survey and its question.

## Notes

- **Translations.** `build.sh` deletes the `.lng` files, which kpkg does not recognise.
- **The data directory** `/usr/share/games/openttd` must be the one the three base set ports install
  into.
