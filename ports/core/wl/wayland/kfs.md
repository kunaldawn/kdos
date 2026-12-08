## About

Wayland is the display protocol of the KDOS desktop: the set of messages a program exchanges with
the compositor, the program that draws the screen and places the windows. The two talk over a
socket, with the compositor as the server and the program as a client. This port is the
protocol's reference implementation. It installs:

- `libwayland-client` and `libwayland-server`, the two halves every program on either end of a
  Wayland socket links.
- `libwayland-cursor` and `libwayland-egl`.
- `wayland-scanner`, the code generator that turns a protocol's XML description into C stubs at
  another port's build time.

In KDOS the compositor, [KWin](#port-kwin), is the server. The Plasma shell, the lock screen and
every application are clients, and so is every toolkit's Wayland backend (GTK 3 and 4, Qt 5 and 6, SDL 3, GLFW), Mesa's Wayland
platform and [Xwayland](#port-xwayland). How the desktop is put together on top of it is in
[The session](../../../../docs/kdos/03-architecture/session.md).

The build is upstream's meson build with the documentation and the test suite left out, and with
the scanner's DTD check kept. A DTD is a document that says how an XML file has to be laid out.

## Flags

- `-Ddocumentation=false` — Builds neither the HTML protocol book nor the generated `man3` pages
  for the library functions. The documentation build looks for `doxygen`, `dot`, `xsltproc`,
  `xmlto` and `mdbook`, and stops configure when any is missing. KDOS cannot supply them all
  when this port is built: no port provides `mdbook`, and `dot` comes from
  [graphviz](#port-graphviz), which `43_toolkits` builds after this port's phase.
- `-Ddtd_validation=true` — Compiles libxml2, an XML parsing library, into `wayland-scanner`. The
  scanner then checks each protocol file it reads against the Wayland DTD it carries inside it. A
  file that fails prints a warning, and stops the scanner only when it is run with `--strict`.
  This is upstream's default, and it is the reason the port depends on [libxml2](#port-libxml2).
- `-Dtests=false` — Builds no test programs; the suite is not run in the build.

## Notes

The scanner is a build tool as much as a library. Every port that speaks a protocol beyond the
core one runs `wayland-scanner` during its own build to produce that protocol's C code. That
covers everything from [wayland-protocols](#port-wayland-protocols) to KDOS's own
[kdos-boxsock](#port-kdos-boxsock). This port therefore has to be installed before any of them is
configured.
