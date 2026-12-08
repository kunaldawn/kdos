## About

Firmware is code that a device driver loads into the hardware it drives. This port holds every
file of [linux-firmware](#port-linux-firmware), the collection of such files, that no other
port's rule takes:

- Marvell, Mellanox, Netronome, QLogic, Chelsio and NXP networking;
- TV tuners and capture cards;
- USB serial adapters;
- the older Wi-Fi chips.

That is 953 files and links, 118,171,243 bytes. This port is not on the installation medium;
`kdos firmware sync` installs it. The Cirrus Logic and TI speaker amplifiers are
[firmware-amplifier](#port-firmware-amplifier).

## Flags

- `--zstd` — Makes upstream's `copy-firmware.sh` compress every `File:` entry of `WHENCE`,
  upstream's list of the firmware files, as it copies it. Every port of the set shares this build,
  and the [linux-firmware](#port-linux-firmware) note describes it.
