## About
[esptool]{.idx} reads and writes the flash of Espressif's ESP8266 and ESP32 chips over a serial line, with
`espefuse` and `espsecure` for fuses and signing. Your account must be in
[the `dialout` group](../../../../docs/kdos/02-user-guide/administration.md#the-device-groups-and-the-udev-rules).

## Flags
- `BUILD_EXTENSION=yes` — makes a failed compile of websockets' C part an error; otherwise it falls back
  to slow Python.

## Notes
`--no-deps` means that pip installs only the modules `build.sh` names. When a release needs another one,
name it there, unless it is a port. PyYAML and Pygments are in the bundle too, but come from their ports.

Build isolation stays on. pip takes the build tools from the bundle.
