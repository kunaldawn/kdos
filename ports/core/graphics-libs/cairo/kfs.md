## About

cairo draws 2D vector graphics, into memory or as PNG, PDF, PostScript or SVG. GTK, pango, librsvg,
poppler, WebKitGTK and Inkscape draw with it.

## Flags

- `-frandom-seed=cairo`, `-D b_lto=true` — link-time optimisation with repeatable section names; see
  [Every port](../../../../docs/kdos/05-developer/writing-ports.md#every-port).
- `-D tee=enabled` — build the surface that draws to several others at once, and its `cairo-tee.pc`.
- `-D xlib=enabled`, `-D xcb=enabled` — the X11 surfaces, which GTK 3 and 4, FLTK, cairomm and
  Ardour need for Xwayland.
- `-D xlib-xcb=enabled` — the functions that join the two; disabled by default.
- `-D spectre=disabled` — only the test suite uses libspectre.
- `-D gtk2-utils=disabled` — GTK 2 is not a port.

## Notes

Keep `-D symbol-lookup=disabled`. On `auto`, cairo links binutils' `libbfd` into `libcairo`, and
every program that draws with cairo would load it.
