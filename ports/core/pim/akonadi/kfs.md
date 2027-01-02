## About

Akonadi stores the mail, contacts and calendars of the KDE PIM programs, and serves them to KMail,
KOrganizer, KAddressBook and Merkuro. `akonadictl` starts, stops and checks the server.

## Flags

- `-Wl,-z,stack-size=1048576` — give each thread a 1 MiB stack.
- `-D DATABASE_BACKEND=SQLITE` — the default, pinned: no MySQL driver is built.
- `-D INSTALL_APPARMOR=OFF` — no AppArmor profiles.
- `-D BUILD_TOOLS=OFF` — the test tools would put a test plugin where the server loads its search
  plugins.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_LibXml2=ON` — otherwise Akonadi's XML library is built without
  validation.

## Notes

- Without the stack flag the server crashes on a long mail thread. musl's thread stack is 128 KiB,
  and the server walks a thread recursively.
- `build.sh` deletes the systemd user unit. The session bus starts the server by its D-Bus service
  file, when the first PIM program asks for it.
- [kirigami](#port-kirigami) and [kirigami-addons](#port-kirigami-addons) are needed only at run
  time, by the QML module. Keep them in `depends`.
