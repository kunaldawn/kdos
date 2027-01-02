## About
ZBar reads barcodes and QR codes: `zbarimg` from a picture, and `zbarcam` from the camera. Each
prints the text. [qrencode](#port-qrencode) makes codes.

## Flags
- `XML_CATALOG_FILES=/etc/xml/catalog` — Where `xmlto` finds the installed stylesheets. Without a
  catalogue it tries to download them and stops.
- `-Dlibrary_type=shared` — The default also builds a static library.
- `-Dgtk=no`, `-Dqt=false`, `-Dgir=false` — The widgets draw into an X window, which a Wayland
  program does not have.
- `-Dx11=enabled`, `-Dxshm=enabled` — Build `zbarcam`'s picture, which runs under Xwayland. Without
  it you aim the camera blind.
- `-Dxv=disabled` — XVideo under Xwayland depends on the graphics driver.
- `-Dimagemagick=enabled`, `-Dgraphicsmagick=disabled` — Stop when ImageMagick is missing. By
  default `zbarimg` is then left out.
- `-Djpeg=enabled`, `-Ddbus=enabled`, `-Dnls=enabled` — Stop on a missing library.

## Notes
No option asks for libv4l2, and the build goes on without it. Many webcams then do not work. The
`grep` of `config.h` stops such a build, so keep [v4l-utils](#port-v4l-utils) in `depends`.

`-Ddoc=true` only asks: without `xmlto` there are no manual pages and no message. The `test` at the
end checks for one.
