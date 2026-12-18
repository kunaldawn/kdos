## About

Kirigami Gallery is a catalogue of
[Kirigami](../../../../docs/kdos/06-reference/glossary.md#kirigami)'s interface components. It
shows every component on a page of its own, with the QML that builds it: pages, drawers, cards,
form layouts, list delegates, dialogs and the rest. It is for developers, and for checking how a
Kirigami theme draws each control.

## Flags

- `-D ENABLE_QML_PROFILING=OFF` — Builds without `QT_QML_DEBUG`. Upstream's default is on, which
  compiles in the QML debugging and profiling service. A program started with `-qmljsdebugger`
  then opens a debug port that accepts connections. A release build has no use for it.
- `-D KF_SKIP_PO_PROCESSING=ON` — Skips building the translations in `poqm/`. kpkg's
  English-only rule would remove them from the package anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).
- `-Wno-dev` — Turns off the warnings CMake prints for the project's own developers.

## Notes

The program sets the Qt Quick Controls style to `org.kde.desktop` unless
`QT_QUICK_CONTROLS_STYLE` names another. That style comes from
[qqc2-desktop-style](#port-qqc2-desktop-style), so the port is in `depends` for run time. Without
it every control falls back to Qt's Basic style.

The program sets its own desktop file name, `org.kde.kirigami2.gallery`. That name matches its
desktop entry, the `.desktop` file that puts it in the menu, so the entry needs no
`StartupWMClass`.
