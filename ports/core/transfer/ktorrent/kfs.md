## About

KTorrent is KDE's BitTorrent client, a window and plugins around [libktorrent](#port-libktorrent).

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6Archive=ON` — With its like, stops the build when a plugin's
  library is missing; upstream drops the plugin.
- `-D BUILD_WITH_GEOIP=OFF` — No country column: it downloads a database from download.db-ip.com at
  its first start, unasked.
