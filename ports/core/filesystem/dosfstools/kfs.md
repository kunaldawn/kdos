## About

dosfstools makes, checks and labels FAT filesystems. `kinstall` formats the
[EFI system partition]{.idx} with it, and `kdos rebuild` needs it.

## Flags

- `--enable-compat-symlinks` — Installs `mkfs.vfat` and `fsck.vfat`. `kinstall` runs `mkfs.vfat` by
  that name, and its first page fails without it.
