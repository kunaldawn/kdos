## About

PIM Data Exporter saves the mail, contacts, calendars and settings of the KDE PIM programs in one
zip file, and restores them. [kmail](#port-kmail) opens it from its Tools menu.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6IconThemes=ON` — otherwise the window silently ignores the
  desktop's icon theme.

## Notes

[breeze-icons](#port-breeze-icons) is needed only at run time, for the icon that the desktop entry
names.
