## About
eudev is the [device manager]{.idx}. The kernel announces each device it finds, and eudev makes
that device usable by the rest of the system. Its daemon (a program that runs in the background)
is `udevd`. It receives the kernel's device events, and for each one:

- it creates and names the nodes and links under `/dev`, the special files through which programs
  reach a device;
- it sets their owners and permissions from its rules;
- it loads the driver a device needs;
- it tells the rest of the system through libudev, its library.

eudev is a fork of systemd's udev that builds without systemd, and KDOS uses it in place of
`systemd-udevd` (see
[No systemd](../../../../docs/kdos/01-philosophy/principles.md#no-systemd)).

On KDOS the `01_udev` boot script starts it. The initramfs, the small archive the kernel
unpacks into memory and runs first, carries `udevd` and `udevadm` with the rules (see
[The initramfs](../../../../docs/kdos/03-architecture/boot-and-init.md#the-initramfs)).
libudev is what the session's input, storage, audio, Bluetooth and camera stacks link to find
their devices.

KDOS's own rules are the files in `fs/etc/udev/rules.d`, which the file-system overlay places
in `/etc/udev/rules.d`, and `79-kdos-net-name.rules`, which this port installs (see Notes). This port does not compile the hardware database. That is done once, over
the finished tree (see
[Databases stamped into the image](../../../../docs/kdos/05-developer/build-system.md#databases-stamped-into-the-image)).

## Flags
- `--enable-manpages` — Install the manual pages `udev(7)`, `udevadm(8)`, `udevd(8)`,
  `udev.conf(5)` and `hwdb(7)`. They are off by default. The source ships them already formatted,
  so this needs no XSLT tool.
- `--bindir=/sbin`, `--sbindir=/sbin` — Install `udevadm` and `udevd` in `/sbin`, which is a link to
  `/usr/sbin`. The install makes no `udevadm` link of its own in `sbindir`, so the program has to
  be installed there, because that is where `01_udev` and the rules call it.
- `--libexecdir=/lib` — Names a directory that nothing in eudev's build uses. eudev's helpers go
  to the root libexec directory instead, and that one follows `--with-rootlibdir`.
- `--with-rootprefix=` — Set an empty root prefix. The build passes it to the compiler as
  `ROOTPREFIX`, which no source file reads. What it changes is configure's split-`/usr` test: a
  root prefix other than the default and other than `${prefix}` turns that test on. `udevd` then
  also reads rules from `/lib/udev/rules.d` and `/usr/lib/udev/rules.d`, and when a rule names a
  helper without a path, it looks for the helper in `/usr/lib/udev` or `/lib/udev`. On KDOS's
  merged layout each pair is one directory, the one the rules and helpers are installed in.
- `--with-rootlibdir=/lib` — Put `libudev.so.1` in `/lib`, and with it the helpers and rules in
  `/lib/udev`. `--libdir=/usr/lib` still places the development link `libudev.so`, `libudev.a` and
  `libudev.pc` under `/usr/lib`.
- `--enable-blkid` — Build udev's `blkid` builtin. It probes each block device (a disk or a
  partition, for example) for its file system type, label and UUID and gives the rules `ID_FS_*`
  properties. Those properties are the source of the `/dev/disk/by-uuid` and `/dev/disk/by-label`
  links. The builtin links libblkid from [util-linux](#port-util-linux). Passing the switch sets
  its value to `yes`, and `yes` makes configure stop when libblkid is missing.
- `--enable-kmod` — Build the `kmod` builtin, through which a rule loads a kernel module (a part
  of the kernel, such as a driver, kept in its own file) for a device's `MODALIAS`.
  `80-drivers.rules` does this for every device that has one. The builtin links libkmod from
  [kmod](#port-kmod), and configure stops when it is missing.
- `--disable-systemd-hwdb` — Install no `systemd-hwdb`. That program is eudev's copy of systemd's
  hwdb compiler, for scripts that call it by that name. Nothing in KDOS does: the image build and
  kpkg's trigger compile the database with `udevadm hwdb --update`.
- `--disable-selinux` — Build without libselinux, which is not a port in the tree.
- `CPPFLAGS="-DDEFAULT_NET_NAMING_SCHEME='\"eudev\"'"` — Make `eudev` the naming scheme `net_id`
  derives network interface names by when neither `net.naming_scheme=` nor `udev.conf` names one.
  Upstream's default is `latest`, systemd's newest scheme, under which the virtio card of a
  virtual machine is `ens3`; eudev's own scheme gives it no name and leaves it `eth0`, so an
  interface keeps its name from one release to the next and a NetworkManager profile tied to it
  still connects after an update.
  `src/udev/netif-naming-scheme.c` names the macro as the build-time switch.

## Patches

`watch-reread-changed-table.patch` changes `reread_partition_table_full()` in
`src/udev/reread-partition-table.c`. The `(udev-synth)` child of `udevd` runs that function when a
program closes a watched disk it had open for writing. A disk is watched when a rule says so:
`60-block.rules` puts `OPTIONS+="watch"` on the `sd*`, `vd*`, `nvme*`, `mmcblk*`, `loop*` and
other block devices it lists.

What happens next depends on the kind of partition table. Upstream updates a GPT table partition
by partition with `BLKPG`, which leaves an unchanged partition alone. For any other table it asks
the kernel to re-read the whole table (`BLKRRPART`), and that re-read removes and re-adds every
partition node even when the table is the same.

For a table that is not GPT, the patch compares the table libblkid has just read from the disk
with the kernel's partitions by number, start and size. An extended partition is compared by its
start alone, because the kernel gives it a size of one or two sectors. When they match, the patch
skips the re-read and sends `change` for the disk and each partition, which re-runs the rules
without touching the nodes. When the table differs, or a value cannot be read, the table is
re-read as upstream does.

Without the patch, a program that writes a whole disk with an MBR table, closes it and then opens
one of its partitions finds the node gone while the re-read runs. Ventoy's `Ventoy2Disk.sh -I`
does exactly that between cleaning its second partition and formatting the first with
`mkexfatfs`, and loses `/dev/sda1` in a live session. It is to be offered upstream to eudev.

## Notes
The source is a GitHub tag archive with no generated `configure`, so `build.sh` runs
`autoreconf -f -i -s` first to generate one. The autotools are in the phase's opening run, ahead
of every shelf, so they are there when this port builds.

eudev needs util-linux's libblkid, so [util-linux](#port-util-linux) is built before it, and
without libudev. The cost is in
[Known gaps](../../../../docs/kdos/06-reference/known-gaps.md#lsblk-shows-a-filesystems-type-label-and-uuid-to-root-only).

`build.sh` installs `79-kdos-net-name.rules`, from beside the recipe, into `/lib/udev/rules.d`.
It names a network interface that has no onboard, slot or path name after the kernel, so the
virtio card of a virtual machine stays `eth0` where `80-net-name-slot.rules` would name it after
its MAC address. It ships in this package rather than under `fs/`, as the naming scheme does, so
that an update in place, which installs packages and no `fs/` file, names interfaces as a new slot
does; see
[Network interface names](../../../../docs/kdos/02-user-guide/administration.md#network-interface-names).

`udev.pc` carries `udevdir=/lib/udev`. A port that installs rules or helpers by asking
pkg-config for that variable puts them there.

`50-udev-default.rules` gives the real-time and PTP clocks to a `clock` group. `fs/etc/group`
carries that group with no member. When a rule names a group the system does not know, `udevd`
leaves the node to root and logs the group on every such device.
