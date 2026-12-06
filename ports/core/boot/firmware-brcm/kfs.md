## About

Broadcom's and Cypress' Wi-Fi and Bluetooth firmware from [linux-firmware](#port-linux-firmware):
`brcm/`, the `brcmfmac` Wi-Fi firmware with its per-board NVRAM files and the `btbcm` Bluetooth
patches, and `cypress/`, the `cyfmac` chips `brcmfmac` also drives. 142 files and links,
12,332,752 bytes. The installation medium carries it. Broadcom's NetXtreme Ethernet firmware is in
[firmware-broadcom](#port-firmware-broadcom).

## Flags

- `--zstd` — Compresses every `File:` entry of `WHENCE` as `copy-firmware.sh` copies it; see
  [linux-firmware](#port-linux-firmware), whose note describes the build every port of the set
  shares.
