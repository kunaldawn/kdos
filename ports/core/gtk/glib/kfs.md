## About

GLib is a library of general-purpose building blocks for programs written in C. GTK and most of
the GNOME and freedesktop software stack are built on it. It is one of the libraries the most
ports in the tree name in `depends`.

One source tree builds several libraries:

- `libglib-2.0`: data structures, the main loop, Unicode and string handling.
- `libgobject-2.0`: the GObject type and object system.
- `libgmodule-2.0`.
- `libgio-2.0`: files, sockets, D-Bus, settings and application support.
- `libgirepository-2.0`.

It also installs the tools other builds run, such as `glib-compile-resources`,
`glib-compile-schemas`, `gdbus-codegen` and `glib-mkenums`, and command-line programs such as
`gio`, `gdbus` and `gsettings`.

GLib is built twice from the same tarball. This port builds it with introspection off.
Introspection data is a description of a library that other programming languages can read, kept
in GIR and typelib files. The tool that generates it,
[gobject-introspection](#port-gobject-introspection), needs GLib to exist first.
[glib-introspection](#port-glib-introspection) builds the same source again, once both are
installed, and packages only the GIR and typelib files. The split, and why its two versions must
stay equal, is in
[A second build of the same source](../../../../docs/kdos/05-developer/writing-ports.md#a-second-build-of-the-same-source).

## Flags

- `-D introspection=disabled` — Generate no GIR or typelib files. They belong to
  glib-introspection, and generating them needs gobject-introspection, which is built after this
  port.
- `-D wrap_mode=nodownload` — Never download a meson subproject, which is a copy of another
  project that meson can fetch and build inside this one. The release archive ships wrap files,
  which tell meson where to download a subproject from, for [pcre2](#port-pcre2),
  [libffi](#port-libffi), [zlib](#port-zlib) and others. With downloads forbidden, a missing one
  stops the configuration instead of being fetched and built inside the port.
- `-D libmount=enabled` — Read mount information through `libmount` from
  [util-linux](#port-util-linux), which GIO's mount monitoring uses. Because the value is
  `enabled`, a missing libmount is an error rather than a GIO built without it.
- `-D libelf=enabled` — Link [elfutils](#port-elfutils)' `libelf`, so that the `gresource` tool can
  list and extract the resources compiled into an ELF file. ELF is the format of Linux programs and
  libraries.
- `-D selinux=disabled` — Build no SELinux support, because the tree has no `libselinux`.
- `-D glib_debug=disabled` — Leave out GLib's debug infrastructure. Upstream's own option text
  says distributions typically want it disabled in production.
- `-D dtrace=disabled`, `-D systemtap=disabled`, `-D sysprof=disabled` — Build none of GLib's
  tracing hooks. None of the three tracers is in the tree.
- `-D nls=disabled` — Build no message catalogues, the files that hold translations of a
  program's messages. The image ships English only, and the package policy would remove the
  catalogues anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-D documentation=false` — Build no API reference. Building it needs gi-docgen, which is not a
  port. The manual pages are built (`-D man-pages=enabled`).

## Notes

The two GLib ports carry `group = glib`, so the version checker offers them only as one bump.

glib-introspection passes this port's meson options with two differences: `introspection` is
turned on, and the manual pages, which it does not package, are turned off. If you change a switch
here, make the same change there. Otherwise the installed typelibs describe a different library
from the one installed.
