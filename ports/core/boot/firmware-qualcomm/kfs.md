## About

firmware-qualcomm is Qualcomm's and Atheros' share of [linux-firmware](#port-linux-firmware).
linux-firmware is the collection of files that device drivers load into the hardware they drive.
This port takes:

- `ath10k/`, `ath11k/` and `ath12k/`, the Wi-Fi firmware of most laptops with a Qualcomm Atheros
  card, and `qca/`, the Bluetooth firmware their combined cards load;
- `ath6k` and `ath9k_htc`;
- `ar3k/`;
- the Atheros USB and `wil6210` files at the top of the tree;
- what is kept of `qcom/`: the AI 100 accelerators and the modem firehose programmers.

That comes to 468 files and links, 86,103,920 bytes. The installation medium carries this port, so
a laptop with a Qualcomm Atheros card has Wi-Fi and Bluetooth in the live session.

## Flags

- `--zstd` — Compresses every `File:` entry of `WHENCE`, upstream's list of the files, as
  `copy-firmware.sh` copies it. The kernel decompresses each file as it loads it. See
  [linux-firmware](#port-linux-firmware), whose note describes the build every port of the set
  shares.
