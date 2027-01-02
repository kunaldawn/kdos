## Notes

`iw`, `pciutils` and `usbutils` are in `depends` because `airmon-ng` runs `iw`, `lspci` and
`lsusb`; without them every capture fails as if the card had no monitor mode. `--enable-hwloc` only
permits the probe, so hwloc is in `depends` too.
