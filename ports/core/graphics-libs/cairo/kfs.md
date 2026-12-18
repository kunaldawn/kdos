## About

cairo is a library for drawing 2D vector graphics. A program describes a picture as paths, fills,
strokes, gradients, text and images, and cairo renders it. The result goes through
[pixman](#port-pixman) into memory, or is written out as PNG, PDF, PostScript or SVG. cairo calls
each of these drawing targets a surface.

GTK, pango, librsvg, poppler, WebKitGTK, Inkscape and GStreamer's overlays draw with it. This build
carries its image, PDF, PS, SVG and script surfaces, the FreeType and fontconfig font backend,
`cairo-gobject`, and the Xlib and XCB surfaces that the X11 backends of GTK 3 and 4 need.

## Flags

- `-frandom-seed=cairo` — Fixes the name GCC gives each object's `.gnu.lto_*` sections. Those
  sections exist under link-time optimisation (LTO), where the compiler optimises the library as
  a whole when it links it, and their names are otherwise random on every build. cairo is one of
  the hot libraries the tree builds with LTO, and every one of them carries the seed (see
  [Every port](../../../../docs/kdos/05-developer/writing-ports.md#every-port)).
- `-D b_lto=true` — Turns on link-time optimisation, through meson's own switch for it.
- `-D fontconfig=enabled`, `-D freetype=enabled` — Build the FreeType font backend (`cairo-ft`),
  which draws text with FreeType and uses fontconfig to find fonts. pango and every GTK program
  render their text through it.
- `-D png=enabled`, `-D zlib=enabled` — Use libpng and zlib. libpng gives the PNG functions and
  the SVG surface. zlib gives the script, PostScript and PDF surfaces, which compress their output
  with it, and the cairo-script interpreter.
- `-D lzo=enabled` — Lets the cairo-script interpreter compress and expand the string data of a
  script trace with LZO, a compression format, through [lzo](#port-lzo).
- `-D glib=enabled` — Builds `cairo-gobject`. It wraps cairo's structures as GObject types, the
  form GLib's object system works with, and pango, GTK and the introspection data are built on
  them.
- `-D tee=enabled` — Builds the tee surface, which sends every drawing operation to several
  surfaces at once, and installs `cairo-tee.pc`. A `.pc` file tells another package's build how to
  compile and link against a library.
- `-D xlib=enabled`, `-D xcb=enabled`, `-D xlib-xcb=enabled` — Build the Xlib and XCB surfaces,
  which draw on X11 through those two client libraries. They install `cairo-xlib.pc` and
  `cairo-xcb.pc`. GTK 3 and 4 stop at setup without them when their X11 backend is built, and
  FLTK, cairomm and Ardour draw on Xlib surfaces under Xwayland. `xlib-xcb`, which upstream leaves
  disabled, adds the Xlib/XCB functions and `cairo-xlib-xcb.pc`.
- `-D dwrite=disabled`, `-D quartz=disabled` — Leave out the Windows DirectWrite and macOS Quartz
  backends. Neither can build on Linux.
- `-D spectre=disabled` — Does not look for [libspectre](#port-libspectre). Only cairo's test
  suite uses it, to rasterise PostScript output for comparison. With the tests off, the switch
  spares the probe and nothing else.
- `-D symbol-lookup=disabled` — Keeps binutils' `libbfd` out of `libcairo`. On `auto`, configure
  finds `libbfd` in the root and links it into `libcairo` itself, for symbol names in the
  backtraces `cairo-trace` records. Every program that draws with cairo would then load libbfd.
- `-D gtk2-utils=disabled` — Builds no GTK 2 debugging utilities. GTK 2 is not a port.
- `-D gtk_doc=false`, `-D tests=disabled` — Build no API reference and no test suite.
- `XML_CATALOG_FILES` — Points libxml2 at `/etc/xml/catalog`. With `gtk_doc=false` no step of this
  build runs an XML tool, so it has no effect here.
