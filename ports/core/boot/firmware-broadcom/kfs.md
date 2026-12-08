## About

Firmware is code that a device driver loads into the hardware it drives. This port is Broadcom's
NetXtreme Ethernet firmware from [linux-firmware](#port-linux-firmware), the collection of such
files: `bnx2/`, `bnx2x/` and `tigon/`.

That is 21 files and links, 2,567,735 bytes. This port is not on the installation medium;
`kdos firmware sync` installs it. Broadcom's and Cypress' Wi-Fi and Bluetooth firmware is
[firmware-brcm](#port-firmware-brcm).

## Flags

- `--zstd` — Makes upstream's `copy-firmware.sh` compress every `File:` entry of `WHENCE`,
  upstream's list of the firmware files, as it copies it. Every port of the set shares this build,
  and the [linux-firmware](#port-linux-firmware) note describes it.
