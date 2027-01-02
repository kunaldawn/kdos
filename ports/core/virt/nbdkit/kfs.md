## About

nbdkit serves disks over the Network Block Device protocol: a file, memory, a URL, or an SSH or NFS
path, through plugins and filters. [libvirt](#port-libvirt) can run it to give a guest a network
disk.

## Flags

- `--disable-perl`, `--disable-python`, and the other languages — no plugins written in them.
- `--disable-probes` — needs systemtap's header; on by default.
- `--disable-torrent` — keeps libtorrent-rasterbar from below libvirt.
- `--disable-vddk` — needs VMware's own library.
- `--enable-linuxdisk` — makes an ext2 image from a directory, with [e2fsprogs](#port-e2fsprogs).
- `--with-iso` — makes an ISO image, with `xorriso` from [libisoburn](#port-libisoburn).
- `--without-zlib-ng` — use zlib.
- `--without-libguestfs`, `--without-libblkio`, `--without-selinux` — not ports.

## Notes

- configure only warns when a library is missing, even for a `--with-` switch. Keep each library in
  `depends`, and read the summary after a bump.
- Keep `--without-libvirt`. libvirt already needs nbdkit, and each would have to be built before the
  other.
