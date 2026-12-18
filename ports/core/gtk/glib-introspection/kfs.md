## About

glib-introspection is the introspection data for GLib's own libraries. Introspection data
describes a C library in a form that other programming languages can read. It comes as two kinds of
file: a GIR file, which is an XML description of the library's functions and types, and a typelib,
which is the same description compiled into a binary file that a language binding loads.

The port installs the GIR files and typelibs `GLib-2.0`, `GLibUnix-2.0`, `GObject-2.0`,
`GModule-2.0`, `Gio-2.0`, `GioUnix-2.0` and `GIRepository-3.0`, under `/usr/share/gir-1.0` and
`/usr/lib/girepository-1.0`.

It is the second build of [glib](#port-glib)'s tarball. glib is built with introspection off,
because [gobject-introspection](#port-gobject-introspection), which generates the data, needs glib
to be installed first. This port builds the same source again once both are installed.

A port that generates introspection data for a GLib-based library names this port in `depends`,
because the GIR it writes includes GLib's, GObject's or Gio's.

The arrangement is described in
[A second build of the same source](../../../../docs/kdos/05-developer/writing-ports.md#a-second-build-of-the-same-source).

## Flags

- `-D introspection=enabled` — Generate the GIR and typelib files. The build runs `g-ir-scanner`
  from the installed gobject-introspection to write them. This and `man-pages` are the two switches
  that differ from glib's build.
- `-D man-pages=disabled` — Build no manual pages. This build packages none of them, because they
  belong to the glib port.

Every other switch is the same as in the glib port, so that the introspection data describes the
library that is installed. See the [glib](#port-glib) page for what each one does.

## Notes

The package holds only the GIR and typelib files. `meson install` writes the whole of GLib into a
staging directory, `stage/`, inside the source tree. `build.sh` then copies the two sets of files
from there into `$PKG`, the directory a package is made from. Packaging anything more would give
two packages the same paths.

The recipe names glib's tarball under glib's own file name, `glib-<version>.tar.xz`, with the same
`sha256`. The source archive and the cache therefore hold one file for both ports.

The recipe's `version` must be glib's, because a typelib describes the library installed beside it.
Both recipes carry `group = glib`, so the version checker offers the two only as one bump.
