## About

svgpart shows SVG images inside other programs. It is a KParts component, which is a piece of
interface that a KDE application can embed in its own window, and it draws the image with Qt SVG.

It has no window or launcher of its own. Konqueror, Ark's preview pane and any other program that
embeds parts by MIME type (the standard label for a file's format) load it to show an
`image/svg+xml` file in place.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the interface translations in `po/`. kpkg's
  English-only rule would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-Wno-dev` — Silences the CMake warnings that are meant for the project's own developers.

## Notes

The part installs as `kf6/parts/svgpart.so` under Qt's plugin directory, with its metainfo file.
The part's JSON metadata is compiled into the plugin and carries the MIME type it serves.

The configure step requires both `Qt6::Svg` and `Qt6::SvgWidgets`.
[qt6-qtsvg](#port-qt6-qtsvg) supplies both.
