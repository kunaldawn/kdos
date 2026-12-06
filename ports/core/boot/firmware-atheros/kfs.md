## About

The laptop share of Qualcomm's and Atheros' firmware in [linux-firmware](#port-linux-firmware): the
`ath10k`, `ath11k` and `ath12k` Wi-Fi firmware and the `qca/` Bluetooth firmware their combined
cards load. 353 files and links, 70,408,619 bytes. The installation medium carries it, so a laptop
with a Qualcomm Atheros card has Wi-Fi in the live session. The older Atheros chips and the
Qualcomm accelerators are in [firmware-qualcomm](#port-firmware-qualcomm).

## Flags

- `--zstd` — Compresses every `File:` entry of `WHENCE` as `copy-firmware.sh` copies it; see
  [linux-firmware](#port-linux-firmware), whose note describes the build every port of the set
  shares.
