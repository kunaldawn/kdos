# Disk health

This page shows how to read a disk's health, be warned before it fails, and copy the data off one that is
failing. Two services watch the disks from boot: [smartd]{.idx} reads each drive's own health record,
[SMART]{.idx}, and `xfs_healer` repairs damaged [XFS]{.idx} metadata while the filesystem is mounted.

## Installation

| Port | Provides |
|---|---|
| [smartmontools](#port-smartmontools) | [`smartctl`]{.idx} and `smartd` |
| [nvme-cli](#port-nvme-cli) | `nvme`, for an NVMe drive's own logs |
| [hdparm](#port-hdparm) | `hdparm`, for an ATA drive's power settings |
| [xfsprogs](#port-xfsprogs) | `xfs_healer`, `xfs_scrub` and [`xfs_property`]{.idx} |
| [plasma-disks](#port-plasma-disks) | The disk-health warning in the tray, and **Storage Device Health** in System Settings |
| [ddrescue](#port-ddrescue) | [`ddrescue`]{.idx}, which copies a failing disk |
| [partclone](#port-partclone) | An image of a healthy filesystem's used blocks |
| [f3](#port-f3) | A test for sticks that report a false size |

The last three are not on the base image. Add them with `sudo kdos update install <port>`.

Both services are enabled. `smartd` stops for good when no disk answers SMART, as in a virtual machine.
`xfs_healer` skips itself when no XFS filesystem is mounted.

## Configuration

**[`/etc/smartd.conf`]{.idx}** has one active line, `DEVICESCAN`: check every disk, NVMe drives included, every
thirty minutes.

**The `autofsck` property** of each XFS filesystem decides what its healer does. `mkfs.xfs` sets `repair`.

| `autofsck` | `xfs_healer` |
|---|---|
| `repair` | Repairs damaged metadata |
| `check`, `optimize` | Only logs the damage |
| `none` | Does not watch the filesystem |
| not set | Logs the damage, if the filesystem has back-reference metadata |

## Usage

The examples use `/dev/sda`, `/dev/nvme0` and an XFS filesystem mounted at `/data`.

### Reading a disk's health

On the desktop, open System Settings → **Storage Device Health**. From a terminal:

```bash
sudo smartctl --scan              # the disks it can reach
sudo smartctl -H /dev/sda         # the verdict
sudo smartctl -x /dev/sda         # the full report
```

`PASSED` says only that no value has crossed the maker's limit. Look at the reallocated, pending and
uncorrectable sector counts in the full report: a number above zero is an earlier sign of trouble.

### Running a self-test

The drive tests itself in the background. A short test takes minutes, and `-t long` reads the whole surface
and takes hours:

```bash
sudo smartctl -t short /dev/sda
sudo smartctl -l selftest /dev/sda        # the result, when it is done
```

### Checking an NVMe drive

```bash
sudo nvme list
sudo nvme smart-log /dev/nvme0            # spare capacity, wear, temperature, errors
sudo nvme error-log /dev/nvme0
```

### Reading what smartd found

```bash
sudo grep smartd /var/log/messages
```

It logs a failing verdict, a growing count of pending or uncorrectable sectors, a new entry in the drive's
error log, and a failed self-test.

### Sending smartd's warnings somewhere else

smartd can run a program of yours with each warning. `-m` alone sends nothing, because the image has no `mail`
command.

1. Write the program, for example `/usr/local/sbin/disk-warning`. `smartd.conf(5)` lists the variables it gets.
2. Change the line with `sudoedit /etc/smartd.conf`:

   ```text
   DEVICESCAN -m root -M exec /usr/local/sbin/disk-warning
   ```

3. Check the file, then restart the daemon:

   ```bash
   sudo smartd -q onecheck
   sudo service restart smartd
   ```

### Repairing XFS online

```bash
sudo xfs_property /data get autofsck
sudo xfs_property /data set autofsck=repair
sudo service restart xfs_healer
service status xfs_healer                 # one healer for each filesystem
```

Restart the service too after you mount an XFS filesystem by hand or plug one in: only those mounted at boot are
watched. `sudo xfs_scrub /data` checks one at once.

### Setting a drive's power behaviour

For an ATA drive:

```bash
sudo hdparm -I /dev/sda          # what the drive supports
sudo hdparm -B 254 /dev/sda      # power management: 128 to 254 never spin down, 1 to 127 may
sudo hdparm -S 120 /dev/sda      # spin down after 120 × 5 seconds idle
```

Nothing applies these again at the next boot.

### Copying data off a failing disk

Every read can make a failing disk worse. Copy it once, whole, to an image on another disk, and do not mount it.
The map file lets you stop and go on later:

```bash
sudo mkdir -p /srv/rescue
sudo ddrescue -n /dev/sdb /srv/rescue/disk.img /srv/rescue/disk.map       # what reads easily
sudo ddrescue -d -r3 /dev/sdb /srv/rescue/disk.img /srv/rescue/disk.map   # then the bad areas
```

Then work on the image. If it holds one filesystem and no partition table:

```bash
sudo mkdir -p /mnt/image
sudo mount -o loop,ro /srv/rescue/disk.img /mnt/image
```

For a healthy disk, see [Imaging a whole filesystem](backups.md#imaging-a-whole-filesystem).

## Tips

- A disk behind a USB bridge may need its type named, as in `sudo smartctl -d sat -H /dev/sdb`. Some bridges pass
  no SMART at all.
- Test a new stick before you trust it; see
  [Checking that a stick is genuine](storage-and-removable-media.md#checking-that-a-stick-is-genuine).

## Troubleshooting

**`service status smartd` says it is not running.** `sudo cat /run/kdos-svc.smartd.log` gives its exit code:

| Code | Cause |
|---|---|
| 17 | No disk answers SMART, which is normal in a virtual machine |
| 2 | A line of `/etc/smartd.conf` is wrong. `sudo smartd -q onecheck` names it |
| 6 | A file cannot be read |

**`smartctl` says `Unable to detect device type` or `Unknown USB bridge`.** Give the type with `-d`, as in
[Tips](#tips). A virtual machine's disk has no SMART.

**`service status xfs_healer` says `not watching any filesystem`.** No XFS filesystem was mounted at boot, or its
`autofsck` is `none`. `/run/kdos-init.xfs_healer.log` gives the reason for each one.

**smartd logs errors on a disk that seems fine.** [Back it up](backups.md) first. Then run a long self-test.

## Known gaps

- [`kdos doctor` cannot check hardware a machine does not have](../../kdos/06-reference/known-gaps.md#kdos-doctor-cannot-check-hardware-a-machine-does-not-have)
- [The native applications have been opened, not used](../../kdos/06-reference/known-gaps.md#the-native-applications-have-been-opened-not-used)

## See also

- [Services that skip themselves](../../kdos/02-user-guide/administration.md#services-that-skip-themselves)
- [Filesystems and fstab](filesystems-and-fstab.md) and [LVM and RAID](lvm-and-raid.md)
- [Logs](logs.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 410.* Previous: [409. LVM and RAID](lvm-and-raid.md) · [Contents](../README.md) · Next: [411. Backups](backups.md)
