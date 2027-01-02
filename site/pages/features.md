---
title: Features · KDOS
description: What makes KDOS different: {{ACCENTS}} accents and a CRT mode, every package built from source, sysvinit and musl with the GNU tools, KDE Plasma on Wayland, updates you can undo, software three ways, signed packages and updates, and two books.
icon: package
---

<!--
  The features page, /features/: one section for each thing that makes KDOS
  different, each saying what it means for the person using it, then how it
  works, then where the book says more. The menu, the homepage's tiles and
  the FAQ link these sections by their ids, so a renamed heading breaks them
  (mksite checks every one). The format is described at the top of
  script/site/mksite.py.
-->

# Features

KDOS is a desktop Linux system you can read from end to end and rebuild on the machine that runs
it. This page goes through its features one at a time. Each section says what the feature means
when you use it, then how it works, then where the book says more. Every picture is KDOS
{{VERSION}}.

If you want to see each choice set beside other distributions, with what it costs, read
[How KDOS differs](book:01-philosophy/how-kdos-differs.md).

## Accents

An accent is a colour scheme for the whole machine, not only for its windows. KDOS has
{{ACCENTS}} accents: {{ACCENT_NAMES}}. {{DEFAULT_ACCENT}} is the default.

You can change the accent in two ways:

- Click a swatch on the KDOS Look page in System Settings.
- Run `kdos theme amber` in a terminal. This command switches to the accent you name.

Plasma (the KDE desktop), the KDE applications, the open terminals, the wallpaper and the lock
screen change at once. You do not have to log out. The login screen, the text consoles, the boot
splash and the boot menu take the new accent the next time each appears.

