## About

The Nextcloud client keeps folders in step with a Nextcloud server, and shows their state in
Dolphin. `nextcloudcmd` is the same engine as a command.

## Flags

- `-D BUILD_UPDATER=OFF` — kpkg and Discover update the package.
- `-D BUILD_SHELL_INTEGRATION_NAUTILUS=OFF` — No scripts for file managers that are not ports.
- `-D CMAKE_DISABLE_FIND_PACKAGE_OpenVFS=ON` — OpenVFS is not a port.

## Notes

Keep `-D_LARGEFILE64_SOURCE`: the client calls `statvfs64()`, which musl declares only then.
