## About

libusb is the user-space USB library. A program uses it to find a USB device and talk to it
directly, without a kernel driver of its own. It offers the four kinds of USB transfer: control,
bulk, interrupt and isochronous.

On KDOS many ports use it to reach their hardware: the software-defined-radio receivers
([airspy](#port-airspy) and the rest), the device flashers and debuggers,
[android-tools](#port-android-tools), the UPS drivers of [nut](#port-nut) and many more.

libusb lists the connected devices and receives hotplug events (a device being plugged in or
removed) through `libudev`, which on KDOS is [eudev](#port-eudev)'s. Upstream's `configure` makes
udev the default on Linux and stops when `libudev` is missing, so eudev is a dependency.

## Flags

- `-j1` — Run the compile with one job at a time. The tree exports `-j$KDOS_JOBS` in `MAKEFLAGS`
  so that `make` runs several jobs in parallel, and this flag overrides it for that one `make`.
  The install runs with the tree's usual parallelism.
