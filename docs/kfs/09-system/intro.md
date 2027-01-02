# System

<!-- kfs:phase 41_system -->

`41_system` installs every [port](../17-appendices/glossary.md#port) that works without graphics: the
services the machine starts, networking, storage, the command line, codecs, fonts, and libraries for
science, radio and hardware. It is the phase with the most ports. It also packages KDOS's own base files,
package manager and installer.

The package pages follow, grouped by [shelf](../17-appendices/glossary.md#shelf). Within a shelf they are
in the order [kpkgdepends]{.idx} builds them.

## What belongs here

A port is here when neither it nor anything in its [dependency closure]{.idx} is one of these:

- Wayland or Xlib (`libX11`);
- Mesa or libdrm;
- cairo or Pango;
- GStreamer, FFmpeg or PipeWire;
- a toolkit: GTK, Qt, wxWidgets, FLTK or Motif.

What the port is for does not count. A terminal game or a text browser is here, and its shelf's other
ports are in Parts X to XII. In the same way the `x11` chapter holds the X protocol headers and the XCB
libraries, `gpu` the Vulkan headers and shader compilers, and `gtk` GLib and dconf. See
[Which phase lists a port](../../kdos/05-developer/writing-ports.md#which-phase-lists-a-port).

## The list, by shelf

The list is the directory `script/phases/41_system/packages.d/`. It has one file for each shelf,
`src-system.txt` and `src-art.txt` for KDOS's own programs, and the [order file](#the-order-file). The
chapters fall into these groups:

The machine itself
: `base` (D-Bus, the system logger, `snooze`, procps), `auth` (PAM, polkit, elogind, turnstile, sudo),
  `boot` (Limine, firmware, microcode), `disk` and `filesystem`, `containers` (`crun` and what else
  podman runs on), and `network` (NetworkManager, nftables, `chrony`, VPN clients).

Libraries
: `base-libs`, `devlibs`, `formats`, `database`, `archiver`, `crypto`, `net-libs` and `i18n`.

The command line
: `shells`, `cli`, `files`, `sysmon`, `editors`, `mail`, `chat`, `transfer`, `servers` and `net-diag`.

Codecs and media
: The `audio-*` shelves, `music-libs`, `video-libs`, `image-libs`, and `fonts`, which also holds FreeType
  and Fontconfig. ALSA is here, and PipeWire is in Part X.

Science and hardware
: `sci-libs`, `math`, `astronomy`, `bioscience`, `gis`, `eda`, `embedded`, `sdr-hw`, `sdr`, `hamradio`,
  `hardware`, `mobile`, `optical` and `ai`.

KDOS's own programs have the last two chapters. `src-art` holds the theme generator, the icons, the
wallpapers, the boot splash and the `kdos-bb` demo. `src-system` holds:

- [kdos-kpkg](#port-kdos-kpkg), the package manager
- [kdos-base-files](#port-kdos-base-files), the package of [`fs/`](../01-preparing/fs-overlay.md)
- [kdos-installer](#port-kdos-installer), the installer
- [kdos-pack](#port-kdos-pack) and [kdos-boxinit](#port-kdos-boxinit), for
  [packs](../17-appendices/glossary.md#pack) and [boxes](../17-appendices/glossary.md#box)
- [kdos-stubld](#port-kdos-stubld), which answers when you start a glibc program: it says that the program
  cannot run on KDOS itself, and that a box can run it
- [kdos-doc](#port-kdos-doc) and [kdos-kfs](#port-kdos-kfs), the two books

## The order file

[`00-order.txt`]{.idx} is read before every shelf's file. Name ports there when they must install in an
order that `depends =` cannot express:

<!-- kfs:include script/phases/41_system/packages.d/00-order.txt -->

Two cases need it. Two ports install the same path, or one takes a path from another through
[`replaces =`]{.idx term="replaces"} and must come after it. It is also the only file of the list that may
name a port an earlier phase installed.

Each name costs time. With [`--port-jobs`]{.idx}, the ports in this file, and those the order puts among
them, build one at a time, and nothing else starts until they are done. kdosbuild tells you when a pair
has to be added (see
[Building a package phase by level](../../kdos/05-developer/build-system.md#building-a-package-phase-by-level)).

## Which ports have full pages

The ports the system is built around have a full page with a note of our own, and
`docs/kfs/data/tier-a.txt` names them. Another port has a full page when it is unusual: it carries a
patch or a vendor bundle, has a long `build.sh`, or is needed by 20 or more ports. The rest have a card.
See [The three tiers](../00-front/reading-a-package-page.md#the-three-tiers).

## See also

- [The userland: `40_lang` to `44_apps`](../../kdos/05-developer/how-kdos-is-built.md#the-userland-40_lang-to-44_apps): the five phases in the whole build
- [The ports catalogue](../../kdos/06-reference/ports-catalogue.md#the-shelves): every shelf and its ports

<!-- book-nav -->
---

*Part IX. System.* Previous: [Part VIII. Languages](../08-lang/intro.md) · [Contents](../README.md) · Next: [Part X. The graphics stack](../10-graphics/intro.md)
