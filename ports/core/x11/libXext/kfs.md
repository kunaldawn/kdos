## About

libXext is the client library for a group of small X extensions, which are optional additions to
the X protocol. The group is SHAPE (non-rectangular windows), MIT-SHM (images passed through
shared memory), XSync, DPMS and a few others.

Almost every X client links it. On KDOS that means the programs that run on Xwayland and the X11
backends of the toolkits and Mesa. See
[No Xorg server, and one carve-out](../../../../docs/kdos/01-philosophy/principles.md#no-xorg-server-and-one-carve-out).

## Flags

- `--disable-specs` — Skip the extension specifications under `specs/`. Upstream builds them
  from DocBook, an XML format for technical documents, by default.
- `--without-xmlto`, `--without-fop`, `--without-xsltproc` — Do not look for the DocBook tools.
  The configure result then does not depend on whether they are in the build root.
