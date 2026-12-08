## About

PyGObject lets a Python program use libraries built on GObject, the object system that GLib
provides and GTK is built on. It is a binding: code that makes a library written in one language
usable from another.

PyGObject contains no code for any particular library. Its `gi` module reads the typelibs that
[gobject-introspection](#port-gobject-introspection) generates, and builds Python classes from
them at import. A typelib is a binary file that describes a library's functions and types. This
way GLib, GTK, GStreamer and every other introspected library are reachable from Python through
`gi.repository`.

Python applications on GTK, and the Python tools that talk D-Bus through GLib, depend on it.

## Flags

- `-Dpython=python3` — Names the Python interpreter that the extension, the compiled part of the
  module, is built for. The value is upstream's default.
- `-Dpycairo=enabled` — Build `gi._gi_cairo`, the converter between cairo's GObject types and
  [python3-cairo](#port-python3-cairo)'s Python objects. A GTK drawing callback written in Python
  needs it. The option's default is `auto`. Under `auto`, a missing cairo leaves the module out,
  and a missing pycairo is not caught at configure. With `enabled`, a missing cairo, cairo-gobject
  or pycairo stops the configure.
- `--wrap-mode=nofallback` — A wrap is Meson's way of downloading a dependency and building it
  inside the project. The source ships fallback wraps for `glib`, `libffi`,
  `gobject-introspection` and `pycairo`. With this mode none of them is downloaded and built in
  place of the port, and a missing dependency stops the configure.

## Notes

The two `test` lines after the install stop the build unless the package holds both compiled
modules, `_gi.*.so` and `_gi_cairo.*.so`. No PyGObject without cairo support can ship.

The build uses one subproject, `pythoncapi-compat`. It is a header-only compatibility layer for
the CPython C API, and it is built from the copy upstream includes under `subprojects/` in the
release tarball. `--wrap-mode=nofallback` does not stop it, because `meson.build` calls it with
`subproject()` rather than as a `dependency()` fallback.
