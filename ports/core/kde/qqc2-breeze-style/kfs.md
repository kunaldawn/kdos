## About

This is the Breeze style for Qt Quick Controls, the buttons, sliders and other ready-made controls
of a Qt Quick interface. It is written in QML, the language Qt Quick interfaces are written in, so
a Qt Quick application looks like Breeze without loading a widget style.

A Qt Quick program gets this style when it runs as a plain `QGuiApplication`.
[plasma-integration](#port-plasma-integration)'s platform theme picks it for such programs
whenever it is installed. Kirigami applications on phones and in a plain Qt Quick setup use it the
same way.

The package also installs a Kirigami platform plugin, `org.kde.breeze`, which gives Kirigami the
Plasma colours, icons, fonts and units.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Tells the build to skip translations. Every KDE port passes it,
  so a later release that adds translations stays English-only with no change to the recipe (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
  This release carries none, and CMake reports the variable as unused.
- `-D USE_DBUS=ON` — Builds the Kirigami plugin with D-Bus, the message bus programs on a desktop
  use to talk to each other. Over it the plugin hears the platform theme's `refreshFonts` signal
  and picks up a changed font, the small font included, while the program runs. It is upstream's
  default on Linux.
- `-D CMAKE_DISABLE_FIND_PACKAGE_X11=ON` — Switches off the configure step's search for the X11
  libraries. Nothing in the build uses what the search finds, so with it off the result is the
  same whatever the build root holds.
