## About

[LibreCAD]{.idx} is a Qt 5 program for 2D drafting. It saves DXF and imports DWG. The port also
installs `ttf2lff`, which converts a TrueType face to its font format.

## Patches

- `no-execinfo.patch` — Includes `<execinfo.h>` only where it exists; musl has none, so a crash report has no stack.

## Notes

Upstream installs the plugins in `bin/resources` and the fonts, patterns and part library nowhere.
`build.sh` puts them in `/usr/lib/librecad/plugins` and `/usr/share/librecad`, which LibreCAD
searches relative to its executable. In any other place it starts without them. The manual page,
icon and metainfo file are installed by hand as well.
