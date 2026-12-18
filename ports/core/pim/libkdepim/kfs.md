## About

libkdepim is a library of widgets, the building blocks of a window, that KDE's PIM applications
share. PIM stands for personal information management: mail, calendars and contacts. The library
holds:

- the progress manager and the status-bar progress widget, which show every running mail and sync
  job;
- the SSL indicator;
- the multiplying-line editor that the composer's recipient list is built from;
- a few line edits and combo boxes.

It also installs the D-Bus interface descriptions of the address book and mail-transport services,
for the PIM modules that call them. D-Bus is the message bus programs use to call each other, and
an interface description is a file that lists the calls a service answers.

[libksieve](#port-libksieve), [mailcommon](#port-mailcommon), [messagelib](#port-messagelib) and
Merkuro require it.

## Flags

- `-D BUILD_DESIGNERPLUGIN=OFF` — Builds no plugin that would show these widgets in Qt Designer,
  Qt's graphical editor for window layouts. Upstream builds one by default, and the configure step
  then requires Qt's `UiPlugin` module from [qt6-qttools](#port-qt6-qttools), which this port's
  `depends` does not name.
- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the translation catalogues under `po/`. KDOS
  packages keep English only, and that package-wide rule would remove the catalogues anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

Upstream looks up Qt D-Bus as optional, then marks it required unless it is named in upstream's
`FORCE_NOT_REQUIRED_DEPENDENCIES`. This recipe leaves that variable empty, so Qt D-Bus is required.
[qt6-qtbase](#port-qt6-qtbase) provides it. Upstream installs the two interface files under
`/usr/share/dbus-1/interfaces` only when Qt D-Bus is found.
