## About

KIO is how KDE programs reach files, on the local disk or on a server, through one worker process for
each URL scheme. It also holds the file dialogs, the properties dialog and "Open With".
[kio-extras](#port-kio-extras) adds SFTP, SMB, archives and more.

## Flags

- `-D BUILD_DESIGNERPLUGIN=OFF` — Nothing here uses the file widgets in Qt Designer.
- `-D WITH_X11=ON`, `-D WITH_WAYLAND=ON` — Upstream's defaults. Without one of them, a program that KIO
  starts there gets no activation token, and its window may not take the focus.

## Notes

- **[kdos-appimage](#port-kdos-appimage) depends on `appimage-preferred-app.patch`.** Without it a
  double click runs an AppImage on the host.
- **[kdoctools](#port-kdoctools) and [acl](#port-acl) are optional upstream** and left out without an
  error. They bring `help:` with the handbooks, and the access-control lists.
- **[kwallet](#port-kwallet) is where the passwords you ask it to remember go.**
- **[kded](#port-kded) is needed at run time.** Without it a window on the trash does not follow what
  programs outside KIO do there.
- **[switcheroo-control](#port-switcheroo-control) is asked at run time** whether there is a second
  graphics card, for programs that want it.
