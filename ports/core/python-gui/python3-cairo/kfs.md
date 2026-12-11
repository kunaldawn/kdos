## About

pycairo lets a Python program draw with [cairo](#port-cairo), a 2D drawing library written in C.
It is a binding: code that makes a library written in one language usable from another. Python
sees it as the `cairo` module, with cairo's surfaces, contexts and patterns.

Some programs draw with it directly. It is also the cairo half of
[python3-gobject](#port-python3-gobject). When GTK calls a drawing callback written in Python, it
hands Python a `cairo.Context`, and PyGObject converts that object through pycairo's C API.
pycairo installs that C API as a header and the `py3cairo.pc` pkg-config file. A pkg-config file
tells another package's build where a library's headers are and how to compile against them.

## Flags

- `-Dpython=python3` — Names the Python interpreter that the extension, the compiled part of the
  module, is built for and installed under. The value is upstream's default.

## Notes

The two `test` lines after the install stop the build unless the package holds both the compiled
`_cairo.*.so` module and `/usr/lib/pkgconfig/py3cairo.pc`.

python3-gobject looks for pycairo first by locating the `cairo` module and the `include/`
directory installed beside it. If that fails, it falls back to `py3cairo.pc`. The pkg-config file
points at the second copy of the header, under `/usr/include/pycairo`.
