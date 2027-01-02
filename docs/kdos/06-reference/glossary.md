# Glossary

This page explains the words the rest of the book uses in a KDOS sense. Each entry says what the thing
is, and links to the page that treats it where there is one. A word in *italics* has an entry of its own.

[Architecture overview](../03-architecture/overview.md) shows how the parts of the running system fit
together, and [How KDOS is built](../05-developer/how-kdos-is-built.md) does the same for the build.

## Terms

### accent

One of KDOS's eight colour palettes: phosphor, amber, ice, bone, norton, borland, perfect and paper.
Bone is the default, and paper is the one light accent. The accent colours the desktop, the terminal,
the login screen, the boot menu and the console. Change it with `kdos theme <accent>` or on System
Settings' KDOS Look page. Your choice is one word in `~/.config/kdos/accent`, and the machine's is in
`/etc/kdos/accent`. See [Theming](../02-user-guide/theming.md).

### alien app

A graphical application that KDOS does not compile. It is built on your machine from the *catalogue*,
or imported as *packs*, and runs in a *box*. The opposite is a *native application*. See
[Applications](../02-user-guide/applications.md#what-an-alien-app-is).

### appbox

`kdos-appbox`, the program that installs, launches and exports boxed applications. See
[kdos-appbox](../04-programs/kdos-appbox.md).

### area

One of the six directories under `src/` that hold KDOS's own code: `system`, `daemons`, `desktop`,
`art`, `libs` and `devtools`. The first four hold *ports*, each at `src/<area>/<name>/`. An area is not
a *shelf*. See [Packaging](../03-architecture/packaging.md#the-recipes-under-src).

### bake

To make the image in the last *phase*, `70_image`. What is baked into the image is put there at build
time and not installed on the running machine. See
[How KDOS is built](../05-developer/how-kdos-is-built.md#packaging-70_image).

### base

The bottom layer of a boxed application: a whole root filesystem that *runtimes* and applications
build on. The *catalogue* has two, `alpine` and `base` (Debian). A base pack is a base carried as a
*pack*. The base image is another thing: the packages on the *medium*, listed in `ports/base`. See
[Packs and boxes](../03-architecture/packs-and-boxes.md#the-catalogue).

### binhost

The binary host: a directory of prebuilt packages with a signed index. `kdos update` uses the one a
release publishes, or the one `binhost =` in `/etc/kdos/update.conf` names, and `kpkg binhost` uses one
on a local path. A package is used only when its architecture, *build-config hash* and *recipe hash*
equal this machine's. See [Packaging](../03-architecture/packaging.md#the-binary-host).

### bless

To confirm a *trial boot*, so that the new version stays. It happens by itself once the services have
started and a Plasma session has run for a minute. On a machine that logs nobody in automatically, the
login screen staying up for a minute counts instead. `kdos-bootctl mark-good` does it by hand. See
[Discover](../04-programs/discover.md#restart-trial-and-confirmation).

### box

A container that one application, or one working environment, runs in. It is run by podman as you,
without root's privileges. There are three kinds:

- a **pack box**, over mounted *packs*;
- a **store box**, over an image the store *lane* built on your machine;
- a **development box**, which distrobox makes over somebody else's image, and which is the least
  confined.

A box limits what an application gets from the desktop. It is not a boundary against you: by default
it shares your home directory. See
[Packs and boxes](../03-architecture/packs-and-boxes.md#the-box) and
[The security model](../03-architecture/security-model.md).

### box colour

The colour of the title bar of a *box*'s windows, which shows which box a window belongs to. Set it
with `accent =` in the *box profile* or on the Boxes page. A box with none has a grey title bar. See
[KWin](../04-programs/kwin.md#the-box-colour).

### box profile

`~/.config/kdos/boxes/<name>.conf`, the settings of one box. `kdos-box profile <name>` prints each
key with what applies it, and marks with `!` a setting it cannot enforce. See
[kdos-appbox](../04-programs/kdos-appbox.md#box-profiles).

### build-config hash

A SHA-256 over the architecture, the target, the C library, the compiler and its flags. With the
*recipe hash* it decides whether a prebuilt package fits this machine. In a package index it is the
`B:` line. See [Packaging](../03-architecture/packaging.md#b--the-build-config-hash).

### builder image

The container image a build runs in: the *KDOS SDK* by default, or an Alpine image, `os-dev`, with
`KDOS_BUILDER=alpine`. Nothing from it is installed. See
[Developing](../05-developer/developing.md#container-engines-and-the-builder-image).

### catalogue

The list of every application KDOS can build into a *box*, as Debian packages. It is
`/usr/share/kdos/appstore/catalogue`, from `src/system/kdos-appbox/catalogue`. It is not
[the ports catalogue](ports-catalogue.md), which lists host *ports*. See
[Packs and boxes](../03-architecture/packs-and-boxes.md#the-catalogue).

### chroot

A directory that a process is made to treat as `/`. Every build *phase* from `20_selfhost` on runs
inside the *target tree* this way, so it uses only what earlier phases put there.
`script/chroot/enter.sh` opens a shell in it. See
[The build system](../05-developer/build-system.md#the-chroot).

### commit

The Wayland request that makes a program's changes to a window take effect. Nothing a program draws is
shown until it commits. See *configure*.

### compose

To put together a pack box's root filesystem from its *packs*. `kdos-packd` does it before every start
of the box. See [Packs and boxes](../03-architecture/packs-and-boxes.md#composition).

### configure

The Wayland message in which the compositor, *KWin*, gives a window its size and state. The program
acknowledges it, draws and *commits*.

### cross toolchain

A compiler and linker that run on one system and make programs for another. The first *phase*,
`00_cross`, builds one into `build/cross`, because the system KDOS is to run on does not exist yet.
See [How KDOS is built](../05-developer/how-kdos-is-built.md#the-cross-toolchain-00_cross).

### data pack

A *pack* that carries a dataset and no program. Programs reach it only through *grafts*. See
[Packs and boxes](../03-architecture/packs-and-boxes.md#grafts-and-data-packs).

### delta

The difference between two versions of a package, a *pack* or a *slot image*, so that an update
downloads only what changed. What it rebuilds is checked against a hash from a signed index. See
[Packaging](../03-architecture/packaging.md#deltas).

### desk

One of the three panel layouts KDOS offers: **KDOS**, the default, **Dock** and **Tiling**. Welcome
Center asks at the first login. `kdos desk <name>` changes it, and `kdos desk undo` puts the old
panels back. See [The Plasma shell](../04-programs/plasma-shell.md#the-desks).

### Discover

KDE's software centre, `plasma-discover`. It shows the *catalogue*, *boxes*, host *ports*, Flatpaks,
firmware and system updates in one window. See [Discover](../04-programs/discover.md).

### elogind

systemd's login manager, taken out and run on its own. It tracks who is logged in, hands the screen
and input devices to the session in front, and suspends or powers off the machine when polkit allows
it. It supervises nothing. See [The session](../03-architecture/session.md).

### EROFS

A compressed, read-only filesystem of the Linux kernel. Every *pack* is one. See
[Packs and boxes](../03-architecture/packs-and-boxes.md#a-pack-is-an-image-with-parts-appended).

### ESP

The EFI system partition, from which UEFI firmware starts the machine. On an installed disk it holds
the Limine loader, the boot menu and one kernel for each *root slot*. `kdos-bootctl` owns it. See
[Boot and init](../03-architecture/boot-and-init.md#one-kernel-per-slot).

### exclusive zone

The strip of a screen that a panel keeps for itself, so that windows stay clear of it. See *layer
surface*.

### facet

One of the three classes of a package's files: run time, development and documentation. The image
installs the first, and `kdos update install --dev` brings the rest. See
[Packaging](../03-architecture/packaging.md#facets).

### fixture

Recorded system state that a test gives a program in place of the live machine, under
`testing/fixtures/`. See [Testing](../05-developer/testing.md#fixtures).

### Flatpak

A format for desktop applications that KDOS does not build. *Discover* installs and updates them once
you have added a remote, such as Flathub. They are not *boxes*. See
[Applications](../02-user-guide/applications.md#flatpaks).

### global theme

A Plasma package that sets colours, style, window decoration, icons, pointer, wallpaper and splash
together. KDOS ships one for each *accent*, `org.kdos.<accent>.desktop`. See
[Theming](../02-user-guide/theming.md).

### glyph tier

Which drawing characters a KDOS terminal program uses: **rich** in a UTF-8 terminal, **vt** on the
Linux console and **ascii** without UTF-8. See
[The design language](../03-architecture/design-language.md#the-glyph-tiers).

### graft

A link that places a *data pack*'s files where a program looks for them, on the host or in a box.
`kdos-appbox import` makes them. See
[Packs and boxes](../03-architecture/packs-and-boxes.md#grafts-and-data-packs).

### greeter

The login screen. On KDOS it is *SDDM*'s, in the `kdos` theme, on a copy of *KWin* of its own. See
[Boot and init](../03-architecture/boot-and-init.md#the-display-manager).

### group

The word has two meanings.

- A **group of software** is a set picked for one job and installed in one step, such as `office`. It
  holds native *ports*, boxed applications or both. See
  [Groups](../02-user-guide/applications.md#groups).
- The **`group =` key** in a *recipe* ties together ports that are released together, so that the
  version checker moves them in one step. See
  [Packaging](../03-architecture/packaging.md#the-group-key).

### held snapshot

A replaced or deleted *snapshot* that is kept in `build/snapshots/.held/` because a *snapshot layer*
still needs it. It goes when nothing does. See
[The build system](../05-developer/build-system.md#what-a-snapshot-directory-holds).

### host

The KDOS system itself, as opposed to what runs in a *box*. In a build, it is also the machine you
build on. See [Architecture overview](../03-architecture/overview.md).

### initramfs

The small archive the kernel unpacks into memory and runs first. It finds, unlocks and mounts the real
root filesystem and hands over to it. On the live *medium* it builds an *overlay* root instead. See
[Boot and init](../03-architecture/boot-and-init.md#the-initramfs).

### KCM

A KDE configuration module: one page of System Settings. See
[KDOS's settings pages](../04-programs/kdos-settings.md).

### KConfig

KDE's settings library and its file format: `[Group]` headers and `Key=value` lines. It merges files of
one name from several directories, and the first directory that sets a key wins. `kwriteconfig6` and
`kreadconfig6` change and read one key. See
[Configuration](configuration.md#where-configuration-lives).

### kded

`kded6`, the KDE daemon that runs small session modules, such as keyboard settings and the device
notifier. KDOS's own module keeps the *accent* in step with the *global theme*. See
[The Plasma shell](../04-programs/plasma-shell.md#kded-kdos).

### KDOS SDK

The build tools of a released KDOS as one container image, `localhost/kdos-sdk:<tag>`. It is the
default *builder image*, and `ports/sdk.idx` names the one this tree uses. See
[Developing](../05-developer/developing.md#container-engines-and-the-builder-image).

### kdos-packd

The root daemon that installs and mounts *packs*, *composes* boxes and places *grafts*. It answers
root and the `wheel` group only. See [The daemons](../04-programs/daemons.md#kdos-packd).

### kdosbuild

The program behind `make build`. It runs the *phases*, writes the logs and timings, takes and restores
*snapshots*, and draws the build screen. See
[The build system](../05-developer/build-system.md#kdosbuild).

### key chord

Keys pressed together, such as `Meta+Return`. `Meta+F1` shows KDOS's own, and System Settings'
Shortcuts page changes any of them. See [KWin](../04-programs/kwin.md#shortcuts).

### kimpanel

The protocol by which an input method such as fcitx5 hands its candidate list to a Plasma widget. See
[The session](../03-architecture/session.md#input-methods).

### KIO

KDE's file access. With it, a KDE program opens `sftp:/`, `smb:/` or `trash:/` as it opens a local
folder. KDOS adds `library:/`, the offline library. See
[The Plasma shell](../04-programs/plasma-shell.md#the-library-as-a-folder).

### Kirigami

KDE's Qt Quick toolkit for applications and settings pages. KDOS's own are written in it. See
[Writing desktop software](../05-developer/writing-desktop-software.md).

### kpkg

The host's package manager. It builds a *port* from its *recipe*, installs the package and decides what
to rebuild. Its database is `/var/lib/kpkg/db/`. See
[Packaging](../03-architecture/packaging.md#kpkg).

### kpkgbuild

The metadata file of a *port*: `key = value` lines that are read and never run as shell. See
[Writing ports](../05-developer/writing-ports.md#kpkgbuild). `kpkgbuild` is also a command, which builds
the port in the current directory without installing it.

### kpkgdepends

The command that prints the order in which to install a list of *ports* and everything they need. See
[Packaging](../03-architecture/packaging.md#kpkg).

### KRunner

Plasma's search and command line, on `Alt+Space`. KDOS adds the `kdos` commands, *routes*, shortcuts
and the offline library to its results. See
[The Plasma shell](../04-programs/plasma-shell.md#krunner-and-the-kdos-runner).

### ksvc

The program that watches a daemon and starts it again five seconds after it exits. Under the name
`service` it lists, starts, stops, enables and disables services, and with `--user` it does so for
*user services*. See
[The kdos command](../04-programs/kdos-command.md#ksvc-and-service).

### KWin

Plasma's compositor and window manager, `kwin_wayland`. It draws every window, runs the effects, keeps
the global shortcuts and the lock screen, and starts *Xwayland*. See
[KWin](../04-programs/kwin.md).

### Landlock

A Linux kernel feature by which a program limits what it and its children may reach, without root.
`kdos sandbox` uses it. See [The kdos command](../04-programs/kdos-command.md#kdos-sandbox).

### lane

A route by which software arrives. The word is used in two places.

- An application reaches a *box* by the **store lane**, which builds it from the *catalogue*, or by the
  **import lane**, which installs *packs* someone exported. See
  [Packs and boxes](../03-architecture/packs-and-boxes.md#two-lanes-one-box).
- An update fills a *root slot* by one of three lanes: image, binhost or source. See
  [Packaging](../03-architecture/packaging.md#the-three-lanes).

### layer surface

A part of the desktop fixed to the edges of a screen, above or below the windows, such as a panel. A
box cannot make one unless its profile grants `layer-shell`. See
[KWin](../04-programs/kwin.md#what-a-box-may-bind).

### layout template

A Plasma package that lays out panels and widgets. Each *desk* is one, such as `org.kdos.desk.dock`.
See [The Plasma shell](../04-programs/plasma-shell.md#how-a-desk-is-laid-out).

### march ledger

`/var/lib/kdos/march.ledger`, where `kdos march` records whether building a *port* for this processor
made it faster. `kdos march report` prints it. See
[The kdos command](../04-programs/kdos-command.md#kdos-march).

### medium

The USB stick or disc image KDOS starts from. See
[Boot and init](../03-architecture/boot-and-init.md#the-live-medium-and-persistence).

### musl

The C library every *host* program uses, where most distributions use glibc. A program built for glibc
runs only in a *box*. See
[Decisions](../01-philosophy/decisions.md#musl-as-the-host-c-library).

### native application

A graphical application built as a *port* and installed on the *host*, such as GIMP or Kate. It runs
without a *box*. The opposite is an *alien app*. See
[Applications](../02-user-guide/applications.md#where-applications-come-from).

### overlay

A filesystem that shows a writable layer on top of read-only ones as a single tree. Changes land in the
top layer. The live *medium*'s root and a pack box's root are overlays. See
[Packs and boxes](../03-architecture/packs-and-boxes.md#composition).

### pack

One application, *runtime*, *base* or dataset as a single signed file, with the extension `.kpack`. See
[Packs and boxes](../03-architecture/packs-and-boxes.md).

### pack store

`/var/lib/kdos/packs`, where installed *packs* are kept. On an installed machine it is
`/home/.kdos/packs`, so both *root slots* share it. It is not the store *lane*. See
[Packs and boxes](../03-architecture/packs-and-boxes.md#installing-a-pack).

### package list

The names of the *ports* a *phase* installs, one to a line: `packages.txt`, or the files of a
`packages.d/` directory with one file for each *shelf*. See
[Packaging](../03-architecture/packaging.md#phases-package-lists-and-shelves).

### phase

One stage of the build: a directory under `script/phases/`. The thirteen run in the order of their
names, from `00_cross` to `70_image`. See
[The build system](../05-developer/build-system.md#phases).

### Phosphor mode

An optional look that makes the screen resemble an old CRT monitor. It is off by default. Turn it on
with `kdos phosphor on` or on the KDOS Look page. It needs hardware OpenGL. It is not `phosphor`, which
is an *accent*. See [KWin](../04-programs/kwin.md#phosphor-mode).

### Plasma

KDE Plasma, the desktop: *KWin*, `plasmashell` with its panels and widgets, *KRunner*, System Settings
and *Discover*. See [The desktop](../02-user-guide/desktop.md).

### plasmoid

A Plasma widget on a panel or the desktop, such as the Start menu or the clock. See
[The Plasma shell](../04-programs/plasma-shell.md#the-system-tray).

### port

One piece of *host* software as the KDOS source tree describes it: a directory with a *kpkgbuild* and a
`build.sh`. Upstream software is in `ports/core/`, on a *shelf*, and KDOS's own is in an *area* under
`src/`. Its bare name is unique. See [Writing ports](../05-developer/writing-ports.md) and
[The ports catalogue](ports-catalogue.md).

### portal

The service by which an application asks the desktop to open a file chooser, share the screen or open a
link. `xdg-desktop-portal` is the front, and `xdg-desktop-portal-kde` answers it. See
[The session](../03-architecture/session.md#portals).

### preedit

Text an input method is still composing, shown before it goes to the application. See *kimpanel*.

### preflight

`testing/preflight.sh`, which checks that the source tree fits together without building anything. See
[Testing](../05-developer/testing.md#preflightsh).

### PSI

Pressure stall information: the kernel's measure, in `/proc/pressure/`, of how long programs wait for
the processor, memory or disk. `kdos-oomd` acts on it. See
[The daemons](../04-programs/daemons.md#kdos-oomd).

### quantum

The number of audio frames PipeWire handles at a time, which sets the delay. In a virtual machine KDOS
raises it to 4096. See
[The session](../03-architecture/session.md#the-quantum-and-why-a-virtual-machine-gets-a-bigger-one).

### RAPL

The processor's energy counters. Only root can read them, so `kdos-energyd` does. See
[The daemons](../04-programs/daemons.md#kdos-energyd).

### rcK

`/etc/init.d/rcK`, the script that stops the services at shutdown, in the reverse order of *rcS*. See
[Boot and init](../03-architecture/boot-and-init.md#shutdown).

### rcS

`/etc/init.d/rcS`, the script that brings the system up. It mounts the filesystems and runs each
enabled service script `/etc/init.d/NN_<name>.sh` in the order of its number. See
[Boot and init](../03-architecture/boot-and-init.md#rcs-and-the-service-scripts).

### recipe

The files that say how to build one *port*: its *kpkgbuild*, its `build.sh`, and any `postinstall.sh`
and patches. See [Writing ports](../05-developer/writing-ports.md).

### recipe hash

A SHA-256 over a *port*'s *recipe*. When it changes, the port is rebuilt. For a port under `src/` it
covers all of `src/libs` too. The note `kfs.md` is not part of it. In a package index it is the `E:`
line. See [Packaging](../03-architecture/packaging.md#e--the-recipe-hash).

### release index

`kdos-update.idx`, the signed list of the files an update may download. `kdos update` fetches nothing
it does not name. See [Packaging](../03-architecture/packaging.md#the-release-index).

### restamp

The word is used for two operations.

- `kdos-pack restamp` brings an old *pack* file up to the current format. The pack must then be signed
  again. See [Packs and boxes](../03-architecture/packs-and-boxes.md#rules-the-format-keeps).
- `kdos-bootctl theme <accent>` changes the colours of an installed machine's boot menu. See
  [Boot and init](../03-architecture/boot-and-init.md#restamping-an-installed-machine).

### rig

The test harness that starts a KDOS image in a virtual machine, drives it and photographs the screen:
`testing/vnc-shot.py` and the scripts around it. See
[Testing](../05-developer/testing.md#the-qemu-rig).

### ring

One of the three divisions of KDOS's software: the core in `ports/core/`, the desktop and tools KDOS
writes itself under `src/`, and the *catalogue* outside them. See
[Architecture overview](../03-architecture/overview.md#the-three-rings).

### root slot

One of the two systems, A and B, on an installed disk. You run one, and an update is written into the
other and tried at the next start. See
[Boot and init](../03-architecture/boot-and-init.md#ab-slot-selection).

### route

A stable name for a place in the system, such as `setup.network`. `kdos menu summon <route>` opens it.
Routes are defined in `/etc/kdos/menu.conf` and `~/.config/kdos/menu.conf`. See
[Configuration](configuration.md#etckdosmenuconf-merged-under-configkdosmenuconf).

### runlevel

The state *sysvinit* holds the machine in: `3` is the running system, `S` is single-user mode, `0`
powers off and `6` restarts. `telinit` changes it. See
[Boot and init](../03-architecture/boot-and-init.md#rcs-and-the-service-scripts).

### runtime

A layer that many boxed applications share, holding a toolkit, such as `rt-gtk` or `rt-qt`. See
[Packs and boxes](../03-architecture/packs-and-boxes.md#the-catalogue).

### SDDM

The display manager: it shows the *greeter*, checks your password and starts your desktop. `kdos-dm`
runs it on `tty1`. See [Boot and init](../03-architecture/boot-and-init.md#the-display-manager) and
[Configuration](configuration.md#etcsddmconfd).

### security-context-v1

The Wayland protocol by which *KWin* knows that a window comes from a *box*. `kdos-boxsock` makes a
tagged socket for each box, and a program in the box can neither see nor change the tag. See
[The daemons](../04-programs/daemons.md#kdos-boxsock).

### self-hosting

Able to build itself. From `20_selfhost` on, KDOS is compiled by tools it built, and the installed
system can rebuild KDOS. See [How KDOS is built](../05-developer/how-kdos-is-built.md).

### session

One person's running desktop, from login to logout. *User services* are not part of it. See
[The session](../03-architecture/session.md).

### shared data

The directories both *root slots* use, such as `/opt` and a database server's files. They are in
`/home/.kdos/data`, so going back to the version before does not change them. See
[Filesystem and IPC](filesystem-and-ipc.md#homekdos--shared-by-both-slots).

### shelf

The subject directory an upstream *port* is filed under: `ports/core/<shelf>/<name>/`. `ports/shelves`
lists them all. A shelf changes neither a port's name nor its package. See
[Packaging](../03-architecture/packaging.md#repositories-and-shelves).

### shim

A link that makes a boxed application an ordinary command. It carries the command's name, is in
`~/.local/bin` or `/usr/local/bin`, and points at `kdos-appbox`. See
[kdos-appbox](../04-programs/kdos-appbox.md#two-trees).

### slot

In code, a named colour that follows the *accent*, such as `KT_BG` or `KT_ERR`. KDOS's terminal
programs never use a fixed colour. See
[The design language](../03-architecture/design-language.md#colour). For the two systems on a disk,
see *root slot*.

### slot image

A whole *root slot* as one signed release. `kdos update apply` writes it into the slot that is not
running and downloads only the files the machine does not have. See
[Packaging](../03-architecture/packaging.md#slot-images).

### snapshot

A saved copy of the build after a *phase*, from which a later build can go on. See
[The build system](../05-developer/build-system.md#snapshots). Two other things have the name: the date
of the Debian archive the *catalogue* uses, and the copy of a box that `kdos-box snapshot` makes (see
[kdos-appbox](../04-programs/kdos-appbox.md#snapshots-and-rollback)).

### snapshot layer

A *snapshot* that holds only what changed since an earlier one. `--full-snapshots` writes none. See
[The build system](../05-developer/build-system.md#layers-and-full-snapshots).

### source archive

The store of every upstream source file the *recipes* name: release files of `kunaldawn/kdos` on
GitHub. `make fetch` reads it and `ports/publish` adds to it. See
[Packaging](../03-architecture/packaging.md#where-sources-come-from).

### source cache

`ports/.srccache`, or the directory `KDOS_SRCCACHE` names: your copy of every source file
`make fetch` has checked. See
[Packaging](../03-architecture/packaging.md#where-sources-come-from).

### source hash

The `sha256 =` line of a *recipe*. It names a source file by its contents. See
[Writing ports](../05-developer/writing-ports.md#checksums).

### sources.idx

`ports/sources.idx`, which says where in the *source archive* each file is. A file you publish is found
only once its line here is committed. See
[Writing ports](../05-developer/writing-ports.md#publishing-sources).

### splash

`kdos-splash`, the picture with the boot stages that you see until the login screen. If it fails, the
boot goes on without it. See [Boot and init](../03-architecture/boot-and-init.md#the-splash).

### store

The store *lane*: building an application from the *catalogue* on your machine. It is not the *pack
store*.

### surface

A window or popup that belongs to the desktop and not to an application, such as a panel, a
notification or the lock screen.

### sysupdate1

`org.freedesktop.sysupdate1`, the D-Bus interface through which *Discover* updates the system. On KDOS
`kdos-sysupdated` serves it. See [The daemons](../04-programs/daemons.md#kdos-sysupdated).

### sysvinit

The package that provides PID 1. It reads `/etc/inittab`, runs *rcS* at boot and *rcK* at shutdown, and
keeps the consoles running. It supervises no service: *ksvc* does. See
[Boot and init](../03-architecture/boot-and-init.md#rcs-and-the-service-scripts).

### target tree

`build/fs`, the root filesystem the build puts together. See *chroot*.

### trial boot

The first start of a new version after an update. If it does not prove itself (see *bless*), the
machine goes back to the version before. On UEFI the trial is one boot. Where the firmware cannot do
that, as on a BIOS machine, the boot menu leads with the new version for up to three boots.
`kdos-bootctl try` starts a trial by hand. See
[Boot and init](../03-architecture/boot-and-init.md#one-boot-through-bootnext).

### turnstile

`turnstiled`, the daemon that starts your *user services* at your first login and stops them after your
last. See [The session](../03-architecture/session.md#the-users-services).

### user service

A program that runs as you for as long as you are logged in anywhere, such as PipeWire and the session
bus. They are defined in `/etc/kdos/user-services/`, and `service --user` lists, starts and stops them.
See [The session](../03-architecture/session.md#the-users-services).

### vendor bundle

A file with the libraries a *port*'s language would otherwise download while it builds, such as Rust
crates, named `<name>-vendor-<version>.tar.xz`. See
[Writing ports](../05-developer/writing-ports.md#vendoring).

### warmup

Starting the boxes named in `~/.config/kdos/favorites` at login, so that their applications open
faster. See [kdos-appbox](../04-programs/kdos-appbox.md#warmup-and-collection).

### whiteout

The marker in an *overlay*'s upper layer that hides a deleted file of a lower one. Only root can write
every kind, so `kdos-pack build` must run as root. See
[Packs and boxes](../03-architecture/packs-and-boxes.md#composition).

### worker

The separate process *KIO* runs for one kind of location, such as `kio_sftp` for `sftp:/`.

### xdg-foreign

The Wayland protocol by which a *portal*'s dialog opens over the window that asked for it, even when
that window is in a box. See [The session](../03-architecture/session.md#portals).

### Xwayland

The one X server on KDOS. *KWin* starts it when a program that speaks only X11 opens a window, on the
host or in a box. See [KWin](../04-programs/kwin.md#xwayland).

## Words this book avoids

| Not used | Instead |
|---|---|
| "app store" | *Discover* for the window, the store *lane* for building an application |
| "distro" | Distribution |
| "just", "simply", "obviously", "of course" | Nothing. State the fact |
| "should work" | What was measured, or that it is untested |
| Past-tense narration of any kind | The decision and its reason, in the present. See [Principles](../01-philosophy/principles.md#documentation-describes-the-present) |
| "sandbox" for a box | *Box*. It limits what an application can do to the desktop, not to your data |
| "group" alone, about the build | The `group =` key, or *shelf* |
| "category" for where a port is filed | *Shelf* |
| "widget" for a settings page | *KCM*, or the page's name |

## See also

- [Architecture overview](../03-architecture/overview.md) — how the running system fits together
- [How KDOS is built](../05-developer/how-kdos-is-built.md) — the build's words in order
- [Command index](command-index.md) — every command by name
- [Configuration](configuration.md) — every setting by name

<!-- book-nav -->
---

*Part VI — Reference, chapter 45.* Previous: [44. Status](status.md) · [Contents](../README.md)
