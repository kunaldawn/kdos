## About

ZBar reads barcodes and QR codes. It has two programs: `zbarimg` reads from an image file and
`zbarcam` reads from a camera. Each prints the decoded text, and the `libzbar` library does the
work under both.

It is the other direction from [qrencode](#port-qrencode). `zbarimg` reads a QR code out of a
screenshot, so a code on the screen becomes text without a phone. `zbarcam` reads one held up to
the camera.

## Flags

- `XML_CATALOG_FILES=/etc/xml/catalog` — Names the XML catalogue libxml2 reads. It is the same
  file [libxml2](#port-libxml2) reads when the variable is unset, so the export names the default.
  A catalogue is a table that maps the web address of a document to a copy on disk. The manual
  pages are DocBook rendered by `xmlto`, which names the DocBook stylesheet by its sourceforge
  URL. Only [docbook-xsl](#port-docbook-xsl)'s catalogue entry maps that URL to the installed
  copy. Without a catalogue `xsltproc` tries to fetch it and the build stops inside `xmlto`.
- `-Dlibrary_type=shared` — Build `libzbar` as a shared library only; upstream's default builds the
  static archive as well.
- `-Dgtk=no`, `-Dqt=false` — Build no GTK or Qt widgets. They draw zbar's X overlay into an X
  window id, which a Wayland-native GTK or Qt window does not have, and upstream marks its Qt 6
  widget experimental.
- `-Djava=disabled`, `-Dpython=no` — No Java or Python bindings.
- `-Dgir=false` — No introspection data; it describes the GTK widget, which is off.
- `-Dx11=enabled` — Build the X11 viewfinder of `zbarcam`, the one front end built. Without it
  `zbarcam` runs only with `--nodisplay` and the camera is aimed blind. With it the picture is an
  X window under Xwayland. Upstream's default, `auto`, drops the window when libX11 is missing;
  set to enabled, a missing [libX11](#port-libX11) stops the configure.
- `-Dxshm=enabled` — Use the MIT shared-memory extension of [libXext](#port-libXext), so the picture
  is not copied through the X socket. Upstream's default, `auto`, uses it only if found; set to
  enabled, a missing extension stops the configure.
- `-Dxv=disabled` — No XVideo. The XImage path draws the picture, and XVideo under Xwayland
  depends on the GPU driver.
- `-Dvideo=true` — Camera support through Video4Linux 2; upstream's default, named.
- `-Dimagemagick=enabled`, `-Dgraphicsmagick=disabled` — Read image files through
  [imagemagick](#port-imagemagick)'s MagickWand. Left at `auto`, a MagickWand that pkg-config does
  not find turns image scanning off and `zbarimg` is not built. Set to enabled, with the
  GraphicsMagick fallback ruled out, a missing ImageMagick stops the configure.
- `-Djpeg=enabled` — JPEG image conversions in libzbar, through
  [libjpeg-turbo](#port-libjpeg-turbo); upstream's default, `auto`, uses it only if found.
- `-Ddbus=enabled` — Let `zbarcam` and `zbarimg` publish each decoded code on D-Bus, the message
  bus that programs use to talk to each other, as `org.linuxtv.Zbar`. The bus policy file for it
  is installed under the system bus's configuration directory, which the [dbus](#port-dbus)
  pkg-config file names. Upstream's default, `auto`, uses libdbus only if found; set to enabled, a
  missing one stops the configure.
- `-Ddoc=true` — Build the manual pages; upstream's default, named. The option only asks: a missing
  `xmlto` turns the manual pages off with no message. The `test` after the install therefore fails
  the build when `zbarimg.1` is not there.
- `-Dnls=enabled` — Translated messages through [gettext](#port-gettext)'s `libintl`; set to
  enabled, a missing one stops the configure.
- `-Dbuild_tests=false` — Build no test programs, which upstream builds by default.

## Notes

`zbarcam` reads a camera through libv4l2 when the configure finds it. libv4l2 converts the pixel
formats that many webcams deliver and that zbar cannot read raw. There is no option for it: the
meson build looks for `libv4l2` and goes on without it. The `grep` after the configure fails the
build when `build/config.h` does not define `HAVE_LIBV4L2_H`. A missing
[v4l-utils](#port-v4l-utils) therefore stops the build instead of producing a `zbarcam` that
cannot see those cameras.

`build.sh` writes a desktop entry, the file that describes a program to the desktop. The entry
runs `zbarcam` in a terminal (`Terminal=true`): the camera picture is its own window, and each
code it reads is printed where it can be copied. The entry is also `NoDisplay=true`, the key that
keeps an entry out of the application menu: on a machine with no `/dev/video0` zbarcam exits at
once, so it is started from a prompt.
