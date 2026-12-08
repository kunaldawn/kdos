## About

Firmware is code that a device driver loads into the hardware it drives. This port is the laptop
share of Qualcomm's and Atheros' firmware in [linux-firmware](#port-linux-firmware), the
collection of such files. It holds the `ath10k`, `ath11k` and `ath12k` Wi-Fi firmware and the
`qca/` Bluetooth firmware that their combined cards load.

That is 353 files and links, 70,408,619 bytes. The installation medium carries this port, so a
laptop with a Qualcomm Atheros card has Wi-Fi in the live session. The older Atheros chips and the
Qualcomm accelerators are in [firmware-qualcomm](#port-firmware-qualcomm).

## Flags

- `--zstd` — Makes upstream's `copy-firmware.sh` compress every `File:` entry of `WHENCE`,
  upstream's list of the firmware files, as it copies it. Every port of the set shares this build,
  and the [linux-firmware](#port-linux-firmware) note describes it.
