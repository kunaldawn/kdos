## About

Inkscape is the SVG editor. It also imports PDF, CorelDRAW, Visio and WordPerfect graphics, and
exports PNG, PDF and PostScript. The port builds it on GTK 3.

## Flags

- `-D WITH_IMAGE_MAGICK=OFF` — Upstream asks for ImageMagick 6.
- `-D WITH_GRAPHICS_MAGICK=ON` — The raster effects, through [graphicsmagick](#port-graphicsmagick).
- `-D WITH_MANPAGE_COMPRESSION=OFF` — Upstream gzips the pages when it finds `gzip`.

## Notes

- **Keep `-D WITH_NLS=ON`.** Extensions ask for the program's text domain, and on musl an unbound
  one gives `NULL`, which crashes Inkscape. Without `msgfmt` from [gettext](#port-gettext) upstream
  turns the option off with only a message.
- **A new poppler can break the PDF importer**, which uses its private headers. Look upstream for a
  patch. `build.sh` applies these in the order of their commits, the version check before
  `poppler-26.08`.
- `ON` does not make a library required. gspell, gtksourceview, libcdr, libvisio, libwpg, readline
  and Magick++ drop out silently when missing, so all are in `depends`.
- `build.sh` removes the extension manager, which installs from the network, and the translated
  tutorials.
