## About
eudev is the [device manager]{.idx}, a fork of systemd's udev that needs no systemd. `udevd` makes
the nodes and links in `/dev`, sets their permissions and loads drivers. libudev is how the
desktop's input, sound and storage programs find devices. KDOS's own rules are in
`fs/etc/udev/rules.d`.

## Flags
- `--enable-manpages` — Install the manual pages, which are off by default.
- `--bindir=/sbin`, `--sbindir=/sbin` — Put `udevadm` where `01_udev` and the rules call it.
- `--with-rootprefix=` — Turn on the split-`/usr` paths, so that `udevd` reads rules and helpers in
  `/lib/udev`.
- `--with-rootlibdir=/lib` — Put the rules and helpers in `/lib/udev`.
- `--enable-blkid`, `--enable-kmod` — Stop if libblkid or libkmod is missing. They make
  `/dev/disk/by-uuid` and load drivers.
- `--disable-systemd-hwdb` — KDOS compiles the hardware database with `udevadm hwdb`.
- `CPPFLAGS="-DDEFAULT_NET_NAMING_SCHEME='\"eudev\"'"` — Keep interface names the same from one
  release to the next. Upstream's default follows systemd's newest scheme.

## Notes
The source is a tag archive without a `configure`, so `build.sh` runs `autoreconf`.

[util-linux](#port-util-linux) is built before this port, for libblkid, and so without libudev; see
[Known gaps](../../../../docs/kdos/06-reference/known-gaps.md#lsblk-shows-a-filesystems-type-label-and-uuid-to-root-only).

`79-kdos-net-name.rules` belongs here and not under `fs/`, because an update in place installs no
`fs/` file; see
[Network interface names](../../../../docs/kdos/02-user-guide/administration.md#network-interface-names).

Keep the patch: without it, a program that rewrites a disk with an MBR table finds its partitions gone
for a moment, and Ventoy fails on that.

A rule that names a group missing from `fs/etc/group` leaves its node to root.
