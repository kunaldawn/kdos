## About

KDBusAddons is the KDE Frameworks library of conveniences over Qt D-Bus. D-Bus is the message bus
that programs on one machine use to call each other. The library adds three things:

- `KDBusService`, which registers an application's unique bus name. A second launch then hands
  its arguments to the running instance.
- `KDEDModule`, the base class of a module that the [kded](#port-kded) daemon loads.
- Helpers for D-Bus activation, where the bus starts a program when something calls it.

Its `kquitapp6` command asks a running application to quit over the bus. [kio](#port-kio) and many
KDE applications link it.

## Flags

- `-D WITH_X11=ON` — Build the X11 code. For a program under Xwayland, the X server a Wayland
  desktop keeps for X11 programs, it passes the launch's startup identifier to the running
  instance. It is upstream's default on Linux. The code goes through Qt's private
  `QX11Info` helper from [qt6-qtbase](#port-qt6-qtbase) and links no X library of its own: that
  header needs only `xcb/xcb.h`. The `libX11` the recipe lists in `depends` is not used by this
  build.
- `-D KF_SKIP_PO_PROCESSING=ON` — Build none of the Qt translation catalogues under `poqm/`. A
  catalogue holds the program's messages in one other language, and
  `ecm_install_po_files_as_qm()` would compile each into a `.qm` file, the form Qt loads. The
  strings in the source are English, and the package-wide English-only rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language.
