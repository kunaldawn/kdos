## About
NetHack is the classic roguelike for the terminal, with its tty and curses interfaces. Each player has
their own saves and scores in `~/.local/share/nethack`. Nothing is setgid.

## Flags
- `-D_GNU_SOURCE` — one curses file includes a system header before NetHack sets this, and does not
  compile without it.
- `-D_XOPEN_SOURCE_EXTENDED` — makes ncurses declare `cchar_t`, which the curses code uses; the build
  fails without it.
- `-DDLB` — packs the data files into one archive, `nhdat`.
- `-DZLIB_COMP` — compresses saves with zlib and not with an external program.
- `-DSYSCF_FILE` — must be an absolute path, because the game runs in the player's directory.
- `-DNOCRASHREPORT` — the crash reporter opens a browser.
- `-DSELF_RECOVER` — lets the game itself offer to recover an interrupted one.
- `-DLUA_USE_POSIX` — goes in `SYSCFLAGS` with the tree's flags, because Lua's build reads nothing else.

## Notes
There is no `configure`. The hints file that `build.sh` writes is the whole configuration. `LIBS` must be
in its `#-POST` part, because the makefile empties it after `#-PRE`.

Build `hacklib.a` first and alone. Two makefiles build it, and in parallel they leave a broken archive.

Do not run `make all`. It builds the Guidebook, which needs `nroff`, `tbl` and `col`.

The release has no Lua, so the recipe has it as a second source. `LUA_VERSION` must match.

`/usr/bin/nethack` is a script. It creates `save/`, `perm`, `logfile` and `xlogfile`, which the game
opens and does not create, and links the data files. Without `sysconf` the game does not start.
