## About

`plasmoid-kdos-checklist` is the first-run checklist: a short list of things to set up on a new
system, which ticks each item off by itself once you have done it.

The port installs two things, both named `org.kdos.checklist`:

- a QML module. QML is the language Qt uses to describe a user interface, and a module is a set
  of QML parts that other programs can load;
- the Getting Started entry in the system tray, which is built on that module.

The module's `ChecklistView` is also the list on the welcome tour's Getting Started page. Both
places therefore show the same items, and both read them from the same probe, the command that
reports the state of each item.

The items are:

- set up a backup;
- pair your phone (optional);
- add a language;
- create your first [box](../../../docs/kdos/06-reference/glossary.md#box);
- check firmware;
- confirm disk encryption.

The probe is `kdos checklist --json`, which kdos-tools provides. It says which of the items this
machine has, and whether each one is done or dismissed. It omits an item whose part of the system
is not installed or that cannot be done here, such as disk encryption on the live medium.

The probe runs every five seconds while an item is still to do, so creating a box ticks its row
within five seconds. Once every item is done or dismissed, the probe stops running and the tray
entry hides itself completely.

Two controls change the list. **Not Now** runs `kdos checklist dismiss <id>`, and **Show
Dismissed Items** runs `kdos checklist restore`.

## Flags

- `-S "$PORT_SRC"` — Tells CMake where the source code is. Here that is the port's own directory,
  because a port of KDOS's own has no tarball to unpack. The build tree is made in `$SRC`, which
  is empty for such a port.
- `-D KDE_INSTALL_USE_QT_SYS_PATHS=ON` — Installs the applet (the tray entry) and the QML module
  under Qt's own directories, `/usr/lib/qt6/plugins/plasma/applets` and `/usr/lib/qt6/qml`. Those
  are the directories where plasmashell and plasma-welcome look.
- `-D BUILD_TESTING=OFF` — Builds no tests into the package. The port does have tests: a QtTest
  suite in `tests/`, which drives a stand-in `kdos` from `tests/fake`. `make plasmatest` runs that
  suite in the development container; the image build does not.
- `-D CMAKE_INSTALL_PREFIX=/usr`, `-D KDE_INSTALL_LIBDIR=lib`, `-D CMAKE_BUILD_TYPE=Release` —
  Set the tree's prefix and library directory, and ask for an optimised build. The library
  directory is named because ECM (extra-cmake-modules, KDE's CMake helpers) would otherwise put
  libraries under `lib64`.

## Notes

The probe reports only each item's id and state. The words of each item, and what its button
opens, are in the module, keyed by the item's id, and never in the probe's output. There are two
reasons: the words are translated with the rest of the desktop, and nothing the probe prints is
run as a command.

The module leaves out an id it does not know. A newer probe with a new item therefore does not
show a row with no words.

Each button runs a program and its arguments, found on `PATH`:

| Item | Button runs |
|---|---|
| backup | `systemsettings kcm_kup` |
| phone | `kdeconnect-app` (KDE Connect 26.08 has no settings module of its own) |
| language | `systemsettings kcm_regionandlang` |
| box | `systemsettings kcm_kdos_boxes` |
| firmware | `plasma-discover --mode update` |
| encryption | `xdg-open` on the KDOS book's Security model chapter |

When the probe fails, the list stays as it was, because a failure says nothing about whether an
item is done. The probe's last line of error appears above the list.
