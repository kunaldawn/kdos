## About
libmirisdr drives radio receivers built on the Mirics MSi2500 and MSi001 chips, such as the early
SDRplay ones. [gr-osmosdr](#port-gr-osmosdr) and [sdrangel](#port-sdrangel) use it. It also has two
commands, `miri_sdr` and `miri_fm`.

## Flags
- `-DDETACH_KERNEL_DRIVER=ON` — Take the radio from the kernel's `msi2500` driver. Off by default,
  and then the radio does not open while that driver holds it.
- `-DMIRISDR_PC_VERSION=$version` — The version in `libmirisdr.pc`. The patch adds this option.

## Patches
- `pc-version.patch` — Lets the recipe set the version. Upstream asks git, which finds nothing in a
  release tarball.

## Notes
The install directory comes from `LIB_SUFFIX`. `CMAKE_INSTALL_LIBDIR` has no effect here.

Users reach the radio through KDOS's own
[udev rules](../../../../docs/kdos/02-user-guide/administration.md#the-device-groups-and-the-udev-rules),
not upstream's. A new device id must be added there.
