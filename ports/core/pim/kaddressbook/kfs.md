## About

KAddressBook is KDE's contact manager, over the address books in Akonadi. It also runs inside
[kontact](#port-kontact).

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KPim6PimCommonActivities=ON` — with the PlasmaActivities one, keep
  address books that belong to a Plasma activity; otherwise dropped with only a warning.

## Notes

- [pimcommon](#port-pimcommon) must be built with its activities library, or configure stops.
- [kdepim-runtime](#port-kdepim-runtime) is needed only at run time. Without it there is no address
  book to show.
