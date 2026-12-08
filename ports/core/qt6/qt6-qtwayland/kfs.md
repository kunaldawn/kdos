## About
Wayland is the protocol through which a program hands its windows to the compositor, the program
that puts them on the screen. Qt Wayland for Qt 6 holds two things:

- The Wayland compositor library, QtWaylandCompositor, with its Qt Quick types.
- Three client plugins that a Qt 6 Wayland window can load: the Adwaita-style window decoration,
  and the `qt-shell` and `ivi-shell` integrations.

The Wayland platform plugin itself, and the xdg-shell integration it uses on this desktop, are
not in this port. They are in [qt6-qtbase](#port-qt6-qtbase).

## Flags
- `-DFEATURE_wayland_server=ON` — with `-DFEATURE_wayland_compositor_quick=ON`: build the
  compositor library, and the types that let a compositor be written in Qt Quick.
  `wayland_compositor_quick` is this module's own feature, so naming it makes a missing
  dependency stop the configure, the step where CMake decides what to build. `wayland_server` is
  decided before this configure starts: [qt6-qtbase](#port-qt6-qtbase) defines it as a feature of
  Qt GUI and installs it switched on, the configure takes that value, and CMake lists
  `FEATURE_wayland_server` among the variables the project did not use. The line states the
  intent and changes nothing.
- `-DTEST_dmabuf_client_buffer=ON` — give the configure test for dma-buf buffer sharing its
  answer in advance, so CMake does not run it. A dma-buf is the kernel's way of passing a
  graphics buffer from one program to another without copying it. The configure runs the test
  before it has looked EGL up, so the test fails whatever the headers say, and the dma-buf
  integration would be dropped (see the
  [ports catalogue](../../../../docs/kdos/06-reference/ports-catalogue.md#qt6)). The test only
  includes the EGL and [libdrm](#port-libdrm) headers and checks that EGL's define
  `EGL_LINUX_DMA_BUF_EXT` and `EGL_EXT_image_dma_buf_import_modifiers`, which
  [mesa](#port-mesa)'s do.
- `-DFEATURE_wayland_dmabuf_client_buffer=ON` — build the compositor's hardware integration that
  takes a client's dma-buf buffers through EGL. This is the feature that test gates.
- `-DFEATURE_wayland_decoration_adwaita=ON` — build the GNOME-style client-side decoration
  plugin. A client-side decoration is a title bar and border that the application draws for
  itself. The plugin needs QtDBus and Qt SVG, and [qt6-qtsvg](#port-qt6-qtsvg) is in `depends`
  for it.
- `-DFEATURE_wayland_client_qt_shell=ON` — with `-DFEATURE_wayland_client_ivi_shell=ON`: build
  the shell integrations for Qt's own `qt-shell` protocol and for the in-vehicle `ivi-shell`.
  Both are upstream's defaults, named.

## Notes
Like every Qt 6 module but `qt6-qtbase`, this port passes no install paths of its own (see
[How Qt 6 is built](../../../../docs/kdos/05-developer/writing-ports.md#how-qt-6-is-built)).
