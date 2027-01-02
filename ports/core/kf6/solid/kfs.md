## About

Solid tells a KDE program about disks, optical drives, batteries, cameras and phones, and mounts and
ejects them. [dolphin](#port-dolphin)'s Places panel, the device notifier, the battery applet and
[digikam](#port-digikam) use it.

## Flags

- `-D CMAKE_REQUIRE_FIND_PACKAGE_IMobileDevice=ON`, `-D CMAKE_REQUIRE_FIND_PACKAGE_PList=ON` —
  Requires both libraries for iPhones and iPads. Upstream drops that support in silence.

## Notes

[udisks2](#port-udisks2) and [upower](#port-upower) are needed at run time only. Without them no KDE
program mounts a disk or shows a battery.

Portable music players are seen as plain storage, because media-player-info is not a port.
