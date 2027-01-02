## About
GLib is the base library of GTK, GNOME and much of the freedesktop software: data structures, the main
loop, the object system, and files, D-Bus and settings. It also installs build tools such as
`glib-compile-resources`.

## Flags
- `-D introspection=disabled` — [gobject-introspection](#port-gobject-introspection) needs GLib first, so
  [glib-introspection](#port-glib-introspection) builds the same source again for this data.
- `-D wrap_mode=nodownload` — A missing library stops the build and is not downloaded.
- `-D libelf=enabled` — Lets `gresource` read the resources inside a program.
- `-D glib_debug=disabled` — Upstream advises this for a release.
- `-D documentation=false` — gi-docgen is not a port.

## Notes
- **Change a switch in both ports.** glib-introspection differs only in `introspection` and `man-pages`.
  Otherwise its data describes another library than the one installed.
- **Bump both together.** `group = glib` makes the version checker offer them as one; see
  [A second build of the same source](../../../../docs/kdos/05-developer/writing-ports.md#a-second-build-of-the-same-source).
