## About

KOrganizer is KDE's calendar and scheduler: the program for keeping appointments, to-do lists
and a journal. It shows and edits the events, to-dos and journal entries of every Akonadi
calendar a [kdepim-runtime](#port-kdepim-runtime) resource serves (local iCalendar files and
folders, CalDAV, Google). Akonadi is the storage service the KDE mail, contacts and calendar
applications share.

Several other ports supply its parts:

- the day, week, month, agenda, timeline and list views come from [eventviews](#port-eventviews);
- the editor comes from [incidenceeditor](#port-incidenceeditor);
- meeting invitations are sent through [kmailtransport](#port-kmailtransport);
- holidays come from [kholidays](#port-kholidays);
- printing comes from [calendarsupport](#port-calendarsupport).

It runs on its own or as the calendar, to-do, journal and special-dates pages of
[kontact](#port-kontact). The port also builds four calendar decorations: week numbers, moon
phases, Wikipedia's picture of the day and "this day in history".

## Flags

- `-D KF_SKIP_PO_PROCESSING=ON` — compile none of the translation catalogues in `po/`, the files
  that hold the interface text in other languages. kpkg removes every non-English catalogue from
  the package anyway (see
  [size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)),
  so this only saves build time.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6DocTools=ON` — require [kdoctools](#port-kdoctools), the
  tool that builds the handbook. The handbook is built only when kdoctools is found. Required, a
  missing kdoctools stops the configure instead of dropping the handbook.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KPim6PimCommonActivities=ON` — with
  `-D CMAKE_REQUIRE_FIND_PACKAGE_PlasmaActivities=ON`: the two together keep Plasma activities
  support in, so calendars can be tied to Plasma activities and shown only in them. Upstream
  searches for [pimcommon](#port-pimcommon)'s `PimCommonActivities` library as optional, and for
  [plasma-activities](#port-plasma-activities) only once that library is found, so either
  missing turns the feature off with only a CMake warning. Both are required here, and the
  configure stops when pimcommon is built without activities.
- `-D CMAKE_DISABLE_FIND_PACKAGE_KF6UserFeedback=ON` — build without KUserFeedback, through
  which KOrganizer would submit usage statistics. It is not a port, and refusing the search
  keeps a stray copy in the build root from turning telemetry on.

## Notes

The picture-of-the-day and this-day-in-history decorations read `en.wikipedia.org` for every
date they draw. No decoration is selected by default (`SelectedPlugins` is empty in upstream's
settings), so nothing is fetched until the user turns one on.

The configure requires Qt's `UiTools` module, from [qt6-qttools](#port-qt6-qttools), though no
source in this release uses it. That is why qt6-qttools is in `depends`.

[kdepim-runtime](#port-kdepim-runtime) is in `depends` for run time only: without its resources
Akonadi has no calendar to show. The Plasma Digital Clock's event list reads the same calendars
through [kdepim-addons](#port-kdepim-addons), which this port does not name.

The Wayland app id is `org.kde.korganizer`, the desktop file name `KAboutData` derives from the
component name `korganizer`. The app id is the name a window reports, and the task manager uses
it to find the window's desktop entry. Here it is the name of the entry upstream installs, which
carries no `StartupWMClass`, so the task manager matches the window to it with no change.

The main entry claims `text/calendar`, as Thunderbird's does. The default for calendar files is
chosen in `mimeapps.list`, not by either entry. `korganizer-view.desktop`, which opens an Akonadi
incidence or a calendar file, and `korganizer-import.desktop` are `NoDisplay=true`, so neither
appears in a menu.

`KF_SKIP_PO_PROCESSING` stops only `ki18n_install()`. `kdoctools_install()` still builds the
handbook in every translated language, and kpkg's language rule removes
`/usr/share/doc/HTML/<lang>/` from the package.

Upstream looks for the X11 libraries without `REQUIRED`, and the recipe cannot refuse them.
[kwindowsystem](#port-kwindowsystem) is built with its X11 backend, so its CMake package finds X11
as a dependency of its own, and `CMAKE_DISABLE_FIND_PACKAGE_X11` stops the configure there. With
X11 found, KOrganizer compiles the path that raises an already open window for a calendar file
and the X11 startup notification, both through kwindowsystem. It links no X11 library itself.
