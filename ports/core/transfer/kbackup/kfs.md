## About

KBackup archives chosen folders into tar files, on a disk or a KIO location. It has no scheduler:
run `kbackup --autobg <profile>` from a crontab.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_Qt6Core5Compat=ON` — Upstream does not require
  [qt6-qt5compat](#port-qt6-qt5compat) and then links it, so the build would fail at the link.
