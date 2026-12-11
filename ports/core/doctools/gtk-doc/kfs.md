## About
gtk-doc builds the API reference of a C library, the pages that describe each function a
programmer can call, from the comments in its sources. GLib, GTK and many GNOME libraries write
their comments for it. A library's build runs its `gtkdoc-*` tools when it is configured with its
documentation on.

The port is also needed when the documentation is off. An autotools project that uses gtk-doc
runs `gtkdocize` before `autoreconf`. `gtkdocize` links (or copies) `gtk-doc.make` and the
`gtk-doc.m4` macro into the source, and without them the project's `configure` cannot be
generated. [gmime](#port-gmime) is built that way: it runs `gtkdocize` and then configures with
`--disable-gtk-doc`.

## Flags
- `-Dautotools_support=true`, `-Dcmake_support=true` — Install the autotools files above and the
  CMake module for projects that build with CMake. Both are upstream's defaults; the recipe
  states them.
- `-Dyelp_manual=false` — Build no gtk-doc user manual. It needs yelp-tools, which the tree does
  not carry.
- `-Dtests=false` — Build no test suite. It needs GLib, which is not in gtk-doc's `depends`, and
  the Python module `parameterized`, which the tree does not carry.

## Notes
[python3-pygments](#port-python3-pygments) and [python3-lxml](#port-python3-lxml) are in `depends`
because the tools import them every time they run:

- `gtkdoc-fixxref` and `gtkdoc-mkhtml2` highlight code examples with Pygments, through
  `gtkdoc/highlight.py`.
- `gtkdoc-mkhtml2` also imports lxml's `etree` when it starts.

Without the two entries, an install from prebuilt packages would lack one or both. Nothing else in
gtk-doc's own `depends` chain installs lxml, and Pygments arrives only through build-only ports
(Doxygen, CMake and Sphinx, behind libxml2).
