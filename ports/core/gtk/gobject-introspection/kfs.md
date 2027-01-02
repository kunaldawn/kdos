## About
GObject Introspection describes a C library so that Python and JavaScript can call it. `g-ir-scanner`
writes a `.gir` file, and `g-ir-compiler` turns it into a `.typelib`. Every port that makes such files
depends on this one and on [glib-introspection](#port-glib-introspection).

## Flags
- `-D cairo=disabled` — Concerns only the tests; the `cairo-1.0` data is installed.
- `-D doctool=disabled` — No `g-ir-doc-tool`.

## Notes
Keep [musl-ldd](#port-musl-ldd) in `depends`. `g-ir-scanner` runs `ldd`, and musl installs none, so without
it the scanner fails in every port that uses it.
