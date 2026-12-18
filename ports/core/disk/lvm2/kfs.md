## About

LVM2 is the Linux [logical volume manager]{.idx}. It lets you treat several disks and partitions as
one pool of storage. Each disk or partition you give it is a physical volume. Physical volumes are
grouped into volume groups, and a volume group is divided into logical volumes, which you use like
partitions. A logical volume can be resized, snapshotted, mirrored, thin-provisioned or cached. All
of this goes through device-mapper, the part of the kernel that builds one block device out of
others.

The port builds both halves of the source tree:

- the `lvm` tool, with its `pvcreate`, `vgchange`, `lvcreate` and other names;
- `libdevmapper` with `dmsetup`, which other storage ports link: [cryptsetup](#port-cryptsetup),
  [parted](#port-parted), [libblockdev](#port-libblockdev) and [udisks2](#port-udisks2) among them.

At boot, `/etc/init.d/03_lvm.sh` activates the volume groups. When the root filesystem is itself on
a logical volume, the initramfs (the small system the kernel starts first) activates the volume
group it needs before that.

## Flags

- `THIN_CONFIGURE_WARN=y`, `CACHE_CONFIGURE_WARN=y` — Set in configure's environment, these mark the
  thin and cache tools as already warned about, so configure skips its `thin_check -V` and
  `cache_check -V` probes. The tools come from
  [thin-provisioning-tools](#port-thin-provisioning-tools). That port links this port's
  `libdevmapper`, so it is built after this one, and the probes would find nothing and turn
  `--needs-check` off. configure still ends with a warning that the tools are missing. The warning
  describes the build machine, not the system the package goes on.
- `CONFIG_SHELL=/bin/bash` — Names the shell that autoconf's configure runs its tests under.
  configure also writes this shell into the scripts it generates, such as `config.status`.
- `--libexecdir=/usr/lib` — This switch moves nothing. lvm2's configure resets `libexecdir` from its
  own `--with-libexecdir` option, which defaults to `$prefix/libexec`, so `lvresize_fs_helper` is
  installed in `/usr/libexec`.
- `--enable-cmdlib` — Builds `liblvm2cmd`, the LVM commands as a shared library. dmeventd's LVM
  plugin links it to run LVM commands. `--enable-dmeventd` turns it on by itself, and configure
  refuses `--disable-cmdlib` beside it. The switch is here to state the setting outright.
- `--enable-pkgconfig` — Installs `devmapper.pc` and the other pkg-config files. These small files
  tell a build where a library is, and they are how the ports that link `libdevmapper` find it.
- `--enable-udev_sync` — Makes LVM and device-mapper wait until udev, the service that manages
  the device files in `/dev`, has finished processing a device. The `/dev/<vg>/<lv>` links therefore
  exist when a command returns. It also installs the device-mapper udev rules, which create those
  links. Needs [eudev](#port-eudev).
- `--enable-dmeventd` — Builds dmeventd, the device-mapper event daemon. It is what makes
  `lvm.conf`'s monitoring work: a thin pool that extends itself when it fills, and repair of a RAID
  or mirror volume after a failed leg.
- `--enable-readline` — Gives the interactive `lvm` shell command-line editing and history, from
  [readline](#port-readline). Because the switch is named, a missing readline is a configure error
  rather than a shell without editing.
- `--with-blkid`, `--enable-blkid_wiping` — Use util-linux's libblkid, in place of LVM's own
  scanner, to detect the filesystem and RAID signatures that `lvcreate` and `pvcreate` offer to
  wipe. Because both are enabled outright, a missing libblkid stops configure.
- `--with-libnvme`, `--enable-nvme-wwid` — Use [libnvme](#port-libnvme) to find an NVMe device's
  alternate WWIDs. These are among the device IDs that `lvmdevices` records for a device. Because
  both are enabled outright, a missing libnvme stops configure.
- `--with-thin-check=/usr/sbin/thin_check` and the seven other `--with-thin-…` and `--with-cache-…`
  paths — Name the programs from thin-provisioning-tools that LVM runs before it activates a thin
  pool or a cached volume. Each path is written into the installed `lvm.conf` and into the tools as
  the default. With the paths given outright, configure does not search for the programs. A search
  would find none, because this port is built before thin-provisioning-tools. `/usr/sbin` is where
  that port installs them.
- `--enable-thin_check_needs_check`, `--enable-cache_check_needs_check` — Make LVM pass the tools
  `--clear-needs-check-flag`, which `thin_check` understands from 0.3 and `cache_check` from 0.5.4.
  Both are on by default, and configure turns each off when its version probe finds an older tool
  or none at all. The probes are skipped here, so the switches state the setting outright.
- `--without-systemd` — Builds without `libsystemd`, which LVM would use for the journal and the
  machine ID. KDOS has no systemd (see
  [No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd)).
- `--with-default-event-activation=0` — Writes `event_activation = 0` as the default in `lvm.conf`.
  Event activation means udev activates a volume group as soon as its last physical volume appears.
  Upstream does that through `69-dm-lvm.rules`, which runs `systemd-run … vgchange -aay`. With it
  off, `lvm pvscan --checkcomplete` in that rule does nothing.
- `--disable-selinux` — Builds without libselinux; the tree has no SELinux.

## Patches

- `musl-stdio-freopen.patch` — musl, the C library KDOS uses, declares `stdin`, `stdout` and `stderr` as `FILE *const`, so a program cannot assign a new stream to them. In `tools/lvmcmdline.c`, where LVM opens `/dev/null` on whichever of the three descriptors is closed, the patch replaces each `stdin = fopen(…)` with `freopen(…, stdin)`. In `lib/commands/toolcontext.c` there is a block that changes the buffering of the standard streams by reopening them; it stores the new stream through those same pointers and faults, so the patch turns that block off everywhere except glibc.

## Notes

- **`69-dm-lvm.rules` is deleted from the package.** With event activation off, the rule would only
  run `lvm pvscan` on every block device event. The activation it exists for goes through
  `systemd-run`, which does not exist here. Nothing activates a volume group when a disk is plugged
  in (hotplug). The boot does it in `03_lvm.sh`, and by hand the command is `vgchange -aay`.
- **Thin and cached volumes need [thin-provisioning-tools](#port-thin-provisioning-tools).** LVM
  refuses to activate a thin pool or a cached volume when `thin_check` or `cache_check` cannot be
  run. That is why that port is built and installed beside this one.
