## About
Three of the classic BSD games for the terminal: `adventure`, `tetris-bsd` and `worm`.

## Flags
- `bsd_games_cfg_build_dirs` — the games to build. `hangman` is out because it needs a word list, which
  no port installs.
- `bsd_games_cfg_other_cflags` — with `_ldflags`, carries the tree's flags; the makefiles ignore the
  environment.
- `bsd_games_cfg_do_chown` — `n`, because the games are not setgid.

## Patches
- `adventure-linkdata-bounds.patch` — stops a loop that reads and writes one element past three arrays.

## Notes
`configure` asks its questions on a terminal. `build.sh` answers all of them in `config.params`. A new
version may ask a new one.

Keep [libbsd](#port-libbsd) in `depends`, although nothing links it. The source includes
`<sys/cdefs.h>`, which musl does not have and libbsd installs.

tetris keeps the scores in the player's own directory, so `build.sh` removes `/var/games`. A shared score
file needs a setgid program or a file that everyone can write, and KDOS ships neither.
