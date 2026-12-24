## About

This port installs two command-line programs for the calendars Akonadi holds. Akonadi is the
service that stores mail, contacts and calendars for the KDE PIM (personal information
management) applications.

- `konsolekalendar` prints, adds, changes and deletes events. It also prints a calendar as text,
  short text or CSV.
- `calendarjanitor` scans calendars for incidences with broken fields and reports them. An
  incidence is one calendar entry: an event, a to-do or a journal. The program can also fix
  them, delete old alarms or back a calendar up to an iCalendar file, the standard file format
  for calendar data.

Both talk to the Akonadi server from [akonadi](#port-akonadi) and read the same calendars as
[korganizer](#port-korganizer) and [merkuro](#port-merkuro).

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — compiles none of the translation catalogues in `po/`, the files
  that hold the interface text in other languages. kpkg, the KDOS package manager, removes every
  non-English catalogue from the package anyway (see
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so this only saves build time.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — makes [kdoctools](#port-kdoctools) a hard
  requirement. The KonsoleKalendar handbook is built only when kdoctools is found. With the flag,
  a missing kdoctools stops the configure step, where CMake checks what is installed, instead of
  dropping the handbook.

## Notes

Neither program starts a calendar of its own. With no Akonadi calendar resource configured, both
find nothing. A resource is the part of Akonadi that connects to one place where data lives: a
local iCalendar file or folder, CalDAV, Google. The resources are agents in
[kdepim-runtime](#port-kdepim-runtime), which this port does not name in `depends`; the
`kde-gear-pim` meta installs it. A meta is a port that only installs a group of other ports.

Upstream installs a desktop entry, `konsolekalendar.desktop`, with `NoDisplay=true` and an
`Exec=` line that runs `kdialog` to say the program is command-line only. The entry is hidden
from every menu and claims no MIME type, so nothing launches it, and `kdialog` is not in
`depends`.

`KF_SKIP_PO_PROCESSING` stops only `ki18n_install()`, which installs the interface translations.
`kdoctools_install()` still builds the handbook in every translated language. kpkg's language
rule then removes `/usr/share/doc/HTML/<lang>/` from the package.
