## About
[aalib]{.idx} draws pictures as text characters, in a terminal or on the console.
[kdos-bb](#port-kdos-bb) draws with it, and aview, gimp and gphoto2 link it.

## Flags
- `-Wno-implicit-function-declaration` — With the five after it, accepts pre-standard C. Without
  them configure's first test fails: "C compiler cannot create executables".
- `ac_cv_lib_gpm_Gpm_Repeat=no` — gpm is not a port. `--with-gpm-mouse=no` would add `-lgpm`.
- `CC="$CC $LDFLAGS"` — Get the linker flags into every link.
- `--with-slang-driver=no` — With [slang](#port-slang) found, the curses driver is turned off.
- `--with-x11-driver=no` — Build no X11 driver.

## Patches
- `config-no-rpath.patch` — Takes the run path out of what `aalib-config --libs` prints.
- `curses-kbd-debug-print.patch` — Stops a debug word landing on the prompt at exit.
- `linuxkbd-bounds.patch` — Fixes an array bound and a cut pointer in the console keyboard driver.
- `ltconfig-musl.patch` — Lets the old libtool build a shared library on musl.
- `m4-quote.patch` — Quotes a macro name, for `aclocal`.
- `ncurses-opaque-window.patch` — Reads the screen size through functions; ncurses hides the fields.

## Notes
Keep the `readelf` check: if configure misses ncurses, the library has no curses driver and still
builds.

[kdos-bb](#port-kdos-bb) needs `curses-resize.patch` to follow a terminal's new size.
