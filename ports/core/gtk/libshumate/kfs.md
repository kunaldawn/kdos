## About
libshumate is a map for GTK 4 programs: a widget you can drag and zoom, drawn from map tiles it
downloads or reads from a file. It draws both picture tiles and vector tiles.
[Fractal](#port-fractal) shows a location somebody shares in a chat on it.

## Flags
- `-Dgtk_doc=false` — Builds no HTML reference, which would need gi-docgen.
- `-Dsysprof=disabled` — Leaves out timing marks for the Sysprof profiler, which is not a port.
- `-Ddemos=false` — Installs no demonstration program.

## Notes
The map widget downloads tiles from the server its program names. libshumate itself names
OpenStreetMap's.
