## About

[Dungeon Crawl Stone Soup]{.idx} is a single-player roguelike. The player descends a dungeon of
randomly generated levels in search of the Orb of Zot. Death is permanent, and there is a large
choice of species, backgrounds and gods.

This port is the game's graphical tiles build. Its program is `crawl`, drawn with SDL2 and
OpenGL and with sound. The game's level and monster data install under `/usr/share/crawl`, and
saves go to `~/.crawl`.

## Flags

- `TILES=y` — together with `SOUND=y`, selects the graphical tiles build rather than the console
  one, with sound through [sdl2-mixer](#port-sdl2-mixer).
- `EXTERNAL_FLAGS` — together with `EXTERNAL_LDFLAGS`, hands the tree's `CXXFLAGS` (compiler
  flags) and `LDFLAGS` (linker flags) to the build. The Makefile assigns `CFLAGS` and `LDFLAGS`
  itself, so values from the environment never reach the compiler. These two variables are the
  ones it appends.
- `bin_prefix=bin` — installs `crawl` into `/usr/bin`. With `prefix=/usr` the Makefile's default
  is `games`, which would put it in `/usr/games`.
- `NO_TRY_GOLD=y` — together with `NO_TRY_LLD=y`, links with the compiler's default linker.
  Without them the Makefile links a test program with `-fuse-ld=lld`, then with `-fuse-ld=gold`,
  and uses the first that works. The linker would then depend on what the build root holds.
- `LANGUAGES=` — installs no translated description files. The Makefile's default is every
  language directory under `dat/descript` except English. The game is English only, like the
  rest of the system.
- `PROPORTIONAL_FONT=/usr/share/fonts/TTF/DejaVuSans.ttf` — together with
  `MONOSPACED_FONT=/usr/share/fonts/TTF/DejaVuSansMono.ttf`, compiles in the paths of the DejaVu
  faces that [ttf-dejavu](#port-ttf-dejavu) installs. Left unset, the Makefile searches the build
  root for those faces. When it does not find them, it installs the copies under `contrib/fonts`
  into the game's data directory.

## Notes

`build.sh` runs `make` twice, once to build and once to install. Its `mk` function passes the
same variables to both runs. Upstream's Makefile reads the build type at install time too, so
`make install` without `TILES` and the rest would install a different build.

Every library is the system's. In a native Linux build the Makefile finds SDL2, FreeType, SQLite,
zlib, libpng and Lua through `pkg-config`, the tool that tells a build where an installed library
is. So nothing under `contrib/`, where upstream keeps its own copies, is compiled.

Lua is [lua54](#port-lua54), found as `lua5.4`. The trap is that the Makefile falls back without
a word. When no Lua 5.4 module answers `pkg-config`, it compiles and links the copy under
`contrib/lua` instead, and the build still succeeds.

[perl](#port-perl), [python3](#port-python3) and [python3-yaml](#port-python3-yaml) are in
`depends` for the build-time generators. One of them is `util/mon-gen.py`, which writes the
monster table from `dat/mons/*.yaml`.

`build.sh` installs upstream's tile icons into hicolor, the icon theme every other theme falls
back to, and writes the desktop entry that puts the game in the menu. The entry has
`StartupWMClass=crawl`, because the window's Wayland app id is SDL's default, the executable's
name.
