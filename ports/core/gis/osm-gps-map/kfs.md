## About

osm-gps-map is a GTK 3 map widget that shows OpenStreetMap tiles. [gramps](#port-gramps) uses it
from Python, through the typelib.

## Flags

- `--enable-introspection=yes` — Stops without [gobject-introspection](#port-gobject-introspection).
  Upstream would drop the typelib, and Gramps would warn at every start.
