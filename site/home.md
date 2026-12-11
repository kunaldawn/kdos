---
title: KDOS — Kool Desktop Operating System
description: KDOS is an independent Linux distribution built from source: KDE Plasma on Wayland, musl and sysvinit underneath, signed updates you can undo, {{PORTS}} prebuilt packages, and two free books on how it works and how it is built.
readme: 1
---

<!--
  kdos.dev's homepage, and the start of README.md. script/site/mksite.py
  writes both from site/ (`make site`); `make sitecheck` fails while
  README.md is not what site/ makes. The format is described at the top of
  mksite.py, and every fact in double braces is one its facts() reads from
  the tree: never type a version or a count here.
-->

::: hero
subtitle: Kool Desktop Operating System
pitch: An independent Linux distribution built from source. It has the KDE Plasma desktop, a retro look in {{ACCENTS}} colour schemes and updates you can undo, and two free books explain all of it.
button: Download KDOS {{VERSION}} | {{RELEASE_URL}}
button: Read the books | page:books
note: x86-64 · UEFI or BIOS · a live ISO under {{ISO_LIMIT}}
:::

::: badges
from-source no-systemd musl-inside plasma wayland ab-updates kpkg phosphor
:::

## What makes it different

KDOS is not based on Debian, Arch, Fedora or any other distribution. It builds every package it
ships from source, the readable code that programmers write and a program is made from. The only
exceptions are firmware and a few others, and they are listed.

KDOS also makes choices that most distributions do not, and each choice has a cost. The book goes
through them one by one: [How KDOS differs](book:01-philosophy/how-kdos-differs.md).

::: tiles
### Built from source
icon: code
link: page:features#built-from-source
Every package in a release is compiled from a recipe, which says where a program's source comes from and how to build it. All the recipes are in one public repository. The exceptions are firmware and a few others, which are listed. Every source a recipe uses is checked by its hash, a fingerprint that shows the file is the right one, and archived.

### No systemd init
icon: terminal
link: page:features#no-systemd-init
Most distributions start with systemd, a large program that brings the system up and runs its background services. KDOS starts with sysvinit, a much smaller one, and shell scripts you can read. A separate program, elogind, gives Plasma the logins and sessions it needs.

### Plasma, the KDOS way
icon: window
link: page:features#plasma-the-kdos-way
The desktop is KDE Plasma {{PLASMA}} on Wayland, the display system that puts windows on the screen, with KDE's applications (KDE Gear {{GEAR}}). KDOS adds its own settings pages, widgets, effects and look.

### Updates you can undo
icon: slots
link: page:features#updates-you-can-undo
On a whole-disk install of {{DISK}} or more, KDOS keeps a second copy of the system. An update is written whole into that second copy. If the updated copy does not start, the computer goes back to the version that worked.

### Software three ways
icon: package
link: page:features#software-three-ways
You can get software in three ways. Install any of {{PORTS}} packages prebuilt. Build one on your own machine from its recipe. Or run a Debian application in a container of its own, kept apart from the rest of the system, which KDOS calls a box.

### Signed end to end
icon: shield
link: page:features#signed-end-to-end
The recipes, the package list, every package and every update are signed. A signature shows who made a file and that nobody has changed it since. Your machine checks the signature before it installs anything.
:::

## See it

Every picture is KDOS {{VERSION}}, photographed in a virtual machine, which is a computer
simulated inside a program. The [tour](page:tour) has all of them, with captions.

::: strip
link: page:tour
splash greeter phosphor-mode desk-tiling discover accent-amber
:::

## Everything written down

Two books describe how KDOS works and how it is built. Both are free to read online, where they
are updated as KDOS changes. Every KDOS machine also carries the KDOS book for its own release.

::: books
### The KDOS book
cover: book
link: book:README.md
button: Read the KDOS book | book:README.md
Start here. It says what KDOS is and why it is built this way, how to install and use it, and how every part works. It is on every KDOS machine and opens offline with `kdos-doc`.

### KDOS from Scratch
cover: kfs
link: kfs:
button: Read KDOS from Scratch | kfs:
button: KDOS from Scratch as PDF | kfs:kfs.pdf
For readers who want to see how KDOS is built. It goes step by step, in the manner of *Linux From Scratch*, with an entry for every package, and it has the commands for looking after a running machine.
:::

## Try KDOS

::: html
KDOS {{VERSION}} is a live ISO under {{ISO_LIMIT}}. An ISO is one file that holds the whole
system, and a live ISO is one a computer can start from. Boot it from a USB stick or in a virtual
machine and try it without installing anything; what you change there is normally lost at
power-off. Install it to a disk when you want to keep it.

It needs a 64-bit PC with UEFI or BIOS firmware and Secure Boot turned off, and 4 GB of memory
or more. Secure Boot is a firmware setting that starts only software signed for it, and KDOS's
boot loader is not signed for Secure Boot. An install that can roll back an update needs a disk
of {{DISK}} or more ({{DISK_NOSWAP}} without swap). Swap is disk space the system uses when
memory runs short.
:::

KDOS {{VERSION}} is an early release made by one person and tested in virtual machines.
[Status and limits](page:specs#status-and-limits) says what works and what does not work yet.

::: actions
button: Download KDOS {{VERSION}} | {{RELEASE_URL}}
button: Install guide | page:download#install
button: Verify the download | page:download#check-it
:::

## Latest release

::: latest
:::

Every release has a page of its own under [News](page:news).
