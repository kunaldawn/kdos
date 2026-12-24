## About

Kontact is KDE's personal information suite. It puts mail, calendar, contacts and news feeds in
one window, with a side bar that switches between KMail, KOrganizer's calendar, to-do list and
journal, KAddressBook, Akregator and Zanshin. Each is embedded as a KPart, KDE's way of showing
one application inside another's window, through [kontactinterface](#port-kontactinterface). A
start page summarises them.

The port is only the shell and its settings. Every page is a plugin that the application itself
installs:

- [kmail](#port-kmail) (mail and the summary page);
- [korganizer](#port-korganizer) (calendar, to-dos, journal, special dates);
- [kaddressbook](#port-kaddressbook);
- [akregator](#port-akregator);
- [zanshin](#port-zanshin).

The introduction page shown before any part is chosen is a
[qt6-qtwebengine](#port-qt6-qtwebengine) view of a [grantleetheme](#port-grantleetheme) template.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — compile none of the translation catalogues in `po/`, the files
  that hold the interface text in other languages. kpkg removes every non-English catalogue from
  the package anyway (see
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so this only saves build time.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — require [kdoctools](#port-kdoctools), the
  tool that builds the handbook. The handbook is built only when kdoctools is found. Required, a
  missing kdoctools stops the configure instead of dropping the handbook.

## Notes

None of the applications whose pages Kontact shows is in `depends`. Each is a separate choice of
what to install, and Kontact with none of them installed has no page to show. The `kde-gear-pim`
meta installs all of them.

The Wayland app id is `org.kde.kontact`, which `main.cpp` sets as the desktop file name. The app
id is the name a window reports, and the task manager uses it to find the window's desktop
entry. Here it is the name of the entry upstream installs, which carries no `StartupWMClass`, so
the task manager matches the window to it with no change.

`KF_SKIP_PO_PROCESSING` stops only `ki18n_install()`. `kdoctools_install()` still builds the
handbook in every translated language, and kpkg's language rule removes
`/usr/share/doc/HTML/<lang>/` from the package.
