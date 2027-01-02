## About
util-linux is the Linux system programs outside coreutils, `mount`, `fdisk`, `agetty` and `lsblk`
among them, and the libraries `libblkid`, `libmount` and `libuuid`. The
[initramfs](../../../../docs/kdos/03-architecture/boot-and-init.md#tools-that-must-be-util-linuxs)
needs seven of its programs.

## Flags
- `--disable-chfn-chsh`, `--disable-nologin`, `--disable-su` — [shadow](#port-shadow) owns these.
- `--disable-login`, `--disable-runuser`, `--disable-pam-lastlog2` — PAM is not built yet;
  [util-linux-login](#port-util-linux-login) provides `login` later.
- `--disable-pylibmount`, `--without-python` — [python3](#port-python3) depends on this port.
- `--without-udev`, `--disable-libmount-udev-support` — [eudev](#port-eudev) depends on this port.
- `--enable-setpriv`, `--with-cap-ng` — Stop without libcap-ng. Init scripts drop privileges with
  `setpriv`.
- `--with-libz` — configure leaves `mkfs.cramfs` and `fsck.cramfs` out without it.
- `--without-libmagic` — Keep `more` the same whether or not [file](#port-file) is installed.
- `--without-econf`, `--without-user` — Neither library is a port.
- `--disable-asciidoc`, `--disable-poman` — Install the manual pages that the tarball carries
  ready-made.
- `--disable-makeinstall-chown`, `--disable-makeinstall-setuid` — Keep `mount`, `umount` and `wall`
  unprivileged; see
  [setuid binaries](../../../../docs/kdos/03-architecture/security-model.md#setuid-binaries).
- `CPPFLAGS=-I/usr/include/utmps` — Use real login records, with `LIBS` on both `make` lines; musl's
  functions are stubs.

## Patches
- `utmps-paths.patch` — Gives `last` and `lslogins` the files of [utmps](#port-utmps); musl's paths
  are under `/dev/null/`.

## Notes
Install no second `blkid`, `losetup` or `switch_root` in `/usr/bin`. `PATH` finds that directory
before `/usr/sbin`.

`agetty` prints no issue file on musl unless `--issue-file` names one. `/etc/inittab` and `kdos-dm`
pass it.
