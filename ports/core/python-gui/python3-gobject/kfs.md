## About

PyGObject lets Python use GLib, GTK, GStreamer and every other library that has introspection data,
through `gi.repository`.

## Flags

- `-Dpycairo=enabled` — GTK drawing callbacks in Python need it; `auto` leaves it out without a word.
- `--wrap-mode=nofallback` — a missing dependency stops the build, where a wrap would be built in its place.

## Notes

The build still uses one subproject, `pythoncapi-compat`, from the copy in the release archive.
