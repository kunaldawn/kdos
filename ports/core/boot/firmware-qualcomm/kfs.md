## About

firmware-qualcomm is the part of Qualcomm's and Atheros' share of
[linux-firmware](#port-linux-firmware) that is not a laptop's. linux-firmware is the collection
of files that device drivers load into the hardware they drive. This port takes:

- `ath6k` and `ath9k_htc`;
- `ar3k/`;
- the Atheros USB and `wil6210` files at the top of the tree;
- what is kept of `qcom/`: the AI 100 accelerators and the modem firehose programmers.

That comes to 115 files and links, 15,695,301 bytes. The port is not on the installation medium;
`kdos firmware sync` installs it. The `ath10k`, `ath11k` and `ath12k` Wi-Fi firmware and the
`qca/` Bluetooth firmware are in a separate port, [firmware-atheros](#port-firmware-atheros).

## Flags

- `--zstd` — Compresses every `File:` entry of `WHENCE`, upstream's list of the files, as
  `copy-firmware.sh` copies it. The kernel decompresses each file as it loads it. See
  [linux-firmware](#port-linux-firmware), whose note describes the build every port of the set
  shares.
