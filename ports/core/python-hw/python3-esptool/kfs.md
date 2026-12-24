## About
[esptool]{.idx} is a command-line tool for Espressif's ESP8266 and ESP32 chips. It talks to
the chip's ROM bootloader, the small program built into the chip that accepts commands over a
serial line: it reads chip information, and writes, reads and erases flash. The bootloader is in
mask ROM, memory fixed when the chip is made, so a chip with nothing valid in flash still answers
it.

The package also installs these commands:

- `espefuse` and `espsecure`, for the chips' eFuses and for flash encryption and secure-boot
  signing.
- `esp_rfc2217_server`, which serves a local serial port over the network (RFC 2217).

[meshtastic-firmware](#port-meshtastic-firmware) depends on it. The serial adapter is reached
through the `dialout` group; see
[The device groups and the udev rules](../../../../docs/kdos/02-user-guide/administration.md#the-device-groups-and-the-udev-rules).

## Flags
- `BUILD_EXTENSION=yes` — An environment variable read by websockets' `setup.py`. It tells
  websockets to build its C `speedups` extension and to stop if the extension does not compile.
  Unset, the extension is optional, and a failed compile leaves pure-Python websockets with only
  a warning in the build log.

## Notes
The `pip install` line installs esptool itself and the five distributions of its runtime
closure that are not ports: esp-pylib, intelhex, reedsolo, rich-click and websockets. All of
them come from the
[vendor bundle](../../../../docs/kdos/06-reference/glossary.md#vendor-bundle)
that `pypackages` describes. The line passes `--no-deps`, so pip installs only what it names.

pyserial, cryptography, PyYAML, Pygments, click and rich are ports in `depends`. PyYAML and
Pygments are named in `pypackages` as well, so the bundle carries their sdists (source
archives) too, and pip installs neither.
See [The three Python keys](../../../../docs/kdos/05-developer/writing-ports.md#the-three-python-keys).

Build isolation stays on, pointed at the bundle. With build isolation, pip builds each sdist in
a temporary environment of its own. The bundle also carries the build backends those sdists
name (setuptools, setuptools-scm, hatchling, poetry-core, flit_core, Cython and their own
requirements). pip installs them into each sdist's temporary build environment, never into the
package.
