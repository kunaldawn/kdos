## About

Snowball is a small language for writing stemmers, the algorithms that reduce a word to its stem
("connected", "connecting" and "connection" to "connect") so that a search matches every form of a
word. The port installs the `snowball` compiler, `stemwords`, which stems the words given on its
input, and `libstemmer`, the C library of the stemmers for every language the project ships.
[appstream](#port-appstream) uses it to stem the words of its search index, and
[calibre](#port-calibre) builds against it as well.

## Flags

- `CFLAGS="$CFLAGS -fPIC"` — Compile with the tree's flags and position-independent code. The
  makefile assigns `CFLAGS` itself, which hides the ones in the environment; given on the `make`
  command line they reach every object, and `-fPIC` is what each object needs to go into the
  shared library.

