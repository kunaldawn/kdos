## About
glib-introspection is the description of GLib's own libraries through which Python, JavaScript and others
call them. Every port that writes such data for a GLib-based library depends on it. It builds
[glib](#port-glib)'s source a second time.

## Flags
- `-D introspection=enabled`, `-D man-pages=disabled` — The only switches that differ from glib's.

## Notes
- **Keep `version` and every other switch equal to glib's**, or the data describes another library than
  the one installed.
- **Package only the `.gir` and `.typelib` files.** They are copied out of `stage/`; anything more would
  be owned by two packages.
