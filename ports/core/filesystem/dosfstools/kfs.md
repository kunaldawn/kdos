## About

dosfstools is the set of tools for FAT filesystems, the disk format MS-DOS used.
`mkfs.fat` creates one, `fsck.fat` checks one and `fatlabel` sets its label.

KDOS needs these tools because
[EFI system partitions]{.idx term="EFI system partition"} are FAT. An EFI system partition, ESP
for short, is the partition a UEFI machine's firmware reads the boot loader from. KDOS uses
dosfstools wherever it writes one:

- `kinstall`, the installer, formats the ESP of a new install with
  `mkfs.vfat -F 32 -n KDOS_EFI`. Its first page marks the install as failing preflight when
  `mkfs.vfat` is missing.
- `kdos rebuild` checks for `mkfs.fat` before it makes a new medium.

[libblockdev](#port-libblockdev) and [gparted](#port-gparted) depend on it too.

## Flags

- `--enable-compat-symlinks` — Also installs the tools under their older names, as links:
  `mkfs.vfat`, `mkfs.msdos` and `mkdosfs` to `mkfs.fat`; `fsck.vfat`, `fsck.msdos` and `dosfsck`
  to `fsck.fat`; and `dosfslabel` to `fatlabel`. The links are off by default. KDOS turns them
  on because `kinstall` runs `mkfs.vfat` by that name, so without them it finds no FAT
  formatter. `fsck -t vfat` also looks for `fsck.vfat`.
- `--docdir=/usr/share/doc/$name` — Where the documentation goes. It is the same directory as
  configure's default, `/usr/share/doc/dosfstools`.
