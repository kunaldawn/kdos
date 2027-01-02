## About

PimCommon holds what the KDE PIM programs share: plugin interfaces, address completion and folder
dialogs.

## Flags

- `-D OPTION_USE_PLASMA_ACTIVITIES=ON` — build the activities library.

## Notes

- Keep `-D CMAKE_REQUIRE_FIND_PACKAGE_PlasmaActivities=ON` with it. Without the library,
  [mailcommon](#port-mailcommon) loses its activity support, and the configure of KAddressBook,
  KOrganizer and kdepim-runtime stops.
- configure requires the other PIM libraries at the version of this Gear release, so bump them
  together.
