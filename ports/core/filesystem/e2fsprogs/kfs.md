## About

e2fsprogs makes and checks ext2, ext3 and [ext4]{.idx} filesystems. `kinstall` formats the root with
it, and the initramfs runs `e2fsck`.

## Flags

- `--enable-elf-shlibs` — Builds shared libraries.
- `--disable-libblkid`, `--disable-libuuid`, `--disable-uuidd`, `--disable-fsck` —
  [util-linux](#port-util-linux) owns these files.
- `--with-libarchive` — Lets `mke2fs -d` read a tar archive.

## Notes

`090_initramfs.sh` copies `e2fsck` with `libext2fs`, `libcom_err` and `libe2p`. If one is renamed,
or `e2fsck` links another, change that script too: it leaves `e2fsck` out with only a note.
