# Applications

<!-- kfs:phase 44_apps -->

This part covers `44_apps`, the last of the userland phases. A
[phase](../17-appendices/glossary.md#phase) is one stage of the build. Read this part if you are
building KDOS and want to know what this phase builds, or why a given application ended up in it.

The phase builds the natively ported applications. In the tree, each piece of software is a
[port](../17-appendices/glossary.md#port), and these are the ports at the top of the dependency
graph: nothing else in the tree needs them. They include:

- browsers and office suites;
- graphics, audio and video programs;
- games and emulators;
- science, engineering and radio applications;
- most applications of KDE Gear, the set of applications the KDE project releases together.

Each sits on the subject shelf of what it does. A [shelf](../17-appendices/glossary.md#shelf) is
the subject directory a port is filed under. Each application is built with the toolkit its
upstream uses, from [Part XI](../11-toolkits/intro.md). Upstream is the project that writes the
application. A toolkit is a library that a program uses to draw its windows, buttons and menus.

The sections below cover four things:

- the rule that decides which ports belong to the phase;
- why some programs without a window of their own are built here;
- how the shelves divide the phase;
- which of its ports have a full page.

The package pages follow, in chapters by shelf, in the shelves' own order. Within a shelf they are
in the order [kpkgdepends]{.idx} builds them. `kpkgdepends` is the tool that works out the order
ports must be installed in from what each one depends on.

## What belongs here

Every file of the phase's list opens with the rule:

<!-- kfs:include script/phases/44_apps/packages.d/3d.txt lines=16-17 pin=5b0d56824dd0 -->

Every port here is a leaf: nothing else in the tree depends on it. An application that another
port depends on is listed in an earlier phase instead:

- in Part XI when its closure reaches a toolkit. A port's closure is its dependencies, their
  dependencies, and so on to the bottom of the tree. `konsole`, `vlc`, `gpsman` (which `xastir`
  uses), Dolphin (which `dolphin-plugins` extends) and KDevelop (which `kdev-php` and
  `kdev-python` extend) are there for this reason;
- in [Part X](../10-graphics/intro.md) when its closure reaches only the graphics stack.

A library that an application here links sits where its own closure puts it. For example,
`libdovi`, which `handbrake` uses, is in [Part IX](../09-system/intro.md).

A check enforces the rule. [`testing/phaseclosure.py`]{.idx term="phaseclosure.py"} refuses a
port of this phase that something depends on or whose closure does not qualify it. The full table
of phases is under
[Which phase lists a port](../../kdos/05-developer/writing-ports.md#which-phase-lists-a-port).

The rule is about the [closure]{.idx term="dependency closure"}, not about having a window.
Several terminal programs are here because something they depend on reaches a toolkit:

- `buildah`, `skopeo` and the XMPP client `profanity` depend on `gpgme`, whose GnuPG asks for
  passphrases through a `pinentry` built against Qt 6;
- `aerc` depends on `notmuch`, `yazi` on `poppler` and `sc-im` on `gnuplot`, all three Part XI
  ports.

The *Depends on* list of each package page shows the link.

The reverse also holds, in two ways:

- An application whose closure stays clear of the graphics stack is a
  [Part IX](../09-system/intro.md) port whatever its shelf. Neovim, `nethack` and `lynx` are
  examples.
- A port whose closure reaches the graphics stack but no toolkit is built here because it is
  on an application shelf. Without that shelf, the port would be a Part X port.

## The list, by shelf

The list is the directory `script/phases/44_apps/packages.d/`. It holds one file per shelf, and the
files are read in byte order as one list, with no separate order file (see
[Package lists](../../kdos/05-developer/build-system.md#package-lists)). Most of the shelves, and
so most of the chapters, fall into a few groups:

Making and viewing
: `graphics` (GIMP, Krita, Inkscape, darktable, digiKam and the image viewers), `3d`, `cad`,
  `fabrication`, `documents` and `office` (LibreOffice, Gnumeric, GnuCash).

Sound and pictures in motion
: `studio` (Ardour, Audacity, MuseScore, LMMS and the trackers), `music-players`,
  `video-players` and `video-tools`.

Play
: the `games-*` shelves, `emulators` (Wine, ScummVM, DOSBox and the console emulators) and
  `libretro`.

The network
: `browsers` (Firefox ESR, Chromium, LibreWolf, Falkon and others), `mail`, `chat` and
  `transfer`.

Work and study
: `editors` (Kate, Qt Creator, Geany, JupyterLab and the KDevelop language plugins), `education`, `math`, `astronomy`, `gis`,
  `eda`, `sdr` and `hamradio`.

The system's own tools
: `files`, `disk`, `sysmon`, `containers`, `virt`, `security` and `printing`. These shelves hold
  the graphical front ends to Part IX's machinery: Filelight, GParted, KDE Partition Manager,
  virt-manager and the like.

The other shelves
: `accessibility`, `pim`, `optical`, `vcs`, `themes` and the rest hold a few ports each:
  applications, and the fonts, themes and libraries that nothing else depends on.

`kde`
: The KDE Gear pieces that belong to no subject shelf: KIO workers, thumbnailers and the other
  integration plugins. A Gear application itself sits on the shelf of its subject: Kate is on
  `editors`, KFind on `files` and the games on the `games-*` shelves. The meta ports that pull in
  whole groups of Gear, such as `kde-gear-core`, are built in [Part XIII](../13-desktop/intro.md).

## What every application recipe shares

A [recipe](../17-appendices/glossary.md#recipe) is the set of build files of a port. The recipes
of this phase have a common shape and some recurring habits. One habit is naming every optional
dependency rather than leaving it to whatever happens to be installed. Both the shape and the
habits are described in
[A graphical application](../../kdos/05-developer/writing-ports.md#a-graphical-application).

An application's [desktop entry]{.idx} is installed by its own port. A desktop entry is the small
file that tells the desktop an application's name, icon and command. It is what gives the
application a row in Kickoff, the [Application Launcher]{.idx term="Application Launcher"}; see
[Desktop entries belong to the port](../../kdos/05-developer/writing-ports.md#desktop-entries-belong-to-the-port).

Where upstream offers a choice, a recipe here chooses which display backends its program is built
with. A display backend is the part of a program that talks to the display server, the program
that puts windows on the screen. The recipe does not choose which backend runs. The toolkits are
built with both backends, and the login profile makes Wayland the first choice, as
[Part XI](../11-toolkits/intro.md#qt-and-kde-frameworks-serve-the-desktop-too) shows. A program
with no [Wayland]{.idx} path at all runs under [Xwayland]{.idx}, an X server that runs inside a
Wayland session, with no change to its recipe.

## Which ports have full pages

A port's [tier](../17-appendices/glossary.md#tier) decides which kind of page it gets in this book
(see [The three tiers](../00-front/reading-a-package-page.md#the-three-tiers)).

No port of this phase is named in `docs/kfs/data/tier-a.txt`, so none is [Tier A]{.idx}. The box
launcher `kdos-appbox`, which starts applications inside a [box](../17-appendices/glossary.md#box),
is not in this phase either. The Boxes settings page and the Discover backend depend on it, so it
is a Part XI port.

A large share of the ports are [Tier B]{.idx}, which get a full page. A port here is Tier B for
at least one of three reasons:

- its `build.sh` is longer than 30 lines;
- it carries a patch;
- it vendors its dependencies, which means it carries them in a
  [vendor bundle](../17-appendices/glossary.md#vendor-bundle).

None is Tier B for having 20 or more dependants, because by the phase's rule nothing depends on
them. The rest are Tier C, shown as compact cards.

## See also

- [Applications](../../kdos/02-user-guide/applications.md): the native applications by need, and how they behave once installed
- [The userland: `40_lang` to `44_apps`](../../kdos/05-developer/how-kdos-is-built.md#the-userland-40_lang-to-44_apps): where this phase sits among the five userland phases
- [Reading a package page](../00-front/reading-a-package-page.md): how the pages below are laid out
- [Part XIII](../13-desktop/intro.md): the next phase

<!-- book-nav -->
---

*Part XII. Applications.* Previous: [Part XI. Toolkits](../11-toolkits/intro.md) · [Contents](../README.md) · Next: [Part XIII. The desktop](../13-desktop/intro.md)
