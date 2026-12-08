## About

MailCommon is a library of mail features that KMail and Merkuro's mail view share. It sits above
Akonadi, the KDE service that stores mail, calendars and contacts for the PIM programs.

The library holds:

- the folder tree and its collection settings;
- favourite folders;
- expiry;
- the mail filters with their filter manager, filter actions and import from other clients'
  filter files;
- the search pattern editor;
- folder and message utilities.

In KDOS, [kmail](#port-kmail), Merkuro, the import wizard and the mbox importer link it.

## Flags

- `-D BUILD_DESIGNERPLUGIN=OFF` — Build no Qt Designer plugin for the widgets. Qt Designer is Qt's
  tool for laying out windows. Upstream builds the plugin by default, and the configure then
  requires Qt's `UiPlugin` module from [qt6-qttools](#port-qt6-qttools), which this port's
  `depends` does not name.
- `-D OPTION_USE_PLASMA_ACTIVITIES=ON` — With
  `-D CMAKE_REQUIRE_FIND_PACKAGE_KPim6PimCommonActivities=ON` and
  `-D CMAKE_REQUIRE_FIND_PACKAGE_PlasmaActivities=ON`: build the activity support. With it, the
  folder tree and folder pickers show only the accounts assigned to the current Plasma activity.
  Upstream turns the option on only when [pimcommon](#port-pimcommon) was built with its
  activities library, and then looks for [plasma-activities](#port-plasma-activities) as
  optional. Requiring both stops the configure instead of carrying on without the feature.
- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the translation catalogues under `po/`. A
  catalogue is a file that holds the interface text in one language, and the package-wide
  English-only rule would remove them anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

Some filter actions use libraries that the configure step requires:

- The actions that encrypt and decrypt use GpgME's C++ and Qt bindings, [gpgmepp](#port-gpgmepp)
  and [qgpgme](#port-qgpgme), 2.0 or newer. They run [gnupg](#port-gnupg)'s `gpg` at run time.
- The "play a sound" action uses Qt Multimedia from [qt6-qtmultimedia](#port-qt6-qtmultimedia).

Every KPim library it finds must be at least PIM 6.8.3, the version of Gear 26.08.3, so the PIM
ports move together. Those libraries are [akonadi](#port-akonadi),
[akonadi-mime](#port-akonadi-mime), [akonadi-contacts](#port-akonadi-contacts),
[libkdepim](#port-libkdepim), [mailimporter](#port-mailimporter),
[kmailtransport](#port-kmailtransport), [messagelib](#port-messagelib),
[pimcommon](#port-pimcommon) and [kidentitymanagement](#port-kidentitymanagement).
