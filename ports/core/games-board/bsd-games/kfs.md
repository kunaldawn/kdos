## About

bsd-games is the Linux packaging of the classic BSD games. KDOS builds three of the collection:
`adventure`, the original Colossal Cave Adventure; `tetris-bsd`; and `worm`. All three are
terminal programs, and the recipe writes a desktop entry for each, so that each game appears in
the application menu.

The package's `configure` is not made by autoconf, the GNU tool that generates a `configure`
script for a package. It is a hand-written interactive script. It asks its questions on a terminal
and writes the answers to `config.params`. When a `config.params` already exists, the script reads
it first, and `bsd_games_cfg_non_interactive=y` makes it take every answer from there without
asking. `build.sh` therefore writes the whole of `config.params` and then runs `./configure` with
no arguments. The flags below are the answers in that file.

## Flags

- `bsd_games_cfg_build_dirs` — The games to build: `adventure tetris worm`, and none of the
  others in the collection. `hangman` is left out because it opens `/usr/share/dict/words` at
  start and exits through `err(1)`, the C call that prints an error and ends the program, when it
  cannot. No port installs a word list.
- `bsd_games_cfg_other_cflags`, `bsd_games_cfg_other_ldflags` — Carry the tree's `CFLAGS` and
  `LDFLAGS`, the compiler and linker options KDOS builds every package with, into the build.
  `Makeconfig` assigns `CFLAGS := $(OPTIMIZE) $(WARNING) @other_cflags@` and
  `LDFLAGS := @other_ldflags@` with `:=`, which discards whatever the environment exported. The
  tree's flags therefore reach the compiler only through these two answers. Among them are the
  prefix maps and build ID that keep a package the same bytes on every build.
  `bsd_games_cfg_optimize_flags` and `bsd_games_cfg_warning_flags` are left empty, so that
  `configure`'s own defaults (`-g -O2` and a list of `-W` warnings) are not added before them.
- `bsd_games_cfg_install_prefix` — Install under `$PKG`, the package's staging root, instead of
  the running system. kpkg makes the package from what it finds there.
- `bsd_games_cfg_do_chown` — `n`: do not change the owner or group of what is installed. The
  install runs into `$PKG`, and the games are not installed setgid. A setgid program runs with
  the rights of the group that owns its file.
- `bsd_games_cfg_vardata_perms` — `0644` for the files under `/var/games`, which is the tetris
  score file `make install` writes. `build.sh` then removes `/var/games`, and with it the only
  file the package would install there: `tetris-user-scorefile.patch` keeps each player's scores
  in their own `$XDG_DATA_HOME/tetris-bsd.scores` (`~/.local/share/tetris-bsd.scores`). Upstream's
  `SECURITY` file gives two ways for a game to update a system-wide score file, a setgid binary or
  a world-writable file, and KDOS ships neither: no setgid program, and no world-writable file
  that every player's tetris reads. The high-score table therefore lists the player's own games.
- `bsd_games_cfg_tetris_scorefile` — `/var/games/tetris-bsd.scores`, the path tetris falls back to
  only when it has neither `XDG_DATA_HOME` nor `HOME`. Nothing installs a file there, so such a
  process saves no score.
- `bsd_games_cfg_ncurses_lib` — Link the games against `-lncurses`, the [ncurses](#port-ncurses)
  port's library.
- `bsd_games_cfg_gzip_manpages` — `n`: install the manual pages uncompressed.

## Patches

- `adventure-linkdata-bounds.patch` — In `adventure/init.c`, upstream's loop in `linkdata()` runs `for (i = 1; i <= LOCSIZ; i++)` over `ltext`, `travel` and `cond`, which are arrays of `LOCSIZ` elements. Its last pass therefore reads `ltext` and `travel` one element past their end and can write `cond` one past its end. The patch stops the loop at `i < LOCSIZ`.

## Notes

[libbsd](#port-libbsd) is in `depends` although nothing links it. The reason is a header file.
Every source file includes bsd-games' own `include/sys/cdefs.h`. That file is a wrapper that does
`#include_next <sys/cdefs.h>`, which asks the compiler for the next header of the same name, so a
system header of that name has to exist. musl, the C library KDOS uses, installs none. On KDOS it
is the copy the libbsd port installs into `/usr/include/sys`.
