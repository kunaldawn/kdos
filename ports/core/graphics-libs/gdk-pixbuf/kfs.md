## About

GdkPixbuf is GNOME's library for loading images. It decodes an image file into a `GdkPixbuf`, an
RGB or RGBA image held in memory, and can then scale and composite the result. The decoding is
done by a set of loaders, one per file format.

GTK 3 loads its icons and pictures through it, and GTK 4 uses it for every format it does not
decode itself. [libnotify](#port-libnotify), [librsvg](#port-librsvg) (whose SVG loader plugs into
it) and the many other ports that name it load images through it too. Its commands include
`gdk-pixbuf-query-loaders`, which writes the cache of installed loaders, and
`gdk-pixbuf-thumbnailer`.

## Flags

- `--wrap-mode=nodownload` — Tells meson never to download a subproject, which is a copy of a
  dependency that meson builds inside the project. The release archive carries wrap files, the
  download instructions for such copies, for glib, libpng, libjpeg-turbo and gi-docgen. With
  downloads forbidden, a missing libpng or libjpeg stops the configuration, where meson would
  otherwise fetch a copy and build it inside the port.
- `-D png=enabled`, `-D jpeg=enabled`, `-D tiff=enabled`, `-D gif=enabled` — Build the PNG, JPEG,
  TIFF and GIF loaders. They are named rather than left at `auto`, so a missing
  [libpng](#port-libpng), [libjpeg-turbo](#port-libjpeg-turbo) or [libtiff](#port-libtiff) is an
  error and not a library that cannot open the format.
- `-D others=enabled` — Build the loaders upstream calls "weakly maintained": ANI, BMP, ICNS, ICO,
  PNM, QTIF, TGA, XBM and XPM. They default to disabled, and without them no program that loads
  images through GdkPixbuf opens those formats.
- `-D glycin=disabled` — Build no glycin loader, which hands decoding to the glycin library.
  [glycin](#port-glycin) links GTK 4, which is built after gdk-pixbuf. On Linux, upstream's `auto`
  turns the loader on as a required dependency, so without the switch the configuration stops. With glycin off, the PNG and JPEG loaders are the
  ones built into the library, and the rest are modules.
- `-D introspection=enabled` — Generate `GdkPixbuf-2.0.gir` and its typelib. These files describe
  the library's API so that other languages can call it. GTK's, libnotify's and librsvg's own
  introspection data include it, so their GIRs cannot be generated without it. It is generated
  against the GLib GIR files that [glib-introspection](#port-glib-introspection) installs, which
  is why that port is in `depends`.
- `-D man=true` — Build the manual pages of the commands with `rst2man`, from
  [python3-docutils](#port-python3-docutils). It is upstream's default. With it, a missing
  `rst2man` stops the configuration instead of leaving the pages out.
- `-D tests=false`, `-D installed_tests=false` — Build no test suite. Upstream builds and installs
  the test programs by default. `installed_tests` takes effect only while `tests` is on. It is
  named so that turning the tests on does not also put them in the package.
