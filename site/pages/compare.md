---
title: How KDOS compares · KDOS
description: KDOS beside Arch, Void, Alpine, Gentoo and Fedora KDE, as of November 2026: init, C library, packages, binary or source, release model, default desktop and whole-system rollback, and what KDOS gives up.
icon: compare
---

<!--
  How KDOS compares, /compare/. The other distributions' cells are the one
  place on the site that states facts this tree cannot check: each says no
  more than that distribution's own pages do, a cell those pages do not
  state outright carries a numbered note saying so, and the Sources section
  names the pages each row was read from. The format is described at the
  top of script/site/mksite.py.
-->

# How KDOS compares

This page puts KDOS beside five distributions people often weigh it against, as of November 2026.
Read it if you are choosing between them. Each of the five does some things better than KDOS, and
[What KDOS gives up](#what-kdos-gives-up) says which. For every choice KDOS made and what it costs,
see [How KDOS differs](book:01-philosophy/how-kdos-differs.md) in the KDOS book.

## Side by side

The table has seven columns. In plain words:

- **Init** is the first program the kernel starts. The kernel is the core of the operating
  system, and init starts everything else.
- **C library** is the code every program is built on. glibc and musl are two C libraries.
- **Packages** names the package manager, which is the tool that installs software, and the
  package file format where one is given.
- **Binary or source** says whether you install ready-made packages or compile them yourself.
- **Releases** says how new versions reach you. A *fixed* distribution comes out in numbered
  versions. A *rolling* one updates its packages continuously, with no numbered versions.
- **Default desktop** is the desktop you get without choosing one.
- **Whole-system rollback** takes the whole system back to the version before an update.

Four names in the KDOS row need a word. `ksvc` is its small service supervisor: it watches each
background service and starts it again if it stops. elogind tracks who is logged in. `kpkg` is
its package manager. A [system slot](book:06-reference/glossary.md#root-slot) is one complete copy
of the system, and an install with two keeps the second so that an update can be undone.

| | Init | C library | Packages | Binary or source | Releases | Default desktop | Whole-system rollback |
|---|---|---|---|---|---|---|---|
| **KDOS** | sysvinit, with `ksvc`; elogind for sessions | musl, with the GNU tools | `kpkg`, `.tar.xz` | Both: every package prebuilt, under a signed index, or built on the machine | Fixed, no set schedule | KDE Plasma on Wayland, with KDE Gear | On an install with two system slots: an update that does not start falls back (5) |
| **Arch Linux** | systemd | glibc | pacman, `.pkg.tar.zst` | Binary; makepkg and the AUR build from source | Rolling | None: you put together your own | Not built in (1) |
| **Void Linux** | runit | glibc or musl | XBPS, `.xbps` | Both: binary, or xbps-src from source | Rolling | None (4); an Xfce live image is offered | Not built in (1) |
| **Alpine Linux** | OpenRC | musl, with BusyBox | apk | Binary; the aports recipes build from source | Fixed: a branch each May and November | None (4) | Not built in (1) |
| **Gentoo** | OpenRC or systemd | glibc or musl | Portage: ebuilds, and GPKG binary packages | Both: source by default, with an official binary package host | Rolling | None (4); a KDE Plasma live image is offered | Not built in (1) |
| **Fedora KDE Plasma Desktop** | systemd | glibc | DNF over RPM | Binary (3) | Fixed: two a year, each updated about 13 months | KDE Plasma, an Edition since Fedora 42 | Not built in (2) |

Some cells say more than the distribution's own pages state outright. These notes say where:

1. None of the project's own pages we read describes a whole-system rollback, and none says there
   is none. Snapshots can be set up by hand with tools of your choice.
2. Fedora's change that made Btrfs the default, in Fedora 33, says there are no automatic snapshots
   or rollbacks. We could not confirm it is unchanged in the current release. Fedora Kinoite, a
   separate atomic edition, keeps the previous system to go back to.
3. Fedora's pages do not say it in words: DNF installs prebuilt RPM packages from Fedora's
   repositories.
4. Read from the download pages, which offer no desktop install. No page states that there is no
   default.
5. Only when the installer erases a whole disk of {{DISK}} or more ({{DISK_NOSWAP}} with no swap)
   with **Two system slots** ticked, which is the default. That puts the system on LVM, the Linux
   layer that divides a disk into volumes. A smaller disk, an install beside another system, or
   that option off gives one slot and no rollback. Going back has been tested on virtual machines
   with UEFI firmware only, never on a real computer's firmware. UEFI and BIOS are the two kinds
   of firmware a PC starts with. The [initramfs](book:06-reference/glossary.md#initramfs) is the
   small archive the kernel unpacks into memory and runs first. On BIOS, a new kernel that fails
   before its initramfs is not undone by itself: you pick the previous version from the boot menu.

## Where KDOS differs

These are the choices that set KDOS apart from the other five.

- **musl with the full GNU tools.** [musl](book:06-reference/glossary.md#musl) and glibc are both
  C libraries, and glibc is the GNU project's. Alpine pairs musl with BusyBox, one program that
  stands in for many of the standard commands. Void and Gentoo offer musl beside glibc. KDOS is
  musl only, with GNU coreutils, grep, sed, gawk, findutils and tar, so the everyday commands take
  the options you know.
- **sysvinit, kept small.** Like OpenRC and runit, it is not systemd. KDOS goes further: there is no
  dependency graph between services, which is a record of which service needs which other one.
  There are only numbered scripts run in order, and each daemon (a program that runs in the
  background) runs under one supervisor, `ksvc`.
- **Source and binary from one tree.** Like Gentoo and Void, any package can be built on the
  machine. Both of those are rolling, so their recipes keep moving. A KDOS release pins every
  recipe and source at one version, so a package built at home comes from the same recipe and
  source as the prebuilt one. KDOS signs the recipe tree and the index of its prebuilt packages,
  and checks each package against that index. There are no USE flags, which are Gentoo's switches
  for build options: a [port](book:06-reference/glossary.md#port), KDOS's name for one piece of
  software and its recipe, is built one way.
- **Plasma without systemd, ready to use.** Fedora KDE ships Plasma on systemd. Void, Alpine and
  Gentoo offer no desktop by default, so you install and set one up yourself. KDOS ships Plasma
  set up, on sysvinit and elogind. It has its own look in {{ACCENTS}} accents, desks (its panel
  layouts) and an optional CRT mode.
- **Updates you can undo.** On an install with two system slots (see note 5), an update is written
  whole into the second slot. If it does not start, it is undone by itself. The same machine
  still installs and builds single packages with `kpkg`. Fedora Kinoite, an image-based edition
  where single packages are layered on top, keeps the previous system too, for you to go back to.
- **Written down.** [Two books](page:books) describe the whole system as it is in the source tree,
  and every machine carries one of them offline.

## What KDOS gives up

KDOS is younger and smaller than every distribution on this page, and that is the largest
difference. Each of the five has a team, years of users and documentation shaped by them. KDOS is
one person's work, tested in virtual machines, with no tested hardware list. Beyond that:

- **Hardware.** x86-64 only, the open NVIDIA drivers only, and no Secure Boot: its boot loader is
  not signed. Secure Boot is the firmware feature that starts only signed boot loaders.
- **Software from elsewhere.** No Snap. Flatpak, a format that packages an application for many
  distributions, is included, but you add a source such as Flathub yourself. Programs shipped as glibc binaries do not run natively. They run in a
  [box](book:06-reference/glossary.md#box), a container which is Debian inside, or not at all.
- **Security.** No SELinux or AppArmor in use. These are two kernel features that confine a
  program by policy. There is no security-advisory service, and fixes arrive only with a new
  release.
- **What expects systemd.** No socket activation, which is systemd starting a service when
  something first connects to it, and no crash dialog when a program crashes.
- **Language.** Every program speaks English only.

Which one suits you depends on what you want:

- If you want the newest packages the day they are released, Arch is built for that.
- If you want a small musl system, Alpine and Void are built for that, and KDOS's full GNU tools
  and Plasma make it the larger system.
- If you want to choose every build option, Gentoo's USE flags give you that.
- If you want Plasma on a widely tested system, Fedora KDE is the safer choice.
- KDOS is for someone who wants a complete Plasma desktop whose every part they can read and
  rebuild, and who does not mind being early.

[Status and limits](page:specs#status-and-limits) lists the rest, and
[What you give up](book:01-philosophy/how-kdos-differs.md#what-you-give-up) states each cost in full.

## Sources

These are the pages each row was read from, in November 2026. Every one is that distribution's
own. If one has changed, please [open an issue]({{ISSUES}}).

- **Arch Linux:** [About](https://archlinux.org/about/),
  [systemd as the default](https://archlinux.org/news/systemd-is-now-the-default-on-new-installations/),
  [glibc](https://archlinux.org/packages/core/x86_64/glibc/),
  [zstd packages](https://archlinux.org/news/now-using-zstandard-instead-of-xz-for-package-compression/)
- **Void Linux:** [home](https://voidlinux.org/),
  [About](https://docs.voidlinux.org/about/index.html),
  [live images](https://docs.voidlinux.org/installation/live-images/index.html),
  [void-packages](https://github.com/void-linux/void-packages)
- **Alpine Linux:** [About](https://alpinelinux.org/about/),
  [Releases](https://alpinelinux.org/releases/),
  [Downloads](https://alpinelinux.org/downloads/),
  [apk](https://docs.alpinelinux.org/user-handbook/0.1a/Working/apk.html),
  [aports](https://github.com/alpinelinux/aports)
- **Gentoo:** [Stage files](https://wiki.gentoo.org/wiki/Handbook:AMD64/Installation/Stage),
  [Downloads](https://www.gentoo.org/downloads/amd64/),
  [Binary packages](https://wiki.gentoo.org/wiki/Binary_package_guide),
  [Binary host](https://wiki.gentoo.org/wiki/Gentoo_Binary_Host_Quickstart),
  [FAQ](https://wiki.gentoo.org/wiki/FAQ)
- **Fedora KDE Plasma Desktop:** [Fedora KDE](https://fedoraproject.org/kde/),
  [the Edition](https://fedoraproject.org/wiki/Changes/Promote_KDE_Plasma_Desktop_variant_to_Edition),
  [systemd](https://fedoraproject.org/wiki/Features/systemd),
  [glibc](https://packages.fedoraproject.org/pkgs/glibc/glibc/),
  [DNF 5](https://fedoraproject.org/wiki/Changes/SwitchToDnf5),
  [Btrfs by default](https://fedoraproject.org/wiki/Changes/BtrfsByDefault),
  [Kinoite](https://fedoraproject.org/atomic-desktops/kinoite/)
- **KDOS:** [How KDOS differs](book:01-philosophy/how-kdos-differs.md),
  [Packages](book:03-architecture/packaging.md#packages),
  [A/B slot selection](book:03-architecture/boot-and-init.md#ab-slot-selection)
