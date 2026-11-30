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

What a writer, reviewer or listing needs about KDOS {{VERSION}}: descriptions to quote, the facts,
the artwork and the screenshots. Use any of it to write about KDOS.

## Descriptions

### In 50 words

KDOS (Kool Desktop Operating System) is an independent Linux distribution built from source
and shipped prebuilt. It runs KDE Plasma {{PLASMA}} on Wayland over musl and sysvinit, takes
signed updates that a large whole-disk install can undo, and is described in two free books. It is an early, one-person release.

### In 100 words

KDOS is an independent Linux distribution for 64-bit PCs, made by one person from source: an
early release, tested in virtual machines. Its C library is musl with the
GNU tools, PID 1 is sysvinit, and the desktop is KDE Plasma {{PLASMA}} on Wayland. All {{PORTS}}
packages are prebuilt, any can also be built locally, and Debian applications run in their
own containers. Updates are signed and, on an install that erases a large enough disk, written
into a second system slot, so one that fails to start is undone. Two books describe the system; every
machine carries one offline.

### In 250 words

KDOS, the Kool Desktop Operating System, is an independent Linux distribution for 64-bit x86 PCs.
Every program is compiled from the recipes in one repository (firmware and a few
[listed](book:01-philosophy/why-kdos.md#what-is-not-built-from-source) files aside), every
upstream source is pinned by its SHA-256 checksum and archived, and once the sources and build
container are fetched, the system builds offline.

The base is unusual for a desktop. The C library is musl, paired with the GNU userland so everyday
commands behave as they do elsewhere. PID 1 is sysvinit with numbered shell scripts,
`ksvc` supervises the services and elogind runs the logins; there is no systemd init. On top is
KDE Plasma {{PLASMA}} with KDE Gear, on Wayland only, in one look from the boot menu to the lock
screen, in {{ACCENTS}} colour schemes and an optional CRT mode.

Software comes three ways: any of {{PORTS}} packages prebuilt from a signed server, the same
package built locally, or a Debian application in a box, a container of its own. Discover
lists all three together. On an install that erases a large enough disk, an update is written
whole into a second system slot, and the machine goes back if the new one does not start.

KDOS is described in two books. The KDOS book, which every machine carries offline, explains how
each part works and why. *KDOS from Scratch* builds the system phase by phase, with a page for
every package. KDOS {{VERSION}} is an early release by one person, tested in virtual machines.

## Key facts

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
| Licence | MIT for KDOS's own code, with [named exceptions](page:build#licence); each upstream project's own licence for the rest |
:::

[The spec sheet](page:specs) has every fact, and [How KDOS compares](page:compare) sets KDOS
beside other distributions.

## Two books

KDOS is written down in two books, changed in the same commit as the code they describe. Online
they follow the development tree; every release carries its own copy.

- [The KDOS book](book:README.md) explains how every part of the system works and why it is built
  that way, from the first boot to the build. It is on every installed machine, offline, as the
  `kdos-doc` package.
- [*KDOS from Scratch*](kfs:) builds the system from nothing, phase by phase, with an entry for every
  package: its source, its build commands and, where it needs them, the reasons for its flags and
  patches. It is also [a PDF](kfs:kfs.pdf).

[The books](page:books) page has their contents and where to start reading.

## Logo, banner and penguin

Every picture is a PNG in each of the {{ACCENTS}} accents: the wordmark and the penguin on a
transparent ground, the accent cards and the book covers on their accent's own. Select one to open
it full size.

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

Every picture is KDOS {{VERSION}} in a virtual machine. Select one to open it full size; the file
it opens is the full-size WebP. [The tour](page:tour) has the same pictures in the order a new user
meets them.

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

The wordmark, penguin, accent cards and covers are drawn by
[`site/art/genart.py`](repo:site/art/genart.py) from KDOS's own palette, logo and boot-splash
penguin. They are files of the KDOS repository, whose [licence](repo:LICENSE) is MIT; no other
licence is stated for them. The screenshots also show KDE Plasma and other upstream programs,
which keep their own licences. To use any of it for something other than writing about KDOS, ask
first in an [issue on GitHub]({{ISSUES}}).

## Contact

KDOS is made by {{AUTHOR}}. For a question, an interview or a correction, open an
[issue on GitHub]({{ISSUES}}), or find the author on GitHub as
[kunaldawn](https://github.com/kunaldawn).
