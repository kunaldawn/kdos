## About

Qualcomm's and Atheros' share of [linux-firmware](#port-linux-firmware) that is not a laptop's:
`ath6k`, `ath9k_htc`, `ar3k/`, the Atheros USB and `wil6210` files at the top of the tree, and what
is kept of `qcom/` (the AI 100 accelerators and the modem firehose programmers). 115 files and
links, 15,695,301 bytes. It is not on the installation medium; `kdos firmware sync` installs it. The
`ath10k`, `ath11k` and `ath12k` Wi-Fi and `qca/` Bluetooth firmware is
[firmware-atheros](#port-firmware-atheros).

## Flags

- `--zstd` — Compresses every `File:` entry of `WHENCE` as `copy-firmware.sh` copies it; see
  [linux-firmware](#port-linux-firmware), whose note describes the build every port of the set
  shares.
