## About

KConfigWidgets supplies the widgets that KDE configuration dialogs are built from. It provides:

- `KConfigDialog`, which binds a dialog's widgets to a `KConfigSkeleton` settings class;
- the standard actions (`KStandardAction`);
- the colour scheme menu (`KColorSchemeMenu`);
- the hamburger menu and the command bar.

In KDOS, [kxmlgui](#port-kxmlgui) and many KDE applications link it.

## Flags

- `-D BUILD_DESIGNERPLUGIN=OFF` — Builds no plugin that would offer these widgets in Qt Designer,
  Qt's graphical editor for laying out windows. Upstream builds one by default, and the configure
  step then requires Qt's `UiPlugin` module from [qt6-qttools](#port-qt6-qttools), which this
  port's `depends` does not name.
- `-D KF_SKIP_PO_PROCESSING=ON` — Leaves the translations unbuilt. The gettext catalogues under
  `po/` hold the interface text in other languages, and `ki18n_install()` would compile each one
  into a `.mo` file. The strings in the source are English, and the package-wide English-only rule
  (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language.
