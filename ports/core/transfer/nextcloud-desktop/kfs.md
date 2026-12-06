## About

The Nextcloud desktop client keeps local folders in step with a Nextcloud server, with
end-to-end encrypted folders, a tray icon, server notifications and Talk replies. It is a Qt 6
program; its Dolphin plug-in draws the sync state over each file's icon and adds a Nextcloud
entry to the context menu. `nextcloudcmd` is the same sync engine as a command.

## Flags

- `-D_LARGEFILE64_SOURCE` — declare `statvfs64()`, which the free-space check calls by name. musl
  defines its `*64` names only on request, and without them the sync library does not compile.
- `-D BUILD_UPDATER=OFF` — no built-in updater: `kpkg` and Discover update the package.
- `-D BUILD_SHELL_INTEGRATION_DOLPHIN=ON` — the Dolphin overlay and menu plug-in, through
  [kio](#port-kio).
- `-D BUILD_SHELL_INTEGRATION_NAUTILUS=OFF` — no Nautilus and Caja extension, which are Python
  scripts for file managers that are not ports.
- `-D CMAKE_DISABLE_FIND_PACKAGE_OpenVFS=ON` — no OpenVFS virtual-files plug-in: OpenVFS is not a
  port, and naming it keeps the build from picking one up. The `suffix` and `xattr` plug-ins,
  which upstream always builds, are in the package.

## Notes

The client links [libp11](#port-libp11) unconditionally, for end-to-end encryption keys held on a
hardware token. Upstream installs a systemd user unit only when `systemd.pc` exists, which it
never does here. Autostart is the client's own setting, which writes an entry under
`~/.config/autostart`.
