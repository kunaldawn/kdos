## About

KOrganizer is KDE's calendar, to-do list and journal, over the calendars in Akonadi. It also runs
inside [kontact](#port-kontact).

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KPim6PimCommonActivities=ON` — with the PlasmaActivities one, keep
  calendars that belong to a Plasma activity; [pimcommon](#port-pimcommon) must have its activities
  library.

## Notes

- configure requires [qt6-qttools](#port-qt6-qttools), although no source uses it.
- Do not disable X11: [kwindowsystem](#port-kwindowsystem)'s CMake package needs it, and configure
  stops.
- [kdepim-runtime](#port-kdepim-runtime) is needed only at run time. Without it there is no calendar
  to show.
