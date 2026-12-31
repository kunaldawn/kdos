## About

Firmware is code that a device driver loads into the hardware it drives. This port is MediaTek's
share of [linux-firmware](#port-linux-firmware), the collection of such files, and with it the
Wi-Fi, Bluetooth and network-card firmware of every maker that has no port of its own. It holds:

- everything under `mediatek/`, the `mt76` Wi-Fi and Bluetooth firmware that is the Wi-Fi of most
  AMD laptops;
- the Ralink files at the top of the tree (`rt2561`, `rt2860`, `rt73` and the rest), because
  Ralink is MediaTek's;
- Marvell's Wi-Fi and Bluetooth (`mrvl/`, `libertas/`, `mwl8k/`), the `mwifiex` cards of the
  Surface tablets among them;
- Texas Instruments' (`ti-connectivity/`), Redpine's (`rsi/`), and Atmel's and ST's older Wi-Fi;
- the small Ethernet cards and PHYs: 3Com, Adaptec, Alacritech, Intel's `e100`, the KLSI USB
  adapter, Tehuti, Airoha, Aeonsemi and Microchip, and the PCMCIA cards' `cis/`.

That is 278 files and links, 53,915,505 bytes. The installation medium carries this port, so a
live session on such a card has a network.

## Notes

The other makers' files are here, and not in a port of their own, because this port is one every
installed machine already has. A file may move only to such a port; see the rule in the
[linux-firmware](#port-linux-firmware) note. `replaces` names firmware-misc for the same reason:
it lets this package take the files from a root whose firmware-misc still owns them.

## Flags

- `--zstd` — Makes upstream's `copy-firmware.sh` compress every `File:` entry of `WHENCE`,
  upstream's list of the firmware files, as it copies it. Every port of the set shares this build,
  and the [linux-firmware](#port-linux-firmware) note describes it.
