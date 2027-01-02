## About
Snowball makes stemmers, which reduce a word to its stem so that a search finds every form of it.
[appstream](#port-appstream) and [calibre](#port-calibre) link `libstemmer`.

## Flags
- `CFLAGS="$CFLAGS -fPIC"` — the makefile sets its own `CFLAGS`, and the shared library needs `-fPIC`.
