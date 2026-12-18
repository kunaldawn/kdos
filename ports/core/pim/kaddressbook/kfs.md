## About

KAddressBook is KDE's contact manager: the program where you keep names, addresses and phone
numbers. It edits the contacts and contact groups held by Akonadi, the storage service of the KDE
PIM (personal information management) programs. What it can do:

- Work in any address book that a [kdepim-runtime](#port-kdepim-runtime) resource serves: a local
  vCard file or folder, CardDAV, Google.
- Search LDAP directories through [kldap](#port-kldap). LDAP is a protocol for looking entries up
  in a directory server.
- Show and print contacts with the themes of [grantleetheme](#port-grantleetheme).

It runs on its own or as a page of [kontact](#port-kontact).

The port also installs `KPim6AddressbookImportExport`. That is the library the vCard, CSV, LDIF,
LDAP and GMX import and export plugins of [kdepim-addons](#port-kdepim-addons) build against,
which makes this a library port as well as an application.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Compiles none of the translation catalogues in `po/`. kpkg, the
  KDOS package tool, removes every non-English catalogue from the package anyway (see
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so this only saves build time.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — Tells CMake to stop unless it finds
  [kdoctools](#port-kdoctools). The handbook, the program's manual, is built only when kdoctools
  is found. With it required, a missing kdoctools stops the configure step instead of
  dropping the handbook.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KPim6PimCommonActivities=ON` — With
  `-D CMAKE_REQUIRE_FIND_PACKAGE_PlasmaActivities=ON`: keeps the feature that ties an address book
  to Plasma activities and shows it only in them. Upstream searches for
  [pimcommon](#port-pimcommon)'s `PimCommonActivities` library as optional, and for
  [plasma-activities](#port-plasma-activities) only once that library is found, so either one
  missing turns the feature off with only a CMake warning. Both are required, and the configure
  step stops when pimcommon is built without activities.
- `-D CMAKE_DISABLE_FIND_PACKAGE_KF6UserFeedback=ON` — Tells CMake not to look for KUserFeedback,
  the library through which KAddressBook would submit usage statistics. It is not a port, and
  refusing the search keeps a stray copy in the build root from turning telemetry on.
- `-D USE_MOLD_LINKER=OFF` — Links with the toolchain's own linker. Upstream's default switches
  to `mold` whenever one is installed, so without the flag the linker depends on what happens to
  be in the build root.

## Notes

Upstream marks [akonadi-search](#port-akonadi-search) as `REQUIRED` on every Unix, with no switch
to turn it off. It indexes contacts for the search field.

[kdepim-runtime](#port-kdepim-runtime) is in `depends`, the recipe's list of the ports this one
needs, for run time only. Without its resources Akonadi has no address book to show.

The Wayland app id, the name a window gives the desktop for itself, is `org.kde.kaddressbook`.
`main.cpp` sets it as the desktop file name, and it is the name of the entry upstream installs.
That entry carries no `StartupWMClass`, so the task manager matches the window to it with no
change. The two other entries view a contact or a contact group and import vCard and LDIF files.
They are `NoDisplay=true` and exist for their `MimeType=` lines.

`KF_SKIP_PO_PROCESSING` stops only `ki18n_install()`. `kdoctools_install()` still builds the
handbook in every translated language, and kpkg's language rule removes
`/usr/share/doc/HTML/<lang>/` from the package.
