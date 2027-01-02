# The graphics stack

<!-- kfs:phase 42_graphics -->

`42_graphics` builds what draws a picture or plays a sound without a toolkit such as GTK or Qt. That
is the Wayland and X11 libraries, Mesa and the other GPU libraries, text and 2D drawing, PipeWire,
[FFmpeg]{.idx}, [GStreamer]{.idx} and SDL.

The package pages follow, grouped by [shelf](../17-appendices/glossary.md#shelf). Within a shelf they are
in the order [kpkgdepends]{.idx} builds them.

## What belongs here

<!-- kfs:include script/phases/42_graphics/packages.d/3d.txt lines=16-18 pin=1169fe2a2986 -->

So a port is here when all three hold:

- It needs one of the ports that line names, directly or through another port.
- It needs no toolkit. A port that does is in [Part XI](../11-toolkits/intro.md) or Part XII.
- It is not an application that nothing else needs. Those are in [Part XII](../12-apps/intro.md), but only
  when they sit on an [application shelf]{.idx} such as `graphics` or `browsers`. KOReader, on
  `documents`, and `nvtop`, on `sysmon`, stay here, and so does `mpv`, which other players link.

[Which phase lists a port](../../kdos/05-developer/writing-ports.md#which-phase-lists-a-port) names the
application shelves.

## The list, by shelf

The list is the directory `script/phases/42_graphics/packages.d/`, with one file for each shelf:

`wl`
: [wayland](#port-wayland), [wayland-protocols](#port-wayland-protocols), `libdecor`, and tools that work
  with any compositor, such as `wl-clipboard` and `waypipe`.

`x11`
: Xlib and the X extension libraries, and [xwayland](#port-xwayland),
  [the one X server KDOS has](../../kdos/01-philosophy/principles.md#no-xorg-server-and-one-carve-out).

`gpu`
: `libdrm`, `libglvnd`, [mesa](#port-mesa), the [Vulkan]{.idx} loader, [VA-API]{.idx} with the Intel
  media drivers, and GLU, GLEW, GLFW and freeglut.

`graphics-libs`, `image-libs`
: cairo, HarfBuzz, Pango, librsvg, and image libraries such as OpenImageIO.

`audio-io`, `media-frameworks`
: [pipewire](#port-pipewire), [wireplumber](#port-wireplumber), OpenAL and PortAudio; FFmpeg, GStreamer
  and libcamera. PipeWire is here and not in Part IX because it needs FFmpeg and GStreamer.

`game-libs`
: SDL 3, `sdl2-compat` and `sdl12-compat`, which run programs written for SDL 2 and SDL 1.2, and LÖVE.

Smaller chapters
: `input` has [libxkbcommon](#port-libxkbcommon), `base` has `kbd`, `xdg` has `xdg-desktop-portal`, and
  `lang` has OpenJDK, Tk and R. The others hold the libraries of their subject that draw.

`src-system`
: Two of KDOS's own programs. [kdos-tools](#port-kdos-tools) is one program under many names, among them
  the [`kdos` command]{.idx term="kdos (command)"}, the service supervisor
  [`ksvc`]{.idx term="supervisor (ksvc)"} and the login prompt [`kdos-getty`]{.idx}. It is here because it
  needs `kbd` and `wl-clipboard`. [kdos-boxsock](#port-kdos-boxsock) gives each
  [box](../17-appendices/glossary.md#box) a Wayland socket of its own, and needs `wayland`.

## Which ports have full pages

Full pages go to the ports that the display and sound of the system rest on, which
`docs/kfs/data/tier-a.txt` names, and to ports that are unusual or that 20 or more others need, such as
cairo and FFmpeg. The rest have a card. See
[The three tiers](../00-front/reading-a-package-page.md#the-three-tiers).

## See also

- [Audio](../../kdos/03-architecture/session.md#audio): what PipeWire and WirePlumber do in the session
- [Xwayland](../../kdos/04-programs/kwin.md#xwayland): how KWin runs the X server built here

<!-- book-nav -->
---

*Part X. The graphics stack.* Previous: [Part IX. System](../09-system/intro.md) · [Contents](../README.md) · Next: [Part XI. Toolkits](../11-toolkits/intro.md)
