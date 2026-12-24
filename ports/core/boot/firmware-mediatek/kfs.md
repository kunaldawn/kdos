## About

Firmware is code that a device driver loads into the hardware it drives. This port is MediaTek's
share of [linux-firmware](#port-linux-firmware), the collection of such files. It holds:

- everything under `mediatek/`, the `mt76` Wi-Fi and Bluetooth firmware that is the Wi-Fi of most
  AMD laptops;
- the Ralink files at the top of the tree (`rt2561`, `rt2860`, `rt73` and the rest), because
  Ralink is MediaTek's.

That is 135 files and links, 40,039,808 bytes. The installation medium carries this port.

## Flags

- `--zstd` — Makes upstream's `copy-firmware.sh` compress every `File:` entry of `WHENCE`,
  upstream's list of the firmware files, as it copies it. Every port of the set shares this build,
  and the [linux-firmware](#port-linux-firmware) note describes it.
