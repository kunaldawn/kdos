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
pitch: An independent Linux distribution built from source, with the KDE Plasma desktop, a retro look in {{ACCENTS}} colour schemes and updates you can undo, all explained in two free books.
button: Download KDOS {{VERSION}} | {{RELEASE_URL}}
button: Read the books | page:books
note: x86-64 · UEFI or BIOS · a live ISO under {{ISO_LIMIT}}
:::

::: badges
from-source no-systemd musl-inside plasma wayland ab-updates kpkg phosphor
:::

## What makes it different

KDOS is not based on Debian, Arch, Fedora or any other distribution: every package it ships,
apart from firmware and a few listed exceptions, is built from source by KDOS itself. It also makes choices most distributions do not, and each has a
cost. The book goes through them one by one:
[How KDOS differs](book:01-philosophy/how-kdos-differs.md).

::: tiles
### Built from source
icon: code
link: page:features#built-from-source
Every package in a release is compiled from a recipe in one public repository, apart from firmware and a few other listed exceptions, and every source it uses is checked by its hash and archived.

### No systemd init
icon: terminal
link: page:features#no-systemd-init
Most distributions start with systemd. KDOS starts with sysvinit and shell scripts you can read, and elogind gives Plasma the logins and sessions it needs.

### Plasma, the KDOS way
icon: window
link: page:features#plasma-the-kdos-way
KDE Plasma {{PLASMA}} on Wayland with KDE's applications (KDE Gear {{GEAR}}), plus KDOS's own settings pages, widgets, effects and look.

### Updates you can undo
icon: slots
link: page:features#updates-you-can-undo
On a whole-disk install of {{DISK}} or more, an update is written whole into a second copy of the system, and if it does not start, the computer goes back to the version that worked.

### Software three ways
icon: package
link: page:features#software-three-ways
Install any of {{PORTS}} packages prebuilt, build one on your own machine from its recipe, or run a Debian application in a container of its own, which KDOS calls a box.

### Signed end to end
icon: shield
link: page:features#signed-end-to-end
The recipes, the package list, every package and every update are signed, and your machine checks the signature before it installs anything.
:::

## See it

Every picture is KDOS {{VERSION}}, photographed in a virtual machine. The
[tour](page:tour) has all of them, with captions.

::: strip
link: page:tour
splash greeter phosphor-mode desk-tiling discover accent-amber
:::

## Everything written down

Two books describe how KDOS works and how it is built. Both are free to read online, where they
are updated as KDOS changes, and every KDOS machine carries the KDOS book for its own release.

::: books
### The KDOS book
cover: book
link: book:README.md
button: Read the KDOS book | book:README.md
What KDOS is and why it is built this way, how to install and use it, and how every part works. It is on every KDOS machine and opens offline with `kdos-doc`.

### KDOS from Scratch
cover: kfs
link: kfs:
button: Read KDOS from Scratch | kfs:
button: KDOS from Scratch as PDF | kfs:kfs.pdf
How KDOS is built, step by step, in the manner of *Linux From Scratch*, with an entry for every package, and the commands for looking after a running machine.
:::

## Try KDOS

::: html
KDOS {{VERSION}} is a live ISO under {{ISO_LIMIT}}. Boot it from a USB stick or in a virtual
machine and try it without installing anything; what you change there is normally lost at power-off. Install
it to a disk when you want to keep it. It needs a 64-bit PC
with UEFI or BIOS firmware and Secure Boot turned off, and 4 GB of memory or more. An install that can roll
back an update needs a disk of {{DISK}} or more ({{DISK_NOSWAP}} without swap).
:::

KDOS {{VERSION}} is an early release by one person, tested in virtual machines:
[Status and limits](page:specs#status-and-limits) says what works and what does not yet.

::: actions
button: Download KDOS {{VERSION}} | {{RELEASE_URL}}
button: Install guide | page:download#install
button: Verify the download | page:download#check-it
:::

## Latest release

::: latest
:::

Every release has a page of its own under [News](page:news).
