## About

timg shows images, animations, PDF pages and video in a terminal. Where the terminal speaks one
of the kitty or iTerm2 graphics protocols or sixel, which are ways for a program to send a real
picture to a terminal, timg draws with it. Everywhere else it draws with coloured Unicode block
characters. Its desktop entry opens PNG, JPEG, GIF, WebP, BMP and TIFF in the session's terminal,
[Konsole](#port-konsole), which draws them as pictures.

## Flags

- `-DTIMG_VERSION_FROM_GIT=Off` — Takes the version from the project's own `CMakeLists.txt`
  instead of running `git describe`. On a release archive that command would need git and find
  no repository.
- `-DWITH_GRAPHICSMAGICK=On` — Builds the general image loader, through
  [graphicsmagick](#port-graphicsmagick)'s Magick++. It opens most formats the specific loaders
  below do not.
- `-DWITH_STB_IMAGE=On`, `-DWITH_QOI_IMAGE=On` — Build the self-contained STB loader, which is
  the fallback for common formats, and the loader for the QOI format. Neither has a port: each
  uses its header from `third_party/` when no system copy is found.
- `-DWITH_TURBOJPEG=On` — Loads JPEG files fast through [libjpeg-turbo](#port-libjpeg-turbo).
  The same branch requires [libexif](#port-libexif), which reads the orientation tag, so a photo
  taken sideways is turned upright.
- `-DWITH_RSVG=On` — Adds SVG through [librsvg](#port-librsvg) and cairo.
- `-DWITH_POPPLER=On` — Adds PDF through [poppler](#port-poppler)'s GLib binding. Each page is a
  frame, so `--frame-offset` and `--frames` choose the pages.
- `-DWITH_LIBSIXEL=On` — Adds Sixel output through [libsixel](#port-libsixel), for terminals
  that speak neither graphics protocol.
- `-DWITH_VIDEO_DECODING=On` — Adds video and animated formats through [ffmpeg](#port-ffmpeg)'s
  libraries. With it on, every image is also scaled through libswscale instead of STB's
  resizer.
- `-DWITH_VIDEO_DEVICE=On` — Adds reading from video devices through libavdevice, which makes
  `timg /dev/video0` a live camera preview in the terminal.
- `-DWITH_OPENSLIDE_SUPPORT=Off` — Leaves out the whole-slide microscopy formats, because
  OpenSlide is not a port. This is upstream's default, written out so the recipe states it.

Every `On` here is also upstream's default, written out. Each option that is on and needs a
library finds it with a required `pkg_check_modules`, the CMake command that looks a library up
through pkg-config. A missing library therefore stops configure rather than building a timg that
cannot open that format. STB and QOI need no library.

## Notes

`build.sh` writes the desktop entry (see
[Desktop entries belong to the port](../../../../docs/kdos/05-developer/writing-ports.md#desktop-entries-belong-to-the-port)).
The entry is `Terminal=true`, so the launcher opens it in Konsole, which draws pictures, and its
name is `Image Viewer (timg)`. It is also `NoDisplay=true`, because with no file timg prints
its usage and exits. It is therefore offered under Open With for its six types and has no Start row.
