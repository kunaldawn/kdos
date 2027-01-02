## About

KEditBookmarks is the bookmark editor behind "Edit Bookmarks…" in Konsole, Kate and other KDE
applications, where the entry does nothing without this port.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_X11=ON` — X11 does nothing under Wayland, but hiding it hides
  [kwindowsystem](#port-kwindowsystem) as well and stops the configure.
