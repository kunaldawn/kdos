## About

libpng is the reference library for reading and writing [PNG]{.idx} images. It is the most
depended-on image library in the tree: freetype, cairo, harfbuzz, gdk-pixbuf, both Qt versions,
KDOS's identity generator `kdos-theme` and most of the graphical applications link it.

It also installs:

- `pngfix`, which checks and repairs PNG files;
- `png-fix-itxt`, which corrects the length field of the uncompressed `iTXt` chunks libpng 1.6.0
  and 1.6.1 wrote wrong;
- the `libpng-config` script.

## Flags

- `LIBS=-lpthread` — Add `-lpthread`, a request for the threads library, to every link configure
  tests and the build makes. [musl](../../../../docs/kdos/06-reference/glossary.md#musl) keeps its
  threads in libc, and its `libpthread.a` is an empty archive, so on this tree the flag links
  nothing and adds no dependency.

## Notes

The recipe keeps upstream's default of building the static archive as well, so `libpng16.a` (and the
`libpng.a` link to it) are installed beside the shared library.
