## About

Wayland is the protocol between a program and the desktop that shows its window. This port has the
libraries for both sides, and `wayland-scanner`, which makes C code from a protocol file.

## Flags

- `-Ddocumentation=false` — it needs `mdbook`, which is not a port, and graphviz, which is built later.

## Notes

Every port that speaks a further protocol runs `wayland-scanner` while it builds, so it needs this port
in `depends`. The scanner checks a file against its DTD, hence the need for [libxml2](#port-libxml2).
