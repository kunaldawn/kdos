## Notes

`configure`, the script that checks the system before the build, treats PCRE2 and readline as
optional and builds a reduced tig without them. Searches fall back to the C library's POSIX
regular expressions, and the prompt loses line editing and history. Wide-character ncurses is
optional too unless asked for. Without it configure only warns that UTF-8 will be drawn wrongly.

The recipe guards against all three. `--with-ncursesw` makes configure stop when wide-character
ncurses is missing. `build.sh` reads `config.h` after `configure` and stops when
`HAVE_PCRE2`, `HAVE_READLINE` or `HAVE_NCURSESW` is not defined. A dependency that goes missing
therefore fails the build instead of producing the reduced program.

`make install` installs only the program and `/etc/tigrc`. The release archive carries the manual
pages already built, `doc/tig.1`, `doc/tigrc.5` and `doc/tigmanual.7`. `build.sh` installs them
as they are, so the build runs neither asciidoc nor xmlto.

The desktop entry is KDOS's own, with `Terminal=true` and `NoDisplay=true`, which keeps it out of
the menu. tig browses the repository of the directory it starts in. An entry started from Start
starts in the home directory, where tig finds no repository and exits at once. You run tig from a
prompt inside a repository.
