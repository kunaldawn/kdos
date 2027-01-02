## About
Ark is KDE's archive manager. It reads tar through [libarchive](#port-libarchive) and zip through
[libzip](#port-libzip), and runs [7zip](#port-7zip), [zip](#port-zip) and [unzip](#port-unzip) for
the rest.

## Flags
- `-D CMAKE_REQUIRE_FIND_PACKAGE_LibZip=ON` — stops configure when libzip is missing; Ark would
  otherwise be built without its zip plugin.

## Notes
`unrar` and `unar` are not ports, so the patched libarchive plugin is the only one that opens a RAR
file. It is read-only and does not open an encrypted one. Without `rar-libarchive.patch`, Ark claims
RAR and then fails with "No suitable plugin found".
