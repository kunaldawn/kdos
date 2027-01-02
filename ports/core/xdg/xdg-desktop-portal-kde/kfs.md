## About
The Plasma backend of [xdg-desktop-portal](#port-xdg-desktop-portal). It shows the file dialogs, screen casts and
screenshots that a boxed application asks for.

## Notes
- `hidden-entries.patch` keeps `NoDisplay` applications out of the application chooser unless they can open the file.
- `build.sh` removes the systemd unit. D-Bus starts the backend from the `Exec=` line of
  `org.freedesktop.impl.portal.desktop.kde.service`; without it every portal request fails.
- Do not move the program. KWin allows screenshots, screen casts and remote input only to the path that
  `org.freedesktop.impl.portal.desktop.kde.desktop` names.
- The build does not check the QML modules the dialogs load: [qt6-qt5compat](#port-qt6-qt5compat),
  [plasma-workspace](#port-plasma-workspace), [kdeclarative](#port-kdeclarative),
  [kirigami-addons](#port-kirigami-addons), [kcmutils](#port-kcmutils) and [kitemmodels](#port-kitemmodels). Without
  one, its dialog does not open.
- `Could NOT find KIOFuse` in the build log is expected. [kio-fuse](#port-kio-fuse) is looked for at run time, to open
  remote files.
