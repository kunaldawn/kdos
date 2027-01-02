## About

Merkuro is a calendar, an address book and a mail reader, in one look for phones and desktops, over
the same Akonadi data as KMail and KOrganizer.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_Plasma=ON` — otherwise the contacts widget is dropped silently.

## Notes

- configure does not check the QML modules. Keep kcontacts, kdeclarative, prison, qt6-qt5compat and
  the like in `depends`.
- Merkuro Mail shows no message unless [mimetreeparser](#port-mimetreeparser) was built with Qt
  Quick.
- The widget starts Akonadi, so KDOS's layouts keep it out of the tray; see
  [Plasma shell](../../../../docs/kdos/04-programs/plasma-shell.md).
