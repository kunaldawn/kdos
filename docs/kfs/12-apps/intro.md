# Applications

<!-- kfs:phase 44_apps -->

`44_apps` builds the applications that run on KDOS itself, without a
[box](../17-appendices/glossary.md#box): browsers, office suites, graphics, sound and video programs,
games, scientific tools, and most of KDE Gear.

The package pages follow, grouped by [shelf](../17-appendices/glossary.md#shelf), which is the
application's subject. Within a shelf they are in the order [kpkgdepends]{.idx} builds them.

## What belongs here

<!-- kfs:include script/phases/44_apps/packages.d/3d.txt lines=16-17 pin=5b0d56824dd0 -->

Nothing depends on a port of this phase except the [meta ports](../13-desktop/intro.md#the-meta-ports),
and [`testing/phaseclosure.py`]{.idx term="phaseclosure.py"} checks that. When another port needs an
application, you find it earlier: GIMP, `konsole`, `vlc`, Dolphin and KDevelop are in
[Part XI](../11-toolkits/intro.md), and `mpv` is in [Part X](../10-graphics/intro.md).

Having a window does not decide it:

- `buildah`, `skopeo`, `profanity`, `aerc` and `yazi` run in a terminal. They are here because something
  they depend on needs a toolkit.
- Neovim, `nethack` and `lynx` need no graphics at all, and are in [Part IX](../09-system/intro.md).

See [Which phase lists a port](../../kdos/05-developer/writing-ports.md#which-phase-lists-a-port).

## The list, by shelf

The list is the directory `script/phases/44_apps/packages.d/`, with one file for each shelf:

Making and viewing
: `graphics` (Krita, Inkscape, darktable, digiKam), `3d`, `cad`, `fabrication`, `documents`, and `office`
  (LibreOffice, Gnumeric, GnuCash).

Sound and video
: `studio` (Ardour, Audacity, MuseScore, LMMS), `music-players`, `video-players` and `video-tools`.

Play
: The `games-*` shelves, `emulators` (Wine, ScummVM, DOSBox) and `libretro`.

The network
: `browsers` (Firefox ESR, Chromium, LibreWolf, Falkon), `mail`, `chat`, `transfer` and `network`.

Work and study
: `editors` (Kate, Emacs, Qt Creator, Geany, JupyterLab), `education`, `math`, `astronomy`, `gis`, `eda`,
  `sdr` and `hamradio`.

The system's tools
: `files`, `disk`, `sysmon`, `containers`, `virt`, `security` and `printing`, with programs such as
  GParted and virt-manager.

`kde`
: The parts of KDE Gear with no subject shelf, such as KIO workers and thumbnailers. A Gear application
  is on its subject's shelf. The ports that install Gear in groups, such as `kde-gear-core`, are in
  [Part XIII](../13-desktop/intro.md#the-meta-ports).

The remaining shelves hold a few ports each.

## What every application recipe shares

An application's port installs its [desktop entry]{.idx}, the file that puts it in the
[Application Launcher]{.idx}. Its recipe says yes or no to every optional dependency, so that the result
does not depend on what happens to be installed.

An application uses Wayland when it can, and [Xwayland]{.idx} when it cannot. The
[login profile](../11-toolkits/intro.md#wayland-or-x11-at-run-time) decides that, not the recipe.
[A graphical application](../../kdos/05-developer/writing-ports.md#a-graphical-application) has the whole
recipe.

## Which ports have full pages

A port here has a full page when it has a patch, a
[vendor bundle](../17-appendices/glossary.md#vendor-bundle) or a `build.sh` of more than 30 lines. The
others have a card (see [The three tiers](../00-front/reading-a-package-page.md#the-three-tiers)).

## See also

- [Applications](../../kdos/02-user-guide/applications.md): which application to use for what
- [The userland: `40_lang` to `44_apps`](../../kdos/05-developer/how-kdos-is-built.md#the-userland-40_lang-to-44_apps): the five phases in the whole build

<!-- book-nav -->
---

*Part XII. Applications.* Previous: [Part XI. Toolkits](../11-toolkits/intro.md) · [Contents](../README.md) · Next: [Part XIII. The desktop](../13-desktop/intro.md)
