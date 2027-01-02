# Filesystems and fstab

This page shows how to add a disk to [`/etc/fstab`]{.idx}, and how to check, label and trim a
[filesystem]{.idx}. Sticks and disks you plug in now and then need no line there; see
[Storage and removable media](storage-and-removable-media.md).

## Installation

[util-linux](#port-util-linux) provides `mount`, `findmnt`, `blkid`, `lsblk`, [`fsck`]{.idx},
[`fstrim`]{.idx}, `wipefs`, `cfdisk` and `sfdisk`. Each filesystem's own tools come from its port:

| Filesystem | Port | Kernel driver |
|---|---|---|
| ext2, ext3, ext4 | [e2fsprogs](#port-e2fsprogs) | built in |
| btrfs | [btrfs-progs](#port-btrfs-progs) | built in |
| xfs | [xfsprogs](#port-xfsprogs) | built in |
| f2fs | [f2fs-tools](#port-f2fs-tools) | module |
| FAT | [dosfstools](#port-dosfstools), [mtools](#port-mtools) | built in |
| exFAT | [exfatprogs](#port-exfatprogs) | built in |
| NTFS | [ntfs-3g](#port-ntfs-3g) | `ntfs` and `ntfs3`, modules. The desktop uses `ntfs` |
| ISO 9660, UDF | [udftools](#port-udftools), for UDF | built in |
| squashfs | [squashfs-tools](#port-squashfs-tools) | built in |
| EROFS | [erofs-utils](#port-erofs-utils) | module |
| HFS+, JFS, NILFS2 | [hfsprogs](#port-hfsprogs), [jfsutils](#port-jfsutils), [nilfs-utils](#port-nilfs-utils) | modules |

All are on the base image except hfsprogs, which `sudo kdos update install hfsprogs` adds.

The root can be ext4, btrfs, xfs or f2fs; see
[The root filesystem](../../kdos/02-user-guide/installation.md#the-root-filesystem).

## Configuration

**`/etc/fstab`** as shipped mounts only the kernel's filesystems and the temporary ones:

<!-- kfs:include fs/etc/fstab -->

The installer puts its own lines above these: the root, the ESP at `/boot/efi`, the swap, and on a machine with
two slots `/home` and a bind mount of `/home/.kdos/packs`. Keep them all. Each shipped line is described in
[`/etc/fstab`](../../kdos/06-reference/configuration.md#etcfstab).

**At boot**, `rcS` runs `fsck -a` on every entry whose last number is not zero, and then mounts everything. An
entry on an LVM volume that appears later is handled by `03_lvm`; see [LVM and RAID](lvm-and-raid.md).

**[`/etc/kdos/timers.d/20-fstrim.timer`]{.idx}** trims every mounted SSD once a day, at 12:47. Its format is on
[Timers](timers.md).

**`/etc/udisks2/mount_options.conf`** sets how the desktop mounts NTFS. `/etc/fstab` and `sudo mount` do not read
it.

## Usage

### Seeing what is mounted

```bash
findmnt                 # what is mounted where, with type and options
df -h                   # space used and free
sudo lsblk -f           # every disk, with filesystem, label and UUID
```

Without `sudo`, `lsblk -f` leaves the type, label and UUID empty.

### Adding a disk to fstab

The example mounts the partition `/dev/sdb1` at `/data`.

1. Print the filesystem's UUID. For a new partition, make the filesystem first, which erases it:

   ```bash
   sudo mkfs.ext4 -L data /dev/sdb1          # a new partition only
   sudo blkid -s UUID -o value /dev/sdb1
   ```

2. Make the [mount point]{.idx}:

   ```bash
   sudo mkdir -p /data
   ```

3. Add a line with `sudoedit /etc/fstab`:

   ```text
   UUID=<uuid>   /data   ext4   defaults,noatime   0 2
   ```

   End it with `2` for ext2, ext3, ext4 and FAT, so that the boot checks it, and with `0` for the others. Add
   `nofail` to the options of a disk that is not always there.

4. Check the table and mount it:

   ```bash
   sudo findmnt --verify
   sudo mount -a
   findmnt /data
   ```

Name a disk by `UUID=` or `LABEL=`, never by `/dev/sdX`, which can change from one boot to the next.

On a machine with two slots, do not mount a disk on or under `/srv`, `/opt` or another directory listed in
`/usr/share/kdos/shared-data`. Both slots share those directories, and one with its own `fstab` line is left
out of the sharing. An update carries your `fstab` lines to the other slot and makes their mount points there.

The `user` and `users` options let nobody but root mount the line, because `mount` is not setuid on KDOS. Only
an NFS share is an exception. Leave a disk that an ordinary account should mount to the desktop.

### Checking a filesystem by hand

Unmount it first with `sudo umount /data`, except where the table says otherwise:

| Filesystem | Check | Notes |
|---|---|---|
| ext2, ext3, ext4 | `sudo e2fsck -f /dev/sdb1` | Asks before each repair. `-n` only reports, `-p` makes the safe repairs |
| xfs | `sudo xfs_repair /dev/sdb1` | `-n` only reports. `sudo xfs_scrub /data` checks it mounted |
| btrfs | `sudo btrfs scrub start -B /data` | Mounted. `btrfs check` is the unmounted one |
| f2fs | `sudo fsck.f2fs /dev/sdb1` | |
| FAT | `sudo fsck.vfat -a /dev/sdb1` | |
| exFAT | `sudo fsck.exfat /dev/sdb1` | |
| NTFS | `sudo ntfsfix /dev/sdb1` | Mends simple faults and marks the disk for Windows to check |

Check the root from the live medium, as on
[Recovering an unbootable system](recovering-an-unbootable-system.md#repairing-from-the-live-medium).

**An NTFS disk that Windows left in use opens read-only from the desktop.** Shut Windows down fully. Without
Windows at hand, unmount the disk and clear the mark with `sudo ntfsfix -d /dev/sdb1`. `sudo mount` has no such
protection and mounts the disk for writing: give it `-o ro`.

### Labelling a filesystem

You can use a label in `fstab` as `LABEL=data`. It also names the directory under `/run/media/<user>/` when you
plug the disk in.

| Filesystem | Command |
|---|---|
| ext2, ext3, ext4 | `sudo e2label /dev/sdb1 data` |
| btrfs | `sudo btrfs filesystem label /data data` |
| xfs | `sudo xfs_admin -L data /dev/sdb1` (unmounted) |
| FAT | `sudo fatlabel /dev/sdb1 DATA` |
| exFAT | `sudo exfatlabel /dev/sdb1 data` |
| NTFS | `sudo ntfslabel /dev/sdb1 data` |

### Trimming an SSD by hand

```bash
sudo fstrim -av
```

It prints one line for each filesystem it trimmed.

### Changing a mount's options

Edit the line in `/etc/fstab`, then apply it without unmounting:

```bash
sudo mount -o remount /data
```

## Tips

- Run `sudo wipefs -a /dev/sdb1` before you make a new filesystem over an old one. It erases the old signatures,
  and without it `mount` may take the disk for the old type and fail.
- No scrub runs by itself. Make a btrfs scrub or an `xfs_scrub` a [timer](timers.md) if you want one.

## Troubleshooting

**The splash says `fsck: errors left uncorrected`.** Read `/run/kdos-fsck.log`, which is gone at the next boot.
Then unmount the filesystem it names and check it by hand.

**The splash says `ROOT FILESYSTEM HAS ERRORS - RUN e2fsck`.** Boot the live medium and run `sudo e2fsck -f` on the
root.

**A filesystem in `fstab` is not mounted after boot.** Run `sudo findmnt --verify`, which names the wrong line,
and `sudo mount -a`, which prints the error.

**`mount: unknown filesystem type`.** Its module did not load. `sudo modprobe f2fs`, or the type it named, says why.

## Known gaps

- [`lsblk` shows a filesystem's type, label and UUID to root only](../../kdos/06-reference/known-gaps.md#lsblk-shows-a-filesystems-type-label-and-uuid-to-root-only)
- [A disk Windows left in use opens read-only](../../kdos/06-reference/known-gaps.md#a-disk-windows-left-in-use-opens-read-only)
- [An NFSv3 mount needs `-o nolock`](../../kdos/06-reference/known-gaps.md#an-nfsv3-mount-needs--o-nolock)

## See also

- [Mount points that must be right](../../kdos/03-architecture/boot-and-init.md#mount-points-that-must-be-right)
- [Mounting an NFS export](file-sharing.md#mounting-an-nfs-export)
- [zram and swap](zram-and-swap.md), [LVM and RAID](lvm-and-raid.md) and [Disk health](disk-health.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 406.* Previous: [405. Live persistence](live-persistence.md) · [Contents](../README.md) · Next: [407. Storage and removable media](storage-and-removable-media.md)
