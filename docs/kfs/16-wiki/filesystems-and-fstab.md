# Filesystems and fstab

This page is for anyone adding a disk to a KDOS machine, or checking, labelling or trimming one.

A filesystem is the structure that organises the files on a disk or a partition. Before you can
use one, it has to be mounted, which means attached to a directory so that its files appear there.
This page covers the [filesystems]{.idx term="filesystem"} a KDOS machine can make, mount and
check, and [`/etc/fstab`]{.idx}, the table of what the boot mounts.

The page shows:

- which [port](../17-appendices/glossary.md#port) provides each filesystem's tools (a port is one
  piece of software as the tree describes it);
- what the image's own `fstab` holds, and what the installer adds to it;
- how the boot checks and mounts the table;
- the tasks of an installed system: adding a disk, checking a filesystem by hand, labelling one
  and trimming an SSD.

Two related subjects are on other pages. The root is the filesystem mounted at `/`, which holds
the system itself. When the root is checked, and why only [ext4]{.idx} gets a check at boot, is
explained in the KDOS book's
[Checking the root](../../kdos/03-architecture/boot-and-init.md#checking-the-root). Swap lines are
on [zram and swap](zram-and-swap.md).

## Installation

The general disk tools come from one port. [util-linux](#port-util-linux) provides `mount`,
`umount`, `findmnt`, `blkid`, `lsblk`, [`fsck`]{.idx}, [`fstrim`]{.idx}, `wipefs`, `cfdisk` and
`sfdisk`.

Its `fsck` is the one the boot runs. It does not check anything itself: it is a front end that
runs the checker of each filesystem type, `fsck.<type>`. [e2fsprogs](#port-e2fsprogs) is built
with `--disable-fsck`, so util-linux's is the only `fsck` on the system.

Each filesystem's own tools come from its port. The kernel also needs a driver for each
filesystem. A driver is either built in, which means it is part of the kernel itself, or a module,
which is a separate file the kernel loads when it is needed.

| Filesystem | Port | Kernel driver |
|---|---|---|
| ext2, ext3, ext4 | [e2fsprogs](#port-e2fsprogs) | built in |
| btrfs | [btrfs-progs](#port-btrfs-progs) | built in |
| xfs | [xfsprogs](#port-xfsprogs) | built in |
| f2fs | [f2fs-tools](#port-f2fs-tools) | module |
| FAT (vfat) | [dosfstools](#port-dosfstools), [mtools](#port-mtools) | built in |
| exFAT | [exfatprogs](#port-exfatprogs) | built in |
| NTFS | [ntfs-3g](#port-ntfs-3g) | `ntfs` and `ntfs3`, modules; [`ntfs-3g`]{.idx} itself mounts through FUSE |
| ISO 9660, UDF | [udftools](#port-udftools) for UDF | built in |
| squashfs | [squashfs-tools](#port-squashfs-tools) | built in |
| EROFS | [erofs-utils](#port-erofs-utils) | module |
| HFS+, JFS, NILFS2 | [hfsprogs](#port-hfsprogs), [jfsutils](#port-jfsutils), [nilfs-utils](#port-nilfs-utils) | modules |

Every port in the table is on the installation image except hfsprogs. To add it, run
`sudo kdos update install hfsprogs` (see [Installing software](updating.md#installing-software)).

The kernel column is read from the kernel's configuration, `ports/core/boot/linux/kdos.config`,
where each driver is `=y` (built in) or `=m` (a module).

Some filesystems are FUSE filesystems, which run as ordinary programs and not inside the kernel.
[fuse](#port-fuse) provides `fusermount3`, the program through which they are mounted. It is
setuid root, which means it runs with root's rights whoever starts it. The FUSE filesystems
mounted through it are e2fsprogs' `fuse2fs`, [sshfs](#port-sshfs) and
[gocryptfs](#port-gocryptfs). `ntfs-3g` is different: it is built `--with-fuse=internal`, with its
own copy of the FUSE library, so it does not use `fusermount3` and mounts as root.

The installer offers four filesystems for the root: ext4, btrfs, xfs and f2fs. These are the ones
the [initramfs](../../kdos/06-reference/glossary.md#initramfs) can mount. The initramfs is the
small archive the kernel runs first, whose job is to get the real system mounted. See
[The root filesystem](../../kdos/02-user-guide/installation.md#the-root-filesystem).

Nothing is started for a filesystem except at boot, and all of these are enabled on the image:

- `rcS`, the script that brings the system up, checks and mounts `/etc/fstab`;
- the boot script `03_lvm` does the same again for entries on the volume groups it activates (see
  [LVM and RAID](lvm-and-raid.md));
- the boot script `53_xfs_healer` watches each XFS filesystem mounted at boot (see [Disk health](disk-health.md));
- a timer runs `fstrim -a` daily.

## Configuration

Each line of `/etc/fstab` names one filesystem: where it comes from, the directory it is mounted
on, its type, its mount options and two numbers. The first number is read by the `dump` backup
program and is `0` on every line here. The second number is the pass number. It tells `fsck`
whether to check the filesystem at boot, and `0` means it is not checked.

**`/etc/fstab`**, from the base filesystem. The image's own table mounts only the kernel's
pseudo-filesystems (such as `/proc` and `/sys`) and the two temporary ones, `/tmp` and `/run`,
which are held in memory and start empty at every boot. A pseudo-filesystem holds no files on a
disk: the kernel presents its own information as files there. Four of the pseudo-filesystems are
ones the kernel does not mount by itself: tracefs, debugfs, securityfs (where
`/sys/kernel/security/lsm` and `lockdown` are read) and bpffs:

<!-- kfs:include fs/etc/fstab -->

The live medium, which is the installation image booted without installing it, uses this table
unchanged. Its root is the [overlay](../../kdos/06-reference/glossary.md#overlay) the initramfs
built, which no line of the table names. Every key and line is described in
[`/etc/fstab`](../../kdos/06-reference/configuration.md#etcfstab).

**The installer's lines.** On an installed system the installer puts its own lines in front of the
image's, and keeps every shipped one. The code that writes them is in
`src/system/kinstall-core/install.c`:

<!-- kfs:include src/system/kinstall-core/install.c lines=3384-3418 pin=3700d7bc6497 -->

So an installed `fstab` holds, in order:

1. the root, by its filesystem UUID (the unique identifier stored in a filesystem when it is
   made);
2. the EFI system partition (the partition the machine's firmware loads its boot program from)
   at `/boot/efi`, with `umask=0077` and pass 2;
3. on the A/B layout (which an erased disk under LVM gets when it has room for two root slots),
   the `home` volume at `/home`, and a bind mount of `/home/.kdos/packs` on `/var/lib/kdos/packs`.
   A bind mount makes a directory appear at a second path. This one puts the packs and boxes on
   the volume both slots share (see [A/B slots and rollback](ab-slots-and-rollback.md));
4. any [swap]{.idx} partition, volume or file. Swap is disk space the kernel uses when memory
   runs short.

A swap file is offered only on a single-root layout, because a file inside one slot's root would
not be there after a switch to the other slot.

The swap file is made before the table is written. Its `/swapfile` line is written only when the
file was made whole. If the file could not be made, it is deleted, the install warns that the
machine has no swap, and the table names none.

The root's `mkfs` with its force and label flags, its options and its pass number come from one
table, in `src/system/kinstall-core/conf.c`:

<!-- kfs:include src/system/kinstall-core/conf.c lines=91-109 pin=f390552b0561 -->

Only ext4 has pass 1; btrfs, xfs and f2fs have 0. See
[The filesystem table](../../kdos/04-programs/kinstall.md#the-filesystem-table).

**The boot's check and mount**, from `/etc/init.d/rcS`, in three steps:

1. `fsck -A -R -T -a` checks every entry with a non-zero pass except the root;
2. `mount -a` mounts every entry;
3. a remount gives the root the options its line names, such as `noatime` (do not record the time
   of each read of a file). Both the initramfs's bare mount and `mount -a` leave those options
   out, so this step is what applies them. The live medium's overlay root has no line and is left
   as it is.


<!-- kfs:include fs/etc/init.d/rcS lines=98-129 pin=fca23847e6c1 -->

**The daily trim**, [`/etc/kdos/timers.d/20-fstrim.timer`]{.idx}, which tells an SSD which blocks
are free:

<!-- kfs:include fs/etc/kdos/timers.d/20-fstrim.timer -->

How a timer line is read is on [Timers](timers.md).

## Usage

### Seeing what is mounted

These three commands show what the machine has mounted and what is on its disks:

```bash
findmnt                 # the mount tree, with each filesystem's source, type and options
df -h                   # space used and free on each
sudo blkid              # every filesystem's type, label and UUID
```

Two of the disk tools need root to give a full answer:

- `lsblk -f` needs root to report a filesystem's type, label and UUID. Run as a user, its columns
  are empty.
- `blkid` run as a user cannot read a device (`blkid -p /dev/sdb1` answers `Permission denied`).
  It prints only what root's last `blkid` left in its cache, which may be out of date, so ask it
  as root.

See [Known gaps](#known-gaps).

### Adding a disk to fstab

A disk named in `/etc/fstab` is mounted at every boot. The steps below use the partition
`/dev/sdb1` and the directory `/srv/data` as the example. They use `sudo` because reading a
device, making a directory under `/srv`, editing `/etc/fstab` and mounting all need root.

1. Find the partition and its filesystem's UUID. The first command lists every disk and
   partition with its filesystem, and the second prints the UUID of one partition:

   ```bash
   sudo lsblk -f
   sudo blkid -s UUID -o value /dev/sdb1
   ```

   For a new partition, make the filesystem first, for example `sudo mkfs.ext4 -L data /dev/sdb1`.

2. Make the [mount point]{.idx}, the directory the filesystem will be attached to. The image
   ships no `/srv`, so `-p` makes it too:

   ```bash
   sudo mkdir -p /srv/data
   ```

3. Add a line with `sudoedit /etc/fstab`, naming the filesystem by its UUID:

   ```text
   UUID=<uuid>   /srv/data   ext4   defaults,noatime   0 2
   ```

   Use pass `2` for ext2, ext3, ext4 and FAT, so that the boot checks it, and `0` for btrfs, xfs and
   f2fs, as the installer does for the root. Add `nofail` to the options of a disk that is not
   always connected, so that its absence is not reported as an error.

4. Check the table, then mount everything it names that is not mounted yet. The last command
   shows the new mount:

   ```bash
   sudo findmnt --verify
   sudo mount -a
   findmnt /srv/data
   ```

   A table with no fault gives `Success, no errors or warnings detected`, and `findmnt` then shows
   the line mounted, `/srv/data /dev/sdb1 ext4 rw,noatime`.

`mount` is not setuid on KDOS (util-linux is built `--disable-makeinstall-setuid`), so a `user` or
`users` option does not let an ordinary account mount the line; see
[setuid binaries](../../kdos/03-architecture/security-model.md#setuid-binaries). There is one
exception and one alternative:

- An NFS share is the exception, because nfs-utils' `mount.nfs` is setuid; see
  [Mounting an NFS export](file-sharing.md#mounting-an-nfs-export).
- A removable disk an ordinary account should mount is left to udisks2 instead; see
  [Storage and removable media](storage-and-removable-media.md).

On the live medium the edit lands in the session's overlay. It lasts only as long as the session,
or as long as a persistence store holds it; see [Live persistence](live-persistence.md).

### Checking a filesystem by hand

A check reads a filesystem's own bookkeeping and reports or repairs what is inconsistent. A
filesystem is checked unmounted, except where its tool says otherwise. Unmount it first:

```bash
sudo umount /srv/data
```

Then run its checker:

| Filesystem | Check | Notes |
|---|---|---|
| ext2, ext3, ext4 | `sudo e2fsck -f /dev/sdb1` | `-f` checks a filesystem marked clean. It asks before each repair, so it needs a terminal; `-n` only reports, and `-p` repairs what is safe without asking |
| xfs | `sudo xfs_repair /dev/sdb1` | `xfs_repair -n` only reports. `sudo xfs_scrub /srv/data` checks while mounted |
| btrfs | `sudo btrfs scrub start -B /srv/data` | Runs mounted, reading every block against its checksum. `btrfs check` is the unmounted, offline check |
| f2fs | `sudo fsck.f2fs /dev/sdb1` | |
| FAT | `sudo fsck.vfat -a /dev/sdb1` | |
| exFAT | `sudo fsck.exfat /dev/sdb1` | |
| NTFS | `sudo ntfsfix /dev/sdb1` | Repairs a few common faults and marks the volume for Windows to check (`Volume is scheduled for check`). The kernel's `ntfs3` then refuses to mount it until Windows has checked it (`volume is dirty and "force" flag is not set!` in `dmesg`); `ntfs-3g` still mounts it |

The root cannot be unmounted on the running system. An ext2, ext3 or ext4 root is checked by the
initramfs at every boot. To check any root by hand, boot the live medium and check it there, as
[Encrypted root](encrypted-root.md#opening-the-root-from-the-live-medium) does for an encrypted one.

### Labelling a filesystem

A label is a name you give a filesystem. It has two uses: it names the filesystem in `fstab`
(`LABEL=data`), and it becomes the mount point's name under `/run/media/<user>/` when udisks2
mounts it.

| Filesystem | Command |
|---|---|
| ext2, ext3, ext4 | `sudo e2label /dev/sdb1 data` |
| btrfs | `sudo btrfs filesystem label /srv/data data` |
| xfs | `sudo xfs_admin -L data /dev/sdb1` (unmounted) |
| FAT | `sudo fatlabel /dev/sdb1 DATA` |
| exFAT | `sudo exfatlabel /dev/sdb1 data` |
| NTFS | `sudo ntfslabel /dev/sdb1 data` |

### Trimming an SSD by hand

A trim tells an SSD which blocks are free. The daily job runs `fstrim -a`. To run it at once and
see what it did:

```bash
sudo fstrim -av
```

It prints one line for each filesystem it trimmed, such as
`/srv/data: 487.1 MiB (510717952 bytes) trimmed on /dev/sdb1`. The job itself runs as the
supervised service `kdos-timer-fstrim`, which `service status timers` lists.

### Changing a mount's options

Edit the line in `/etc/fstab`, then apply it to the mounted filesystem without unmounting:

```bash
sudo mount -o remount /srv/data
```

## Tips

- Name filesystems by `UUID=` or `LABEL=`, and not by `/dev/sdX`. Device names follow the order in
  which disks are found, and that order can change from one boot to the next.
- A removable device that `/etc/fstab` names is mounted at that line's mount point and with its
  options when udisks2 mounts it.
- No periodic online check runs, because e2fsprogs is built without its cron directory
  (`--without-crond-dir`) and xfsprogs without `xfs_scrub_all`. You can make a btrfs scrub or an
  `xfs_scrub` a job of the system's timer table; see [Timers](timers.md).
- Clear a partition with `sudo wipefs -a /dev/sdb1` before making a new filesystem over an old
  one. `mkfs.btrfs -f` over an XFS filesystem leaves the XFS superblock at offset 0 beside the new
  btrfs one at 64 KiB. A superblock is the record at a fixed place on a device that identifies
  the filesystem. `sudo wipefs /dev/sdb1` lists both, and a `mount` that is not told
  `-t btrfs` tries XFS and fails with `fsconfig() failed: Data consistency error.`
- The installer mounts ext4 and xfs without `discard`; the daily `fstrim` covers them. btrfs and
  f2fs discard on their own.
- `kdos why /etc/fstab` prints the reason recorded against the file: why `/tmp` must be mounted
  mode 1777.

## Troubleshooting

**The splash says `fsck: errors left uncorrected, see /run/kdos-fsck.log`.** A filesystem with a pass
number had errors `fsck -a` would not repair alone. It is mounted anyway. Read the report, then
unmount that filesystem and check it by hand as in
[Checking a filesystem by hand](#checking-a-filesystem-by-hand):

```bash
cat /run/kdos-fsck.log
```

The log is in `/run` and is gone at the next boot. A boot whose `fsck` printed nothing, as on the
live medium, writes none. An entry on a volume group activated by `03_lvm` is checked there, and
its report is appended to the same file.

**The splash says `ROOT FILESYSTEM HAS ERRORS - RUN e2fsck`.** The initramfs's `e2fsck -p` left
errors on an ext root and the boot went on. Boot the live medium and run `sudo e2fsck -f` on the
root's device.

**A filesystem in `fstab` is not mounted after boot.** Mount it by hand to see the error the boot
printed. The first command checks the table and the second mounts everything in it:

```bash
sudo findmnt --verify
sudo mount -a
```

`findmnt --verify` reports a line whose source does not exist, a type the kernel does not know and
a mount point that is missing, and exits 1. A line naming a disk that is not there reads:

```text
/nonexist
   [E] unreachable on boot required target: No such file or directory
   [W] unreachable source: /dev/vdz9: No such file or directory
   [W] cannot detect on-disk filesystem type (No such file or directory)

0 parse errors, 1 error, 2 warnings
```

and `mount -a` says `mount: /nonexist: fsconfig() failed: /dev/vdz9: Can't lookup blockdev.`
For an entry on a logical volume, see [LVM and RAID](lvm-and-raid.md#troubleshooting).

**`mount: unknown filesystem type 'f2fs'`, or `'ntfs'`, `'ntfs3'`, `'erofs'`, `'hfsplus'`, `'jfs'`, `'nilfs2'`.**
These drivers are modules, and `mount` has the kernel load the one it needs. This message
therefore means the module could not be loaded. `modprobe` is the command that loads a module, and
`sudo modprobe f2fs` (or the type named) prints why, such as
`modprobe: FATAL: Module f2fs not found in directory /lib/modules/<version>` when the modules of
the running kernel are not installed.

**`lsblk -f` shows empty columns.** Run it as root; see [Known gaps](#known-gaps).

## Known gaps

- [`lsblk` shows a filesystem's type, label and UUID to root only](../../kdos/06-reference/known-gaps.md#lsblk-shows-a-filesystems-type-label-and-uuid-to-root-only)
- [An NFSv3 mount needs `-o nolock`](../../kdos/06-reference/known-gaps.md#an-nfsv3-mount-needs--o-nolock)
- [A root filesystem on LVM has been booted only in a virtual machine](../../kdos/06-reference/known-gaps.md#a-root-filesystem-on-lvm-has-been-booted-only-in-a-virtual-machine)
- [Features whose library has no port](../../kdos/06-reference/known-gaps.md#features-whose-library-has-no-port):
  ntfs-3g reads no boot geometry from `libhd`, and btrfs-progs cannot convert a ReiserFS volume

## See also

- [Storage](../../kdos/02-user-guide/administration.md#storage): the boot's checks, swap, zram and removable media
- [Checking the root](../../kdos/03-architecture/boot-and-init.md#checking-the-root): the initramfs's check and the two boot passes
- [Mount points that must be right](../../kdos/03-architecture/boot-and-init.md#mount-points-that-must-be-right): the pseudo-filesystems and why each is mounted
- [`/etc/fstab`](../../kdos/06-reference/configuration.md#etcfstab): the file, in the configuration reference
- [The filesystem table](../../kdos/04-programs/kinstall.md#the-filesystem-table): the installer's four root filesystems
- [Mount options](../../kdos/03-architecture/security-model.md#mount-options): `nosuid`, `nodev` and `noexec` across the system
- [zram and swap](zram-and-swap.md), [LVM and RAID](lvm-and-raid.md), [Encrypted root](encrypted-root.md), [Storage and removable media](storage-and-removable-media.md), [Disk health](disk-health.md), [Timers](timers.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 402.* Previous: [401. Live persistence](live-persistence.md) · [Contents](../README.md) · Next: [403. Storage and removable media](storage-and-removable-media.md)
