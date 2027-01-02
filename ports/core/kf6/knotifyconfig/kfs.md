## About

KNotifyConfig is the widget in which you choose what each of a program's notifications does. System
Settings, [konsole](#port-konsole) and [kdevelop](#port-kdevelop) show it.

## Flags

- `-D CMAKE_DISABLE_FIND_PACKAGE_Canberra=ON` — Previews a sound through
  [qt6-qtmultimedia](#port-qt6-qtmultimedia). Otherwise the build takes whichever of the two
  libraries it finds.
