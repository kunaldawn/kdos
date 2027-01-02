## About

[Neverball]{.idx} is a 3D game in which you tilt the floor to roll a ball through an obstacle course.
Neverputt, a minigolf game for up to four players at one computer, is built from the same source.

## Flags

- `-fcommon` — a header defines a variable without `extern`, and GCC's default makes the second
  definition a link error.
- `SDL_CPPFLAGS`, `SDL_LIBS` — answered from `pkg-config`, because
  [sdl2-compat](#port-sdl2-compat) has no `sdl2-config`.
- `OGL_LIBS=-lOpenGL` — link [libglvnd](#port-libglvnd)'s `libOpenGL` without GLX, which the games do
  not use.
- `ENABLE_NLS=0` — build without translations.
- `DATADIR=/usr/share/neverball` — where the games find their data; the default is the source tree.

## Notes

The makefile sets `CFLAGS` itself, so the tree's flags reach the compiler only on the `make` line.

`make sols` compiles every level with `mapc`, and `build.sh` then deletes the `.map` sources. The
tool is installed as `neverball-mapc`.
