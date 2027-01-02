## About
[Brogue CE]{.idx} is a roguelike with 26 random levels. This is its SDL2 front end, started as `brogue`.

## Flags
- `SDL_CONFIG='pkg-config sdl2'` — the default, `sdl2-config`, is not in
  [sdl2-compat](#port-sdl2-compat).
- `DATADIR=/usr/share/brogue-ce` — the default is the directory the game is started in.
- `RELEASE=YES` — without it the game's version ends in `-dev`.

## Notes
Brogue writes its saves and reads `keymap.txt` in the directory it starts in. So `/usr/bin/brogue` is a
script that goes to `~/.local/share/brogue-ce` and runs the program in `/usr/libexec/brogue-ce`. Keep
that program's name: SDL makes the window's app id from it.

The makefile has no install rule, so `build.sh` installs each file. Check the list on a bump.
