## About

PIM Data Exporter backs up and restores KDE PIM data in one zip archive. PIM stands for personal
information management: mail, calendars and contacts. The archive holds:

- KMail's mail, accounts, identities, transports, filters and settings;
- the address books, calendars, alarms and feeds of KAddressBook, KOrganizer, KAlarm and
  Akregator.

You can restore the archive on another machine, where the exporter recreates the Akonadi resources
and settings. Akonadi is KDE's storage service for PIM data, and a resource is one account or
store it serves.

The port installs two programs. `pimdataexporter` is the window, which [kmail](#port-kmail) opens
from its Tools menu. `pimdataexporterconsole` is for scripted backups.

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — Compiles none of the translation catalogues in `po/`. kpkg
  removes every non-English catalogue from the package anyway (see
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so this only saves build time.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6IconThemes=ON` — Makes sure the program calls
  `KIconTheme::initTheme()` at start-up, which makes the window's icons follow the desktop's icon
  theme and colour scheme. Upstream finds [kiconthemes](#port-kiconthemes) quietly and links it
  only when it is found. With the flag the search is required.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — The handbook, which is the application's
  manual, is built only when [kdoctools](#port-kdoctools) is found. With the flag the search is
  required, so a missing kdoctools stops the configure step instead of dropping the
  handbook.
- `-D CMAKE_DISABLE_FIND_PACKAGE_KF6UserFeedback=ON` — Refuses the search for KUserFeedback,
  through which the exporter would submit usage statistics. KUserFeedback is not a port, and
  refusing the search keeps a stray copy in the build root from turning telemetry on.

## Notes

ktextaddons' `TextAddonsWidgets` is found without `REQUIRED` but marked `TYPE REQUIRED`. The
feature summary, which CMake prints at the end of the configure step, stops the configure without
it.

The exporter reads and writes what the Akonadi resources of
[kdepim-runtime](#port-kdepim-runtime) hold, and restoring an archive creates such resources. Even
so, the port does not name kdepim-runtime. [kmail](#port-kmail), which opens the exporter, already
does, and the `kde-gear-pim` meta installs both.

The desktop entry names the icon `kontact`. [breeze-icons](#port-breeze-icons) draws it, and is in
`depends` for run time only. The program sets `org.kde.pimdataexporter` as its desktop file name,
which is the name of the entry. The entry carries no `StartupWMClass`, so the task manager matches
the window to it with no change. While a backup or restore runs, the window shows an icon in the
system tray through [kstatusnotifieritem](#port-kstatusnotifieritem).

`KF_SKIP_PO_PROCESSING` stops only `ki18n_install()`. `kdoctools_install()` still builds the
handbook in every translated language, and kpkg's language rule removes
`/usr/share/doc/HTML/<lang>/` from the package.
