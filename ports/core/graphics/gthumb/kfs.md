## About

gThumb is GNOME's photo and video browser. It shows a folder as thumbnails, opens a picture in a
viewer, organises pictures with catalogues and tags, imports from removable devices and folders,
and does simple editing. It is built for GTK 4 and libadwaita, the libraries GNOME applications
draw their windows with.

## Flags

- `CFLAGS="$CFLAGS -std=gnu23"` — Tells GCC, the C compiler, to read the sources as GNU C23, the
  2023 edition of the C language with GNU's extensions. The sources are C23: they use `bool`
  without `<stdbool.h>`, the header an older edition needs for it. The project names no standard
  itself, because GCC's own default is GNU C23. The tree's `-std=gnu11` takes that default away.
  GCC uses the last `-std=` on a command line, so this flag is added after the tree's (see
  [A source written for C23](../../../../docs/kdos/05-developer/build-troubleshooting.md#a-source-written-for-c23)).
- `-Ddeveloper-mode=false` — Builds no debug code or tests, and loads no resources from the
  source tree. This is the default of upstream, the gThumb project itself.
- `-Dflatpak-build=false` — Makes an ordinary install, not a flatpak one. Upstream's default.
- `-Dcolord=false` — Stops the build looking for colord, which reads the monitor's colour
  profile. colord is not a port, so images are shown untransformed for the display.
- `-Dlibwebp=true` — One of the format options: `-Dlibwebp`, `-Dlibrsvg`, `-Dlibheif`,
  `-Dlibjxl`, `-Dlibtiff`, `-Dlibgif` and `-Dlibraw`. Each enables a probe, a check for that
  format's library, and each library is in `depends`. They are upstream's defaults, written out.
  The probes are not required. A missing library still configures and builds a gThumb without
  that loader, and only the `meson setup` summary shows it.

## Notes

GStreamer is a quiet probe as well, and it has no option. Without
[gstreamer](#port-gstreamer) and its plug-in ports, videos show only as file icons.

Upstream installs only an SVG application icon. The loop after the install rasterises it
(draws it as pixels) with `rsvg-convert` into hicolor PNGs at four sizes (see
[Desktop entries belong to the port](../../../../docs/kdos/05-developer/writing-ports.md#desktop-entries-belong-to-the-port)).

A desktop entry is the `.desktop` file that puts an application in the menu. This port writes its
own over upstream's. Its `StartupWMClass` is the GApplication id, which is the Wayland app id, the
name a window reports to the desktop. The entry carries no `MimeType`, the key that lists the file
types an application opens. The image types already have a handler. For a type that no
`mimeapps.list` names, a second claim would make the default whichever entry sorts first.
