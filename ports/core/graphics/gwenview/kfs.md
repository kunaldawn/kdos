## About

Gwenview is KDE's image viewer: folders, slideshows, RAW files, cropping, annotation and camera
import.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Baloo=ON` — Without [baloo](#port-baloo) upstream drops ratings
  and tags with a message.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KDcrawQt6=ON` — RAW files, through [libkdcraw](#port-libkdcraw).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_CFitsio=ON` — FITS files, through [cfitsio](#port-cfitsio).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Purpose=ON` — The Share menu, through [purpose](#port-purpose).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_PlasmaActivities=ON` — Puts opened pictures in the session's recent
  files.

## Notes

- The patch stops a crash when a sliding bar, such as Crop, changes height while it slides. Delete
  it when upstream has the fix.
- Keep `inode/directory` out of the desktop entry, or a folder can open in Gwenview and not in the
  file manager.
