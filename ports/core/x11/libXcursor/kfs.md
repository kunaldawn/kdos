## About

libXcursor loads cursor themes for X clients, the programs that draw through an X server. It
works in three steps:

- it finds a named cursor in the Xcursor theme directories, such as `~/.icons` and
  `/usr/share/icons`;
- it reads the cursor's images at the size asked for;
- it uploads them as a RENDER cursor, an animated one when the cursor has several frames.

Through it, a program running on Xwayland gets the same named cursors as the rest of the
desktop. See
[No Xorg server, and one carve-out](../../../../docs/kdos/01-philosophy/principles.md#no-xorg-server-and-one-carve-out).
