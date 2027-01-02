## About

GdkPixbuf loads images for GTK 3 and for the formats that GTK 4 does not decode itself.
[libnotify](#port-libnotify) and [librsvg](#port-librsvg), which adds an SVG loader, build on it.

## Flags

- `-D png=enabled`, `-D jpeg=enabled`, `-D tiff=enabled`, `-D gif=enabled` — named, so that a
  missing library stops the build instead of leaving a format out.
- `-D others=enabled` — the ANI, BMP, ICNS, ICO, PNM, QTIF, TGA, XBM and XPM loaders, which are off
  by default.
- `-D glycin=disabled` — [glycin](#port-glycin) needs GTK 4, which is built after this port; on
  `auto` configure stops.
- `-D installed_tests=false` — install no test programs.

## Notes

GTK, libnotify and librsvg include `GdkPixbuf-2.0.gir` in their own introspection data. Without
`-D introspection=enabled` their builds stop. It needs
[glib-introspection](#port-glib-introspection).
