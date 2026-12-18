## About

Merkuro is KDE's convergent personal information suite. "Convergent" means one interface that fits
a phone as well as a window. It is three Kirigami applications: Merkuro Calendar, Merkuro Contacts
and Merkuro Mail. Kirigami is KDE's toolkit for such interfaces, which are written in QML, Qt's
language for describing a user interface.

The three work over Akonadi, KDE's storage service for mail, calendars and contacts. They use the
same Akonadi calendars, address books and mail folders that [korganizer](#port-korganizer),
[kaddressbook](#port-kaddressbook) and [kmail](#port-kmail) use. The port also carries a Plasma
widget that lists contacts and shows a contact's details and QR code.

Mail is read with [mimetreeparser](#port-mimetreeparser) and written with
[messagelib](#port-messagelib)'s composer. Calendar maps come from
[qt6-qtlocation](#port-qt6-qtlocation).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Compiles none of the translation catalogues in `po/`. kpkg
  removes every non-English catalogue from the package anyway (see
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so this only saves build time.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Plasma=ON` — Builds the contacts widget for the Plasma panel and
  desktop. `src/contacts/applet` builds it only when it finds [libplasma](#port-libplasma). The
  search has no `REQUIRED` and prints no message when libplasma is absent. With the flag the
  search is required, so a missing libplasma stops the configure step.

## Notes

Upstream asks for every KDE PIM package at 6.9.0 or newer. That is the PIM version of Gear
26.12.0. So [libkleo](#port-libkleo), [kmbox](#port-kmbox) and
[mimetreeparser](#port-mimetreeparser) must be at 26.12.0 like the rest of the PIM set, or the
configure step stops on the version check.

The three applications load their QML at run time, and that QML imports modules the configure step
never checks. The modules are:

- `org.kde.kirigami`, `org.kde.kirigamiaddons.*` and `org.kde.kitemmodels`;
- `org.kde.prison` (the QR codes);
- `org.kde.contacts` from [kcontacts](#port-kcontacts);
- `org.kde.kquickcontrolsaddons` from [kdeclarative](#port-kdeclarative);
- `Qt5Compat.GraphicalEffects` from [qt6-qt5compat](#port-qt6-qt5compat);
- `QtLocation` and `QtPositioning`;
- the `org.kde.desktop` style from [qqc2-desktop-style](#port-qqc2-desktop-style).

Each is in `depends`, `QtPositioning` through qt6-qtlocation's own. Four more come from PIM
libraries:

- `org.kde.akonadi` from [akonadi](#port-akonadi) and `org.kde.akonadi.mime` from
  [akonadi-mime](#port-akonadi-mime). Both always build their QML modules.
- `org.kde.kidentitymanagement` from [kidentitymanagement](#port-kidentitymanagement), whose
  `KPim6IdentityManagementQuick` the configure step requires.
- `org.kde.pim.mimetreeparser` from [mimetreeparser](#port-mimetreeparser). It builds its QML
  module only when it finds Qt Quick, something no configure step here checks. Merkuro Mail's
  message view does not load when mimetreeparser is built without it.

The widget is a Plasma applet, `org.kde.merkuro.contact.applet`. It imports `org.kde.plasma.*` and
`org.kde.ksvg` ([ksvg](#port-ksvg)). The Plasma shell loads it and runs it; none of the three
applications does. Its metadata turns it on by default in the system tray, and loading it starts
Akonadi. For that reason every KDOS desk's layout script leaves it out of the tray (see
[Plasma shell](../../../../docs/kdos/04-programs/plasma-shell.md)). The widget is still built and
installed. If you add it in the tray's settings you get it as upstream ships it, Akonadi with it.

[kdepim-runtime](#port-kdepim-runtime) is in `depends` for run time only. Without its resources
Akonadi has no calendar, address book or mail folder to show.

Each application's Wayland app id is the desktop file name that `KAboutData` derives from its
component name (`merkuro.calendar`, `merkuro.contact`, `merkuro.mail`). The app id is the name a
window gives the desktop so that the desktop can match it to a launcher entry. Here it is the name
of each application's entry: `org.kde.merkuro.calendar`, `org.kde.merkuro.contact` and
`org.kde.merkuro.mail`. None of the entries carries a `StartupWMClass`, so the task manager
matches each window with no change.

A fourth entry, `org.kde.merkuro.desktop`, starts Merkuro Calendar and is `NoDisplay=true`. It is
hidden because `MERKURO_FLATPAK`, which would make it a visible launcher for all three, is not
set.

The calendar's entry claims `text/calendar`, as Thunderbird's and KOrganizer's do. The default is
chosen in `mimeapps.list`.
