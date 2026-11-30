# Toolkits

<!-- kfs:phase 43_toolkits -->

This part covers `43_toolkits`, the [phase](../../kdos/06-reference/glossary.md#phase) that
builds the widget toolkits applications are written in: GTK 3 and 4 with libadwaita, Qt 5 and
Qt 6, the KDE Frameworks, wxWidgets, FLTK and Motif. With them come the web engines, desktop
portals, services and libraries built on top of those toolkits. Because of where its dependencies
lead, the phase also builds the container runtime that [boxes](../../kdos/06-reference/glossary.md#box)
run on.

Read this page if you are following the build through this phase, or adding or changing a port that
links a toolkit. It explains:

- the rule that decides which ports belong to the phase;
- the [shelves](../../kdos/06-reference/glossary.md#shelf) that carry it;
- how a toolkit built here chooses between Wayland and X11 when an application starts;
- which of its ports have a full page.

The package pages follow, in one chapter per shelf, in the shelves' own order. Within a shelf they
appear in the order [kpkgdepends]{.idx} builds them.

## What belongs here

Every file of the phase's list opens with the rule:

<!-- kfs:include script/phases/43_toolkits/packages.d/ai.txt lines=16-18 pin=d75397030850 -->

An application belongs here too when another port depends on it. `konsole`, `vlc`, `audacious` and
`brasero` are programs with windows, but another port names each of them in `depends =`
(`dolphin` names `konsole`, for one), so they are built here and not in [Part XII](../12-apps/intro.md).
Dolphin and KDevelop, both KDE Gear applications, are here for the same reason: `dolphin-plugins`
depends on Dolphin, and `kdev-php` and `kdev-python` on KDevelop. See
[Which phase lists a port](../../kdos/05-developer/writing-ports.md#which-phase-lists-a-port).

The same rule puts a few ports here that have nothing graphical about their purpose:

- `podman` depends on `gpgme`, which depends on GnuPG, which depends on `pinentry`, the passphrase
  prompt. This tree builds `pinentry` with its Qt 6 front end, so the whole chain lands here.
  `distrobox` depends on `podman`, and `kdos-appbox`, the box launcher, on both.
- `qemu` depends on `gtk3` and `vte3`, which its GTK display window uses.
- `kdos-sounds`, the KDOS sound theme, depends on `ocean-sound-theme`, which is built with Qt 6.

Their pages are in the `containers`, `virt`, `src-system` and `src-art` chapters of this part.

## Qt and KDE Frameworks serve the desktop too

The applications of every later phase link the [toolkits]{.idx term="toolkit"} built here, and so
does the desktop: KWin, plasmashell, System Settings and every KDOS settings page, widget and KWin
plugin are Qt 6 and KDE Frameworks 6 programs, built in [Part XIII](../13-desktop/intro.md) on the
libraries of this phase (see
[The desktop is KDE Plasma](../../kdos/01-philosophy/principles.md#the-desktop-is-kde-plasma)). The
Plasma libraries that applications link as well, `libplasma`, `kpipewire`, `plasma-activities`
and `union` among them, are therefore built here rather than there.

KDOS's own code links only the toolkit its area of `src/` allows, and
[`testing/preflight.sh`]{.idx term="preflight.sh"} checks the rule on the built tree. When a build
tree exists, it reads the [`NEEDED`]{.idx term="DT_NEEDED"} entries (the shared libraries an ELF
file asks the loader for) of every ELF file that a package built from a port under `src/`
installs, and of each library those name, one level down. It allows:

| Code | May link |
|---|---|
| A program from `src/desktop` | Qt 6, KDE Frameworks 6 and the Plasma libraries; nothing else from the toolkit list, so no GTK, no Qt 5 and no Xlib named directly |
| A program from `src/system`, `src/daemons`, `src/art` or `src/devtools`; any set-id file; anything under `sbin`; any program `rcS` starts | No toolkit at all |

The second row keeps the boot and the root daemons from ever depending on a GUI stack. `libxcb` is
allowed everywhere, because [Xwayland]{.idx} speaks XCB.

GTK and Qt are built with both their Wayland and their X11 backends, so a program that has only an
X11 path still runs, under Xwayland. SDL is built with its Wayland backend alone, and Tk and Motif
have only X11. Which backend an application uses at run time is not decided by its recipe: the
login profile, [`fs/etc/profile.d/10-wayland.sh`]{.idx term="/etc/profile.d/10-wayland.sh"}, sets
the preference.

<!-- kfs:include fs/etc/profile.d/10-wayland.sh lines=82-93 pin=a3a54207979f -->

What each line means for each toolkit is in
[Toolkits, Wayland and X11](../../kdos/02-user-guide/applications.md#toolkits-wayland-and-x11);
how GTK and Qt applications take the desktop's colours, through two more variables of the same
file, is in
[Theming native applications](../../kdos/02-user-guide/theming.md#theming-native-applications);
how the Qt 6 modules are configured to match is in
[How Qt 6 is built](../../kdos/05-developer/writing-ports.md#how-qt-6-is-built).

## The list, by shelf

The list is `script/phases/43_toolkits/packages.d/`, one file per shelf, read in byte order as one
list, with no order file (see
[Package lists](../../kdos/05-developer/build-system.md#package-lists)). The chapters that carry the phase are these:

`gtk`
: GTK 3 and GTK 4 with their C++ bindings, libadwaita and libhandy, VTE, GtkSourceView, gvfs,
  `libpeas`, `blueprint-compiler`, and the Xfce libraries. GLib, below them, is Part IX's.

`qt6`, `qt5`, `qt-extra`
: The Qt 6 modules from `qtbase` up to QtWebEngine, with PySide6; the subset of Qt 5 that
  applications build on; and third-party Qt libraries outside KDE Frameworks.

`kf6`, `kde`
: KDE Frameworks 6, from `kcoreaddons` and `kconfig` to KIO and Kirigami, and the KDE pieces
  outside Frameworks that applications link: the Plasma libraries (`libplasma`, `kpipewire`,
  `plasma-activities`, `union`), the Plasma integration plugin, KIO workers and thumbnailers, and
  the KDE Wayland libraries.

`toolkits`, `web-engines`
: wxWidgets, FLTK and Motif; WebKitGTK, built twice, as `webkitgtk` for GTK 3 and `webkitgtk6`
  for GTK 4.

`xdg`
: The GTK portal backend, `libportal`, `libcanberra`, the application-indicator libraries and
  `zenity`.

The subject chapters
: `crypto` and `security` (GPGME and its Qt binding, GnuPG, `pinentry`, `libkleo`), `containers`
  and `virt`, `printing` (cups-filters, SANE and the KDE scanning libraries), `disk` (`udisks2`
  and `libblockdev`), `media-frameworks` (the remaining GStreamer plugin sets and MLT), and the
  other shelves' libraries over a toolkit, each in the chapter of its own shelf.

## Which ports have full pages

Each port gets one of three kinds of page, explained in
[The three tiers](../00-front/reading-a-package-page.md#the-three-tiers). The [Tier A]{.idx} ports
of this phase, with a full hand-written page, are:

- [podman](#port-podman), the container runtime under every [box]{.idx};
- [libplasma](#port-libplasma), the library the Plasma shell and every Plasma widget are built on;
- [kdos-appbox](#port-kdos-appbox), the box launcher;
- [kdos-sounds](#port-kdos-sounds), the KDOS sound theme, rendered at build time by `kdos-sfx`
  from kdos-tools.

Other ports have [Tier B]{.idx} pages. `qt6-qtbase`, `gtk3`, `gtk4`, `qt6-qtdeclarative`,
`qt6-qtwayland` and the core Frameworks, `kcoreaddons`, `kconfig`, `ki18n` and `kio` among them,
are Tier B because 20 or more ports depend on each. Before you change one, read its *Required by*
list: those are the ports a change to it can break. Other ports are Tier B because they carry a patch or
a long `build.sh`. The rest of the phase is shown on compact cards.

## See also

- [The userland: `40_lang` to `44_apps`](../../kdos/05-developer/how-kdos-is-built.md#the-userland-40_lang-to-44_apps): the phase among the five userland phases
- [A graphical application](../../kdos/05-developer/writing-ports.md#a-graphical-application): the recipe shape of a port that builds on these toolkits
- [Writing desktop software](../../kdos/05-developer/writing-desktop-software.md): how KDOS's own Plasma code is written on these toolkits
- [Reading a package page](../00-front/reading-a-package-page.md): how the pages below are laid out
- [Part XII](../12-apps/intro.md): the next phase

<!-- book-nav -->
---

*Part XI. Toolkits.* Previous: [Part X. The graphics stack](../10-graphics/intro.md) · [Contents](../README.md) · Next: [Part XII. Applications](../12-apps/intro.md)
