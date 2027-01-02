## About

Plasma Vaults are encrypted folders, opened from the system tray. [gocryptfs](#port-gocryptfs)
encrypts them.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_KF6NetworkManagerQt=ON` — Without
  [networkmanager-qt](#port-networkmanager-qt) an offline vault is still offered, and the network
  stays up.

## Notes

- gocryptfs, [fuse](#port-fuse), [kded](#port-kded) and [lsof](#port-lsof) are run-time
  dependencies. Without lsof a busy vault cannot be forced closed.
- The import wizard also lists CryFS and EncFS, which are not ports.
