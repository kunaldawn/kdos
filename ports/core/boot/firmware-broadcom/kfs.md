## About

Broadcom's NetXtreme Ethernet firmware from [linux-firmware](#port-linux-firmware): `bnx2/`,
`bnx2x/` and `tigon/`. 21 files and links, 2,567,735 bytes. It is not on the installation medium;
`kdos firmware sync` installs it. Broadcom's and Cypress' Wi-Fi and Bluetooth firmware is
[firmware-brcm](#port-firmware-brcm).

## Flags

- `--zstd` — Compresses every `File:` entry of `WHENCE` as `copy-firmware.sh` copies it; see
  [linux-firmware](#port-linux-firmware), whose note describes the build every port of the set
  shares.
