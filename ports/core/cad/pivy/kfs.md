## About

Pivy lets Python use [coin](#port-coin), the scene-graph library, and [soqt](#port-soqt), its Qt
viewer. [freecad](#port-freecad)'s workbenches draw in the 3D view through it. The binding is
generated with [swig](#port-swig).

## Flags

- `-DPyInt_AsLong=PyLong_AsLong` — With the five after it, maps Python 2 names that pivy still calls
  and SWIG 4.3 and later no longer define.
- `-DPIVY_USE_QT6=ON` — Must match the Qt that [soqt](#port-soqt) is built with; the default is Qt 5.
- `-DDISABLE_SWIG_WARNINGS=ON` — Silences SWIG while it generates the wrappers.

## Patches

- `swig-4.4-init.patch` — Returns `-1` and not `NULL` when SoQt's module fails to start, because SWIG 4.4's function returns an `int`.
