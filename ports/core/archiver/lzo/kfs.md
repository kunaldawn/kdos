## About
LZO is a compression library built for speed. [libarchive](#port-libarchive),
[squashfs-tools](#port-squashfs-tools), [btrfs-progs](#port-btrfs-progs), [qemu](#port-qemu) and
[openvpn](#port-openvpn) link it. It is built early in `30_foundation`, because
[cmake](#port-cmake) needs libarchive.

## Flags
- `--enable-shared` — LZO's configure builds only the static library otherwise, and every port here
  links the shared one.
