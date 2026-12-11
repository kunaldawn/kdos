## About

This port is a lookup table. It records which vendor port ships each file of
[linux-firmware](#port-linux-firmware), the collection of firmware files that device drivers
load into the hardware they drive. A vendor port is one of the ports that split the collection
by maker, such as [firmware-intel](#port-firmware-intel) and [firmware-amd](#port-firmware-amd).

The table is one file, `/usr/share/kdos/firmware-map`. It has one `<port> <path>` line per file
and link, 7,196 lines and 370,067 bytes.
[`kdos firmware sync`](../../../../docs/kdos/04-programs/kdos-command.md#kdos-firmware) reads it
to turn a firmware file a driver asks for into the port to install.

The table is built from the same tarball by the same `build.sh` as the vendor ports, so it
answers with their rule for which port takes a file, not a copy of it. The installation medium
carries it.

## Flags

- `--zstd` — Makes upstream's `copy-firmware.sh` compress each `File:` entry of `WHENCE`,
  upstream's list of the firmware files, as it copies it into the staging tree. That tree is the
  vendor ports' own, so each path is recorded as they install it and then without its `.zst`,
  which is the name a driver requests; see [linux-firmware](#port-linux-firmware).
