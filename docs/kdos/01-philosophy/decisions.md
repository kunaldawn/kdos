# Decisions

This chapter explains the choices in KDOS where a reasonable engineer could have gone the other
way. It is for two kinds of reader. One wants to know why the system has the shape it has. The
other is a contributor about to propose a different approach, whose objection may already have an
answer here.

The choices cover:

- the desktop, its compositor (the program that draws the windows on the screen), the login and
  the look;
- how software is found, and the application catalogue;
- the C library (the library through which programs ask the kernel for anything), the base
  userland (the everyday command-line tools) and PID 1 (the first program the kernel starts);
- where upstream sources are kept, and what the build runs in;
- how the ports tree, KDOS's own code and the build phases are laid out;
- how CPU optimisation is chosen;
- how the system updates and installs;
- several smaller ones.

Read [Why KDOS](why-kdos.md), [How KDOS differs](how-kdos-differs.md) and
[Principles](principles.md) first. The entries assume the goals and rules set out there.

Each entry gives the conclusion first. Most then give the question it answers, the alternatives and
why they were not taken, and what the choice costs. An entry leaves a part out where the conclusion
already says everything there is to say about it. The entries link to the chapters that describe
the mechanism as built. The final section, [Narrowings](#narrowings), collects smaller decisions
that look like missing features.

## Index

Each row links to its entry and gives the conclusion in one line.

| Decision | Conclusion |
|---|---|
| [The desktop](#kde-plasma-and-all-of-gear-as-the-desktop) | KDE Plasma and all of KDE Gear that can run here, each family pinned to one release |
| [The compositor](#kwin-is-the-compositor) | KWin, configured and patched, never forked |
| [The login](#sddm-with-a-wayland-greeter) | SDDM, its greeter on `kwin_wayland`, and no X11 session |
| [The look](#kdos-modern-with-phosphor-mode-on-request) | KDOS Modern in eight accents from one palette; Phosphor mode off until asked for |
| [Windows](#floating-windows-with-smart-snap-tiling-on-request) | Floating windows with edge and quarter snap; an automatic tiler bundled and off |
| [Application delivery](#a-base-on-the-medium-every-port-prebuilt-beside-it) | The medium carries the base; every native port is prebuilt in the release's binhost or built on the machine; podman builds catalogue applications on request |
| [Finding software](#discover-with-kdos-backends-as-the-one-software-centre) | Discover, with KDOS backends for ports, packs, boxes and the root slots; no Flathub and no "Get New…" |
| [Application packaging](#one-pack-per-application-not-one-image) | One artefact per application over shared runtimes, never one image |
| [The base distribution in boxes](#debian-inside-boxes-not-alpine) | Debian trixie, with Alpine carried as a scratch base |
| [The host C library](#musl-as-the-host-c-library) | musl, which forecloses runtime CPU dispatch |
| [The base userland](#gnu-at-every-name-no-multi-call-userland) | GNU coreutils in full, grep, sed, gawk, findutils, diffutils, patch and tar; no toybox, BusyBox or uutils |
| [PID 1](#sysvinit-as-pid-1) | sysvinit 3.18 with runlevels; util-linux `agetty` and `sulogin`; elogind for logins and turnstile for a user's services |
| [Where upstream sources live](#upstream-archives-are-hash-checked-release-assets) | Numbered volumes of shelves, each file under `<shelf>--<file>` and checked by its sha256, fetched by `make fetch` |
| [The builder](#one-sdk-image-as-the-builder) | The previous release's own build tools as one image, pinned by SHA-256; Alpine only with no pin and as a cross-check |
| [CPU optimisation](#-march-measured-per-machine-not-chosen-for-a-population) | Measured per machine by `kdos march`, never a shipped feature level |
| [Compiler flags](#one-release-flag-set-raised-per-port) | `-O2` with hardening for every port; `-O3` per port on precedent; LTO only for a listed set of hot libraries |
| [The vulnerability database](#alpines-security-database-not-nvd-or-osv) | A vendored, pruned copy of Alpine's secdb, answered offline |
| [Recipe format](#the-build-shell-lives-beside-the-recipe) | Two files: parsed metadata, plus ordinary bash |
| [The ports tree](#ports-are-shelved-by-subject-identity-is-the-bare-name) | 102 subject shelves under `ports/core`; a port is its bare name, unique across the tree |
| [KDOS's own code](#kdoss-own-code-is-divided-by-what-each-program-is) | Six areas under `src/`, every port exactly two levels deep; only `src/desktop` links a toolkit, and only Qt and KDE's |
| [Build phases](#build-phases-are-named-banded-and-closed) | Thirteen named phases in bands of ten, split by the dependency graph; each list names exactly what its phase installs |
| [Binhost signing](#signing-the-index-not-every-package) | One signature over the index; a signature file holds several |
| [Updates](#updates-are-signed-slot-images-with-a-binhost-on-the-way) | The release's signed image, or its signed packages, written into the inactive root slot and kept after a healthy session; a source build on request |
| [The installer](#one-installer-backend-two-front-ends) | One backend under a Kirigami front end and a text one; Partition Manager for manual layouts |
| [The ASCII demo](#freezing-a-demo-rather-than-writing-one) | A frozen hard fork of the AA-project's `bb` 1.3rc1 |
| [Narrowings](#narrowings) | Small decisions that read like gaps |

## KDE Plasma and all of Gear as the desktop

This entry is about what you see and use once you have logged in. The desktop is
[KDE Plasma](../06-reference/glossary.md#plasma), the desktop environment of the KDE project. It
runs on Wayland only (Wayland is the protocol through which applications put their windows on the
screen). Under it are the KDE Frameworks, the libraries KDE software is built on. Beside it is
every module of KDE Gear, KDE's collection of applications, that can run on KDOS.

KDOS does not maintain a desktop of its own. It integrates Plasma. That means the look and the
defaults, and also the settings pages, [plasmoids](../06-reference/glossary.md#plasmoid), KWin
plugins and Discover backends that bring KDOS's own mechanisms (packs, boxes, the two root slots,
the firewall) onto Plasma's own surfaces.

The question was what a person sits in front of. A desktop written for KDOS was the alternative.
Its appeal is the one the rest of the system has: it would be small enough to read whole. It was
not taken because most of what a desktop has to do is not specific to KDOS:

- window management;
- a lock screen that survives its own crash;
- screen capture through portals;
- input methods;
- a screen reader;
- several monitors at different scales;
- colour management;
- drag and drop;
- session restore.

Each of those is a protocol whose behaviour shows only under real applications and real hardware.
Plasma has had years of both, and everything KDOS wants to add fits the plug-in points Plasma
already has.

Plasma was chosen among the complete desktops for three reasons.

1. Its 6.8 series runs on Wayland alone, which is the display rule KDOS keeps anyway
   ([Principles](principles.md#no-xorg-server-and-one-carve-out)).
2. It runs without systemd. Alpine, Chimera Linux, Gentoo and Void ship it on elogind with inits of
   their own, so each part KDOS needs has a working precedent, on musl among them.
3. Its configuration is layered files. KDOS's defaults are therefore a directory in the
   configuration search path, after the machine owner's `/etc/xdg`, and the programs that read them
   need no patches.

All of Gear is ported rather than a selection, for two reasons. A machine with no network has only
what its medium carries ([Principles](principles.md#offline-by-construction)). Gear's applications
are also written against the same frameworks, so they share the look, the file dialogs, the
shortcuts and the settings without integration work per application.

Five Gear modules are left out because they cannot work here:

- kjournald needs libsystemd;
- kmag reads the screen in a way Wayland does not allow;
- kmousetool needs X11;
- plasma-settings is Plasma Mobile's settings shell;
- colord-kde lists only the devices colord knows, which under Wayland are never the displays.

Thirteen of Plasma's own modules are left out for the same kind of reason:

- the GRUB and Plymouth themes and the Plymouth settings page (KDOS boots with Limine and its own
  splash);
- DrKonqi (it needs `systemd-coredump`);
- the Flatpak settings page (there is no Flatpak);
- the KDE Frameworks 5 integration plug-in (no KDE Frameworks 5 are built);
- plasma-firewall (it drives firewalld or ufw through systemd);
- the Plasma Login Manager (it needs systemd);
- the Bigscreen and Mobile shells with the phone dialer, the text-message client and the nano
  shell they share.

**One version per family.** Every Plasma module is at one version, every framework at one and every
Gear module at one. A family moves in one change that rebuilds it, because Plasma's modules require
each other at the same version and Gear's PIM modules each require the others at their own
release's version or newer. Each family has its
own rule for moving:

- Plasma follows its latest bugfix release. It takes a new minor release only once every KDOS
  plugin tied to it has been rebuilt and passes its tests.
- KDE Frameworks moves when Plasma requires it or a fix is needed, always as the whole set.
- Gear takes each point release of its series, and a new series after that series' first bugfix
  release.

A change that moves one module of a family alone fails
[preflight](../06-reference/glossary.md#preflight), the tree's check of its own wiring.
[Packaging](../03-architecture/packaging.md) gives the set the tree pins.

The cost is weight and a release lock.

- Qt, KDE Frameworks, Plasma and Gear are hundreds of recipes and more code than the rest of the
  host, and they lengthen the first build by hours.
- KDOS's code that uses Plasma's internal interfaces (the Discover backend, the System Monitor
  plugin and the KWin effect) is rebuilt and tested again at every Plasma minor release.
- KDE's translations are not built. The image is English only, as the rest of the system is. KDOS's
  own Qt code still marks every string for translation, so a translated release needs a build flag
  and no rewrite.

## KWin is the compositor

A compositor is the program that draws every window on the screen and passes keyboard and mouse
input to the right one. On KDOS it is [KWin](../06-reference/glossary.md#kwin), Plasma's own. KDOS
builds it from its release tarball with the options KDOS needs and a small number of carried
patches. KDOS does not fork it, which would mean keeping a separate copy of its source and
developing that copy apart from upstream.

KWin's behaviour is set in three ways:

- through its configuration (defaults for `kwinrc` and `kglobalshortcutsrc` in
  `/usr/share/kdos/xdg`);
- through KWin scripts and effects;
- through window rules, which `kdos-appbox` writes into each user's `kwinrulesrc` for the boxes it
  creates.

What none of those reaches is a `.patch` with a `Subject:` line, written to be offered upstream.

A fork of the compositor was the alternative, and it would let KDOS change anything. It was not
taken because a fork stops receiving upstream's fixes. A compositor's fixes are security and
hardware fixes more often than features, and a fork's owner reads and applies each of them by hand.
A patch is a smaller promise. At the next release it applies or it fails loudly, and it never
drifts in silence.

Two needs show where the line falls:

- **Phosphor mode's CRT pass** is a full-screen effect over every output. Only a C++ effect that
  paints the whole screen can be that; KWin's scripted effects paint one window at a time. An
  effect built outside KWin records the exact KWin version it was built against, and KWin refuses
  to load it at any other version, point releases included. A separately packaged effect would
  therefore stop loading at the next bugfix release without a word. Built into KWin by a patch, the
  effect is compiled with every KWin, so it can only fail to build, never fail to load.
- **What a boxed application may bind.** KWin denies a client that arrives through a tagged
  security-context socket a short list of interfaces, among them window management, fake input,
  screen casting and clipboard control. KDOS's patch extends the list to the rest of the
  desktop-shell interfaces and lets a box's profile grant one back by name.

The cost is a rebase of every patch at every Plasma release, which means adjusting each patch until
it applies to the new source. A set of KDOS plugins tied to KWin's internal interfaces is also
rebuilt with it.

Each patch's description says where it stands with upstream. The sandbox patches are to be offered,
and name their merge request once it is open. The CRT effect is KDOS's own, and upstream is to be
offered a generic screen-shader effect in its place. A patch upstream accepts is dropped at the
release that carries it.

## SDDM with a Wayland greeter

The login screen is [SDDM](../06-reference/glossary.md#sddm). SDDM is a display manager: the
program that shows the login screen and starts your desktop once you have logged in. The screen
itself is drawn by a part of SDDM called the [greeter](../06-reference/glossary.md#greeter).

This is what happens at boot and at login:

- `init` starts SDDM on the first virtual terminal once the boot splash has gone dark. A virtual
  terminal is one of the full-screen consoles the kernel provides and lets you switch between.
- The greeter runs on `kwin_wayland` with no Xwayland, and it offers one session, Plasma on
  Wayland.
- A login goes through PAM, the system's authentication layer. There,
  [elogind](../06-reference/glossary.md#elogind) records the session and
  [turnstile](../06-reference/glossary.md#turnstile) starts the user's services. SDDM then starts
  Plasma.
- The second virtual terminal keeps a text login for recovery.
- When no SDDM can start, `init` falls back to a password prompt on the first virtual terminal,
  never to an automatic login.

The alternative was a text login on the first terminal that starts the desktop from the shell
profile, and it is one program fewer. It was not taken because Plasma's session expects a display
manager. Switch User asks it for a second greeter on a free terminal, logging out returns to it,
and its settings page is where autologin and the login screen's look are set.

Plasma's own login manager was the other candidate. It needs systemd, at build time and in its
greeter, and SDDM does not.

SDDM's Wayland greeter is the path both SDDM's upstream and Plasma's mark as experimental. KDOS
takes it because an X11 greeter would put an X server on the login path, which
[Principles](principles.md#no-xorg-server-and-one-carve-out) rules out. That is the cost. The login
screen runs on a code path few distributions ship, so every boot, login, logout, user switch, lock
and suspend through it is a test KDOS has to run itself.

## KDOS Modern, with Phosphor mode on request

This entry is about how the desktop looks. The look is called KDOS Modern. It is Plasma's Breeze
widgets and window decoration, configured square and painted in KDOS's colours. A KDOS Plasma
style, marks in the icon theme, wallpapers, a splash and a login screen follow the same style.

There are eight [accents](../06-reference/glossary.md#accent), `bone` by default. Each is a
separately named KDE colour scheme and global theme. Every colour file, Konsole scheme, wallpaper
and login-screen palette is generated at build time from the one palette in `libkcolor`. The boot
menu, the splash and the text consoles take their colours from that same table, so the machine
wears one accent from the firmware to the desktop. Every text colour of every generated scheme must
clear a contrast ratio of 4.5:1 against the backgrounds it is drawn on.

Forking Breeze, the lock screen or the login theme was the alternative, and it gives the most
control. It was not taken because forked QML and third-party widget engines break at Plasma
releases. The break often shows as a lock screen that draws nothing, not as a failed build. KDOS
derives instead. A package that has to differ from Breeze starts from the installed Breeze files at
build time and carries a patch with a `Subject:` line, so when upstream drifts the build fails.

[Phosphor mode](../06-reference/glossary.md#phosphor-mode) is an extra layer on KDOS Modern, off
until somebody turns it on. A CRT is a cathode-ray tube, the glass screen of an old monitor.
Phosphor mode adds a CRT pass over the whole screen in the current accent, and CRT motion for
windows, the login, the lock screen and the logout. Turning it on also moves `bone` and
`paper`, the two accents that do not read as a CRT, to `phosphor`. Turning it off puts the previous
accent back.

It is opt-in for three reasons.

1. Its Retro preset's scanlines cost contrast.
2. It cannot run on software rendering, where the processor draws the screen without a graphics
   card's help, so a first boot in a virtual machine would look different from the same image on
   hardware.
3. While it runs, the screen gives up the hardware cursor plane, and direct scanout everywhere but
   a fullscreen window. The cursor plane lets the graphics hardware draw the pointer by itself, and
   direct scanout sends a window's picture straight to the display without the compositor redrawing
   it.

You can turn it on in three places: one switch on the Welcome tour's look page, one command
(`kdos phosphor on`), and one entry on System Settings' Desktop Effects page. The
[design language](../03-architecture/design-language.md#phosphor-mode) has the details.

## Floating windows with smart snap, tiling on request

This entry is about where a window goes when it opens. Windows float where KWin places them, which
means they can overlap and you move them freely. They also snap. A window dragged to an edge takes
half the screen, and a window dragged to a corner takes a quarter. Each virtual desktop keeps its
own layout of custom tiles.

A tiler arranges windows side by side for you so that none overlaps. An automatic tiler, the
Krohnkite KWin script, ships with the system and is off. Choosing the tiling desk on the welcome
tour, or the one switch for it, turns it on.

Tiling by default was the alternative, and it suits a person who lives in terminals. It was not
taken because it surprises everybody who expects a new window to open where it can be seen whole,
and it turns every application's first window into a layout decision. One tiler is bundled, not
two, so there is one behaviour to document and test.

The cost is a third-party script tied to KWin's scripting interface. It is pinned to a release and
tested again at every Plasma minor release.

## A base on the medium, every port prebuilt beside it

This entry is about which software is already on the USB stick or disc image you install from, and
how you get the rest. Three words come up throughout:

- The [medium](../06-reference/glossary.md#medium) is the USB stick or disc image KDOS boots from.
- A [port](../06-reference/glossary.md#port) is one piece of software that KDOS builds from source,
  described by a [recipe](../06-reference/glossary.md#recipe). Software built this way is called
  native.
- The [binhost](../06-reference/glossary.md#binhost) is where a release publishes its prebuilt
  packages.

### What the medium carries

The installation medium carries the *base*: the ports [`ports/base`](../../../ports/base) names and
their dependency closure, which is everything those ports need and everything those need in turn.
`script/lib/imageset.py` computes the closure over each recipe's `depends =` line, without
following it into a compiler `ports/buildonly` lists.

The base is about 1,000 of the about 2,450 packages a build makes. It holds:

- the Plasma session;
- the core KDE applications;
- Firefox ESR;
- applications to work and play with (Calligra, GIMP, Kdenlive, Kwave, eight KDE games, Luanti and
  a set of emulators);
- networking, printing and scanning;
- the box stack;
- every program of KDOS's own.

It holds no compiler. The toolchain is the `build-tools` group, installed prebuilt before a build
on the machine.

The applications are seeded in an order, and the last seeds leave first when the image outgrows its
size gate. A seed is a port `ports/base` names itself, before its dependencies are added. The size
gate is the build's check that fails a base ISO larger than `KDOS_ISO_MAX`; see
[the size gate](../05-developer/build-system.md#the-image-ledger-and-the-size-gate).

### Everything else KDOS ports

The build compiles every port all the same, and the release publishes every package it made on its
signed binhost. The rest of the native ports are therefore one download away. They are KDE Gear but
five modules that cannot run here, LibreOffice, Krita, Blender, Wine and the other applications
[The ports catalogue](../06-reference/ports-catalogue.md) lists by shelf. There are two ways to
install one:

- `kdos update install` takes a port or one of the groups `ports/groups` names.
- Discover offers each port labelled *Prebuilt*.

Any port can instead be built on the machine from its recipe (`kdos update install --source`, or
Discover's *Built from source*), with what it lacks downloaded prebuilt or built too.
`/var/lib/kdos/origin` records which way each package came, and an update keeps it that way.

### Software KDOS does not port

For everything KDOS does not port, the medium carries a catalogue, and podman builds what somebody
asks for. Podman is a tool that runs containers, which are isolated environments with their own
files.

A catalogue row is a parent chain of apt packages (apt is Debian's package tool). Installing a row
builds a podman image per row in its chain, each `FROM` the one below. It then creates a
[box](../06-reference/glossary.md#box) (a rootless podman container one application runs in) over
the top one.

The catalogue file installs to `/usr/share/kdos/appstore/catalogue`. Discover's KDOS backend,
kinstall (the installer) and `kdos app` all read that one file, so adding an application to KDOS is
one line in a text file.

Discover lists the catalogue beside the native ports. kinstall offers it by group. There are six
groups, from two applications in `office` to seven each in `development` and `science`, none
ticked, so choosing the seven science applications is one choice rather than seven. kinstall offers
the native groups on the same page, and installs them into the new system from the binhost while it
installs. A catalogue group and a native group of one id are one group, its boxed and its native
half, so `science` means the same job on both lists and in Discover.

### The alternatives for native ports, and what the choice costs

Carrying every native port on the medium was rejected. A whole-tree ISO is about 20 GB, eleven times
the base's, and most of it is software a given machine never runs.

Building every port on the machine that wants it was rejected as the default for the reason [the
updates decision](#updates-are-signed-slot-images-with-a-binhost-on-the-way) gives: a browser or an
office suite takes hours to compile.

`make build KDOS_IMAGE=full` still writes a medium that carries every package, for a machine that
installs offline.

The base and the binhost have three costs.

1. Anything outside the base needs a network, or the binhost on a disk, to install.
2. A release is not whole without its binhost. Every release has to build, sign and publish every
   package beside the ISO. A machine takes only the binhost of the release its recipe tree names,
   so the packages are tied to the base of the same tag.
3. The image lane of an update writes the base alone. It then installs the machine's world set (what
   was installed on purpose) and its missing dependencies into the new slot from the same release's
   binhost, or builds the ones that came from source. A prebuilt package the binhost does not cover
   refuses the image lane before the slot is written.

### The alternative for catalogue applications, and what the choice costs

Carrying every catalogue application prebuilt on the ISO, as
[packs](../06-reference/glossary.md#pack) (the application images described below), was rejected.
It puts every application on every medium whether or not it is ever launched, costs an hour of
building to add one row, and needs a release channel to push the whole set through.

Building catalogue applications on request has three costs.

1. A store install is unsigned. It pulls its base image from a public registry and its packages
   from Debian's archive, and nothing in `/etc/kdos/keys` vouches for either. `kdos-box create`
   prints exactly that about an OCI base, and it is true of every application built this way. The
   claim that everything is verified holds for an imported set and for nothing else.
2. Installing needs a network, and minutes of apt.
3. A live session keeps less of what it installs. `$HOME` is on the boot overlay there, so the
   container store runs through fuse-overlayfs. What a store install builds is written under
   `$HOME`, held in memory and lost at power-off unless the session has a persistence store (see
   [Getting started](../02-user-guide/getting-started.md#keep-what-you-change)). A pack box's
   writable layer is always a tmpfs there, persistence store or not, because the kernel refuses an
   overlay upper directory on overlayfs. Whatever a box writes outside the home directory is
   therefore gone at shutdown. See
   [Known gaps](../06-reference/known-gaps.md#a-live-session-cannot-create-a-persistent-box).

### Carrying applications without a network

Those costs are why import and the pack format exist. Two commands move a set of applications from
one machine to another:

- `kdos-appbox export <file.ktar> <id|group>...` writes the built images as packs with an index.
  The index is signed when `KDOS_PACK_KEY` names a readable key. Otherwise the command says plainly
  that the index is unsigned.
- `kdos-appbox import <file.ktar> [<id>...]` stages each pack through `kdos-packd`, the root daemon
  that mounts packs, which hashes and signature-checks it where it mounts it. With no names it
  imports the whole set the archive carries.

An imported application is better verified than a store-installed one and needs no network.
kinstall imports a set it finds on a stick, but into the live session rather than onto the new disk
(see [Installation](../02-user-guide/installation.md#8-applications)). The pack format is how a set
is carried, not how software is distributed.

## Discover, with KDOS backends, as the one software centre

[Discover](../06-reference/glossary.md#discover) is Plasma's software centre, and on KDOS it is
where software is found, installed, removed and updated. Discover reaches each source of software
through a plug-in called a backend. KDOS builds it with three:

- a backend of KDOS's own, for the native ports, the catalogue's packs and boxes, the boxes already
  installed, and packs on an attached medium or opened from a file;
- Discover's `sysupdate1` backend, which `kdos-sysupdated` answers for the two root slots;
- Discover's fwupd backend, for firmware.

The Flatpak, Snap, PackageKit and KNewStuff backends are not built, and there is no Flathub. Every
source Discover offers is described in this repository, and every native one is built from it
([Principles](principles.md#offline-by-construction)). A native port that is not installed is
listed once with two origins, *Prebuilt* and *Built from source*. The catalogue's boxes, each
labelled *Box app*, fill Flathub's role under KDOS's own confinement.

A software centre of KDOS's own was the alternative, and it would understand packs and boxes with
no translation. It was not taken because it would be a second place to look, beside the one every
Plasma user already knows and every update notification already opens.

The cost is twofold.

1. The KDOS backend is written against Discover's internal programming interface, so it is rebuilt
   and tested again at every Plasma minor release.
2. Discover shows nothing that has no AppStream metadata, the description file a software centre
   reads about each application. The image build therefore generates that metadata for the ports,
   the packs and the catalogue. A port, pack or box without it is invisible there, though it still
   installs from the command line.

## One pack per application, not one image

This entry is about the form a catalogue application takes when it is built on a machine or carried
to one. Each application is its own artefact:

- When the store builds it, it is a podman image per catalogue row. The image is built over a small
  set of shared [runtimes](../06-reference/glossary.md#runtime) (layers holding a toolkit or a
  family of libraries that many applications sit on).
- When a set is exported, it is one flattened [pack](../06-reference/glossary.md#pack) per chosen
  application.

Installing an application disturbs nothing else. In the store, a shared runtime's image is stored
once however many applications sit on it.

The question was how the catalogue's 98 applications (the `app` rows in
`src/system/kdos-appbox/catalogue`) reach a machine: as one container image, or as separate
artefacts.

A single image was rejected because it puts every application on every install whether or not it
is ever launched, and it turns adding one application into a rebuild of the whole image.

The alternative also hits two limits that have nothing to do with size. Both come from overlayfs,
the kernel filesystem that stacks several directories into one view:

- Overlayfs cannot add a layer to a mounted overlay. Installing an application into a shared box
  would therefore mean restarting a container other applications are running in.
- A hundred lower directories do not fit in the 4096 bytes `mount(2)` allows for its option
  string.

Per application, a store-built stack is two to four images: the base, none, one or two runtimes,
and the application, each `FROM` the one below. A runtime's files are therefore one copy on disk
under every box built over it. An exported pack gives that sharing up. It holds its base and
runtimes as well as the application and requires nothing, so it can be imported onto a machine that
has none of them.

The cost is one `conmon`, podman's container monitor, per running application rather than one for
all of them, and only for applications that are open. See
[Packs and boxes](../03-architecture/packs-and-boxes.md#where-a-pack-comes-from) for what an export
holds and [Composition](../03-architecture/packs-and-boxes.md#composition) for how an imported box's
root is assembled.

## Debian inside boxes, not Alpine

A box holds a small Linux system of its own for the application to run on, and this entry is about
which distribution that system comes from. The application catalogue is built on Debian's dated
`debian:trixie-<date>-slim` image, with every row installed from the Debian snapshot archive of the
same date.

The question was which base distribution the catalogue should use. KDOS itself uses musl as its C
library and would pair naturally with Alpine.

The catalogue decided it. Its purpose is to offer the strongest free application in each segment
it covers: office, creative work, development, science, CAD and 3D printing, games. Debian packages
and patches nearly all of them, where Alpine's repositories lack a number of them.

An application Debian does not package, VSCodium or a proprietary one such as Google Chrome, is a
Debian package all the same. Its publisher ships it as a `.deb` or from an apt repository, which a
`deb` or `repo` line in the catalogue fetches, and apt resolves its dependencies from Debian.

An all-musl system would be more consistent and its images far smaller, and neither buys anything
for a user who wants to open a CAD file.

The catalogue's `snapshot` line decides which copy of the Debian archive the packages come from:

- `snapshot = auto` pins the Debian archive to the date the base image itself was built from, so
  the packages installed on top cannot disagree with the root filesystem under them.
- A literal timestamp pins it explicitly.
- `off` reads the live archive and gives up reproducibility.

Alpine is present all the same, as a second base pinned to `alpine:3.24.1`: about 3 MB of busybox
and musl, with no packages added. A clean scratch userland that needs no network is worth one row,
and Alpine is the one non-Debian root filesystem small enough that carrying it costs little.

The cost is size, and it is accepted. A Debian box is much larger than the same program would be on
Alpine. Every generated `apt-get install` passes `--no-install-recommends` to keep it from growing
further.

## musl as the host C library

The C library is the library through which a program asks the kernel for anything, such as opening
a file or starting another program, so nearly every program on a system links against it. The host
is the system KDOS itself runs, as opposed to the boxes. The host C library is
[musl](../06-reference/glossary.md#musl).

The question was which C library the host is compiled against, and the alternative was glibc, which
the Debian base of the boxes uses. musl was chosen because it is small, readable and close to the
standards, which suits a system meant to be understood in full.

musl closes some doors, and they are stated here so that nobody has to discover them later.

- It has no `glibc-hwcaps` mechanism. Runtime dispatch for CPU optimisation, which means building
  several variants of a library and letting the loader pick one, is therefore not available. That
  is one reason [`kdos march`](../04-programs/kdos-command.md#kdos-march) measures per machine
  instead.
- Some upstream code assumes glibc extensions and needs a build flag or a patch.
- A header warning that glibc does not emit can turn an upstream `-Werror` build fatal.

The application catalogue is glibc, inside boxes built on the Debian base. That is the purpose of
the [ring](../06-reference/glossary.md#ring) boundary: the host and the boxes need not share a C
library.

## GNU at every name, no multi-call userland

The base userland is the set of everyday command-line tools that scripts and people rely on, such
as the ones that copy files, search text and unpack archives. On KDOS it is GNU's: coreutils in
full, as separate programs, with grep, sed, gawk, findutils, diffutils, patch and tar. They are
cross-built in `10_bootstrap` and rebuilt as ports in `30_foundation`, two of the build's phases.
util-linux, procps-ng and iproute2 supply the system tools.

A multi-call userland is one program that acts as many tools, depending on the name it is started
under. The question was whether a compact one could serve as the base, as BusyBox does for Alpine.
The alternatives were toybox, BusyBox, uutils, chimerautils and sbase.

The deciding property is how a tool fails. A compact tool that differs from GNU tends to differ
silently: an `install -m644` that writes 0600, an `awk` that prints nothing, a `grep` that matches
nothing and reports no error. On a system that compiles every package, each such difference is a
build that goes wrong without failing, and the wrong output reaches the image.

The candidates compare as follows:

- BusyBox on musl gives different answers from GNU on about a third of a probe set, several of them
  wrong with no error, and its current releases are labelled unstable.
- uutils needs Rust, which the build has only after its compilers phase.
- GNU coreutils passes its own test suite on musl.

The cost is a longer first build stage and a few megabytes on the image. In return, every configure
script meets the tools upstream tested against, and a build which passes produced what it says it
did. See [Packaging](../03-architecture/packaging.md#the-base-userland).

## sysvinit as PID 1

PID 1 is the first program the kernel starts, also called init, and it starts everything else. On
KDOS it is [sysvinit](../06-reference/glossary.md#sysvinit) 3.18: `init`, `telinit`, `halt`,
`poweroff`, `reboot`, `shutdown`, `runlevel` and `killall5`, and nothing else from that package.
Every console is util-linux's `agetty`, and single-user mode is util-linux's `sulogin`.

The question was which init runs the numbered shell scripts, with systemd ruled out by
[principle](principles.md#no-systemd-init-units-or-service-manager). sysvinit was chosen for three
properties.

1. It gives [runlevels](../06-reference/glossary.md#runlevel), the numbered states an init can be
   asked to enter. Single-user mode, power-off and reboot are therefore states of `/etc/inittab`
   and need no code paths of their own.
2. It builds on musl and against utmps, the library that keeps the login records on musl, with no
   patch. It therefore writes the boot and runlevel records `who -b` and `who -r` read and the
   `/run/runlevel` file `runlevel` falls back on.
3. Its shutdown order is a list of `wait` entries anyone can read.

It does not supervise services, which means watching a background program and restarting it when it
stops. That stays the job of [`ksvc`](../06-reference/glossary.md#ksvc), so the choice of PID 1
changes nothing about how a daemon is run.

The constraint it brings is that `telinit` is the only way to ask it for a runlevel. It ignores
`SIGTERM`, and `SIGUSR2` closes its control FIFO for the rest of the boot. A program that wants the
machine off therefore runs `telinit 0` and never signals PID 1. See
[Boot and init](../03-architecture/boot-and-init.md#shutdown) for how the machine is taken down, and
[Login records](../03-architecture/boot-and-init.md#login-records) for the records `init` writes.

sysvinit has no notion of a login, and Plasma is built on one, so two programs run beside it.

**elogind** is logind, taken out of systemd's source tree and built on its own. It serves
`org.freedesktop.login1`, a D-Bus interface (D-Bus is the message system programs on a Linux
desktop use to call each other). Through it:

- SDDM records sessions and switches users;
- KWin opens the display and the input devices;
- PowerDevil suspends the machine and owns the lid;
- the lock screen locks before sleep.

elogind runs under `ksvc` like any daemon, and its power-off and reboot paths are sysvinit's, so a
Shut Down from Plasma still goes through runlevel 0 and `rcK`.

**turnstile** runs beside elogind for the part of `systemd --user`, systemd's manager of each
user's own services, that Plasma needs. It counts a user's logins across SDDM and the text
consoles, creates `/run/user/<uid>` at the first and removes it at the last, and has a backend
start that user's services. On KDOS the backend is a short script that runs
`/etc/kdos/user-services/` under `ksvc`, so a user's session bus and PipeWire are supervised exactly
as the system's daemons are.

systemd itself was the obvious way to get all of that, and it was not taken for reasons beyond the
principle:

- Its upstream calls its musl support incomplete and makes no promise to keep it.
- From version 260 it runs no SysV scripts, so every script in `/etc/init.d` would have to become a
  unit.
- It would make one project of the journal, the units and the user manager, jobs this system gives
  one program each.

dinit, on which Chimera Linux runs Plasma with elogind and turnstile, was the other candidate. It
would replace both sysvinit and `ksvc` with a service manager that orders services by a dependency
graph, and gain nothing Plasma needs: turnstile asks its backend only to start a user's services
and to say when they are ready.

The cost is about 226,000 lines of C from systemd's tree on the host, built with the patches Alpine
carries for musl, and pinned. elogind moves to a new release only with its patches proven again
through a full boot, login, logout, user switch, lock and suspend.

## Upstream archives are hash-checked release assets

KDOS builds its software from the source code each project publishes, usually as a compressed
archive. "Upstream" means the project that wrote the software. This entry is about where KDOS keeps
its copies of those archives, and it matters to you when you build KDOS or add a port.

Upstream source archives are not kept in git. Every source file a recipe names by a `sha256 =`
line is a release asset in the GitHub repository `kunaldawn/kdos`. A release asset is a file
attached to a release on GitHub. The `sha256 =` line holds the file's SHA-256 hash, a fingerprint
computed from the file's contents that changes when any byte of the file changes.

The exception is a small set of upstream files that git does carry, such as bash's and readline's
patch levels, the IANA registries, `certdata.txt` and a Tesseract language model. Those are never
archived.

### How the archive is laid out

The archive is a run of numbered volumes, pre-releases tagged `sources-1`, `sources-2` and on. Each
[shelf](../06-reference/glossary.md#shelf) of `ports/core` (a shelf is the subject directory a port
is filed under) has its volume, the second field of its line in `ports/shelves`.

A file goes into the volume of the first shelf, in the tree's sorted order, whose recipe names it,
under the name `<shelf>--<file>`. A file only old history names is kept as `attic--<file>` in the
highest volume. The asset carries the shelf and the file's own name, so a file's address reads like
what it is:

```
https://github.com/kunaldawn/kdos/releases/download/sources-1/archiver--zstd-1.5.7.tar.gz
```

The committed file `ports/sources.idx` records the release and the asset for each hash.

These are the archive's figures:

- The current recipes name 2,903 distinct files, 39.8 GiB in total: 45 that git carries, and 2,858
  that belong in the archive, spread over 102 shelves.
- The five volumes hold 243 to 1,000 assets each, a split file's parts counted, within GitHub's
  limit of 1,000 assets per release. `ports/shelves` assigns shelves to the first four. A file
  whose volume is full goes to the lowest-numbered volume with room, or opens the next one, which
  is how the fifth came to be.
- Sixty-four of the archived files exceed the 100 MiB a push to github.com refuses. They appear 90
  times across the port directories, because a file such as the LLVM source tarball serves several
  ports.
- The largest, `texlive`'s texmf tree, is 4.96 GB, over GitHub's 2 GiB limit per asset. Any file
  larger than 1,900 MiB is therefore stored as `<asset>.part01` onwards and joined by
  `ports/fetch`. The texmf tree and the Chromium source tarball are stored that way.

Two environment variables point the fetch somewhere else. `KDOS_SOURCES_REPO` names a different
archive repository, and `KDOS_SOURCES_BASE` a different download base. Setting `KDOS_SOURCES_BASE`
empty makes `make fetch` skip the archive and go from the local cache straight to upstream.

### The hash is the identity

The hash is the identity and the name is advisory. A recipe names contents, not a location. A file
that verifies is the file the recipe meant whether it came from the archive, from upstream or from
a mirror added in ten years, and none of those changes a commit. A readable name is what lets a
person browsing a release, or reading a URL in a log, see which file it is. The hash already
guarantees which bytes it is.

Two upstream files of different bytes under one filename on one shelf would meet in one volume, so
the second is stored as `<shelf>--<port>--<file>`, and a third as
`<shelf>--<port>--<hash12>--<file>`.

GitHub rewrites every character outside `[A-Za-z0-9._-]` in an asset name to a dot. The index
therefore records the name GitHub returned rather than the one asked for, and each asset's label
keeps the true name for the release page.

### Volumes and the index

Volumes keep the release page short: five archive releases rather than one per shelf. Each of the
first four is a readable run of neighbouring shelves in sorted order, its title naming the first
and the last. The fifth has no shelves of its own and holds the files that found their volume
full. A volume is planned to about 650 assets, so it has room for the versions to come before
GitHub's limit of 1,000.

The mapping is committed and never changes for a shelf that has one. `ports/publish --plan` gives a
volume only to a shelf without one, packing those into the highest volume and then new ones, so no
planning run moves a file. A file whose volume is full goes to the lowest-numbered volume with
room, or opens the next volume, and the index records where it went. A later `--rehome` brings it
home once its volume has room.

The index is what the naming costs: one committed line per file,
`<hash> <tag> <asset> <port>/<file>`, with `parts=<N>:<h1>,…` for a split file. `ports/publish`
writes the index only after GitHub reports every uploaded asset's digest equal to the bytes it sent.

The first line of the index, `# kdos-sources-index 2`, is its format. An index without it is not
read at all, so a checkout with an index of another format fetches from upstream rather than
misreading an address. The newest index says where every archived file is now, and an old checkout
can be fetched with it (`ports/fetch --tree <dir>`).

### What is never replaced, and what removes a file

The archive is append-only by default. A verified asset is never replaced, because replacing one
would silently change what an old commit builds. A checkout from five years ago finds the bytes it
was written against after upstream has moved or gone.

Two maintainer commands remove assets, and both say so by name.

- `ports/publish --rehome` moves a file whose port has changed shelf into the new shelf's volume
  and name, and a file that spilled back into its own volume. It deletes the old copy only once the
  new one is verified and both the working and the pushed index place the file elsewhere.
- `ports/publish --orphans --prune=yes-delete` deletes files no current recipe names. It spares
  every file a recipe at any `v*` tag names or a freeze list under `build/freeze/` holds. A
  checkout older than the pruning fetches those files from upstream.

For each KDOS release, `ports/publish --freeze <tag>` attaches `sources.sha256`, the list of every
hash that tag's recipes name, to the release of that tag, creating it as a draft when it does not
exist. The list is a convenience, one file that says what the release needs. What pins the hashes is
the tag itself: its recipes carry them, and git cannot change those without changing the tag.

### The archive on the release page

The archive's releases share the repository's release page with the KDOS releases. Each volume's
notes hold a section per shelf, with the shelf's description and every file of it the volume holds,
with version, size and hash. Each is a pre-release created with `make_latest` off, so "latest"
always means a KDOS system release.

GitHub's immutable releases stay off on the repository. The setting applies to every release in
it, and it would freeze an archive release at its first publication, after which no source could be
added to it.

### What the archive costs

The first cost is that a clone alone does not build. `make fetch` downloads the sources. It has to
run once after a clone and again after a recipe changes, and it is the only build step that uses
the network. It takes each file from the local cache or the archive, and falls back to the upstream
URL in the recipe's `source =` line. A file missing from the archive, or an archive that cannot be
reached, therefore costs a download from upstream rather than a failed build, as long as upstream
still has the file. See
[Where sources come from](../05-developer/developing.md#where-sources-come-from) for the order it
looks in, and [How KDOS is built](../05-developer/how-kdos-is-built.md) for where `make fetch`
sits in the build as a whole.

The second cost is on the publishing side. A new or bumped source has to reach the archive, by
`ports/publish`, before the commit naming it is pushed, or that commit builds on the machine that
wrote it and nowhere else. The pre-push hook in `script/hooks/` enforces this by refusing a push
whose recipes name a hash the archive cannot be shown to hold. See
[Writing ports](../05-developer/writing-ports.md#publishing-sources) for the procedure.

### Why not Git LFS or plain git

Git LFS, git's extension for storing large files outside the repository, would make a clone the
whole input to a build. It is not used because the sources do not fit in it.

- A free account has 10 GiB of LFS storage and 10 GiB of monthly bandwidth, shared across every
  repository the account owns.
- The current sources take 39.8 GiB, about four times that storage, on their own, before any older
  version the history names, and a single clone uses most of a month's bandwidth.
- Past the allowance LFS reads are blocked outright, not slowed, so a repository that depends on
  LFS stops checking out.

Release assets carry no total-size or bandwidth limit and allow 2 GiB per asset, and the files near
or over that are stored in parts. Plain git objects are not possible at all, since sixty-four of the
files exceed the push limit.

## One SDK image as the builder

Every phase of a build runs in one container image, the builder, and by default that image is the
KDOS SDK: `localhost/kdos-sdk:<tag>`, the build tools of a released KDOS build tree, written by
`70_image`'s `115_sdk.sh` and published beside that release's ISO as `kdos-sdk-<tag>.tar.xz`. It
holds GCC, binutils and musl, the GNU userland and the tools the configure scripts call, Python,
git, curl, `kpkg`, and the toolchains vendor bundles are generated with (Rust, Go, Node.js, GHC
and cabal). The same image runs `make build`, `make fetch` when its toolchain labels match the
tree's recipes, and the development image `testing/devdeps-image.sh` builds. The
first compilers of a build are then KDOS's own, from the release before, and not another
distribution's.

The question was what the starting compilers of a build should be, given that the result must not
depend on them. A build already cannot reach its builder's files: `00_cross` builds a cross
toolchain with them, and from `20_selfhost` on everything is compiled inside the new tree by a
compiler KDOS built. What the builder still decides is whether a clone can be built without
trusting another distribution's binaries, and whether the tools in it are the ones the tree
expects. An Alpine image answers neither: Alpine's GCC, Python and Rust are whatever its branch
carries that week, and a package manager newer than the compiler a port is built with can write a
lock file that compiler refuses. A separate image per task (one to build, a Debian one to fetch, an
Alpine one for the development image) is three sets of versions to keep in step. The SDK is one
set, the one the previous release was built with, and its labels say which.

**The tree pins its SDK by hash.** `ports/sdk.idx` names it in one line, `<sha256> <size>
<release> <asset> <ref>`; `make sdk-pull` downloads the asset, deletes it unless its size and
SHA-256 are the pin's, and loads it as `<ref>`. The release signing key is not in git, so that line
is the whole of a clone's trust in the download, and the pre-push hook refuses a pin whose asset its
release does not hold. An image cannot carry the hash of the commit that pins it, so a tree pins
the SDK of the release before it, and the pin for a release is committed after that release is
published: the `v0.3` tree pins `kdos-sdk-v0.2`, and the next tree pins `kdos-sdk-v0.3`. A pinned
SDK whose toolchains are older than the tree's recipes leaves `make fetch` to the Debian
`kdos-fetch` image while the pin is one `ports/fetch` lists for it.

**Alpine stays as the bootstrap and the cross-check.** `KDOS_BUILDER=alpine`, or a tree whose
`ports/sdk.idx` pins nothing, builds in `os-dev`, made from the repository's `Dockerfile` on Alpine
3.23. It trusts no KDOS binary, so it is how the chain of SDKs starts and how it is rebuilt if an
SDK is ever lost: the first SDK was cut from a tree built in it. It is also the second builder of a
reproducibility check: the same tree built in both gives the same packages, but for the few that
differ between any two builds, which the package store's check mode compares byte for byte (see
[Reproducible packages](../03-architecture/packaging.md#reproducible-packages)).

The cost is a download and a binary seed. The first `make build` of a clone downloads the SDK, about
620 MiB compressed and 3.5 GB loaded, before it compiles anything, and a release grows by that
asset. The seed is a binary KDOS made, not a smaller one: trusting a build means trusting the
previous release's compilers, and through the chain of SDKs the Alpine compilers that built the
first. That is the trusting-trust question every distribution that builds itself has, answered here
by the Alpine cross-check rather than by a reduced seed. A tree also builds with the previous
release's GCC as its first compiler for a whole cycle; the build configuration, which fixes the
compiler of every package, is the tree's own and not the SDK's. See
[Container engines and the builder image](../05-developer/developing.md#container-engines-and-the-builder-image)
and [How KDOS is built](../05-developer/how-kdos-is-built.md).

## `-march` measured per machine, not chosen for a population

This entry is about making programs faster on your particular processor. A compiler can be told,
with a `-march` flag, to use instructions that only newer processors have. The x86-64 processors
are grouped into feature levels by the instructions they offer: v1, the baseline every one of them
has, then `x86-64-v2`, `-v3` and `-v4`. A program built for a higher level may run faster, and it
does not run at all on a processor below that level.

KDOS measures CPU optimisation on the machine that will run the result.
[`kdos march`](../04-programs/kdos-command.md#kdos-march) does this for each port it is given:

1. It builds the port twice, once with the highest x86-64 feature level the CPU's `/proc/cpuinfo`
   flags allow.
2. It runs that port's own benchmark against both builds.
3. It keeps the flags only where the median win exceeds 3 per cent plus the machine's own measured
   noise.

The verdicts go to a ledger, `/var/lib/kdos/march.ledger`, which `kdos march report` prints: kept,
reverted and unmeasurable.

Three rules keep the measurement honest:

- A port with no `bench =` line in its recipe is unmeasurable, never a winner. Six ports under
  `ports/core` carry one.
- Each measurement takes the median of five runs by default. A single run measures the scheduler,
  and a mean measures the worst outlier.
- The noise floor is the larger spread of the two builds' own runs. A busy or thermally throttled
  machine therefore has to see a larger win before it keeps the flags.

The alternative was to ship every package built for one feature level. It was rejected because
published benchmarks of `x86-64-v3` show both gains and regressions: some programs run faster and
others slower, and some draw more power for the same work. A distribution that shipped v3 everywhere
would ship those regressions and never learn of them. Runtime dispatch, which would choose between
variants at load time, is not available on musl (see
[musl as the host C library](#musl-as-the-host-c-library)).

Every KDOS machine carries its compilers and its recipe tree, so rebuilding per machine is
available here in a way it is not for a binary distribution. That turns "which flags" into "did they
help on this machine", which is a question with a measurable answer.

## One release flag set, raised per port

Compiler flags are the options a build passes to the compiler and the linker. They decide how hard
the compiler works to make a program fast, and which protections against memory errors it builds
in. This entry says which flags every port gets, and matters to you when you write a recipe or ask
why a program is not built for more speed.

Every port from `20_selfhost` on builds with one set of flags, from `script/env/chroot.env`:

- for compiling,
  `-O2 -pipe -fPIC -fno-semantic-interposition -fstack-clash-protection -D_FORTIFY_SOURCE=2`;
- added to those, `-std=gnu11` for C, `-D_GLIBCXX_ASSERTIONS` for C++ and
  `-isystem /usr/include/fortify` for both (the fortified headers described below);
- for linking, `-Wl,-O1,--sort-common,--as-needed,-z,now,-z,pack-relative-relocs`;
- for Go, `-buildmode=pie`.

The whole set, with the defaults for CMake, cargo and Go, is in
[Writing ports](../05-developer/writing-ports.md#the-release-flags).

### Why `-O2`, and where a port goes higher

The `-O` flag sets the optimisation level: `-O2` and `-O3` ask the compiler for progressively more
optimisation, and `-Os` asks for small code. `-O2` is the level Arch, Fedora, Debian and Gentoo
build with. Alpine's base is `-Os` and T2 SDE's is `-Os` with `-O2` for hot code; both raise single
packages rather than the whole tree.

`-O3` across every port means larger code. It also means more exposure to undefined behaviour in
code nobody here has tested at that level. The gain is mostly vectorisation, which on the baseline
SSE2 target is small.

So `-O3`, LTO and PGO are per port. LTO, link-time optimisation, lets the compiler optimise across
all of a program's source files at once. PGO, profile-guided optimisation, optimises with
measurements from a trial run of the program.

- A recipe raises its own level where upstream's default or Alpine's recipe does.
- LTO is for a short list of hot code only: the media codecs and ffmpeg, zstd and lz4, pipewire,
  pixman, cairo and harfbuzz, python and Pillow, and cmake's own build. The list is in
  [Writing ports](../05-developer/writing-ports.md#every-port).
- CMake's Release `-O3` is left in place, because it is the configuration upstream tests.
- The one level below `-O2` is in the bare-metal cross compilers. The `libgcc` and `libstdc++`
  they build for a microcontroller are compiled `-Os`, as Alpine's are, because that code is linked
  into flash measured in kilobytes.

### What `-fno-semantic-interposition` trades

`-fPIC` makes code that can be loaded at any address, which a shared library needs. The global
`-fPIC` keeps static archives linkable into shared libraries. Under it, though, GCC may not inline
an exported function into a caller in the same file, since a preloaded library could replace it.

`-fno-semantic-interposition` gives that inlining back. The cost is that `LD_PRELOAD`, the variable
that loads a library ahead of all others, cannot replace a library's call to a function defined in
the same source file. Calls between files, and exported data, still go through the PLT and GOT, the
tables through which a program reaches functions and data in shared libraries.

### What is ruled out

Each rule below is given with its reason:

- **No feature level above x86-64 v1**, in any language. That is
  [`kdos march`'s](#-march-measured-per-machine-not-chosen-for-a-population) question, per machine.
- **No `-Ofast` or `-ffast-math` from the tree.** They break IEEE and `errno` semantics that
  numerical, database and audio code depends on. Where upstream chose one for its own code, as
  goxel, Hydrogen, Sauerbraten, Routino and SPLAT! do, the recipe keeps upstream's choice after the
  exported flags: that is the configuration upstream tests.
- **No global `-DNDEBUG`**, the definition that switches a program's assertions off. Some headers
  change a structure's layout under it, so a library and its consumer built with different settings
  would disagree. CMake's Release sets it for its own project. A meson port keeps its assertions
  unless it is one of the few hot ones listed in
  [Writing ports](../05-developer/writing-ports.md#meson).
- **No global `RUSTFLAGS`.** It replaces a project's own `.cargo/config` flags. No global
  `panic=abort`, which changes what `catch_unwind` does.
- **No global `-Werror`** of any kind. The flag turns compiler warnings into errors. It gains
  nothing at run time and fails ports hours into a build.
- **Hardening is not traded for speed.** These stay on every C and C++ port:
  - default PIE and SSP from the compiler (a PIE, or position-independent executable, can be loaded
    at a different address on each run, and SSP is the stack protector, which detects a stack
    buffer overflow before the function returns);
  - stack-clash probes;
  - a read-only GOT;
  - fortified C library calls through the `fortify-headers` port (musl has no `_FORTIFY_SOURCE` of
    its own);
  - libstdc++'s assertions.

  Go executables are PIE. Where the tree's flags do not reach is measured, not assumed:
  - Go has no stack protector or fortification.
  - GHC links its compiler and programs with `-z,now` but without PIE (its static libraries are not
    position-independent, so a `-pie` link fails, and only a `-dynamic` program links as PIE).
  - Rust has no stack protector by design.
  - yices2, wine, valgrind, LuaJIT (texlive's `luajittex`) and mednafen turn the stack protector
    off in their own builds.
  - What `00_cross` and `10_bootstrap` build, `kpkg` among it, is not fortified.

  The table is in [Writing ports](../05-developer/writing-ports.md#the-release-flags).
- **No control-flow protection** (`-fcf-protection`, Intel CET). The instructions cost nothing on
  an old processor, but the shadow stack needs the C library to enable it per process and to
  handle it across `setjmp`, signals and threads, and musl does neither. Indirect-branch tracking
  alone protects nothing without a kernel that enforces it for user space. Revisit when musl
  enables user shadow stacks.
- **`00_cross` and `10_bootstrap` keep their own plain flags**, from `script/env/host.env`. A flag
  the cross toolchain mishandled would break the compiler every later phase is built with. The
  exception is `kpkg` and `kinstall`. No package phase rebuilds them, so the binaries
  `10_bootstrap` compiles are the ones that ship, and their compile lines carry the tree's
  hardening themselves: `-fstack-protector-strong -fstack-clash-protection` and
  `-Wl,-O1,--as-needed,-z,now,-z,pack-relative-relocs -Wl,--build-id=sha1`.

## Alpine's security database, not NVD or OSV

[`kdos cve`](../04-programs/kdos-command.md#kdos-cve) tells you which of the packages KDOS builds
are older than a known security fix. A CVE is an entry in the public list of known security
vulnerabilities, each with its own number. This entry is about where the command gets its data.

It answers from a copy of Alpine Linux's security database that is vendored, meaning kept inside
this repository, and pruned. The copy is `src/system/kdos-tools/secdb/secdb.txt`, installed to
`/usr/share/kdos/secdb.txt`. It is about 335 KiB: 4,706 fix records for 879 packages, merged from
fourteen Alpine branches (`main` and `community` for v3.19 to v3.25) by `secdb/vendor.py`. It is
committed and diffable, so the answer needs no network.

The question it answers is narrow and exact: is the version KDOS pins older than the version
Alpine records as fixing a CVE on the branch KDOS pins. That is a version comparison, not a scan of
binaries. It uses libkpkg's `kp_vercmp`, the same comparator `kdos-portup`, the port-version
checker, uses.

Two other databases were considered:

- NVD was rejected because its data feeds are retired in favour of an API, which needs a network.
- OSV was rejected because it carries the same facts in a far larger download.

Alpine is the closest distribution to KDOS that publishes machine-readable security data: musl,
the same upstream tarballs, comparable version pins.

The limit is stated with every run:

- The database is keyed by Alpine package names, so a port named differently needs a
  `secdb = <alpine-name>` line in its recipe.
- A CVE fixed in a version Alpine never shipped is invisible.
- A package with no entry is reported unknown, never clean.
- The data ages, so `kdos cve` warns once it is more than 180 days old. `ports/update --cve` is
  the separate online cross-check.

See [Packaging](../03-architecture/packaging.md#vulnerability-tracking) for the database as built.

## The build shell lives beside the recipe

A [port](../06-reference/glossary.md#port) is the description of how KDOS builds one piece of
software. This entry is about the files that description is written in, and why the build commands
have a file of their own.

A port is two files. `kpkgbuild` is declarative metadata: lines such as the name, the version and
the dependencies. It is parsed and never sourced, which means a program reads its lines as data and
no shell ever runs them. `build.sh` beside it is ordinary bash. `bash -n`, shellcheck, syntax
highlighting and `git diff` all work on it, and no parser has to understand shell.

Three other formats were considered.

**A list of commands with no shell at all.** An argument-vector list, in which each command is
written as its separate arguments, would fit most ports. A minority need heredocs (blocks of text
written inline in a script), loops, redirects, globs and command substitution, and a format that
cannot express those cannot build them.

**A shell interpreter embedded in `kpkg`,** the host package manager. This was rejected because
there is no embeddable evaluator. The candidates are either parsers that do not execute, or
programs with their own `main()`, which would mean vendoring tens of thousands of lines of
third-party C into a tree that vendors almost none. It would gain nothing either, since bash is in
the sysroot (the tree the host is compiled into) before `kpkg` is compiled and ships on the target
regardless.

**A single file with the shell carried inline under INI-style section headers.** This was rejected
on a concrete case. The `rust` port's `build.sh` writes a `config.toml` through a heredoc whose
body contains a line reading exactly `[build]`, the start of a TOML section. A recipe format with
`[build]` as one of its own section headers would read that line as the start of its own section.

See [Writing ports](../05-developer/writing-ports.md) for the format as built.

## Ports are shelved by subject; identity is the bare name

This entry is about how the recipes are arranged on disk, and matters to you when you look for a
port or add one.

The upstream ports, about 2,400, are filed on 102 **shelves**, one directory per subject:
`ports/core/<shelf>/<name>/`, such as `ports/core/kde/kwin/` or `ports/core/games-board/kpat/`.

The shelf list is closed. It is the file `ports/shelves`, with one line per shelf giving its id,
the source-archive volume that keeps its files, and what belongs on it. A port may sit only on a
shelf that file lists.

A port's identity is its bare name: the shelf is where the recipe is filed and nothing more.

The question was how a person finds, reviews and places a port among some 2,400. A single flat
directory answers none of those. `ls` shows thousands of names in alphabetical order. Nothing says
that `kpat` and `gnome-mines` are the same kind of thing, or that a new card game belongs beside
them. Subject directories answer all three, in the way T2 SDE's `package/<repository>/<name>/`
does.

### The details that follow

Several details follow from what the rest of the system already assumes:

- **The shelves sit under `ports/core`, not directly under `ports/`.** `ports/` also holds the
  fetch, publish and update tools, the source index and the caches. `ports/core` is the repository
  root: every `PORT_REPO` value and the `/etc/kpkg.conf` default name it, as `/ports/core` inside
  the chroot's bind of `ports/`, and never a shelf inside it. (`PORT_REPO` is the list of
  repositories `kpkg` searches for a port.)
- **The shelf comes from the path alone. There is no `shelf =` recipe key.** A recipe's bytes are
  its [recipe hash](../03-architecture/packaging.md#e--the-recipe-hash), the fingerprint that
  decides what the build rebuilds. A new key in every recipe would change every hash and, under
  strict recipe matching, rebuild the whole tree. A key would also be a second statement of the
  shelf that could disagree with the first.
- **Everything names a port by its bare name.** `depends =` lines, the package lists, the package
  database, the binary host's index, delta names and `ports/sources.idx` all say `kwin`, never
  `kde/kwin`. Moving a port to another shelf is therefore a `git mv` plus moving its name to that
  shelf's file in its phase's package list, and changes no hash and no package. The same holds for
  prose: a comment or a page that means a port names the port, not its shelved path, since a path
  goes stale the day the port moves. A path appears only to show the layout itself.
- **A name is unique across the whole tree, and a duplicate is an error, not a choice.** `kpkg`
  looks a name up flat and then on every shelf of a repository. A second match inside one
  repository stops it with both paths named, as T2's tools abort on a name found in two trees.
  Picking the first would build whichever copy sorts earlier, with nothing saying so. The pre-push
  hook and preflight refuse a duplicate across `ports/core` and the `src/` areas before it is
  pushed.
- **`kpkg` descends into the shelves itself; they are never listed on `PORT_REPO`.** That list
  holds at most eight repositories, and a hundred shelves would not fit on it.
- **A shelf's name is constrained.** It is lowercase letters, digits and `-`.
  - It is never `libs`. A source-less port hashes `../../libs` from its directory, which for a core
    port is `ports/core/libs`, and a shelf by that name would be hashed whole into
    `containers-common` and `musl-ldd`.
  - It is never `core`, and never the name of a port, because a shelf named `perl` or `llvm` could
    not be told from a port of that name at the top of `ports/core`.
- **A `group =` family shares a shelf,** so the version checker's joint bump touches one directory.
- **KDOS's own ports are not shelved.** They keep their own areas under `src/`, for the reason in
  the next entry.

### How a shelf is chosen

The shelves are chosen by rules applied in order, the first that matches deciding:

1. a `group =` family stays together;
2. a name-prefix family (`python3-*`, `qt6-*`, `libretro-*`, `font-*`) decides;
3. KDE Frameworks go to `kf6`;
4. data and plug-ins follow the program they exist for;
5. an application is filed by what a person does with it and never by its toolkit or desktop
   project;
6. a library goes to its domain shelf when it has one.

[Writing ports](../05-developer/writing-ports.md#choosing-a-shelf) gives them in full.

The package lists are grouped by the same shelves, so there is one classification of the ports
rather than two that drift apart. See
[Packaging](../03-architecture/packaging.md#phases-package-lists-and-shelves).

### The alternatives to shelves, and what shelves cost

Three other arrangements were rejected:

- A single recipe key naming a category, read by the tools, was rejected for the hash reason above.
- Listing each shelf on `PORT_REPO` as a repository of its own was rejected because of its
  eight-entry limit, and because the first-wins rule between repositories would turn a duplicate
  into a silent choice.
- Filing applications under their toolkit or desktop project (a `kde-apps` or `gnome-apps` shelf)
  was rejected because a person looks for a file manager or a card game, not for the library it
  links.

The cost is judgement, and some checking:

- Some ports fit two shelves, and a rule has to pick one. Where the rules do not settle it, the
  shelf of the port's only main consumer wins, or failing that the shelf a person would open first.
- A name has to be unique across every one of the ports. One flat directory would enforce that by
  construction. Across shelves, the tools check it.
- Every tool that walks the tree descends exactly one level. A walker that did not would see no
  ports at all and report success, which is why `kpkg` warns about a repository that holds no port
  at either depth.

## KDOS's own code is divided by what each program is

This entry is about where the programs KDOS writes itself are kept in the repository. It matters to
you when you look for a program's source or add a new one.

KDOS's own software lives in six areas under `src/`, each one kind of thing:

| Area | Holds |
|---|---|
| `src/desktop` | KDOS's part of the Plasma desktop: Qt 6 and KDE Frameworks code (settings pages, plasmoids, the KRunner runner, KWin effects and scripts, the Discover backend, the look-and-feel packages, the installer's graphical front end) and the small C helpers the session runs, which link no toolkit |
| `src/daemons` | Root daemons whose client is the desktop account |
| `src/system` | The package manager, the `kdos` command and its services, packs and boxes and the socket that tags a box's windows, the installer's backend and text front end, and the two books as installed documentation; `kdos-kpkg` is built by script |
| `src/art` | Themes, pictures, sounds and the programs that generate them |
| `src/libs` | The nine `libk*` libraries |
| `src/devtools` | Programs that run on the build machine and are never installed: `kdosbuild` and `kdos-portup` |

A new program goes to the first area that fits:

1. a library goes to `src/libs`;
2. a program not installed on the target goes to `src/devtools`;
3. code that is part of the Plasma desktop, or that only the graphical session runs, goes to
   `src/desktop`;
4. a root daemon for the desktop account goes to `src/daemons`;
5. a picture, theme, sound or generator goes to `src/art`;
6. anything else goes to `src/system`, box infrastructure included.

Only `src/desktop` may link a toolkit (a library for building graphical interfaces), and only Qt 6,
KDE Frameworks and Plasma's own libraries. Preflight refuses any other `src/` port that links one
([Principles](principles.md#the-desktop-is-kde-plasma)).

Every port sits exactly two levels below `src/`, at `src/<area>/<name>/`. That depth is not a
style. Three things rely on it:

- every recipe that compiles a `libk*` library finds it at `$PORT_SRC/../../libs`;
- the recipe hash of every source-less port walks the same path;
- `kdos-installer` links its siblings `kinstall-core` and `kdos-appbox`'s `catalogue.c` into its
  own directory by `../` paths.

A third level would break all three.

The areas also carry the build's phase split. `40_lang` to `44_apps` and `60_kernel` search
`src/system` and `src/art`, and only `50_desktop` adds `src/desktop` and `src/daemons`. KDOS's
settings pages, plasmoids, KWin plugins and Discover backend link libplasma, KWin and libdiscover,
which `50_desktop` builds, and the daemons serve the session it assembles. No userland port can
therefore come to depend on either: the phase building it could not resolve the name. That makes
five repositories in the desktop phase, under the eight `PORT_REPO` holds.

Three other layouts were rejected:

- Flattening every program into `src/<name>/`. `../../libs` would stop resolving, the libraries
  would sit among the programs, and the phase split would have nothing to hang on.
- Grouping the libraries by kind. Their `libk` prefix already namespaces them, and moving them
  would change every `-I` flag in every build script that uses one and every path the recipe hash
  walks, for no gain.
- Shelving KDOS's own ports under `ports/core` with the upstream ones. This was rejected for the
  depth reason: a shelved port's `../../libs` is inside `ports/core`.

## Build phases are named, banded and closed

A [phase](../06-reference/glossary.md#phase) is one stage of the build. This entry is about how the
phases are named and what each one may contain. It matters to you when you run part of a build or
decide which phase a new port belongs to.

The build's phases live in `script/phases/`, one directory each. Each is named for what it builds
and numbered in bands of ten: `00_cross`, `10_bootstrap`, `20_selfhost`, `30_foundation`,
`31_compilers`, `40_lang`, `41_system`, `42_graphics`, `43_toolkits`, `44_apps`, `50_desktop`,
`60_kernel` and `70_image`. Each directory holds its steps or its package list (the list of ports
the phase installs) and its own environment, `phase.env`.

Steps inside a phase are numbered with gaps too, such as `10_bootstrap/060_gzip.sh`, `061_tar.sh`
and `062_coreutils.sh`. Their order is therefore the number and never an accident of the alphabet.

The gaps in the numbering mean a phase can be added between two others without renaming either.
That in turn avoids renaming every [snapshot](../06-reference/glossary.md#snapshot) (a saved copy
of a finished phase's result), log directory and page that names the later one. The names say what
a phase builds, so `--phases 43_toolkits` reads as what it does.

### How the userland is split

**The userland is split by the dependency graph, not by subject.** The userland is every program
that is not the kernel, and the dependency graph is the record of which port needs which. A port's
dependency closure is everything it needs, directly or through another port. Each phase's boundary
is a property of every port's dependency closure:

- `31_compilers` holds the large compilers (LLVM and Clang with their runtimes, Rust, Go, GHC, Zig,
  Node.js and Ruby) and a handful of tools built with them, and every later phase builds on them;
- `41_system` holds the ports that reach neither the graphics stack nor a toolkit;
- `42_graphics` holds those that reach the graphics stack but no toolkit;
- `43_toolkits` holds those that reach a toolkit;
- `44_apps` holds the applications nothing depends on, which reach a toolkit or, filed on an
  application shelf, the graphics stack.

Every port's dependencies sit in its own phase or an earlier one.
[Writing ports](../05-developer/writing-ports.md#which-phase-lists-a-port) gives the rule a new port
is placed by.

The split puts a restore point after `30_foundation`, about the first hour of native building. That
point is in front of the compilers that take most of the hours before `40_lang`. Another restore
point follows each layer of the userland.

`41_system`, 1,057 ports, is one phase because the graph does not support a finer cut.

- Any split of it by subject pushes a hundred or more ports past their subject's phase, because a
  system library filed on a hardware shelf sits under `openssh`, `gnutls` and `cups`.
- A split by dependency depth is valid but puts `zsh` beside `libpng`.

Its `packages.d/` gives it its grouping instead.

### What a phase's list holds

**From `30_foundation` on, a phase's list names exactly the ports the phase installs.** The
alternative is a list that names only what it wants and lets `depends =` pull in the rest. Such a
list lets a port move silently into an earlier phase when something there starts depending on it.
It also lets a list reach forward into a later phase's ports.

`testing/phaseclosure.py`, run by [preflight](../06-reference/glossary.md#preflight), checks this.
It requires each list's closure, less what earlier phases installed, to equal the list, and names
each port that breaks it with both phases.

**A large list is a directory of shelf files.** The five userland phases, `40_lang` to `44_apps`,
each read `packages.d/*.txt` in byte order as one list. The directory holds:

- one `<shelf>.txt` per shelf the phase draws on;
- one `src-<area>.txt` for the ports it builds from an area under `src/`;
- where a phase needs a run whose order a comment pins, an `00-order.txt` that sorts first and
  holds it. `41_system` carries that file with its header and no run in it.

A phase with one short list keeps a single `packages.txt`: its pinned run first and, where the list
holds more, the rest grouped by shelf under comment banners. The lists of `20_selfhost` and
`60_kernel` are a pinned run alone.

### Where the settings and the hook live

**Shared settings are written once.** Three files hold them:

- `script/env/common.env` holds what every phase sets (the reproducibility variables, `MAKEFLAGS`,
  strict recipe matching);
- `script/env/host.env` holds what the two host phases share;
- `script/env/chroot.env` holds what every chroot phase shares, such as the pinned compiler. A
  chroot phase runs its commands inside the tree being built
  ([chroot](../06-reference/glossary.md#chroot)).

A `phase.env` sources one of them and sets only what differs.

Some keys stay in the `phase.env` text itself. They are the keys the orchestrator, the program that
runs the phases, reads: the title, the description, the snapshot paths and exclusions, and
`CHROOT`. The orchestrator reads that file's text and follows no `source`. Set in a shared file
instead, `CHROOT=1` would run every chroot phase on the host. `PORT_REPO` stays there too, because
`testing/phaseclosure.py` reads it from that text in the same way. A phase that sets none searches
kpkg's default, `/ports/core`.

The pre-push hook, a script git runs before a push, sits in `script/hooks/` and nowhere else. A
clone is set up once with `git config core.hooksPath script/hooks`, which tells git to look for its
hooks there, and a hook at any other path would silently not run. See
[The pre-push check](../05-developer/developing.md#the-pre-push-check).

### What the phases cost

The cost is more phases and more snapshots.

Snapshots are off by default. A build asked for them (`--snapshot`, or `S` in the start-up picker)
saves a compressed layer as each phase up to `50_desktop` finishes. The layer holds what that phase
changed in the tree, on top of the whole tree the first phase saved, so each restore point is paid
for in disk. A phase opts out by leaving `KDOS_SNAPSHOT_PATHS` empty, as `60_kernel` and `70_image`
do. See [Snapshots](../05-developer/build-system.md#snapshots).

A list that names every port it installs is also longer than one that names only what it wants. A
new dependency that crosses a phase boundary fails preflight until a list moves.

Some real edges in the graph become visible this way:

- `podman`, `distrobox`, `qemu`, `libvirt` and `sane-backends` build in `43_toolkits`, because
  `gpgme` reaches Qt through `gnupg` and `pinentry`;
- `kdos-tools` builds in `42_graphics`, because `kbd` reaches Wayland through `libxkbcommon`.

See [The build system](../05-developer/build-system.md#phases).

## Signing the index, not every package

A digital signature lets a machine check that a file came from the holder of a particular key and
has not been altered since. This entry is about what KDOS signs so that a machine can trust the
prebuilt packages it downloads.

A [binhost](../06-reference/glossary.md#binhost) (a directory of prebuilt host packages with a signed
index) is protected by one Ed25519 signature over its index, `PACKAGES.sig` beside `PACKAGES`.
Ed25519 is a signature algorithm. The index carries every package's SHA-256, so one signature
covers all of them transitively: a package whose hash matches the signed index is the package the
signer listed.

A per-package `<file>.sig` sidecar, a signature file kept beside the package, exists for the
separate case of a package travelling on a USB stick with no index beside it.

Signing every artefact as the primary mechanism was rejected. It multiplies the work and the number
of things that can be individually wrong, without improving what is proven.

A signature file holds any number of signatures, one per line. It verifies when at least one line
verifies against a key in the local keyring, the set of keys the machine trusts. During a key
rollover, the change from one signing key to the next, both keys sign and a client trusting either
keeps working. Adding that to a format that holds only one signature would be a format change every
client has to understand.

The key id inside a signature is a label, not a selector. Every line is tried against every key in
the local keyring and against nothing outside it, so the id can never supply a key. See
[Packaging](../03-architecture/packaging.md#signing).

## Updates are signed slot images, with a binhost on the way

This entry is about how an installed machine moves to a new version of KDOS. An installed disk has
two [root slots](../06-reference/glossary.md#root-slot), two copies of the root filesystem named A
and B, and only one of them is running at a time.

An update of the operating system is a release, written into the root slot that is not running and
booted on trial. The system you are using is never the one being changed.

### What a release publishes, and how it is applied

Each release publishes, signed with its release key, what its build produced:

- the packages on a [binhost](../06-reference/glossary.md#binhost), a directory of prebuilt
  packages, with deltas against the release before;
- whole-slot images with deltas from each of the two releases before it.

A [delta](../06-reference/glossary.md#delta) is the difference between two versions of a file, so
an update downloads only what changed.

Two things apply an update: the command `kdos update apply`, and Discover through
`kdos-sysupdated`, the daemon that answers Discover's `sysupdate1` calls. Both do all the
downloading and writing in one step while the running system is untouched, then ask for a restart.
Nothing is applied unasked, and the nightly check reads only what is already on the machine.

Where the update comes from depends on the release:

- A release that carries an image updates by image. The image is the base, and the world set (what
  was installed on purpose) follows it into the slot from the same release's binhost.
- Otherwise the inactive slot is filled from the binhost. A machine with a package the binhost does
  not match is told so before the slot is touched.

Either way a package that was built on the machine is built again in the slot, and the rest are
downloaded. `kdos update apply --source` builds the release's signed recipe tree on the machine
instead.

### When the new slot is kept

A boot of the new slot before it is confirmed is a
[trial boot](../06-reference/glossary.md#trial-boot). The new slot is kept only once a boot of it
has done two things. It has finished `rcS`, the script that brings the system up at boot. It has
then had a Plasma session (or, on a machine SDDM does not log in automatically, the login screen)
up and answering for a minute. `kdos-sysupdated` marks the slot good only when both have happened.

A trial that never gets that far uses up its attempts and the next boot falls back to the slot that
worked.

Waiting for a session on every machine would roll a good release back whenever its one trial boot
is left at the login screen. A desktop that breaks only after a login is therefore kept, and System
Versions starts the other slot by hand.

### The alternative to published binaries, and what updates cost

Building every update on the machine was the alternative, and it needs no published binaries at
all. One signed recipe tree is the whole trust root, and every source is checked against a hash it
names. It was not taken as the default for three reasons:

- an update that compiles a new Qt or a browser takes hours and the network for every source;
- a machine offline cannot update;
- a person who asked for a desktop should not wait for a compiler.

Images are preferred to packages because an image is one hash for the whole root. It cannot
half-apply, and the slot it writes is the slot that was tested.

The costs are these:

- a release has to build, sign and publish its binhost and images beside the ISO;
- the release key vouches for binaries, not only for a recipe tree;
- every update ends in a restart.

Every binary is still built from this tree's recipes, so a published package can be rebuilt and
compared byte for byte ([Principles](principles.md#reproducible-by-construction)). See
[Packaging](../03-architecture/packaging.md#updating-a-machine).

## One installer backend, two front ends

This entry is about the program that puts KDOS on a disk. A backend is the part of a program that
does the work, and a front end is the part you see and answer.

The installer is one backend, `kinstall`'s probing, configuration and installation code, under two
front ends:

- a [Kirigami](../06-reference/glossary.md#kirigami) application on the live desktop (Kirigami is
  KDE's library for building application interfaces);
- a text interface for a serial console and for unattended installs.

The graphical front end asks the same questions the text one does. It works with the backend like
this:

- It runs as the live session's user.
- It asks the backend what the machine holds and what an answer would do.
- It starts the backend as root through polkit, the service that decides whether a user may do
  something that needs root, with the answers on its standard input.
- It follows the backend's progress as a stream of JSON events.

No Qt code therefore runs as root, and the two front ends share one check of the answers.

A manual disk layout is made in KDE Partition Manager, and the installer takes it from there. At the
account step the installer either creates the user, which is the default, or leaves the machine for
its first owner, who meets plasma-setup at the first boot.

Two installers were the alternative: a graphical one written in Qt beside the text one kept for
serial consoles. It was not taken because two installers are two implementations of what a disk
layout, an encrypted root and a pair of root slots mean, and the one nobody is testing drifts
([Principles](principles.md#one-implementation-of-an-idea)).

The backend links no toolkit, so it still runs from a serial console and before any desktop exists.
The cost is an event protocol between the backend and the graphical front end that both sides have
to keep.

## Freezing a demo rather than writing one

KDOS ships a demo, `kdos-bb`, that plays animated scenes drawn in text characters in a terminal, set
to music. This entry is about where that program comes from.

The ASCII-art demo, `kdos-bb`, is a frozen hard fork of the AA-project's `bb` 1.3rc1, recorded in
`src/art/kdos-bb/KDOS-FORK`. ASCII art is a picture made of text characters. A hard fork is a copy
of a project's source that is developed apart from the original, and this one is frozen: it does
not follow upstream.

Of the 81 files upstream ships, the fork keeps:

- the sources and headers the binary is built from;
- the three `.s3m` tracker modules (a tracker module is a music file that holds both the
  instrument samples and the score);
- the authors' own credits scroll.

The autotools apparatus, upstream's generated configure-and-make build, is replaced by a static
`aconfig.h` and a `build.sh` that calls the compiler. The fork's `src/` holds 44 C sources, one of
them `kdostux.c`, an image generated by `genimg.py`, and 16 headers, one of them `aconfig.h`.

`KDOS-FORK` lists every change the fork makes, and they fall into two groups.

### Changes the demo needs to run here

- `clear_zbuff()` clears exactly the `sizeof(int)` per cell it allocates. Clearing `sizeof(long)`,
  double that on x86-64, corrupts the heap.
- The message scroll moves overlapping ranges with `memmove`, because `memcpy` on them is undefined
  and musl does not tolerate it.
- `REGISTERS(n)` expands to nothing, because the x86-32-only `regparm` attribute warns on every
  declaration here.
- The drawing is paced on a deadline grid of one frame per 16 ms.
- The mixer runs on its own thread so the music does not starve while a frame is drawn.
- The scene clock follows the music player so the two stay in step.
- Each frame is wrapped in synchronized output (DECSET 2026), so a terminal that supports it draws
  whole frames rather than halves of two.

### Changes to what the demo shows and how it starts

- It starts by itself, with `-nosound` and `-mixer` as flags in place of upstream's two start-up
  questions.
- The flash words and the closing text carry KDOS's mark.
- The mascot fills two beats: the flash word upstream left as an empty strobe, and a logo beat
  before the closing text scrolls.
- The closing text turns its own pages in time with the last module.

Every upstream contributor line and every Special Thanks in the credits is kept unchanged. The
credits add one KDOS entry, for the musl fix and the threaded mixer, and point to `KDOS-FORK`
beside `COPYING` for what the fork changed.

### The alternative to a fork

A demo written from scratch was the alternative. `bb` is a set of scenes paced against the three
tracker modules it ships with. Reaching that from nothing would be a project of its own, where the
fork needed only the changes listed above. See [kdos-bb](../04-programs/kdos-bb.md).

## Narrowings

A narrowing is a decision that reads like a gap. The thing is not there, and it is not there because
a smaller answer was chosen over a larger one. Each of these is too small for a full entry of its
own, and each has the same shape: what was asked for, what is built instead, and what the larger
answer would have cost.

### Invitations are read, not answered

An invitation in a message `aerc` shows is read and never answered. `aerc` is a mail client that
runs in a terminal, and an invitation arrives as a `text/calendar` part of a message.

The shipped `aerc` configuration sends `text/calendar` parts through `kdos-part ics`, which runs
aerc's own calendar filter. The filter prints the event (summary, times, location, who was asked)
and writes nothing anywhere.

The reason is when a filter runs. A filter runs every time a message scrolls past, so one that
imported would accept every meeting it was scrolled over.

Filing an invitation from aerc is manual and works. You have two ways:

- `:save` the part out of the message and `khal import` it;
- open it, which hands it to the system's calendar handler, Thunderbird.

### No raw-block-device applications

Applications that need raw block devices are not in the catalogue: partitioners, drive-health
tools, recovery tools. A raw block device is a whole disk or partition as the kernel presents it,
below any filesystem.

A rootless container, one started by an ordinary user without root's privileges, cannot do anything
useful with a block device. A launcher that opens onto a permission error teaches somebody that the
machine is broken.

Those jobs are native tools on the host, where the privilege is: `parted`, `gptfdisk`,
`smartmontools`, `testdisk` and `ddrescue` are ports.

### No other compositor's private protocols

Programs that need another compositor's private protocols are not on the host. A private protocol
here is a Wayland extension that one family of compositors implements and others do not.

`grim` and `wf-recorder` capture the screen through the wlroots capture protocols, which KWin does
not implement. Screenshots and recordings are therefore Spectacle's. Spectacle asks KWin's own
screenshot interface and the screen-cast portal, and `kdos-shot` is a front end to it.

The desktop is shared over VNC by krfb and over RDP by krdp, which reach the screen the same way.

### Nothing downloads at run time

Nothing downloads a component at run time on its own. Once installed, nothing may depend on a
download an offline machine cannot make. Three cases follow from that rule:

- **Wine gets no Microsoft core fonts**, which would be fetched from Microsoft's servers. A Windows
  program that wants a specific proprietary font gets a substitute.
- **`winetricks`**, which fetches Windows runtimes from their vendors, is a native port in the
  `gaming` group and downloads only the runtime a person names. It is not in the box catalogue, and
  nothing on the base runs it.
- **KDE's "Get New…" service, KNewStuff, is switched off for every program** (`ghns=false` under
  `[KDE Action Restrictions]` in the distribution's `kdeglobals`). No settings page therefore
  offers to fetch a theme, a wallpaper or a script from store.kde.org. What KDOS offers instead is
  a curated add-on pack in the base, which Discover lists.

### A library edit rebuilds every in-tree port

Editing a library rebuilds every port of KDOS's own software that builds from the tree, not only its
consumers. This matters to you when you change a file under `src/libs` and see more rebuilt than
you expected.

A port under `src/` with no `source =` line builds from the tree, as every port there does. Each
one that uses a `libk*` library compiles it into itself, its `build.sh` naming the ones it uses as
a glob under `$LIBS`.

Working out which ports an edit reaches would need a shell parser inside the package manager. So
`kp_hash.c` puts the whole of `src/libs` into the
[recipe hash](../06-reference/glossary.md#recipe-hash) of every such port instead. The recipe hash
is the fingerprint that decides whether a port is rebuilt.

The test is the recipe and where it sits:

- The hash walks `src/libs` for every port with no source (no `source =` line, or an empty one)
  whose directory has a `../../libs` beside it. That is every port under `src/`, since each sits at
  `src/<area>/<name>/`.
- The two source-less ports under `ports/core`, `musl-ldd` and `containers-common`, sit on a shelf,
  where `../../libs` is `ports/core/libs`, a name no shelf may take. They hash their own directory
  alone.
- Every other port under `ports/core` is unaffected.

Each rebuild takes seconds, while a parser would be a second build system whose mistakes show only
as missed rebuilds.

### util-linux switch_root in the initramfs

The [initramfs](../06-reference/glossary.md#initramfs) is the small archive the kernel unpacks into
memory and runs first, to get the real system mounted. Its last act is to hand over to the real
root filesystem, and the program that does so is `switch_root`.

The initramfs carries util-linux's `switch_root`, which moves the new root onto the root of the
mount namespace (the set of mounted filesystems a process sees) before it `chroot()`s.

A `switch_root` that only `chroot()`s leaves every process on the booted system chrooted, that is,
running with a changed root directory. The kernel refuses a chrooted caller a new user namespace,
the kernel feature a rootless container is built on, so every rootless container would be refused.
The machine boots normally either way.

The initramfs step therefore refuses to build an initramfs whose `switch_root`, `mount`, `umount`,
`losetup`, `dmesg`, `setsid` or `blkid` does not name util-linux in its `--version`. See
[Boot and init](../03-architecture/boot-and-init.md#switch_root).

## See also

- [Why KDOS](why-kdos.md) — the properties these decisions serve
- [How KDOS differs](how-kdos-differs.md) — how other distributions answer the same questions
- [Principles](principles.md) — the rules that follow from them
- [Packs and boxes](../03-architecture/packs-and-boxes.md) — the pack and store decisions as built
- [Session](../03-architecture/session.md) — the login, elogind, turnstile and Plasma's start-up
  as built
- [The window model](../03-architecture/window-model.md) — KWin as KDOS configures it
- [Writing ports](../05-developer/writing-ports.md) — the recipe format and publishing sources
- [How KDOS is built](../05-developer/how-kdos-is-built.md) — the build from a clone to an ISO,
  where the source archive and the recipe hash come into play
- [The ports catalogue](../06-reference/ports-catalogue.md) — every port the build and security
  decisions apply to, by shelf
- [Known gaps](../06-reference/known-gaps.md) — what these decisions leave undone
- [Glossary](../06-reference/glossary.md) — the terms these entries use

<!-- book-nav -->
---

*Part I — Introduction, chapter 4.* Previous: [3. Principles](principles.md) · [Contents](../README.md) · Next: [5. Getting started](../02-user-guide/getting-started.md)
