## About
[ANTLR 2]{.idx} turns a grammar into the code that parses it. Later releases cannot read its grammars,
and [NCO](#port-nco) has one. The port installs the `antlr` tool, in Java, and the C++ library that a
generated parser links.

## Flags
- `--disable-python` — Its module is Python 2 code.
- `--disable-csharp` — There is no C# compiler in the tree.
- `prefix=$PKG/usr`, `libdir=$PKG/usr/lib` — For `make install` only, because the makefiles ignore `DESTDIR`.

## Patches
- `gcc-headers.patch` — Adds `<cstdio>` and `<cstring>` to a header that uses both.
- `reproducible-timestamp.patch` — Takes the version's build date from `SOURCE_DATE_EPOCH`.

## Notes
- **The jar is packed again** in a fixed order with fixed dates, or each build's package differs.
- **Keep `/usr/lib/antlr.jar`.** The `antlr` script reads it; the copy in `/usr/share` goes.
