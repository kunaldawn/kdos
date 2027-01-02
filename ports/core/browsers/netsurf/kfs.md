## About

NetSurf is a small web browser for slow machines, with its own layout engine and a GTK 3 window. Its
parsers and decoders are ports of their own, among them [libhubbub](#port-libhubbub),
[libcss](#port-libcss), [libdom](#port-libdom) and [libsvgtiny](#port-libsvgtiny).

## Flags

- `-fcommon` — Merges the globals NetSurf defines in several files, which is a link error otherwise.
- `-I$SRC_ROOT/shim` — The source includes `<libutf8proc/utf8proc.h>`; [utf8proc](#port-utf8proc)
  installs `utf8proc.h`.
- `NETSURF_USE_CURL=YES` — With its like, stops the build when a library is missing; most default to
  `AUTO`, which drops the feature.
- `NETSURF_USE_ROSPRITE=NO` — librosprite is not a port.
- `GTK_TRANSLATIONS_HTML=en` — Installs the English pages only; kpkg's prune does not know these
  files.

## Notes

- The `-src` tarball is the browser alone. Each NetSurf library must be built first, from its own
  port.
- `make install` installs no manual page, icon or desktop entry, so `build.sh` does. The icon is
  padded to a square first, or the scaled one is distorted.
