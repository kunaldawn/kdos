## About

Firmware is code that a device driver loads into the hardware it drives. This port is Broadcom's
and Cypress' share of [linux-firmware](#port-linux-firmware), the collection of such files. It
holds:

- `brcm/`, the `brcmfmac` Wi-Fi firmware with its per-board NVRAM files and the `btbcm` Bluetooth
  patches;
- `cypress/`, for the `cyfmac` chips that `brcmfmac` also drives;
- `bnx2/`, `bnx2x/` and `tigon/`, the NetXtreme Ethernet firmware.

That is 163 files and links, 14,900,487 bytes. The installation medium carries this port, so a
laptop with a Broadcom or Cypress card has Wi-Fi and Bluetooth in the live session.

## Flags

- `--zstd` — Makes upstream's `copy-firmware.sh` compress every `File:` entry of `WHENCE`,
  upstream's list of the firmware files, as it copies it. Every port of the set shares this build,
  and the [linux-firmware](#port-linux-firmware) note describes it.
