## About
UHD is the driver library for the USRP radios of Ettus Research. [gnuradio](#port-gnuradio),
[sdrangel](#port-sdrangel) and other radio programs use it. It has a Python module and commands such
as `uhd_find_devices`.

## Flags
- `-DUHD_VERSION=$version` — Upstream asks git for the version, which finds nothing in a tarball.
- `-DENABLE_C_API=ON`, `-DENABLE_PYTHON_API=ON`, `-DENABLE_UTILS=ON`, `-DENABLE_USB=ON` — Stop when
  something a part needs is missing. The default leaves the part out.
- `-DENABLE_PYMOD_UTILS=OFF`, `-DENABLE_SIM=OFF` — Leave out the extra Python tools and the
  simulated radio.
- `-DENABLE_DPDK=OFF` — DPDK is not a port.
- `-DENABLE_MAN_PAGES=OFF` — Upstream's own step fails, or installs pages for commands that are not
  built. The loop after the install does it.

## Patches
- `gcc-15.patch` — Includes `<cstdint>`, which declares `int32_t`.

## Notes
Keep the `series` key. The next line, 4.11, needs gRPC, which is not a port.

Keep `runtime = python3-mako`. The
[run-time needs](../../../../docs/kdos/03-architecture/packaging.md#run-time-needs) record does not
read the submodules that import it. Without the line the image builder stops in a prebuilt install.

The package has no firmware for the radios. `uhd_images_downloader` fetches it.

Users reach the USB radios through KDOS's own
[udev rules](../../../../docs/kdos/02-user-guide/administration.md#the-device-groups-and-the-udev-rules),
not upstream's.
