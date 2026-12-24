## About

GNU readline is the line editor that interactive programs link to give their prompt Emacs- and
vi-style editing, history and completion. `libhistory`, its history half, comes with it. On KDOS
it is the line editing of [bash](#port-bash), of [gawk](#port-gawk)'s debugger, and of the many
other shells, calculators and debuggers in the tree that name it.

readline builds in `20_selfhost` because gawk links it. `30_foundation` names it again, and
[python3](#port-python3), one of the build tools that phase installs first, depends on it, so a
changed recipe is rebuilt there ahead of python3.

The port builds upstream's release with its official patch series applied. The series is a set of
numbered files (`readline<ver>-NNN`) that upstream publishes for each release. Each is a
`source =` of the recipe with its own `sha256 =`, so the archive and every patch are verified
before anything is unpacked (see
[Patches](../../../../docs/kdos/05-developer/writing-ports.md#patches)). The `for` loop at the top
of `build.sh` applies them in order with `-p0`, because they are diffs taken from the top of the
release tree.

## Flags

- `--with-curses` — Prefer a curses library to a termcap one for the terminal functions (`tgetent`,
  `tputs` and the rest), which look up and use what a terminal can do. configure consults the
  preference only when its search ends at a `termcap` library or at readline's bundled termcap.
  With `bash_cv_termcap_lib` given below, it never searches, so the switch changes nothing in this
  build.
- `--with-shared-termcap-library` — Link `libreadline.so` itself against that library. The shared
  library then records that it needs `libncursesw.so.6`, and a program linking readline does not
  have to name ncurses as well. readline's default leaves that to each program.
- `--disable-install-examples` — Do not copy the C sources of readline's example programs
  (`examples/*.c`) into `/usr/share/readline`.
- `bash_cv_termcap_lib=libncursesw` — Answer, in advance, configure's question of which library
  holds `tgetent`. Left to search, configure tries libc, `termcap`, `tinfo` and `curses` before
  `ncursesw`, and finds it in `libcurses.so`, the compatibility link the [ncurses](#port-ncurses)
  port installs. The link line would then name `-lcurses` and the `Requires.private:` of
  `readline.pc` would name `ncurses`, both aliases. With the answer they name `ncursesw`, the
  library itself.
- `SHLIB_XLDFLAGS` — The linker flags readline's makefiles add when they link the shared
  libraries. readline's default for Linux is `-Wl,-rpath,$(libdir) -Wl,-soname,…`. The first part
  writes a run-time search path for libraries into the file; the second writes the soname, the
  name programs record for the library. The recipe passes the soname part alone, on both `make`
  lines, so `libreadline.so` and `libhistory.so` carry no run-time search path. A plain `/usr/lib`
  `RPATH` is one of the findings the
  [package lint](../../../../docs/kdos/05-developer/writing-ports.md#what-the-package-lint-refuses)
  warns on, and it names a directory the loader searches anyway.

## Notes

The last line of `build.sh` is a check, not a build step. It reads the dynamic section of the
installed `libreadline.so`, the part of the file that lists what the loader needs to know, and
fails the build if it carries an `RPATH` or `RUNPATH`. A change that lets readline's default
`-rpath` through stops the build there, so the package is never made with it.
