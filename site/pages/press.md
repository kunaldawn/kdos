---
title: Press kit · KDOS
description: Descriptions of KDOS in 50, 100 and 250 words, the key facts, the logo, banner, penguin and book covers in every accent, every screenshot full size, and how to reach the author.
icon: press
---

<!--
  The press kit, /press/. The format is described at the top of
  script/site/mksite.py. The three descriptions are counted after the facts
  are filled in: keep each at its number of words.
-->

# Press kit

This page is for anyone writing about KDOS {{VERSION}}: a journalist, a reviewer, or the editor of
a software listing. It gathers what you need in one place:

- descriptions of KDOS at three lengths, ready to quote;
- the key facts in one table;
- the logo, the penguin and the book covers;
- every screenshot at full size;
- how to reach the author.

You may quote the descriptions and the facts, and use the artwork and the screenshots, to write
about KDOS. [Using the artwork](#using-the-artwork) gives the licences of the pictures, and
[Components with redistribution limits](#components-with-redistribution-limits) names the parts
of KDOS itself that may not be sold.

## Descriptions

Pick the length that fits your space. The descriptions use a few technical names, and the book's
glossary explains each one:

- [musl](book:06-reference/glossary.md#musl) is the C library KDOS uses. A C library is the code
  almost every program links to reach the kernel.
- [sysvinit](book:06-reference/glossary.md#sysvinit) provides PID 1, the first process the kernel
  starts.
- A [box](book:06-reference/glossary.md#box) is a container that one application runs in.

### In 50 words

KDOS (Kool Desktop Operating System) is an independent Linux distribution, built from source and
shipped prebuilt. Its desktop is KDE Plasma {{PLASMA}} on Wayland, over musl and sysvinit. Updates
are signed, and a large whole-disk install can undo one. Two free books describe it. It is an
early, one-person release.

### In 100 words

KDOS is an independent Linux distribution for 64-bit PCs. One person makes it from source. It is an
early release, tested in virtual machines. Its C library is musl with the GNU tools, PID 1 is
sysvinit, and the desktop is KDE Plasma {{PLASMA}} on Wayland. All {{PORTS}} packages are prebuilt;
any can be built locally. Debian applications run in their own containers. Updates are signed. On
an install that erases a large enough disk, an update goes into a second system slot, so one
that fails to start is undone. Two books describe it; every machine carries one offline.

### In 250 words

KDOS, the Kool Desktop Operating System, is an independent Linux distribution for 64-bit x86 PCs.
Every program is compiled from the recipes in one repository (firmware and a few
[listed](book:01-philosophy/why-kdos.md#what-is-not-built-from-source) files aside). Every
upstream source is pinned by its SHA-256 checksum and archived. Once the sources and build
container are fetched, the system builds offline.

The base is unusual for a desktop. The C library is musl, paired with the GNU userland so everyday
commands behave as they do elsewhere. PID 1 is sysvinit with numbered shell scripts,
`ksvc` supervises the services and elogind runs the logins; there is no systemd init. On top is
KDE Plasma {{PLASMA}} with KDE Gear, on Wayland only. One look runs from the boot menu to the
lock screen, in {{ACCENTS}} colour schemes and an optional CRT mode.

Software comes three ways. Any of {{PORTS}} packages comes prebuilt from a signed server. The same
package can be built locally. A Debian application runs in a box, a container of its own. Discover
lists all three together. On an install that erases a large enough disk, an update is written
whole into a second system slot, and the machine goes back if the new one does not start.

Two books describe KDOS. The KDOS book, which every machine carries offline, explains how each part
works and why. *KDOS from Scratch* builds the system phase by phase, with a page for every package.
KDOS {{VERSION}} is an early release by one person, tested in virtual machines.

## Key facts

The table below gives the facts a listing or a review needs. Each version number is the one this
release ships.

::: facts
| | |
|---|---|
| Name | KDOS, the Kool Desktop Operating System |
| Release | {{VERSION}}, a live ISO under {{ISO_LIMIT}} that installs to disk |
| Based on | Independent: built from source in [its own repository]({{REPO}}) |
| Architecture | x86_64, UEFI or BIOS, with Secure Boot turned off |
| Desktop | KDE Plasma {{PLASMA}} on Wayland, with KDE Frameworks {{KF}} and KDE Gear {{GEAR}} |
| Init and C library | sysvinit {{SYSVINIT}} and musl {{MUSL}} |
| Kernel | Linux {{LINUX}} |
| Packages | {{PORTS}} packages, every one prebuilt for the release |
| Updates | Signed; on a whole-disk install of {{DISK}} or more, written to a second system slot and undone if it does not start (tested in virtual machines only) |
| Status | An early release by one person, tested in virtual machines; [what does not work yet](page:specs#status-and-limits) |
| Documentation | Two books: the KDOS book, {{PARTS}} parts and {{CHAPTERS}} chapters, and *KDOS from Scratch* |
| Developer | {{AUTHOR}}, India |
| Licence | MIT for KDOS's own code, with [named exceptions](page:build#licence); each upstream project's own licence for the rest. A few components on the ISO [may not be sold](#components-with-redistribution-limits) |
:::

For more detail, [the spec sheet](page:specs) has every fact, and
[How KDOS compares](page:compare) sets KDOS beside other distributions.

## Two books

KDOS is written down in two books. They are changed in the same commit as the code they describe;
a commit is one saved change in the project's history. The online copies follow the development
tree, and every release carries its own copy.

- [The KDOS book](book:README.md) explains how every part of the system works and why it is built
  that way, from the first boot to the build. It is on every installed machine, offline, as the
  `kdos-doc` package.
- [*KDOS from Scratch*](kfs:) builds the system from nothing, phase by phase. It has an entry for
  every package, which gives the package's source and its build commands. Where a package needs
  flags or patches, the entry gives the reasons for them. The book is also [a PDF](kfs:kfs.pdf).

[The books](page:books) page has their contents and where to start reading.

## Logo, banner and penguin

This section holds the artwork you can put beside an article. An
[accent](book:06-reference/glossary.md#accent) is one of KDOS's colour palettes, and every picture
comes as a PNG in each of the {{ACCENTS}} accents:

- the wordmark and the penguin are on a transparent ground;
- the accent cards and the book covers are on their accent's own ground.

Select a picture to open it full size.

### The wordmark

::: artkit
banner
:::

### The penguin

::: artkit
penguin
:::

### The accents

::: artkit
accent
:::

## Book covers

The covers of the two books, in every accent.

### The KDOS book

::: artkit
cover-book
:::

### KDOS from Scratch

::: artkit
cover-kfs
:::

## Screenshots

Every picture shows KDOS {{VERSION}} running in a virtual machine. Select one to open it full
size. The file that opens is the full-size WebP. [The tour](page:tour) has the same pictures in the
order a new user meets them.

::: gallery
colour: phosphor-mode greeter
group: Boot and login
limine splash welcome greeter lock-screen
group: The desktop
desktop start-menu overview krunner desk-dock desk-tiling
group: Applications
terminal dolphin kate okular discover discover-app
group: Accents and Phosphor mode
settings-look accent-bone accent-amber accent-phosphor accent-ice accent-norton accent-borland accent-perfect accent-paper phosphor-mode
group: The installer
installer-welcome installer-disk installer-look
group: Terminal and console
kdos-command console kdos-bb kdos-bb-face
:::

## Using the artwork

This section says where the pictures come from and what licence covers them.

The wordmark, penguin, accent cards and covers are drawn by a script,
[`site/art/genart.py`](repo:site/art/genart.py), from KDOS's own palette, logo and boot-splash
penguin. They are files of the KDOS repository, whose [licence](repo:LICENSE) is MIT. No other
licence is stated for them.

The screenshots also show KDE Plasma and other upstream programs, which keep their own licences.

If you want to use the artwork or the screenshots for something other than writing about KDOS,
ask first in an [issue on GitHub]({{ISSUES}}).

## Components with redistribution limits

Anyone may download KDOS, copy it and give it away. A few components on the ISO are under
licences that limit how they, and so a copy of the ISO, may be passed on:

- **Not for sale:** {{LIMIT_SALE}}. Their licences forbid selling them, charging a fee for
  distributing them or putting them in a commercial product, so a copy of the ISO that is sold
  has to leave them out.
- **Unmodified binaries:** {{LIMIT_BINARY}}, the firmware and processor microcode. Many of their
  files may be passed on only unmodified.
- **Conditions on use:** {{LIMIT_OTHER}}. Their licences grant no patent licence, or license the
  files a package is built from for a stated purpose only.

The [spec sheet](page:specs#components-with-redistribution-limits) says more about each kind.

## Contact

KDOS is made by {{AUTHOR}}. If you have a question, want an interview or have found something to
correct, open an [issue on GitHub]({{ISSUES}}). You can also find the author on GitHub as
[kunaldawn](https://github.com/kunaldawn).
