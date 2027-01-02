## About
LVM2 is the Linux [logical volume manager]{.idx}: it joins disks into groups and divides them into
volumes you can resize and snapshot. Its `libdevmapper` is what [cryptsetup](#port-cryptsetup),
[parted](#port-parted) and [udisks2](#port-udisks2) link.

## Flags
- `THIN_CONFIGURE_WARN=y`, `CACHE_CONFIGURE_WARN=y` — Skip a version test of tools that are built after this port.
- `--with-thin-check=/usr/sbin/thin_check` — This and the seven after it name those tools, which configure could
  not find.
- `--enable-thin_check_needs_check`, `--enable-cache_check_needs_check` — configure turns these off when it finds
  no tools.
- `--enable-udev_sync` — Commands wait for udev, so that `/dev/<vg>/<lv>` exists when they return.
- `--enable-dmeventd` — Thin pools that grow, and repair of a broken mirror.
- `--with-default-event-activation=0` — Upstream's activation on plugging in runs `systemd-run`.
- `--enable-pkgconfig` — The other ports find `libdevmapper` through these files.

## Patches
- `musl-stdio-freopen.patch` — Uses `freopen()`, because musl's `stdin`, `stdout` and `stderr` cannot be
  assigned, and turns off a block that would crash on them.

## Notes
- **Nothing activates a volume group when you plug a disk in.** `69-dm-lvm.rules` is deleted, because it
  needs systemd. The boot does it in `03_lvm.sh`; later, run `vgchange -aay`.
- **A thin pool or cached volume does not start** without
  [thin-provisioning-tools](#port-thin-provisioning-tools).
- **`--libexecdir` has no effect here.** LVM's own default puts `lvresize_fs_helper` in `/usr/libexec`.
