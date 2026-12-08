## About

[Brogue CE]{.idx} is the community edition of Brogue, a roguelike: a game in which you explore a
randomly generated dungeon and a dead character stays dead. The dungeon has 26 levels and you
play for the Amulet of Yendor. The game has a small set of rules and a lot of interaction between
monsters, terrain and items.

This port builds only the graphical front end. It draws with SDL2, a library that gives a game
its window, input and sound, and it can show the dungeon either as tiles or as glyphs. The
command that starts the game is `brogue`.

## Flags

- `SDL_CONFIG='pkg-config sdl2'` — names the command the Makefile runs to learn SDL2's compile and
  link flags. The default is `sdl2-config`, which [sdl2-compat](#port-sdl2-compat) does not
  install. `pkg-config sdl2` answers in its place and takes the same `--cflags` and `--libs`
  arguments.
- `DATADIR=/usr/share/brogue-ce` — sets the directory the game reads `assets/` from, and compiles
  it into the program. The assets are the tile sheet, its table and the window icon. The default
  is `.`, the directory the program is run from.
- `TERMINAL=NO` — together with `GRAPHICS=YES`, builds the SDL2 front end only and leaves out the
  ncurses one, which plays in a terminal. Both values are upstream's defaults; the recipe names
  them.
- `RELEASE=YES` — asks for a release build. Without it the Makefile runs
  `tools/git-extra-version`. That script has no git repository to ask here, so it appends `-dev`
  to the version string the game shows.

## Notes

Brogue writes its saves, recordings and high scores into its working directory, the directory a
program is started in. For a game started from the menu, that would be the home directory, or
`/` when the launcher sets none. So the port installs the game in two parts:

- The program itself goes to `/usr/libexec/brogue-ce/brogue`.
- The `brogue` in `/usr/bin` is a small script that `build.sh` writes. It creates
  `${XDG_DATA_HOME:-$HOME/.local/share}/brogue-ce`, changes into it and starts the game there.

The key map is not under `DATADIR`. The game opens `keymap.txt` in its working directory, which
is the save directory above. The copy installed as `/usr/share/brogue-ce/keymap.txt` has every
line commented out. It is the documented sample: to rebind keys, a player copies it into the save
directory.

The Makefile has no install target, so `build.sh` installs the program, the key map, the assets,
the icon and the licence by hand.

The executable keeps the name `brogue`. SDL uses the executable's name as its default Wayland app
id, the name a window reports to the desktop. So `StartupWMClass=brogue` in the menu entry
matches the window, although the command the entry runs is the script.
