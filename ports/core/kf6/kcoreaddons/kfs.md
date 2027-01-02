## About

KCoreAddons holds the parts of KDE Frameworks that draw nothing: plugin loading, background jobs,
directory watching, file system detection and text helpers. Almost every KDE port links it.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_UDev=ON` — Requires libudev, from [eudev](#port-eudev). Without it,
  a disk mounted through FUSE is reported as plain FUSE and not as its real file system.

## Notes

`KF_SKIP_PO_PROCESSING` also skips upstream's English plural forms, so a duration reads
`5 millisecond(s)`.
