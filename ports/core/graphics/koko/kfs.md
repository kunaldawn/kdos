## About

Koko, named Photos in the menu, is KDE's picture and video gallery. It groups by folder, date and
place, and finds places offline.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6PrintSupport=ON` — Without it the print action is left out.
- `-D CMAKE_DISABLE_FIND_PACKAGE_XCB=ON` — Code for X11 only.

## Notes

configure does not check [qt6-qtmultimedia](#port-qt6-qtmultimedia), which plays videos, or
[kimageformats](#port-kimageformats), which reads AVIF, HEIF and RAW. Both load at run time, so keep
them in `depends`.
