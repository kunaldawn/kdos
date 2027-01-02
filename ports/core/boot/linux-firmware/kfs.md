## About

linux-firmware is the collection of [firmware]{.idx} files that drivers load into the hardware. Without
it most machines have no Wi-Fi, and `amdgpu` and `xe` draw nothing. This port is empty: it depends on
the eight ports that split the collection by maker, listed in
[Microcode and firmware](../../../../docs/kfs/16-wiki/microcode-and-firmware.md).

## Notes

These rules hold for every `firmware-*` port built from this tarball.

- **The ports move as one**: one version, one tarball, one `build.sh`. Preflight fails when one differs.
  `fw_vendor` in it gives each file to a port, and the first match wins.
- **Move a file only to a port that every machine with the old one also has.** An update deletes what
  the old port no longer ships, and a laptop without its Wi-Fi firmware cannot fetch it back.
  `testing/updatecompat.sh` checks this.
- **Compare two lists at every [linux](#port-linux) bump**: the Mellanox versions `build.sh` keeps with
  the driver's `MLXSW_SP*_FW_FILENAME`, and the GSP versions in `fw_live` with what `nouveau` asks for.
- **A release can drop a file that the kernel still needs.** Compare both `WHENCE` files with
  `modinfo -F firmware` before a bump.
- **Give `zstd` a file, not a pipe.** It then records the size, which the kernel needs.
