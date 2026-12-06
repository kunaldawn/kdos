---
title: Spec sheet · KDOS
description: The facts about KDOS {{VERSION}}: an independent x86-64 Linux distribution from India with KDE Plasma {{PLASMA}} on Wayland, sysvinit, musl {{MUSL}}, Linux {{LINUX}}, the kpkg package manager and fixed releases, and what it cannot do yet.
icon: terminal
---

<!--
  The spec sheet, /specs/: every field a listing such as DistroWatch asks
  for, in its order, then what KDOS cannot do yet. Every version and count is
  a fact mksite reads from the tree. The format is described at the top of
  script/site/mksite.py.
-->

# Spec sheet

KDOS is an independent Linux distribution: a KDE Plasma desktop on a small base system that KDOS
builds itself. This page puts every fact a review or a listing asks for about KDOS {{VERSION}} in
one place, and then says what it cannot do yet. Each version and count here is read from the
source tree when the page is made.

## At a glance

::: facts
| | |
|---|---|
| OS type | Linux |
| Based on | Independent: every native package is built from source in [its own repository]({{REPO}}), except firmware and the [listed exceptions](book:01-philosophy/why-kdos.md#what-is-not-built-from-source); none comes from another distribution |
| Origin | India |
| Architecture | x86-64 only |
| Desktop | KDE Plasma {{PLASMA}} on Wayland, with KDE Frameworks {{KF}} and KDE Gear {{GEAR}}; Xwayland for X11 programs |
| Category | Desktop, live medium |
| Status | Active: an early release by one person, tested in virtual machines (see [Status and limits](#status-and-limits)) |
| Init | sysvinit {{SYSVINIT}}, running numbered shell scripts, with KDOS's `ksvc` restarting any service that stops; elogind for logins and sessions; no systemd init |
| C library | musl {{MUSL}}, with the GNU userland (coreutils, grep, sed, gawk, findutils and tar) and util-linux, so the everyday commands take the same options as on other Linux systems |
| Kernel | Linux {{LINUX}} |
| Package management | `kpkg`, KDOS's own package manager, written in C, with `kdos update` and Discover over it; {{PORTS}} native packages, called *ports*, every one prebuilt for the release and buildable on the machine from its recipe; packages are `.tar.xz` files |
| Release model | Fixed releases, not rolling: a machine changes version only when it takes the next release |
| Licence | MIT for KDOS's own code, except {{LICENCE_OTHER}}, which derive from other projects and keep their licences; each upstream project's own licence for the rest ([Licence](page:build#licence)) |
| Developer | {{AUTHOR}} |
| Support | [GitHub issues]({{ISSUES}}), for bugs and questions alike; there is no forum or mailing list |
| Release | {{VERSION}}, a live ISO under {{ISO_LIMIT}} that installs to disk |
| Needs | A 64-bit PC with UEFI or BIOS firmware and Secure Boot turned off, 4 GB of memory or more, and {{DISK}} of disk for an install that can undo updates ({{DISK_NOSWAP}} with no swap); a smaller disk, down to about {{DISK_ONE}} with no swap, installs with no undo |
| On the ISO | Plasma with Konsole, Dolphin, Kate, Okular, Gwenview, Ark, Spectacle, Elisa, Haruna, KDE Connect and Discover; Firefox ESR {{FIREFOX}} and VLC; Calligra (Words, Sheets, Stage), GIMP, Kdenlive (without motion tracking), Kwave, Kamoso and KTorrent; eight KDE games and Luanti; RetroArch with five cores, Stella and DOSBox Staging, with no games; the Orca screen reader and BRLTTY for braille displays; the KDOS book; no build tools: the `build-tools` group adds the assembler, the linker, `make` and the rest a compiler needs |
| More software | LibreOffice and Thunderbird install in one step as the `everyday` group, and the larger free games as the `games` group. Beside the ports, applications built from Debian's packages run in containers of their own, called *boxes*: the {{APPS}} that KDOS's catalogue sets up, offered by the installer, Discover and `kdos app`, and, in Discover, most other Debian desktop applications. No Flatpak or Snap |
| Updates | Signed, and only when you ask. When the installer erases a disk of {{DISK}} or more ({{DISK_NOSWAP}} with no swap) with **Two system slots** ticked (the default, which puts the system on LVM, Linux's volume manager), a new release goes into a second copy of the system and is undone by itself if it does not start (on BIOS, a new kernel that fails before its initramfs is not: you pick the previous version from the boot menu); with one slot, it installs over the running system |
| Documentation | [Two books](page:books): the KDOS book, {{PARTS}} parts and {{CHAPTERS}} chapters, on every machine, and *KDOS from Scratch*, with an entry for every package |
:::

::: terminal
kdos version
kdos theme list
:::

## Status and limits

KDOS {{VERSION}} is an early release by one person, developed and tested in virtual machines. It
comes with no warranty and no list of tested hardware, so on real hardware you may be the first to
try your combination of parts. It suits someone at home in a terminal who wants a desktop whose
every part they can read and rebuild. It is the wrong choice if you need broad hardware support,
commercial software or a system that stays out of your way.

Know these before you try it:

- **Dual boot:** the installer does not shrink partitions, so installing beside Windows or another
  Linux takes [manual steps](book:02-user-guide/installation.md#beside-another-system) in Partition Manager and gives one
  system slot, with no undo for updates. On UEFI, KDOS's boot menu gets an entry for the other
  system's loader; on BIOS, KDOS's boot loader takes the disk's boot code, so the other system
  cannot start from that disk.
- **Firmware:** the ISO carries firmware for Intel, AMD, MediaTek and Realtek hardware, for the
  Qualcomm Atheros and Broadcom Wi-Fi and Bluetooth of most laptops, and for the Cirrus and TI
  speaker amplifiers. NVIDIA graphics from the GeForce GTX 950 (second-generation Maxwell) on and
  less common devices need firmware from the network: the installer
  adds it when it has a connection, and `sudo kdos firmware sync` adds it later, over Ethernet, a
  USB-tethered phone or a Wi-Fi card that works.
- **NVIDIA:** the open nouveau and NVK drivers only; there is no proprietary NVIDIA driver.
- **Outside software:** there is no Flatpak or Snap, and programs shipped as glibc binaries, such
  as most commercial software and AppImages, do not run natively: they run in a box or not at all.
  Windows programs have Wine.
- **Language:** every program speaks English only, and Chinese, Japanese and Korean text shows as
  boxes until its fonts are installed: `sudo kdos update install lang-zh` (or `lang-ja`, `lang-ko`).
- **Power:** KDOS offers Sleep (suspend to memory), but waking from it has not been tested on any
  machine, and a
  virtual machine with QEMU's virtio-gpu offers no Sleep, since no resume
  [has been measured on that driver](book:06-reference/known-gaps.md#a-virtio-gpu-machine-is-offered-no-suspend);
  there is no hibernation.
- **Crash reports:** a crashed program shows no crash dialog.
- **Add-on downloads:** Plasma's *Get New* downloads of themes and widgets are switched off; KDOS's
  own wallpapers, colour schemes and widgets come on the ISO.
- **Login screen:** SDDM's Wayland greeter, which its upstream still calls experimental.
- **Updates:** going back to the other slot has been tested on virtual machines with UEFI firmware
  only, never on a real computer's firmware; on BIOS, a new kernel that fails before its initramfs
  is not undone by itself, and you pick the previous version from the boot menu. Moving an installed machine from one published release to the next
  has not been tested yet.
- **Security:** there is no Secure Boot, no SELinux or AppArmor in use, and no security-advisory service;
  fixes reach a machine only with a new release. `kdos cve` lists the installed packages that are
  behind a known fix, offline.

[Known gaps](book:06-reference/known-gaps.md) lists every gap, and
[Status](book:06-reference/status.md) how mature each part is, with the evidence.
