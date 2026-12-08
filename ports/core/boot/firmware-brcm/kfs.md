## About

Firmware is code that a device driver loads into the hardware it drives. This port is Broadcom's
and Cypress' Wi-Fi and Bluetooth firmware from [linux-firmware](#port-linux-firmware), the
collection of such files. It holds:

- `brcm/`, the `brcmfmac` Wi-Fi firmware with its per-board NVRAM files and the `btbcm` Bluetooth
  patches;
- `cypress/`, for the `cyfmac` chips that `brcmfmac` also drives.

That is 142 files and links, 12,332,752 bytes. The installation medium carries this port.
Broadcom's NetXtreme Ethernet firmware is in [firmware-broadcom](#port-firmware-broadcom).

## Flags

- `--zstd` — Makes upstream's `copy-firmware.sh` compress every `File:` entry of `WHENCE`,
  upstream's list of the firmware files, as it copies it. Every port of the set shares this build,
  and the [linux-firmware](#port-linux-firmware) note describes it.
