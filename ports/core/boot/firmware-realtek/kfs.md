## About

firmware-realtek is Realtek's share of [linux-firmware](#port-linux-firmware), the collection of
files that device drivers load into the hardware they drive. It holds:

- the `rtw88`, `rtw89` and `rtlwifi` Wi-Fi firmware;
- the `rtl_bt` Bluetooth firmware;
- the `rtl_nic` firmware that the `r8169` driver loads for most Realtek Ethernet.

That comes to 169 files and links, 10,742,646 bytes. The installation medium carries it.

## Flags

- `--zstd` — Compresses every `File:` entry of `WHENCE`, upstream's list of the files, as
  `copy-firmware.sh` copies it. The kernel decompresses each file as it loads it. See
  [linux-firmware](#port-linux-firmware), whose note describes the build every port of the set
  shares.
