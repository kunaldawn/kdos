## About

libX11, also called Xlib, is the core client library of the X Window System. X is a way of
drawing windows in which programs (the X clients) talk to a separate program that owns the
screen (the X server). libX11 is the client's side of that conversation. It opens the connection
to an X server, here over [libxcb](#port-libxcb), and provides what an X client uses: the
requests, the events, the keyboard mapping, the input methods and the compose tables.

The one X server on KDOS is Xwayland, which serves X clients beside the Wayland desktop. Those
programs link libX11. So do the X11 backends of Mesa, GTK, Qt and mpv, which sit beside their
Wayland ones. See
[No Xorg server, and one carve-out](../../../../docs/kdos/01-philosophy/principles.md#no-xorg-server-and-one-carve-out).

## Flags

- `--disable-specs` — Skip the specifications under `specs/`: the Xlib manual, the XIM and
  locale documents, and the compose-sequence charts. Upstream builds them from DocBook, an XML
  format for technical documents, by default.
- `--without-xmlto`, `--without-fop`, `--without-xsltproc` — Do not look for the DocBook
  tools those documents are built with. The configure result then does not depend on whether
  they are in the build root.
- `--without-perl` — Do not use Perl. libX11 runs it for two things only: `nls/compose-check.pl`,
  a check of the compose tables under `make check`, and the compose-chart generator of the
  specs. The library and its manual pages are built without it.
