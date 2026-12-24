## About

libplasma is the library that every piece of the Plasma shell is built on. The shell is the part
of the desktop that draws the panels and the widgets. The library defines what it is made of:

- applets, also called plasmoids: the widgets, such as a clock or a launcher;
- containments, which hold applets: desktops and panels;
- the corona, which arranges the containments on the screens.

It loads each of them as a KPackage package of QML, Qt's language for describing a user
interface. Three more things come with it:

- Its `PlasmaQuick` library gives applets and containments their windows: panels, popups and
  dialogs.
- Its QML modules, `org.kde.plasma.core`, `org.kde.plasma.components`, `org.kde.plasma.extras`
  and `org.kde.plasma.plasmoid`, are what a plasmoid is written in.
- The Plasma style it draws with is a desktop theme, a set of SVG pieces (SVG is a vector image
  format). Breeze is installed here under the id `default` and is drawn in the colours of the
  colour scheme. Breeze Light and Breeze Dark are installed here too; they reuse Breeze's SVGs
  with fixed colours. [oxygen](#port-oxygen) adds Oxygen and Air.

[plasma-workspace](#port-plasma-workspace), [plasma-desktop](#port-plasma-desktop),
[kwin](#port-kwin) and [kdeplasma-addons](#port-kdeplasma-addons) link it. So do the Gear
applications that ship a widget beside their window, such as kclock and kweather.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Tells the build not to compile the translations of the
  library's messages. Every KDOS package is English-only, so the packaging rule would remove them
  anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

Upstream's defaults are the ones KDOS wants, so the recipe passes no other switch:

- `ENABLE_ACTIVITIES` is on by default. It makes [plasma-activities](#port-plasma-activities) a
  requirement, so that a containment can belong to an activity.
- `GZIP_DESKTOPTHEME_SVG` is on by default: the theme's SVGs are installed compressed, as `.svgz`
  files. They are made with `gzip -n` from [gzip](#port-gzip). With `-n`, gzip stores no file name
  and no time in its output, so the package is the same on every build.
- `BUILD_EXAMPLES` is off by default.

The configure step, where CMake inspects the system before anything is compiled, checks for four
QML modules that the library needs when it runs. It stops when one is missing:

- `Qt5Compat.GraphicalEffects` from [qt6-qt5compat](#port-qt6-qt5compat)
- `org.kde.config` from [kconfig](#port-kconfig)
- `org.kde.kirigami` from [kirigami](#port-kirigami)
- `org.kde.ksvg` from [ksvg](#port-ksvg)

The library uses Qt's private GUI API, which carries no compatibility promise between Qt
releases, so it is rebuilt with every Qt bump. Plasmoids are QML and load against whichever
release is installed.

The plasmoid and wallpaper templates go to `/usr/share/kdevappwizard/templates`, where
KAppTemplate and KDevelop list them.
