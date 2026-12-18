## About

Tux Paint is a drawing program for children. It offers brushes, stamps, shapes, lines, text and
the "magic" tools, which are effects shipped as plugins under `/usr/lib/tuxpaint/plugins`.

It is an SDL 2 program, drawn here by [sdl2-compat](#port-sdl2-compat) on SDL 3. It has its own
large-button interface and uses no toolkit.

## Flags

A build normally receives the tree's compiler flags in `CFLAGS` and its linker flags in
`LDFLAGS`. This makefile assigns `CFLAGS` and `LDFLAGS` itself and never reads them from the
environment. It does read `CPPFLAGS`, at the head of its own `CFLAGS`. So `build.sh` hands the
tree's compile flags over in `CPPFLAGS`, and passes everything else on the `make` command line,
in `_make`.

- `-D_POSIX_PRIORITY_SCHEDULING` — Defines the macro that keeps `sched_yield()` working. The font
  loader in `src/fonts.c` runs in a forked child, a second copy of the program, and that child
  calls `sched_yield()` to let the parent run. With this macro undefined the file defines
  `sched_yield()` away to nothing. glibc's headers define the macro; musl's do not.
- `-DHAVE_STRCASESTR` — Tells `src/tuxpaint.c` that the C library has `strcasestr`. Without it,
  the file defines its own copy whenever `__USE_GNU`, a glibc-internal macro, is undefined, as it
  always is under musl.
- `-Wno-implicit-function-declaration` — Lets a call to a function with no declaration in scope
  compile silently instead of failing with the error GCC makes of it.
- `LDFLAGS="$LDFLAGS"` — Gives the link step the tree's flags. The makefile's own `LDFLAGS` on
  Linux is empty, so this replaces nothing.
- `OPTFLAGS='$(FASTMATH)'` — Replaces the makefile's `-O2 -g $(FASTMATH)` for the program with
  `-ffast-math` alone. The optimisation level comes from the tree's flags in `CPPFLAGS`. Leaving
  out `-g` means the program ships no DWARF, the format debugging information is stored in.
- `MAGIC_CFLAGS` — Replaces the makefile's flags for the magic plugins, which are
  `-g3 -O2 $(FASTMATH)` and warnings. The replacement is the tree's `CFLAGS` plus `$(FASTMATH)`,
  `-fno-common`, the SDL include flags and `-Isrc/`. The plugins are then built with the tree's
  hardening and without DWARF.
- `PACKAGE_ONLY=yes` — Installs the desktop entries and hicolor icons into `DESTDIR`, the
  directory the package is assembled in, instead of registering them with xdg-utils on the build
  machine.
- `COMPLETIONDIR=$PKG/usr/share/bash-completion/completions` — Installs the bash completion where
  bash-completion looks for it, instead of upstream's `/etc/bash_completion.d`. `build.sh` then
  renames the file to `tuxpaint`, the command it completes, because that is the name
  bash-completion loads it by.

## Notes

**One job at a time.** The makefile is not safe in parallel, so both `make` runs pass `-j1`.

**English documentation only.** `build.sh` keeps only the English documentation and manual pages.
It removes:

- every directory under `/usr/share/doc/tuxpaint-<version>` other than `en` and `html`;
- every directory under `/usr/share/man` other than the `man<section>` ones;
- `maketuxfont.py`, a Python helper that upstream installs with the zh_TW font documents.

**The desktop entries and the window's name.** A desktop entry is the `.desktop` file that
describes a program to the application menu. `build.sh` replaces upstream's entries with two of
its own, and `app-id.patch` changes the name the window carries so that the two match.

Tux Paint names its window by setting SDL's `SDL_VIDEO_X11_WMCLASS` with `putenv()` in `setup()`,
and SDL takes the Wayland app id from it as well. Upstream's value is `TuxPaint.TuxPaint`, which
names no desktop entry. KWin finds a window's icon only by a file named after its app id, so with
upstream's value the window shows the generic icon. `app-id.patch` sets `tuxpaint` instead, the
name of the entry and of the AppStream launchable. Both entries carry `StartupWMClass=tuxpaint`.
The patch is to be offered upstream.
