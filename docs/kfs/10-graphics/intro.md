# The graphics stack

<!-- kfs:phase 42_graphics -->

This part covers `42_graphics`. A [phase](../../kdos/06-reference/glossary.md#phase) is one stage
of the build, and this one builds everything that draws a picture or plays a sound without a GUI
toolkit. A GUI toolkit is a library that applications use to draw their windows, buttons and
menus; GTK and Qt are two of them.

Read this part to find where a graphics or media library is built. It also helps you decide which
phase a new [port](../17-appendices/glossary.md#port) of that kind belongs to. A port is one piece
of software as the tree describes it.

The phase builds:

- The Wayland libraries and protocols. Wayland is the protocol an application uses to hand its
  windows to the compositor, the program that puts them on the screen.
- The X11 client libraries and Xwayland. X11 is the older display protocol, and Xwayland is an X
  server that runs under a Wayland compositor so that X11 applications still work.
- The GPU stack around Mesa. The GPU is the graphics processor, and Mesa is an open-source
  implementation of the OpenGL and Vulkan graphics interfaces.
- The 2D rendering and text-layout libraries.
- PipeWire, [FFmpeg]{.idx} and [GStreamer]{.idx}, and SDL. PipeWire is a server that carries
  audio and video between programs, and FFmpeg and GStreamer are media frameworks.
- Every other library or tool whose dependency closure reaches one of those without reaching a
  toolkit. A port's dependency closure is its dependencies, their dependencies, and so on.

The sections below cover four things:

- the rule that fills the phase;
- the [shelves](../../kdos/06-reference/glossary.md#shelf) (port categories) that carry it;
- why two programs of KDOS's own are built here;
- which ports have a full page.

The package pages follow in chapters by shelf, in the shelves' own order. Within a shelf they are
in the order [kpkgdepends]{.idx} builds them. `kpkgdepends` is the tool that turns a list of ports
into the order they must be installed in.

## What belongs here

This section tells you whether a port is listed in this phase or in a later one. The phase's list
is a set of files, and every one of them opens with the rule:

<!-- kfs:include script/phases/42_graphics/packages.d/3d.txt lines=16-18 pin=1169fe2a2986 -->

The rule has three parts.

**The closure reaches the graphics stack.** The rule names nine ports that stand for that stack,
from `wayland` to `pipewire`. The port's dependency closure, defined above, has to contain at
least one of them.

**The closure reaches no toolkit.** A port whose closure reaches GTK, Qt, wxWidgets, FLTK or Motif
is never here; it belongs to [Part XI](../11-toolkits/intro.md) or Part XII.

**The port is not a leaf application.** A leaf is a port that nothing else depends on. "Leaf
applications" is meant narrowly:

- A port that nothing else depends on goes to [Part XII](../12-apps/intro.md) only when it sits
  on one of the [application shelves]{.idx term="application shelf"}, such as `graphics`,
  `browsers` or `video-players`.
- On any other shelf it stays here: KOReader on `documents` and `nvtop` on `sysmon` are two
  examples.
- An application that other ports depend on also stays here even on an application shelf. `mpv`
  on `video-players` does, because frontends such as Haruna and Celluloid link it.

The application shelves are listed under
[Which phase lists a port](../../kdos/05-developer/writing-ports.md#which-phase-lists-a-port).

The [Wayland]{.idx} base is built in this phase, not in Part XIII with the desktop, because it is
useful without a compositor. `wl-clipboard`, `waypipe` and `wev` work under any Wayland
compositor, and [Xwayland]{.idx} is started by whichever compositor runs it. The `50_desktop`
list, by the rule in its header, holds what the desktop session is and nothing an application
needs at build time.

## The list, by shelf

Use this section to find the chapter that holds a port, or the file to add a new one to. A shelf
is the subject directory a port is filed under, and each shelf of this phase has a chapter of its
own.

The list is the directory `script/phases/42_graphics/packages.d/`, one file per shelf. The files
are read in byte order as one list, and there is no separate order file. These are the chapters
that carry the phase:

`x11`
: Xlib and the X extension libraries (`libXext`, `libXrandr`, `libXi` and the rest), `xkbcomp`,
  `xauth`, and [Xwayland](#port-xwayland). Xlib is the C library an X11 application uses to talk
  to an X server. Xwayland is the one X server KDOS has (see
  [No Xorg server](../../kdos/01-philosophy/principles.md#no-xorg-server-and-one-carve-out)). The
  protocol headers and the XCB libraries under them are built in Part IX.

`wl`
: [wayland](#port-wayland) and [wayland-protocols](#port-wayland-protocols), `libdecor`, the C++
  binding `waylandpp`, and Wayland utilities that need no particular compositor: `wl-clipboard`,
  `waypipe`, `wev` and `wayland-utils`.

`gpu`
: `libdrm`, `libglvnd`, [Mesa](#port-mesa), the [Vulkan]{.idx} loader and tools,
  [VA-API]{.idx} (the Video Acceleration API) with the Intel media drivers, and the GL helper
  libraries GLU, GLEW, GLFW and freeglut. GL is short for OpenGL.

`graphics-libs`, `image-libs`
: cairo, HarfBuzz, Pango and librsvg with their C++ bindings, and the image libraries whose
  closure reaches the graphics stack, such as `chafa` and OpenImageIO. cairo draws 2D shapes,
  HarfBuzz and Pango shape and lay out text, and librsvg renders SVG images.

`audio-io`, `media-frameworks`
: [PipeWire](#port-pipewire) and [WirePlumber](#port-wireplumber), OpenAL and PortAudio; FFmpeg,
  GStreamer and its plugin sets, and libcamera. PipeWire is here because its closure reaches
  FFmpeg and GStreamer.

`game-libs`
: SDL 3, its two compatibility layers, their image, font, sound and network libraries, and the
  LÖVE game framework. The layers let a program written for an older SDL run on the current one:
  `sdl2-compat` answers SDL 2 calls through SDL 3, and `sdl12-compat` answers SDL 1.2 calls
  through SDL 2.

Smaller chapters
: `input` holds [libxkbcommon](#port-libxkbcommon), whose closure reaches Wayland, and `libei`.
  `base` holds `kbd`, the console key tables and utilities. `xdg` holds `xdg-desktop-portal`.
  `lang` holds OpenJDK, Tk with BWidget, and R. The remaining subject shelves, from `3d` to
  `virt`, hold the libraries and tools of their fields that draw without a toolkit, such as VTK,
  MuPDF and KOReader.

`src-system`
: Two programs of KDOS's own, each built here because of what it depends on.

  [kdos-tools](#port-kdos-tools) is one binary installed under many names. Among them are the
  service supervisor [`ksvc`]{.idx term="supervisor (ksvc)"}, the
  [`kdos` command]{.idx term="kdos (command)"} and the console login prompt
  [`kdos-getty`]{.idx}. It is built here because two of its dependencies reach the graphics
  stack. One is `kbd`, which provides the [`loadkeys`]{.idx} the getty runs and depends on
  libxkbcommon. The other is `wl-clipboard`.

  [kdos-boxsock](#port-kdos-boxsock) sits beside it. A
  [box](../../kdos/06-reference/glossary.md#box) is a container that one application, or one
  working environment, runs in. A socket is the connection point a program opens so that other
  programs can reach it. `kdos-boxsock` provides the Wayland socket through which each box's
  applications connect. The socket is tagged with the box through the Wayland
  `security-context-v1` protocol that KWin serves. The port is built here because it depends on
  `wayland`.

## Which ports have full pages

This section tells you how much the book says about a port before you look it up. The book gives
each port one of three treatments (see
[The three tiers](../00-front/reading-a-package-page.md#the-three-tiers)):

- **[Tier A]{.idx}**: a full page with a hand-written note beside the recipe. The
  [recipe](../17-appendices/glossary.md#recipe) is the port's build files. In this phase the
  Tier A ports are the display and audio spine: wayland and wayland-protocols, libxkbcommon, Mesa,
  Xwayland, PipeWire and WirePlumber, and `kdos-tools` and `kdos-boxsock`.
- **[Tier B]{.idx}**: a full page for a port with something unusual about it, whose note says
  what that is. A port is Tier B when it carries a patch, vendors its dependencies, has a
  `build.sh` over 30 lines, or is a dependency of 20 or more ports. A patch is a file of changes
  applied to the upstream source before it is built. A port vendors its dependencies when it
  uses a [vendor bundle](../17-appendices/glossary.md#vendor-bundle), a single archive file of them
  made in advance so that the build needs no network. Many of this phase's Tier B pages are
  libraries much of the tree links: `libdrm`, `libX11`, `libglvnd`, the Vulkan loader, cairo,
  HarfBuzz, Pango, librsvg, FFmpeg and GStreamer among them.
- **Tier C**: every other port, shown as a short card.

## See also

- [The userland: `40_lang` to `44_apps`](../../kdos/05-developer/how-kdos-is-built.md#the-userland-40_lang-to-44_apps): the phase among the five userland phases
- [Audio](../../kdos/03-architecture/session.md#audio): what PipeWire and WirePlumber do in the session
- [Xwayland](../../kdos/04-programs/kwin.md#xwayland): how KWin runs the X server built here
- [Reading a package page](../00-front/reading-a-package-page.md): how the pages below are laid out
- [Part XI](../11-toolkits/intro.md): the next phase

<!-- book-nav -->
---

*Part X. The graphics stack.* Previous: [Part IX. System](../09-system/intro.md) · [Contents](../README.md) · Next: [Part XI. Toolkits](../11-toolkits/intro.md)
