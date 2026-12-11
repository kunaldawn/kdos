## About

[Neverball]{.idx} is a 3D game in which you tilt the floor to roll a ball through an obstacle
course, collecting coins against the clock. Neverputt, a hot-seat minigolf game for up to four
players, is built from the same source on the same engine. Hot-seat means the players take turns
at one computer. A third program, `mapc`, compiles the levels of both. The two games draw with
OpenGL through SDL2.

## Flags

- `-fcommon` — appended to the build's `CFLAGS`: let a global variable that is defined in more
  than one object file link as one common symbol. A header in the source defines a global without
  `extern`, so every file including it defines the variable again. GCC's default, `-fno-common`,
  makes that a multiple-definition error at link time. The makefile sets `CFLAGS := -O2` itself,
  so the build's own flags reach the compiler only by being passed on the `make` line.
- `SDL_CPPFLAGS` — with `SDL_LIBS`, `PNG_CPPFLAGS` and `PNG_LIBS`: the compiler and linker options
  for SDL2 and libpng. The makefile asks `sdl2-config` and `libpng-config` for these, and the
  tree's SDL2 is [sdl2-compat](#port-sdl2-compat), which installs no `sdl2-config`. All four are
  answered from `pkg-config` instead.
- `OGL_LIBS=-lOpenGL` — link `libOpenGL`, the vendor-neutral OpenGL library from
  [libglvnd](#port-libglvnd), rather than the makefile's `-lGL`, which pulls in GLX as well. GLX
  is the layer that connects OpenGL to an X11 window. The context comes from SDL, through EGL on
  Wayland, so GLX is not needed.
- `ENABLE_NLS=0` — build without gettext, the library programs use to show translated messages.
  The games are English only and the `locales` target has nothing to do.
- `DATADIR=/usr/share/neverball` — compile in where the games find their data. The makefile's
  default is `./data`, the source tree, which only works for a game run from where it was built.

## Notes

Only the programs and the compiled levels are built. `build.sh` runs
`make neverball neverputt mapc`, then `make sols`, which runs `mapc` over every `.map` level
source in `data/` and writes the compiled `.sol` beside it. `build.sh` then copies `data/` whole
and deletes the `.map` files, which nothing reads once the levels are compiled.

`mapc` is installed as `neverball-mapc`, with its manual page renamed to match.

The makefile's `desktops` target, which translates upstream's desktop entries, is not run.
`build.sh` writes both entries itself. A desktop entry is the file that lists a program in the
application menu. Each window's Wayland app id, the name it reports to the compositor, is SDL's
default: the executable's name. That is what `StartupWMClass` names in each entry, so the desktop
can tell which window belongs to it.
