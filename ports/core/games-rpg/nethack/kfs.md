## About

NetHack is the roguelike: a descent through the Dungeons of Doom drawn in characters, played in a
terminal. A roguelike is a game in which you explore a randomly generated dungeon and a dead
character stays dead. KDOS builds its tty and curses interfaces.

KDOS installs the game so that every player has a playground of their own, under
`${XDG_DATA_HOME:-~/.local/share}/nethack`. The playground is the directory where the game keeps
its saves and scores. There is no setgid binary, which is a program that runs with the rights of
the group that owns its file, and no score file shared between players.

NetHack has no `configure`. Instead `sys/unix/setup.sh` splices a hints file into each generated
`Makefile`. The hints file that `build.sh` writes to `sys/unix/hints/kdos` is therefore the
port's whole configuration. The segment a line sits in matters. Assignments in the `#-PRE`
segment land before the stock Makefile body, and they lose to anything the body assigns.
`util/Makefile`'s body sets `LIBS` empty, which is why `LIBS` is set in the `#-POST` segment
instead.

## Flags

- `-D_GNU_SOURCE` — Asks the C library for its GNU extensions in every file. `config1.h` defines
  `_GNU_SOURCE` itself and needs it to come before any system header. But
  `win/curses/cursmain.c` includes `curses.h` on the line above `hack.h`, so that file would
  configure the C library without it and then call `mempcpy()` through a fortifying `<string.h>`.
  Set on the command line, it is in force before the first include of every file.
- `-DDLB` — Packs most of the game's data files into one archive, `nhdat`, read through NetHack's
  data librarian, instead of installing them as separate files.
- `-DZLIB_COMP` — Compresses save and bones files in-process with [zlib](#port-zlib) rather than
  by running an external `compress` program. It is why `LIBS = -lz` is in the hints.
- `-DHACKDIR` — Sets the compiled-in directory of the read-only game data, `/usr/share/nethack`.
- `-DSYSCF`, `-DSYSCF_FILE` — Make the game read a system-wide configuration file, and name it
  `/etc/nethack/sysconf`. `config.h` turns `SYSCF` on in any case, and a build with it refuses to
  start when it cannot read the file, so the recipe installs one. The path is absolute because
  the game runs in the player's playground, where a relative name would not find it.
- `-DTIMED_DELAY` — Pauses for display effects with a timer, `usleep()`, rather than with extra
  screen output, whose delay varies with the terminal.
- `-DDUMPLOG` — Writes an end-of-game dump of the character. The shipped `sysconf` names the file
  `dumplog.%n.%d.txt`, a relative name, so the dump lands in the player's own playground.
- `-DCURSES_GRAPHICS` — Builds the curses interface beside the tty one.
- `-DCURSES_UNICODE`, `-D_XOPEN_SOURCE_EXTENDED` — Draw the curses interface through ncurses's
  wide-character API, the one that can show characters outside plain ASCII. The curses sources
  use the type `cchar_t` whenever the header defines `NCURSES_WIDECHAR`. The ncurses header
  defines it to 0 unless X/Open's extended interface is asked for, which leaves the type
  undeclared and the build failing. `_XOPEN_SOURCE_EXTENDED` exposes it, and `CURSES_UNICODE` is
  upstream's switch for drawing through it. Both go with the `-lncursesw` in `WINLIB`.
- `-DCONFIG_ERROR_SECURE=FALSE` — Reports every error in a configuration file, with line numbers
  and context. The default, `TRUE`, shows only the first error when `NETHACKOPTIONS` points the
  game at a file.
- `-DNOCRASHREPORT` — Builds no crash reporter. On Linux `config.h` otherwise compiles one in.
  On a panic, that reporter runs `/usr/bin/xdg-open` to open a browser on the bug-report page
  `sysconf` names in `CRASHREPORTURL`. With the reporter compiled in, `config.h` also turns on
  `NOSTATICFN`, which drops `static` from the game's internal functions. The shipped `sysconf`
  names no such page, so the reporter would never open one.
- `-DSELF_RECOVER` — Lets the game itself offer to recover an interrupted game when it finds that
  character's lock and level files. Without it the player is told only to destroy the old game
  or quit, and `nethack-recover` is the one way back.
- `-DLUA_USE_POSIX` — Builds the bundled Lua with its POSIX facilities. It is set in `SYSCFLAGS`,
  which is what Lua's own build reads. That build never sees `CFLAGS`, so the tree's flags are
  repeated there.
- `LUA_VERSION` — Passed to both `make` lines, so that the directory the Makefiles look under,
  `lib/lua-<version>`, and the Lua release the recipe pins are the same version.
- `WINLIB` — The libraries the interfaces link, here `-lncursesw` alone. The
  [ncurses](#port-ncurses) port is built wide-character and without `--with-termlib`, so there is
  no `libtinfo` to link, and its `libncurses.so` is only a link to `libncursesw.so`.
- `CHOWN`, `CHGRP` — Set to `true`, a command that does nothing, so the install changes no owner
  or group. The game runs as the player, and every file it writes belongs to the player.

## Notes

The game is linked against a static Lua built from `lib/lua-<version>/src`. The release archive
does not carry that tree (upstream's `make fetch-lua` downloads it). So the recipe's second
source is that Lua release, and `build.sh` copies it into `lib/` before the build.

`hacklib.a` is built first, on its own. Both `src/Makefile` and `util/Makefile` build it, the
second by running another `make hacklib.a` in `src/`. Under a parallel make the two runs of `ar`,
the tool that writes the archive, can meet and leave an archive with no index, which fails the
link of `makedefs`.

`make install` then builds Lua, the game, `recover`, the data files and the DLB archive.
`make all` is not run because it also builds the Guidebook, which needs `nroff`, `tbl` and `col`.

**The playground is per player.** NetHack keeps saves, bones, level files, locks and the score
file in its working directory, the directory a program is started in. The alternative,
`VAR_PLAYGROUND`, is a compile-time string that no runtime value can reach. So the one way to
give each player their own playground is to give each player a working directory: `unixmain.c`
reads `$NETHACKDIR` and changes into it before it opens a file.

`/usr/bin/nethack` is a wrapper script that does this. In order, it:

- sets `NETHACKDIR`;
- creates `save/`, because the game does not, and a missing one is a save error mid-game;
- creates the empty `perm`, `logfile` and `xlogfile`, which the game locks but opens without
  `O_CREAT`, the flag that would create a missing file;
- links `nhdat`, `license` and `symbols` from `/usr/share/nethack`;
- runs the real binary from `/usr/libexec/nethack`.

`nethack-recover` runs `recover` from the same directory.

For the same reason the binaries move out of `HACKDIR` into `/usr/libexec/nethack`. The score
file, logs, lock and empty `save/` that `make install` seeds there are deleted. They are
per-player state, and shipped in a read-only directory they would be files nobody may write.

The shipped `sysconf` sets `WIZARDS=*` and `EXPLORERS=*`, which opens debug and explore mode to
every player. With no shared playground and no privileged binary, such a game can only rewrite
files its player already owns.
