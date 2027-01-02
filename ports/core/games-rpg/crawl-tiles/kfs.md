## About
[Dungeon Crawl Stone Soup]{.idx} is a roguelike with many species, backgrounds and gods. This is its
SDL2 build with tiles and sound, `crawl`. Saves go to `~/.crawl`.

## Flags
- `EXTERNAL_FLAGS` — with `EXTERNAL_LDFLAGS`, carries the tree's flags; the makefile ignores the
  environment.
- `bin_prefix=bin` — the default is `/usr/games`.
- `NO_TRY_GOLD=y` — with `NO_TRY_LLD=y`, stops the makefile from picking whatever linker it finds.
- `LANGUAGES=` — installs no translations.
- `PROPORTIONAL_FONT=/usr/share/fonts/TTF/DejaVuSans.ttf` — uses [ttf-dejavu](#port-ttf-dejavu)'s font;
  unset, the makefile may install its own copy.

## Notes
When `pkg-config` does not find [lua54](#port-lua54), the makefile compiles its own Lua and the build
still succeeds. Keep lua54 in `depends`.

Give `make install` the same variables as the build, as the `mk` function does. Without them it installs
another build.
