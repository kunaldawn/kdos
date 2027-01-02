## About
GNU readline is the line editor of [bash](#port-bash), [python3](#port-python3) and most shells,
calculators and debuggers in the tree. It is built in `20_selfhost` because [gawk](#port-gawk) links
it.

## Flags
- `--with-shared-termcap-library` — Records `libncursesw.so.6` in the library, so that a program need not link
  ncurses itself.
- `--disable-install-examples` — Installs no example sources.
- `bash_cv_termcap_lib=libncursesw` — Names the library that holds `tgetent`. configure would pick
  `libcurses.so`, a link, and write that name into `readline.pc`.
- `SHLIB_XLDFLAGS` — Keeps the soname part of readline's own value and drops its `-rpath`.

## Notes
- **Upstream's fixes are separate files**, `readline<ver>-NNN`. Each is a `source =` with its own
  `sha256 =`, and the loop applies them with `-p0`. A release at a new patch level needs its new files.
- **The last line of `build.sh` is a check.** It fails the build when `libreadline.so` carries an
  `RPATH` or `RUNPATH`.
