## About

Solid is KDE's hardware abstraction. It gives a program one API for the storage devices,
partitions, optical drives, batteries, cameras, media players and network shares a machine has,
with mounting, unmounting and ejecting.

Each kind of information comes from a backend, the part of Solid that asks one source:

- udev for devices;
- udisks2 for storage and mounting;
- UPower for batteries and AC power;
- `/etc/fstab` and the mount table for network shares;
- libimobiledevice for iPhones and iPads;
- KDE Connect for paired phones.

The `solid-hardware6` command queries Solid from the shell.

[dolphin](#port-dolphin)'s Places panel, [kio](#port-kio), the Plasma device notifier and battery
applet, and [digikam](#port-digikam)'s camera import are built on it.

## Flags

- `-D UDEV_DISABLED=OFF` — Use udev, the service that tracks the devices the kernel finds. This
  is upstream's default, and with it the configure step (where CMake checks what the build needs)
  requires udev on Linux. The udev backend and, with it, the udisks2 backend are built only with
  udev, so with udev disabled Solid would see no storage device at all. libudev comes from
  [eudev](#port-eudev).
- `-D CMAKE_REQUIRE_FIND_PACKAGE_IMobileDevice=ON` — Passed together with
  `-D CMAKE_REQUIRE_FIND_PACKAGE_PList=ON`. The pair makes
  [libimobiledevice](#port-libimobiledevice) and [libplist](#port-libplist) requirements of the
  configure. Upstream treats them as optional: without both, the backend for Apple devices is
  left out, with only a line in the configure summary to say so. With the two switches, a missing
  one stops the configure.
- `-D KF_SKIP_PO_PROCESSING=ON` — Build none of the Qt translation catalogues under `poqm/`. A
  catalogue holds the program's text translated into one language, and
  `ecm_install_po_files_as_qm()` would compile each into a `.qm` file. The strings in the source
  are English, and the package-wide English-only rule (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy))
  would remove every catalogue in another language.

## Notes

The configure has three more requirements. The device predicate parser is generated with
[flex](#port-flex) and [bison](#port-bison), and the udisks2 backend reads mount points through
libmount from [util-linux](#port-util-linux).

[udisks2](#port-udisks2) and [upower](#port-upower) are run-time dependencies: Solid needs them
when a program runs, and reaches them over the system bus. Without `udisksd` no disk can be
mounted from a KDE program, and without `upowerd` no battery is shown.

The configure also looks for the data files of media-player-info, a run-time option of the udev
backend that names portable music players. media-player-info is not a port, so such players are
seen as plain storage.
