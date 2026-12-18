## About

Firmware is code that a device driver loads into the hardware it drives. This port holds every
file of [linux-firmware](#port-linux-firmware), the collection of such files, that no vendor
port's rule takes:

- `cirrus/`, `cs42l43.bin` and `ti/audio/`, the firmware and tunings of the Cirrus Logic and TI
  smart speaker amplifiers in many laptops, with the TI links at the top of the tree;
- Marvell, Mellanox, Netronome, QLogic, Chelsio and NXP networking;
- TV tuners and capture cards;
- USB serial adapters;
- the older Wi-Fi chips.

That is 3,882 files and links, 124,307,763 bytes. This port is not on the installation medium;
`kdos firmware sync` installs it. Until it is installed, a laptop whose speakers sit behind one
of those amplifiers plays nothing through them, though headphones work.

## Flags

- `--zstd` — Makes upstream's `copy-firmware.sh` compress every `File:` entry of `WHENCE`,
  upstream's list of the firmware files, as it copies it. Every port of the set shares this build,
  and the [linux-firmware](#port-linux-firmware) note describes it.
