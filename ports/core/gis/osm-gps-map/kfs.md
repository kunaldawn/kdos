## About

osm-gps-map is a map widget for GTK 3 programs. It draws a slippy map, one you can drag and zoom,
from OpenStreetMap and other tile servers. It caches the tiles on disk, and overlays tracks,
images, polygons and markers. Tiles are fetched through [libsoup3](#port-libsoup3).

The port also builds a GObject introspection typelib, `OsmGpsMap-1.0`. A typelib is a compiled
description of a library's interface that lets other languages call it. It is how
[gramps](#port-gramps)'s Geography views reach the widget from Python.

## Flags

- `--enable-introspection=yes` — Builds the typelib and fails configure when
  [gobject-introspection](#port-gobject-introspection) is missing. Upstream builds the typelib
  only when it is found.
- `--disable-gtk-doc` — Builds no API reference. The port installs no developer documentation.

## Notes

The `test` line at the end stops the build if the typelib is missing. Without the typelib Gramps
would show its "OsmGpsMap module not loaded" warning on every start.
