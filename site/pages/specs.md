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

This page is for anyone who wants the facts about KDOS {{VERSION}} in one place, whether you are
writing a review, filling in a listing or deciding if KDOS will run on your computer.

KDOS is an independent Linux distribution. It is a KDE Plasma desktop on a small base system that
KDOS builds itself. The table below gives the facts, and the section after it says what KDOS
cannot do yet. Each version and count here is read from the source tree when the page is made.

## At a glance

Each row answers one question a review or a listing asks about the system.

::: facts
| | |
|---|---|
| OS type | Linux |
| Based on | Independent. Every native package is built from source in [its own repository]({{REPO}}), except firmware and the [listed exceptions](book:01-philosophy/why-kdos.md#what-is-not-built-from-source); none comes from another distribution |
| Origin | India |
| Architecture | x86-64 only |
| Desktop | KDE Plasma {{PLASMA}} on Wayland, with KDE Frameworks {{KF}} and KDE Gear {{GEAR}}. Wayland is the display system that puts windows on the screen. Xwayland runs X11 programs, which are those written for the older Linux display system |
| Category | Desktop, live medium |
| Status | Active: an early release by one person, tested in virtual machines (see [Status and limits](#status-and-limits)) |
| Init | sysvinit {{SYSVINIT}}. An init is the first program the kernel starts. This one runs numbered shell scripts, with KDOS's `ksvc` restarting any service that stops. elogind keeps track of logins and sessions; no systemd init |
| C library | musl {{MUSL}}. A C library is the code almost every program links to reach the kernel. KDOS pairs it with the GNU userland (coreutils, grep, sed, gawk, findutils and tar) and util-linux, so the everyday commands take the same options as on other Linux systems |
| Kernel | Linux {{LINUX}} |
| Package management | `kpkg`, KDOS's own package manager, written in C, with `kdos update` and Discover over it. There are {{PORTS}} native packages, called *ports*. Every one is prebuilt for the release, and you can also build it on the machine from its recipe, the files that describe its build. Packages are `.tar.xz` files |
| Release model | Fixed releases, not rolling: a machine changes version only when it takes the next release |
| Licence | MIT for KDOS's own code, except {{LICENCE_OTHER}}, which derive from other projects and keep their licences; each upstream project's own licence for the rest ([Licence](page:build#licence)). A few components on the ISO may not be sold ([Components with redistribution limits](#components-with-redistribution-limits)) |
| Developer | {{AUTHOR}} |
| Support | [GitHub issues]({{ISSUES}}), for bugs and questions alike; there is no forum or mailing list |
| Release | {{VERSION}}, a live ISO under {{ISO_LIMIT}} that installs to disk. A live ISO is a disc image that starts the system without installing it |
| Needs | A 64-bit PC with UEFI or BIOS firmware and Secure Boot turned off, and 4 GB of memory or more. UEFI and BIOS are the two kinds of software built into a PC that start it, and Secure Boot is a UEFI setting that lets only signed boot software start. An install that can undo updates needs {{DISK}} of disk ({{DISK_NOSWAP}} with no swap; swap is disk space the system uses as extra memory). A smaller disk, down to about {{DISK_ONE}} with no swap, installs with no undo |
| On the ISO | Plasma with Konsole, Dolphin, Kate, Okular, Gwenview, Ark, Spectacle, Elisa, Haruna, KDE Connect and Discover. Firefox ESR {{FIREFOX}} and VLC. Calligra (Words, Sheets, Stage), GIMP, Kdenlive (without motion tracking), Kwave, Kamoso and KTorrent. Eight KDE games and Luanti. The emulators RetroArch with five cores, Stella and DOSBox Staging, with no games. The Orca screen reader and BRLTTY for braille displays. The KDOS book. There are no build tools: the `build-tools` group adds the assembler, the linker, `make` and the rest a compiler needs |
| More software | LibreOffice and Thunderbird install in one step as the `everyday` group, and the larger free games as the `games` group. Beside the ports, applications built from Debian's packages run in containers of their own, called *boxes*. A container keeps a program and the system files it needs apart from the rest of the system. The boxed applications are the {{APPS}} that KDOS's catalogue sets up, offered by the installer, Discover and `kdos app`, and, in Discover, most other Debian desktop applications. Flatpak is on the ISO with no source set up: [add Flathub](book:02-user-guide/applications.md#flatpaks) to use it. No Snap |
| Updates | Signed, and only when you ask. An install with two system slots puts a new release into a second copy of the system, and undoes it by itself if it does not start. You get two slots when the installer erases a disk of {{DISK}} or more ({{DISK_NOSWAP}} with no swap) with **Two system slots** ticked (the default, which puts the system on LVM, Linux's volume manager). There is one exception: on BIOS, a new kernel that fails before its initramfs is not undone, and you pick the previous version from the boot menu. The initramfs is the small archive the kernel unpacks into memory and runs first. With one slot, a new release installs over the running system |
| Documentation | [Two books](page:books): the KDOS book, {{PARTS}} parts and {{CHAPTERS}} chapters, on every machine, and *KDOS from Scratch*, with an entry for every package |
:::

Two commands report some of these facts on a running system. `kdos version` says which release of
KDOS this is, with its kernel, C library, userland, session and accent. An accent is the colour
set the whole system wears, and `kdos theme list` prints the accents and marks the one in force
with `*`.

::: terminal
kdos version
kdos theme list
:::

## Status and limits

KDOS {{VERSION}} is an early release by one person, developed and tested in virtual machines,
which are computers imitated by software. It comes with no warranty and no list of tested
hardware, so on real hardware you may be the first to try your combination of parts.

It suits someone at home in a terminal who wants a desktop whose every part they can read and
rebuild. It is the wrong choice if you need broad hardware support, commercial software or a
system that stays out of your way.

Know these before you try it:

- **Dual boot:** the installer adds KDOS in free space and does not shrink partitions, so you [make
  the room first](book:02-user-guide/installation.md#beside-another-system), in Windows itself. It
  needs UEFI. On legacy BIOS you make the partitions by hand, and KDOS's boot loader takes the
  disk's boot code, so the other system cannot start from that disk.
- **Firmware:** many devices work only after the system loads a small program, called firmware,
  into them. The ISO carries firmware for Intel, AMD, MediaTek and Realtek hardware and for the
  Qualcomm Atheros, Broadcom, Marvell and TI Wi-Fi and Bluetooth of most laptops, and NVIDIA's
  for the GeForce GTX 950 to the RTX 40. An NVIDIA RTX 50, the Cirrus and TI speaker amplifiers of some
  laptops and less common devices need firmware from the network. The installer adds it when it
  has a connection, and `sudo kdos firmware sync` adds it later, over Ethernet, a USB-tethered
  phone or a Wi-Fi card that works. (`sudo` runs a command as the administrator.)
- **NVIDIA:** the open nouveau and NVK drivers only; there is no proprietary NVIDIA driver.
- **Outside software:** Flatpak, a format that delivers applications to any Linux distribution,
  works once you add a source such as Flathub. There is no Snap. Programs shipped as glibc
  binaries, such as most commercial software and AppImages, do not run natively: they run in a box
  or not at all, and opening an AppImage offers to make the box. glibc is the C library most Linux
  distributions use, and KDOS uses musl. Windows programs have Wine.
- **Language:** every program speaks English only. Chinese, Japanese and Korean text shows as
  boxes until its fonts are installed: `sudo kdos update install lang-zh` (or `lang-ja`,
  `lang-ko`) installs them.
- **Power:** KDOS offers Sleep (suspend to memory), but waking from it has not been tested on any
  machine. A virtual machine with QEMU's virtio-gpu offers no Sleep, since no resume
  [has been measured on that driver](book:06-reference/known-gaps.md#a-virtio-gpu-machine-is-offered-no-suspend).
  Hibernation, which is suspend to disk, is offered where the disk swap is as large as memory, and
  has been tested in QEMU only.
- **Crash reports:** a crashed program shows no crash dialog.
- **Add-on downloads:** Plasma's *Get New* downloads of themes and widgets are switched off; KDOS's
  own wallpapers, colour schemes and widgets come on the ISO.
- **Login screen:** SDDM's Wayland greeter, which its upstream still calls experimental. SDDM is
  the program that shows the login screen, and the greeter is that screen.
- **Updates:** going back to the other slot has been tested on virtual machines with UEFI firmware
  only, never on a real computer's firmware. On BIOS, a new kernel that fails before its initramfs
  is not undone by itself, and you pick the previous version from the boot menu. Moving an
  installed machine from one published release to the next has not been tested yet.
- **Security:** there is no Secure Boot, no SELinux or AppArmor in use, and no security-advisory
  service; fixes reach a machine only with a new release. SELinux and AppArmor are kernel features
  that limit what each program may do. `kdos cve` lists the installed packages that are behind a
  known fix, offline.

[Known gaps](book:06-reference/known-gaps.md) lists every gap, and
[Status](book:06-reference/status.md) how mature each part is, with the evidence.

## Components with redistribution limits

Anyone may download KDOS {{VERSION}}, copy it and give it away. A few components on the ISO are
under licences that limit how they may be passed on, and so limit how a copy of the ISO may be
passed on. They fall into three kinds:

- **Not for sale:** {{LIMIT_SALE}}. Their licences let anyone copy them and give them away, but
  not sell them, charge a fee for distributing them or put them in a commercial product. A copy
  of the ISO that is sold, or that comes with something sold, has to leave them out.
- **Unmodified binaries:** {{LIMIT_BINARY}}. These carry firmware from the linux-firmware
  collection and Intel's processor microcode. Many of their files may be passed on only as the
  unmodified binary files, and some may not be reverse engineered.
- **Conditions on use:** {{LIMIT_OTHER}}. They may be passed on freely, but their licences grant
  no patent licence, or license the specification files a package is built from only for
  implementing and evaluating that specification.

Every other component is under its upstream project's licence, and none of those forbids selling
it or passing it on. On a KDOS machine, `kpkg info <port>` names a package's licence and
`/usr/share/licenses/<port>/` holds the texts.
