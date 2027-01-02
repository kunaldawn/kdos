## About

libX11, also called Xlib, is the client library of the X Window System, built on
[libxcb](#port-libxcb). Programs that run on [Xwayland](#port-xwayland) link it, and so do the X11
backends of the toolkits.

## Flags

- `--disable-specs` — No DocBook manuals, whose tools the build does not look for either.
- `--without-perl` — Perl only checks the compose tables and draws their charts.
