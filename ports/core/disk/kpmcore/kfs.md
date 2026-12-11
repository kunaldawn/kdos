## About

KPMcore is the engine of KDE Partition Manager, the program you use to divide a disk into
partitions and format them. It reads the disks and their partition tables, models every filesystem
it knows, and runs the operations (create, delete, resize, move, copy, check, label, format,
encrypt) as a queue of jobs.

The library itself runs as the user. Every command that touches a device goes through
`kpmcore_externalcommand`, a helper program that runs as root. D-Bus starts the helper on the
system bus when the library first asks for it, after polkit, the service that decides who may take
a privileged action, has allowed the request.

[partitionmanager](#port-partitionmanager) is built on it, and the graphical KDOS installer opens
Partition Manager when a person lays out the disk by hand.

## Flags

- `-D PARTMAN_SFDISKBACKEND=ON` — Builds the sfdisk backend, `pmsfdiskbackendplugin`, the one
  backend for Linux disks and the library's default. It reads disks with `lsblk`, `blkid` and
  `sfdisk --json` and writes partition tables with `sfdisk`, all from
  [util-linux](#port-util-linux). Upstream's default is the same; the switch is pinned because
  without it the library finds no disks.
- `-D PARTMAN_DUMMYBACKEND=OFF` — Builds no dummy backend. It is a stand-in for the test suite
  that reports an invented disk, and Partition Manager's settings would offer it as a backend a
  person could choose.
- `-D KF_SKIP_PO_PROCESSING=ON` — Builds none of the translation catalogues under `po/`, which
  the package-wide English-only rule would remove anyway (see
  [Size and language policy](../../../../docs/kdos/05-developer/writing-ports.md#size-and-language-policy)).

## Notes

**How the root helper is started and who may use it.** The helper is installed as
`/usr/lib/libexec/kpmcore_externalcommand`. Two files come with it:

- a system-bus activation file, `org.kde.kpmcore.helperinterface.service` (`User=root`) under
  `/usr/share/dbus-1/system-services`, which tells D-Bus how to start the helper;
- a bus policy under `/usr/share/dbus-1/system.d` that lets only root own the name.

D-Bus starts it through the setuid `dbus-daemon-launch-helper` of [dbus](#port-dbus). A setuid
program runs with the rights of the user who owns its file, whoever starts it.

The helper has one polkit action, `org.kde.kpmcore.externalcommand.init`. It is `auth_admin_keep`
for an active session and `no` for an inactive one, with no `allow_any`. A request from outside an
active elogind session is therefore refused outright, and one from the person at the machine
raises the authentication agent's prompt for an administrator's password.

The live medium is the exception. There the installer's polkit rule, which
`/etc/init.d/63_live-installer.sh` copies into `/etc/polkit-1/rules.d` at boot, grants the action
to the local active session with no password; see [kdos-installer-gui](#port-kdos-installer-gui).

**Which commands the helper runs.** The helper runs only the commands on its compiled allowlist,
and only from the trusted prefixes `/`, `/usr` and `/usr/local`, looking in `bin/` before `sbin/`
under each. A toybox applet in `/usr/bin` therefore wins over a util-linux tool of the same name
in `/usr/sbin`. Each tool the helper runs must be the real one wherever both exist.

**Which tools it needs at run time.** Every filesystem is supported only as far as its tools are
installed, so the run-time tools are in `depends`:

- filesystems: [e2fsprogs](#port-e2fsprogs), [dosfstools](#port-dosfstools),
  [exfatprogs](#port-exfatprogs), [btrfs-progs](#port-btrfs-progs), [xfsprogs](#port-xfsprogs),
  [f2fs-tools](#port-f2fs-tools), [ntfs-3g](#port-ntfs-3g), [udftools](#port-udftools),
  [nilfs-utils](#port-nilfs-utils) and [jfsutils](#port-jfsutils);
- LUKS, the format for encrypted disks, through [cryptsetup](#port-cryptsetup);
- LVM through [lvm2](#port-lvm2);
- software RAID through [mdadm](#port-mdadm);
- the SMART status page through `smartctl` from [smartmontools](#port-smartmontools).

`udevadm` from [eudev](#port-eudev) waits for the kernel to settle after a table changes.

ReiserFS, OCFS2, HFS+ and bcachefs have no tools in the tree, so Partition Manager offers no
operation on those filesystems beyond deleting the partition.
