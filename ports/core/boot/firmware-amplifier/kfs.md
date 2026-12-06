## About

The firmware of the smart speaker amplifiers in many laptops, from
[linux-firmware](#port-linux-firmware): `cirrus/`, the Cirrus Logic CS35L41, CS35L54, CS35L56,
CS35L57 and CS35L63 amplifier firmware and tunings; `cs42l43.bin`, for the CS42L43 codec's own
amplifier; and `ti/audio/`, the TI TAS2563, TAS257x, TAS2781 and TAS2783 tunings with the
top-level links into it. 2,929 files and links, 6,136,520 bytes. The installation medium carries
it: without it the amplifiers stay silent and the laptop's speakers play nothing, though
headphones work.

## Flags

- `--zstd` — Compresses every `File:` entry of `WHENCE` as `copy-firmware.sh` copies it; see
  [linux-firmware](#port-linux-firmware), whose note describes the build every port of the set
  shares.
