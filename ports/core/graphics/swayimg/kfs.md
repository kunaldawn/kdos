## About

swayimg is an image viewer. It draws its own window straight on Wayland, or on the console
through DRM, the kernel's display interface, with no compositor at all. It shows single images, a
gallery of thumbnails and slideshows, and you configure and script it in Lua. It is one of the
[applications](../../../../docs/kdos/02-user-guide/applications.md) here that need no toolkit.
Its desktop entry is hidden from the menu: it is a handler that pictures are opened in by type.

## Flags

- `-Dversion=$version` — Sets the version the program reports. Left at its default, `0.0.0`, the
  build asks `git describe`. A release archive is not a git repository, so the version would stay
  `0.0.0`.
- `-Dwayland=enabled`, `-Ddrm=enabled` — Build both front ends: a Wayland window, and drawing
  straight on the console through [libdrm](#port-libdrm) when no compositor runs.
- `-Dcompositor=disabled` — Leaves out the integration with Sway's and Hyprland's IPC sockets,
  through which swayimg places its window over the focused one. Those are the only two
  compositors it speaks to, and KWin is neither.
- `-Dliblua=luajit` — Embeds [luajit](#port-luajit) as the Lua engine. This is upstream's
  default, written out so the recipe states it.
- `-Dexr=enabled`, `-Dgif=enabled`, `-Dheif=enabled`, `-Davif=enabled`, `-Djpeg=enabled`,
  `-Djp2=enabled`, `-Djxl=enabled`, `-Dpng=enabled`, `-Dsvg=enabled`, `-Dtiff=enabled`,
  `-Dsixel=enabled`, `-Draw=enabled`, `-Dwebp=enabled`, `-Dvideo=enabled`, `-Dexif=enabled`,
  `-Dkrita=enabled` —
  Turn on every format whose reader needs a library (BMP, PNM, QOI, TGA and a few others are
  built in). Each is `auto` by default, which builds the reader only when its library is found.
  Passed as `enabled`, a missing library stops `meson setup` instead of building a viewer that
  quietly cannot open that type. Of these, `raw` is camera raw files through
  [libraw](#port-libraw), `video` a storyboard of a clip's frames through
  [ffmpeg](#port-ffmpeg), `sixel` the Sixel image format through
  [libsixel](#port-libsixel), `exif` the orientation and metadata of photographs through
  [exiv2](#port-exiv2), and `krita` the merged image inside a Krita `.kra` file, read through
  [minizip-ng](#port-minizip-ng).
- `-Dbash=enabled`, `-Dzsh=enabled` — Install the bash and zsh completions, the files that let
  the shell complete swayimg's options when you press Tab. Both are `auto` upstream.
- `-Ddesktop=true`, `-Dman=true`, `-Dluameta=true` — Upstream's defaults, written out: the
  desktop entry with its hicolor icons, the manual page, and the Lua definitions file with an
  example configuration under `/usr/share/swayimg`.
- `-Ddoc=false` — Leaves out the documentation in Markdown, which is installed by default.
- `-Dtests=disabled` — Builds no unit tests. This is upstream's default, written out.

## Notes

`build.sh` replaces upstream's desktop entry with one that adds `TryExec=swayimg` and
`StartupWMClass=swayimg`. That value is the app_id the window carries unless `--appid` or its
configuration names another. The entry stays `NoDisplay=true`, as upstream ships it, and keeps
upstream's `MimeType=` list.