[The accents](book:02-user-guide/theming.md#the-eight-accents) describes each one, and
[Theming](book:02-user-guide/theming.md) says what changes when.

::: js
Pick one here and this page changes with it.
:::

::: accents
crt-shot: phosphor-mode
:::

## Phosphor mode

Phosphor mode makes your screen look like an old CRT monitor, the glass picture tube that
computers had before flat screens. It is one switch, and it is off until you turn it on.

Turn it on from the KDOS Look page or with `kdos phosphor on`. While it is on:

- Every frame gets a soft glow in the accent's colour.
- Retro, the stronger of its two preset tunings, adds scanlines and curved glass.
- Windows unfold from a line as they open.
- The desktop warms up like a picture tube after you log in.
- The screen collapses to a dot as it locks.

Bone and Paper are the two accents that do not read as a CRT. While the mode is on they give way
to the green of the Phosphor accent. The other accents keep their colours.

Screenshots and screen recordings still get the plain picture. If you have turned on reduced
motion, the movement stops. `kdos phosphor off` puts back exactly what the mode changed.

Phosphor mode needs a graphics card that KWin can use for 3D. KWin is the Plasma program that
draws your windows on the screen. On software rendering, where the processor draws the picture
and no graphics card helps, the mode refuses to turn on. A virtual machine therefore needs 3D
acceleration (virgl, in QEMU).

[Phosphor mode](book:02-user-guide/theming.md#phosphor-mode) has the tunings and what they cost.

::: figure
phosphor-mode
:::

## Built from source

Every program on a KDOS machine comes from a build recipe you can read, and you can compile it
again yourself. A recipe says where a program's source code comes from and how to turn it into a
package.

KDOS is not based on another distribution. It has {{PORTS}} packages, from the kernel (the core of
the system, which runs the hardware) to Plasma. Each one is built from a recipe in
[one repository]({{REPO}}), and every source file the recipes name is archived with the release.

Every package also comes prebuilt, so you never have to compile anything unless you want to.

A few things are not compiled here, firmware among them. They are
[listed](book:01-philosophy/why-kdos.md#what-is-not-built-from-source).
[KDOS can build KDOS](book:01-philosophy/why-kdos.md#kdos-can-build-kdos) tells how the system
compiles its own compiler.

::: figure
terminal
caption: Konsole running fastfetch. The packages it counts were all built by kpkg, KDOS's package manager, from the recipes in the KDOS repository.
:::

## No systemd init

On KDOS, starting the machine is a list of shell scripts you can read from top to bottom. The boot
splash names each step as it runs, so you can see where a boot stopped.

The program behind this is the init: the first program the kernel runs, also known as PID 1. Most
distributions use systemd as their init. KDOS uses sysvinit {{SYSVINIT}}, the classic Unix init,
which here runs numbered scripts in order. Two more programs work beside it:

- A small supervisor, `ksvc`, restarts any background service that stops.
- elogind gives Plasma the logins and sessions it needs.

This choice has a price. There is no *socket activation*, which is systemd's way of starting a
service when a program first connects to its socket. A crashed program also shows no crash dialog.

[Init and service supervision](book:01-philosophy/how-kdos-differs.md#init-and-service-supervision)
compares this with other distributions, and
[rcS and the service scripts](book:03-architecture/boot-and-init.md#rcs-and-the-service-scripts)
describes the boot.

::: figure
splash
:::

## musl with GNU tools

KDOS puts a small C library underneath and the commands you already know on top.

The C library is the code every program on the system is built on. Most distributions use glibc.
KDOS uses musl {{MUSL}}, which is small enough to read.

On top of musl are the full GNU commands (coreutils, grep, sed, gawk, findutils, tar and the rest)
and util-linux, the standard collection of Linux system tools. Everyday commands therefore take
the same options as on any other Linux system.

The price falls on programs that are shipped only as a ready-made glibc binary, such as most
commercial software and AppImages (applications packed into one file). A program like that runs
only in a box (a Debian container, described below) or not at all. Opening an AppImage offers to
make that box for you.

[The C library](book:01-philosophy/how-kdos-differs.md#the-c-library) and
[The core userland](book:01-philosophy/how-kdos-differs.md#the-core-userland) say why.

::: figure
kdos-command
caption: kdos version names the release, the kernel, the C library and the userland: musl and GNU.
:::

## Plasma, the KDOS way

You get a complete KDE desktop, set up by KDOS, with keyboard routes to most of it.

KDOS ships KDE Plasma {{PLASMA}} and nearly all of the KDE Gear {{GEAR}} applications. The desktop
runs on Wayland only. Wayland is the current way for Linux programs to put windows on the screen,
and X11 is the older one. Older X11 programs run through Xwayland, a program that shows X11
windows on a Wayland desktop.

KDOS adds its own settings pages, widgets and effects. It also adds three *desks*. A desk is a
whole panel layout, and you switch between them:

- **KDOS** has one panel along the bottom.
- **Dock** has a top bar and a floating dock.
- **Tiling** lays every window out edge to edge.

KRunner is the search box on `Meta+Space` (`Meta` is the Windows key). On KDOS it also takes
commands in plain words, such as `desk dock` or `install gimp`.

[The desks](book:02-user-guide/desktop.md#the-desks) and
[KRunner and the KDOS runner](book:02-user-guide/desktop.md#krunner-and-the-kdos-runner) have the
details.

::: figure
desk-tiling
:::

## Updates you can undo

On a machine installed with two system slots, an update that does not start is undone by itself.
You can also go back to the previous version whenever you like.

A *system slot* is a complete copy of the system. The installer makes two slots when both of these
are true:

- It erases a whole disk of {{DISK}} or more ({{DISK_NOSWAP}} with no swap, the disk space Linux
  uses as extra memory).
- Its **Two system slots** option is ticked, which it is by default.

The two-slot layout puts the system on LVM, Linux's volume manager.

An update then works like this:

1. The update is written whole into the slot you are not running, while you keep working.
2. The next start tries the updated slot.
3. The update is kept once the desktop has stayed up for a minute. On a computer without automatic
   login, the login screen staying up for a minute counts instead. If neither happens, the next
   start goes back to the version that worked.

Nothing updates until you choose to.

The limits:

- Without automatic login, a desktop that breaks only after you log in
  [is not undone on its own](book:06-reference/known-gaps.md#without-automatic-login-a-desktop-that-breaks-only-after-a-login-is-not-rolled-back).
  System Settings' System Versions page takes you back by hand.
- An install beside another system, on a smaller disk, or with that option off has one slot and no
  undo. An update is written over the running system.
- Going back has been tested on virtual machines with UEFI firmware only, never on a real
  computer's firmware. Firmware is the software built into a computer that starts it. UEFI is the
  current kind and BIOS is the older one.
- On BIOS, a new kernel that fails before its initramfs (the small startup system it loads first)
  is not undone by itself. You pick the previous version from the boot menu.
- Moving an installed machine from one published release to the next has not been tested yet.

[A/B slot selection](book:03-architecture/boot-and-init.md#ab-slot-selection) and
[Updating a machine](book:03-architecture/packaging.md#updating-a-machine) describe how it works.

::: figure
installer-disk
:::

## Software three ways

You can install what you need the way you prefer: prebuilt, compiled on your machine, or from
Debian in a box.

- **Prebuilt.** Any of the {{PORTS}} packages, downloaded from the release's signed package
  server. Install one at a time in Discover, Plasma's software centre, or with
  `sudo kdos update install <name>`. Or install one of the {{GROUPS}} ready-made groups, such as
  `office`, from the installer or with `sudo kdos update install office`. The `sudo` in front runs
  the command as the administrator.
- **Built here.** The same recipe, compiled on your machine.
- **In a box.** A box is a container of its own that runs a Debian application. A container is an
  isolated environment with its own set of files, kept apart from the rest of the system. A box is
  built from
  Debian's packages when you install it, over the network. KDOS's catalogue sets up {{APPS}}, and
  Discover offers most other Debian desktop applications too.

The base system also carries Flatpak, a format for applications that run on any Linux distribution.
No source is set up, so nothing comes from one until you
[add Flathub](book:02-user-guide/applications.md#flatpaks) in Discover. Flatpaks are installed for
your account alone, without a password. Double-click an
[AppImage](book:02-user-guide/applications.md#appimages) and KDOS offers to install it in a box, or
to run it once and keep nothing. There is no Snap.

[Adding software](page:download#adding-software) shows the commands, and
[Where applications come from](book:02-user-guide/applications.md#where-applications-come-from)
compares them all.

::: figure
discover-app
:::

## Signed end to end

A KDOS package or update you install is what the release built. The machine checks that before it
installs anything.

The check rests on signatures and hashes. A signature shows that a file comes from the release and
has not been altered. A hash is a short fingerprint worked out from a file's contents, so a changed
file gives a different hash. KDOS uses them like this:

- The recipe tree, the package index and every update image are signed.
- Every package is checked against the hash the signed index records. A KDOS machine therefore
  refuses anything that was changed on the way.
- The machine also refuses a recipe tree older than the one it has, so an old one cannot be
  replayed to hold back fixes.
- The checksum list of the ISO, the disc image you download, is signed too, for you to
  [check before you boot it](page:download#check-it).

The limits are stated as plainly: no Secure Boot, no SELinux or AppArmor in use and no
security-advisory service, and fixes arrive with a new release.

[Signing and trust](book:03-architecture/security-model.md#signing-and-trust) and
[What is not protected](book:03-architecture/security-model.md#what-is-not-protected) cover both.

::: figure
discover
caption: Discover installs KDOS packages and system updates, each checked against the release's signature first.
:::

## Two books

KDOS comes with its own manual, and the manual describes the system as it is today.

- *The KDOS book* has {{PARTS}} parts and {{CHAPTERS}} chapters. It says what KDOS is and why, how
  to use it and how every part works. It is updated with the code it describes. Every KDOS machine
  carries it, readable offline.
- *KDOS from Scratch* builds the system phase by phase, with an entry for every package. It comes
  as HTML and as a PDF.

::: figure
okular
:::

::: actions
button: The books | page:books
button: Read the KDOS book | book:README.md
button: KDOS from Scratch | kfs:
:::
