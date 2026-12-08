## About

Firmware is code that a device driver loads into the hardware it drives. This port holds the
firmware of the smart speaker amplifiers in many laptops, taken from
[linux-firmware](#port-linux-firmware), the collection of such files. It holds:

- `cirrus/`, the Cirrus Logic CS35L41, CS35L54, CS35L56, CS35L57 and CS35L63 amplifier firmware
  and tunings;
- `cs42l43.bin`, for the CS42L43 codec's own amplifier;
- `ti/audio/`, the TI TAS2563, TAS257x, TAS2781 and TAS2783 tunings, with the top-level links
  into it.

That is 2,929 files and links, 6,136,520 bytes. The installation medium carries this port.
Without it the amplifiers stay silent and the laptop's speakers play nothing, though headphones
work.

## Flags

- `--zstd` — Makes upstream's `copy-firmware.sh` compress every `File:` entry of `WHENCE`,
  upstream's list of the firmware files, as it copies it. Every port of the set shares this build,
  and the [linux-firmware](#port-linux-firmware) note describes it.
