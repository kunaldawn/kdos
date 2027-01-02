## About

KGet is KDE's download manager, for HTTP, FTP, Metalink and BitTorrent.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_SQLite3=ON` — The history falls back to XML without it.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_Gpgmepp=ON` — With `QGpgmeQt6`, checks signatures.
- `-D CMAKE_REQUIRE_FIND_PACKAGE_KTorrent6=ON` — BitTorrent, through
  [libktorrent](#port-libktorrent).
- `-D CMAKE_DISABLE_FIND_PACKAGE_LibMms=ON` — libmms is not a port.
