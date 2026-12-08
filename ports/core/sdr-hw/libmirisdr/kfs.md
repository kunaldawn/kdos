## About

libmirisdr is a driver library for radio receivers built on the Mirics MSi2500 USB bridge and
MSi001 tuner, the chips of the early SDRplay receivers among others. A program uses it to tune
such a receiver and read the samples it produces. The library works in user space: it runs as part
of an ordinary program, not inside the kernel, and talks to the device over
[libusb](#port-libusb).

The port installs:

- the shared library `libmirisdr.so`;
- its headers `mirisdr.h` and `mirisdr_export.h`;
- its pkg-config file, which tells another build how to compile and link against the library;
- the `miri_sdr` and `miri_fm` tools.

In KDOS, [gr-osmosdr](#port-gr-osmosdr) and [sdrangel](#port-sdrangel) use it.

The source is libmirisdr-4, a further development of Miroslav Slugen's libmirisdr-2 and its
libmirisdr-3-bsz fork.

## Flags

- `-DLIB_SUFFIX=` — Installs the library into `lib` with nothing appended. The project's
  `CMakeLists.txt` writes `lib${LIB_SUFFIX}` for both the install path and the pkg-config
  `libdir`. It does not use `GNUInstallDirs`, CMake's standard module for install
  directories, so `CMAKE_INSTALL_LIBDIR` has no effect on it. Left unset, the variable expands to
  nothing as well, so the flag pins upstream's default layout, the one the `test` lines check.
- `-DCMAKE_SKIP_INSTALL_RPATH=ON` — Installs the library and tools with no `RPATH`, a list of
  directories recorded inside a binary where the loader looks for its shared libraries. The
  project sets its install `RPATH` to `${CMAKE_INSTALL_PREFIX}/lib`, which is `/usr/lib`, a
  directory the loader searches anyway.
- `-DDETACH_KERNEL_DRIVER=ON` — Lets the library take the device from a kernel driver that has
  claimed its USB interface. Linux has one for this hardware, `msi2500`, which presents it as a
  V4L2 device (V4L2 is the kernel's interface for video and radio capture hardware). With the
  flag, the library detaches that driver when the device is opened and reattaches it when the
  device is closed. The option is off upstream, where opening the device would fail while that
  driver holds it.
- `-DMIRISDR_PC_VERSION=$version` — Sets the version written into `libmirisdr.pc`. The option
  exists only with this port's patch, `pc-version.patch`.

## Patches

- `pc-version.patch` — After `include(Version)` in `CMakeLists.txt`, sets `VERSION` from `MIRISDR_PC_VERSION` when that is given. Upstream marks its patch level as `git`, and its `Version.cmake` then takes `VERSION` from `git describe`. A release tarball is not a git checkout, so that is either empty or, with no git at all, the placeholder `v4.0.x-xxx-xunknown`, and either one ends up on the `Version:` line of `libmirisdr.pc`.

## Notes

The project always builds a static library beside the shared one. A static library is copied
into each program that links it, where a shared one is loaded when the program starts. `build.sh`
removes `libmirisdr.a` after the install.

The three `test` lines and the `grep` at the end of `build.sh` fail the build unless all of these
are in the package: the shared library, the header, the `miri_sdr` program and a non-empty
`Version:` line in the pkg-config file. The `grep` is the one that proves the patch took effect.

A user gets access to the device through the tree's udev rules. udev is the service that sets up
device files when hardware is plugged in, and these rules give the SDRplay vendor id `1df7` and
the `04bb:0537` stick to the `dialout` group (see
[The device groups and the udev rules](../../../../docs/kdos/02-user-guide/administration.md#the-device-groups-and-the-udev-rules)).
Upstream's `mirisdr.rules` is not installed.
