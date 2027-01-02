## About

kdesdk-kio is the `perldoc:/` KIO worker, which shows Perl's documentation in Dolphin and other KDE
programs.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_Perl=ON` — stop without [perl](#port-perl); upstream then builds an
  empty package.

## Notes

Every `perldoc:/` page shows an error. The worker's script needs `Pod::Parser`, which perl does not
ship and no port installs. The build does not check for it.
