## About
libpng is the library for [PNG]{.idx} images. freetype, cairo, gdk-pixbuf, Qt and most graphical
programs link it. It also installs `pngfix`, which repairs PNG files.

## Flags
- `LIBS=-lpthread` — Ask for the threads library by name. On musl it is empty, so this links
  nothing.
