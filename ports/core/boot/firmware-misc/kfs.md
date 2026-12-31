## About

Firmware is code that a device driver loads into the hardware it drives. This port holds every
file of [linux-firmware](#port-linux-firmware), the collection of such files, that no vendor
port's rule takes:

- `cirrus/`, `cs42l43.bin` and `ti/audio/`, the firmware and tunings of the Cirrus Logic and TI
  smart speaker amplifiers in many laptops, with the TI links at the top of the tree;
- Mellanox, Netronome, QLogic, Chelsio and NXP networking, and Marvell's switches and server
  accelerators;
- TV tuners and capture cards;
- USB serial adapters.

The Wi-Fi, Bluetooth and small network cards of makers without a port are in
[firmware-mediatek](#port-firmware-mediatek), which the medium carries.

That is 3,739 files and links, 102,047,722 bytes. This port is not on the installation medium;
`kdos firmware sync` installs it. Until it is installed, a laptop whose speakers sit behind one
of those amplifiers plays nothing through them, though headphones work.

## Flags

- `--zstd` — Makes upstream's `copy-firmware.sh` compress every `File:` entry of `WHENCE`,
  upstream's list of the firmware files, as it copies it. Every port of the set shares this build,
  and the [linux-firmware](#port-linux-firmware) note describes it.
