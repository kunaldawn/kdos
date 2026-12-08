## About

Moon-buggy is a game for the terminal, drawn with curses, the library programs use to draw
text-mode screens. A buggy drives across the moon, and you jump its craters and shoot the meteors
in its way. It runs in any terminal; the desktop entry the recipe writes opens it in one.

## Notes

`hangup-restore.patch` keeps the game from crashing when its terminal goes away, as it does when
the terminal window is closed with the game running. The crash comes from a loop of three
functions:

- `fatal()` calls `prepare_for_exit()`.
- `prepare_for_exit()` calls `term_restore()`.
- Upstream's `term_restore()` calls `fatal()` when `tcgetattr()`, the call that reads the
  terminal's settings, fails.

On a terminal that has hung up every `tcgetattr()` fails, so those calls recurse until the stack
runs out and the game dies of `SIGSEGV`, the signal for an invalid memory access. The patched
`term_restore()` clears each flag before it acts on it and ignores the result. The game then exits
with `Fatal error: Cannot read keyboard input` and status 1, or dies of the `SIGHUP` it was sent,
whichever it reaches first. `SIGHUP` is the signal a program receives when its terminal closes.

`build.sh` installs through `install-exec install-data-local install-man install-info-am` rather
than `make install`, which also runs upstream's `install-data-hook`. That hook runs the
just-installed binary with `-c` to create the shared score file. The binary writes to the
directory compiled into it, `/var/lib/moon-buggy`, which `DESTDIR` does not reach. (`DESTDIR` is
the staging directory that `make` installs into when a package is being built.) The file would
therefore be written on the build machine, or as the builder's own `~/.mbscore` where that
directory is missing, and never into the package.

Without the hook the package ships the empty `/var/lib/moon-buggy` alone, which a user cannot
write to, so the game keeps each user's high scores in `~/.mbscore`.
