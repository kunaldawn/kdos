# The KDOS Book

This book describes KDOS: what it is, how to install and run it, how it works from power-on to the
desktop, and how it is built from source.

## Preface

KDOS is a Linux distribution for 64-bit PCs (x86_64). Its programs are compiled in this repository
from the source their own authors publish. Firmware and a few bootstrap binaries are taken
prebuilt; [Why KDOS](01-philosophy/why-kdos.md#what-is-not-built-from-source) lists every one.

Three choices set it apart from most distributions:

- The C library is [musl](06-reference/glossary.md#musl), not glibc.
- The init system is [sysvinit](06-reference/glossary.md#sysvinit), not systemd.
- There is no Xorg server and no X11 session. Plasma runs on Wayland, and Xwayland serves the
  applications that still need X.

The desktop is KDE Plasma 6.8 with KDE Gear, the KDE applications. Five Gear modules are left out,
because they cannot run here. KDE's code is built as upstream releases it, with a small set of
patches. KDOS adds its own settings pages, applets, [KWin](06-reference/glossary.md#kwin) effects, a
[Discover](06-reference/glossary.md#discover) backend, a visual look and an update system.

A release has two parts:

- **A live ISO** with the base system: Plasma, the everyday KDE applications, Firefox ESR,
  networking, printing and the KDOS tools, but no compiler.
- **The [binhost](06-reference/glossary.md#binhost)**, a signed store holding all of the about 2,500
  native [ports](06-reference/glossary.md#port), prebuilt. What the ISO leaves out installs from it.

An application KDOS does not port runs in a container called a
[box](06-reference/glossary.md#box), or as a Flatpak once you have added a source for them.

### Who the book is for

The book is for anyone trying KDOS, installing it, looking after a machine that runs it, or
building and changing it.

It assumes basic command-line Linux, and does not explain these words: file, directory,
permission, process, daemon, root, `PATH`, exit status, standard error, signal, kernel, boot loader,
package manager. It assumes nothing about KDOS. A KDOS word is explained in the
[glossary](06-reference/glossary.md), which its first use on a page links.

The chapters for developers also assume that you can read C and shell, and that you have compiled
a program from source before.

### The two books

This book says what each part of KDOS is and why it was chosen. The second book,
[KDOS from Scratch](../kfs/README.md), gives the commands: the build phase by phase, a page for
every package, and the tasks of running a machine.

## How to read this book

Pick the path that matches why you are here. The numbers are the chapter numbers in the
[Contents](#contents).

### Understanding the whole system

Read the book front to back, or take the shortest route that covers it all: 1, 2, 3, 4, 7, 8, then
12 to 19 in order, 20, 30, 44 and 43.

### Installing and using KDOS

1. [Getting started](02-user-guide/getting-started.md) (5): download the ISO, write a medium, boot
   it
2. [Installation](02-user-guide/installation.md) (6): the installer, page by page
3. [The desktop](02-user-guide/desktop.md) (7) and [Applications](02-user-guide/applications.md) (8)
4. [Theming](02-user-guide/theming.md) (9) and [Accessibility](02-user-guide/accessibility.md) (11)
5. [Known gaps](06-reference/known-gaps.md) (43), before you depend on something that is not there

### Administering a KDOS machine

1. [Administration](02-user-guide/administration.md) (10): each task as a command or a file
2. [The kdos command](04-programs/kdos-command.md) (28): `kdos status`, `kdos doctor` and the rest
3. [Boot and init](03-architecture/boot-and-init.md) (13),
   [Packaging](03-architecture/packaging.md) (15) and
   [Packs and boxes](03-architecture/packs-and-boxes.md) (16)
4. [The security model](03-architecture/security-model.md) (17) and
   [The daemons](04-programs/daemons.md) (26)
5. [Configuration](06-reference/configuration.md) (40) and
   [Filesystem and IPC](06-reference/filesystem-and-ipc.md) (41), to look things up

### Building and extending KDOS

1. [Principles](01-philosophy/principles.md) (3): the rules every change is held to
2. [Architecture overview](03-architecture/overview.md) (12) and
   [How KDOS is built](05-developer/how-kdos-is-built.md) (30)
3. [Developing](05-developer/developing.md) (31): the first build, and the loops that avoid one
4. [Writing ports](05-developer/writing-ports.md) (33) and
   [Build troubleshooting](05-developer/build-troubleshooting.md) (34)
5. [Writing desktop software](05-developer/writing-desktop-software.md) (36) and
   [The design language](03-architecture/design-language.md) (18)
6. [The C libraries](05-developer/c-libraries.md) (35), [Testing](05-developer/testing.md) (37) and
   [Repository layout](06-reference/repository-layout.md) (42)

## Contents

Forty-five chapters in six parts.

### Part I — Introduction

What KDOS is, how it differs, and why.

1. [Why KDOS](01-philosophy/why-kdos.md): what defines it, who should run it, what you give up, and
   what is not built from source
2. [How KDOS differs](01-philosophy/how-kdos-differs.md): compared point by point with other
   distributions
3. [Principles](01-philosophy/principles.md): the rules every change is held to, and what each costs
4. [Decisions](01-philosophy/decisions.md): each close choice, the alternative, and why it lost

### Part II — Using KDOS

Getting a machine running and living on it.

5. [Getting started](02-user-guide/getting-started.md): from a download to a running desktop
6. [Installation](02-user-guide/installation.md): the installer, encryption, A/B slots, unattended
   installs
7. [The desktop](02-user-guide/desktop.md): desks, panel, menu, windows, shortcuts, notifications
8. [Applications](02-user-guide/applications.md): finding, installing, running and removing software
9. [Theming](02-user-guide/theming.md): accents, Phosphor mode, wallpaper, sounds, fonts
10. [Administration](02-user-guide/administration.md): services, users, storage, network, updates,
    diagnosis
11. [Accessibility](02-user-guide/accessibility.md): screen reader, braille, magnifier, keyboard
    aids

### Part III — Architecture

How the running system is put together.

12. [Architecture overview](03-architecture/overview.md): the whole system on one page
13. [Boot and init](03-architecture/boot-and-init.md): from the firmware to the login
14. [The session](03-architecture/session.md): what a login starts
15. [Packaging](03-architecture/packaging.md): ports, `kpkg`, the binhost, updates, vulnerabilities
16. [Packs and boxes](03-architecture/packs-and-boxes.md): the pack format, mounting, the box
17. [The security model](03-architecture/security-model.md): what is protected, and what is not
18. [The design language](03-architecture/design-language.md): colour, type, motion, Phosphor mode
19. [The window model](03-architecture/window-model.md): focus, placement, tiling, workspaces

### Part IV — Programs

The programs KDOS writes itself, and what it adds to KDE's.

20. [The programs](04-programs/README.md): every KDOS program, and every name it answers to
21. [KWin](04-programs/kwin.md): defaults, patches, shortcuts, window memory, Phosphor mode
22. [The Plasma shell](04-programs/plasma-shell.md): desks, tray, KRunner, notices, the tour
23. [KDOS settings pages](04-programs/kdos-settings.md): the pages KDOS adds to System Settings
24. [Discover](04-programs/discover.md): the KDOS backend, system updates, the notifier
25. [kdos-appbox](04-programs/kdos-appbox.md): `kdos-appbox`, `kdos-box` and `xdg-open`
26. [The daemons](04-programs/daemons.md): the six root daemons and the other services
27. [kinstall](04-programs/kinstall.md): the installer's reference, and its answer file
28. [The kdos command](04-programs/kdos-command.md): every subcommand
29. [kdos-bb](04-programs/kdos-bb.md): the ASCII-art demo

### Part V — Building and developing

How KDOS is made, and how to change it.

30. [How KDOS is built](05-developer/how-kdos-is-built.md): one build, from `git clone` to the ISO
31. [Developing](05-developer/developing.md): every make target, rebuilding one thing, releases
32. [The build system](05-developer/build-system.md): phases, the chroot, snapshots, build plans
33. [Writing ports](05-developer/writing-ports.md): the recipe format, adding a port, publishing
34. [Build troubleshooting](05-developer/build-troubleshooting.md): failures, by the message you see
35. [The C libraries](05-developer/c-libraries.md): the nine `libk*` libraries
36. [Writing desktop software](05-developer/writing-desktop-software.md): settings pages, widgets,
    KWin effects
37. [Testing](05-developer/testing.md): the checks, the harnesses and the QEMU rig

### Part VI — Reference

Lookup tables.

38. [The ports catalogue](06-reference/ports-catalogue.md): every port, by shelf and phase
39. [Command index](06-reference/command-index.md): every command and where it is documented
40. [Configuration](06-reference/configuration.md): every configuration file, key and default
41. [Filesystem and IPC](06-reference/filesystem-and-ipc.md): paths, sockets, D-Bus names,
    environment
42. [Repository layout](06-reference/repository-layout.md): the source tree, directory by directory
43. [Known gaps](06-reference/known-gaps.md): what KDOS does not do, and what to do instead
44. [Status](06-reference/status.md): how mature each part is
45. [Glossary](06-reference/glossary.md): what each KDOS word means

## Conventions

The book describes the system as it is in this source tree. When a behaviour changes, its page
changes in the same commit. A count or a measurement was taken from this tree.

The KDOS version is stated in the [repository README](../../README.md) and in
[Status](06-reference/status.md#release-line). On a running system it is in `/etc/os-release`.

## See also

- [Repository README](../../README.md): the shortest path to a running system
- [KDOS from Scratch](../kfs/README.md): the companion book
