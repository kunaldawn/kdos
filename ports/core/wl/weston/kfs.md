## About

Weston is the reference Wayland compositor, from the same project as [wayland](#port-wayland). A
compositor is the program that draws the screen and places the windows. KDOS does not run Weston
as a desktop: the desktop's compositor is [KWin](#port-kwin). This build is for two other jobs:

- It is the compositor of the development image. There, `testing/atspi/headless.sh` starts it
  with its headless backend to draw a KDOS settings page or plasmoid in a container and dump the
  page's accessibility tree, the description of a window's controls that assistive software such
  as a screen reader reads.
- It can run nested in a Plasma session as a window of its own, for testing a Wayland client
  against a second compositor.

The build is upstream's meson build with only the headless and nested Wayland backends, the pixman
software renderer, and the desktop shell. A backend is the part of Weston that decides where the
picture goes.

## Flags

- `--libexecdir=lib` — The desktop shell's helper programs, `weston-desktop-shell` and
  `weston-keyboard`, go in `/usr/lib` beside the other ports' helpers, not in `/usr/libexec`.
- `-Dbackend-headless=true` — The backend that draws into memory with no display at all. It is the
  one the development image runs, because a container has neither a display server nor a GPU.
- `-Dbackend-wayland=true` — Runs Weston as a window inside another Wayland compositor, such as a
  Plasma session.
- `-Dbackend-drm=false` — The backend that drives a real screen through KMS, the kernel's
  interface for setting up displays. It needs `libseat`, which no port provides, and KDOS's
  screens belong to KWin.
- `-Dbackend-x11=false` — Running nested under an X server. KDOS has no X server to run under
  besides Xwayland.
- `-Dbackend-rdp=false`, `-Dbackend-vnc=false`, `-Dbackend-pipewire=false` — The remote-desktop and
  screencast backends. The VNC backend needs `neatvnc`, which no port provides, and Plasma's own
  remote desktop covers both jobs.
- `-Dbackend-default=headless` — What `weston` starts with no `--backend` and no parent display.
  Inside a Wayland session Weston picks the Wayland backend by itself, and where only an X
  display is set it picks `x11`. With neither, upstream's default would be `drm`, which this
  build does not have.
- `-Drenderer-gl=false`, `-Drenderer-vulkan=false` — Only the pixman renderer, which draws on the
  CPU. The headless runs have no render device, and leaving the GPU renderers out keeps
  [mesa](#port-mesa) out of the dependencies.
- `-Dxwayland=false` — No X11 clients inside Weston.
- `-Dsystemd=false` — The plugin for systemd's readiness notification, watchdog and socket
  activation. KDOS has no systemd.
- `-Dshell-desktop=true` — The traditional desktop shell, the shell `weston` loads by default and
  the one the AT-SPI dumps run under. It builds `weston-desktop-shell`, the client that draws the
  panel and the background, against [cairo](#port-cairo) and [pango](#port-pango).
- `-Dshell-ivi=false`, `-Dshell-kiosk=false`, `-Dshell-lua=false` — The automotive, kiosk and
  Lua-scripted shells.
- `-Dcolor-management-lcms=true` — Colour management through [lcms2](#port-lcms2), which a
  client's colour-managed surface needs.
- `-Dimage-jpeg=false`, `-Dimage-webp=false` — JPEG and WebP backgrounds for the desktop shell.
  PNG still loads.
- `-Dtools=debug` — Installs `weston-debug`, which subscribes to the compositor's debug scopes. The
  terminal and the calibrators are not built.
- `-Ddemo-clients=false`, `-Dsimple-clients=[]` — None of the sample clients.
- `-Dtests=false`, `-Ddoc=false` — No test suite and no documentation build.

## Notes

`usr/share/wayland-sessions/weston.desktop` is deleted from the package. SDDM, the login screen,
lists every file in that directory as a session to log in to. A Weston session started from it
would open with this build's default, the headless backend: a login that leaves a black screen.

The AT-SPI dumps run under Weston and not under KWin's virtual backend. AT-SPI is the interface
through which a program publishes its accessibility tree. KWin's virtual backend needs a render
device, which a container does not have, and it quits on the first frame it has to draw its own
QML, taking every client with it. Weston with the pixman renderer needs nothing.

A surface's accessibility tree belongs to the client, so the compositor does not change it. What
it does change is anything the surface asks KWin itself over D-Bus. See
[Testing](../../../../docs/kdos/05-developer/testing.md#the-machine-where-nothing-is-skipped).
