## About

KIconThemes finds icons for KDE programs. A program asks for an icon by name, and the library
looks the name up in the installed icon themes, following the freedesktop icon theme rules. It
provides:

- `KIconLoader`, which does the lookup;
- the `KIconEngine` that recolours symbolic icons to the colour scheme;
- the icon chooser dialog;
- the `kiconfinder6` command, which prints the file an icon name resolves to.

[kio](#port-kio), [kxmlgui](#port-kxmlgui) and many KDE applications link it.

## Flags

- `-D USE_BreezeIcons=ON` — Link the library of [breeze-icons](#port-breeze-icons). Every program
  that links KIconThemes then makes Breeze Qt's fallback icon theme as it starts, so an icon
  missing from the theme in use is taken from Breeze, which carries the icons KDE programs name.
  It is upstream's default. With it on, the configure step requires `KF6BreezeIcons`, which is
  why that port is in `depends`, the recipe's list of the ports this one needs.
- `-D KICONTHEMES_USE_QTQUICK=ON` — Build the QML plugin, `org.kde.iconthemes`, for Qt Quick
  programs, whose interfaces are written in Qt's QML language. It is upstream's default and needs
  [qt6-qtdeclarative](#port-qt6-qtdeclarative).
- `-D BUILD_DESIGNERPLUGIN=OFF` — Build no plugin that shows the icon widgets in Qt Designer,
  Qt's graphical form editor. Upstream builds one by default, and the configure step then
  requires Qt's `UiPlugin` module from [qt6-qttools](#port-qt6-qttools), which this port's
  `depends` does not name.
- `-D KF_SKIP_PO_PROCESSING=ON` — Build none of the gettext catalogues under `po/`, the files
  that hold the translations. Without the switch, `ki18n_install()` would compile them into `.mo`
  files. KDOS passes it because the strings in the source are English, and the package-wide
  English-only rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language.
