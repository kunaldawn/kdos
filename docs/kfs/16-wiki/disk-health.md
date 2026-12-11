# Disk health

This page is for anyone who wants to know whether a disk is healthy, be warned before one fails,
or rescue data from one that is failing.

A KDOS machine watches its disks with two background programs:

- [smartd]{.idx} asks every disk that answers [SMART]{.idx} how it is doing, and writes what it
  finds to the system log. SMART is the self-monitoring a drive does of its own health.
- `xfs_healer` watches each [XFS]{.idx} [filesystem]{.idx} mounted at boot. A filesystem is the
  structure that organises files on a disk, and XFS is one kind. Where the filesystem allows it,
  `xfs_healer` has the kernel repair damaged metadata while the filesystem stays mounted. Metadata
  is the filesystem's own bookkeeping, as opposed to the contents of your files.

The page first shows which ports provide the tools, and how the two watchers are started and
configured. It then walks through the tasks:

- reading a disk's health;
- running a self-test;
- checking an NVMe drive;
- routing smartd's warnings;
- setting a drive's power behaviour;
- copying data off a failing disk.

A watcher sometimes skips itself, or stops for good on some exits. The reason is explained in the
KDOS book's
[Services that skip themselves](../../kdos/02-user-guide/administration.md#services-that-skip-themselves).

## Installation

These ports provide the disk-health tools. A [port](../17-appendices/glossary.md#port) is one
piece of software as KDOS builds and packages it.

This page names drives by the interface that connects them to the machine. ATA is the interface of
most hard disks and of SATA solid-state drives. NVMe is the interface of solid-state drives that
connect over PCI Express. SCSI and SAS are interfaces found mostly in servers.

| Port | Provides |
|---|---|
| [smartmontools](#port-smartmontools) | [`smartctl`]{.idx}, which reads a disk's SMART data and starts its self-tests, and the `smartd` daemon (a program that runs in the background) |
| [nvme-cli](#port-nvme-cli) | `nvme`, for an NVMe drive's own logs and settings |
| [hdparm](#port-hdparm) | `hdparm`, which sets an ATA drive's power management and spindown |
| [xfsprogs](#port-xfsprogs) | `xfs_healer`, at `/usr/libexec/xfsprogs/xfs_healer` and started only by its boot script; `xfs_scrub` and [`xfs_property`]{.idx} |
| [ddrescue](#port-ddrescue) | [`ddrescue`]{.idx}, which copies a failing disk with retries and a resumable map file |
| [partclone](#port-partclone) | Images a healthy filesystem by copying only its used blocks |
| [f3](#port-f3) | `f3probe`, `f3write` and `f3read`, which find a stick that reports a false size |
| [libatasmart](#port-libatasmart) | The SMART library udisks2 reads for the native disk applications |

All of them are on the live medium and on an installed system, with three exceptions: ddrescue,
partclone and f3 are not on the installation image. To add one, run
`sudo kdos update install <port>` (see [Installing software](updating.md#installing-software)).

Two boot scripts start the watchers. Both are part of the base filesystem and both are enabled on
the image: `/etc/service.disabled/` holds no marker for either.

| Script | Service name | Starts | Skips or stops |
|---|---|---|---|
| `52_smartd` | `smartd` | `smartd -n` under the [supervisor]{.idx term="supervisor (ksvc)"}, the program that watches a daemon and starts it again if it stops | Stops for good, without a restart, when no disk answers SMART (exit 17), as in any [virtual machine]{.idx}, or when [`/etc/smartd.conf`]{.idx} cannot be parsed (2) or read (6) |
| `53_xfs_healer` | `xfs_healer` | One `xfs_healer` per XFS filesystem mounted when it runs, each named `xfs_healer-N` | Skips a filesystem whose kernel has no XFS health monitor or whose `autofsck` property is `none`, and prints `no XFS filesystem to watch` when none is left. A healer stops for good, without a restart, when its filesystem goes away (exit 0) or on an error (1) |

On the desktop, [plasma-disks](#port-plasma-disks) reads each disk's SMART health. It runs
`smartctl` behind a KAuth helper, because no session may open a raw block device. A raw block
device is the disk itself, such as `/dev/sda`, as opposed to the files stored on it. A KAuth helper
is a small program that KDE software asks to do one task as root on its behalf.

## Configuration

Three files and one filesystem property decide how the watchers behave. You need this section only
if you want to change what they do, or to understand why one of them stopped.

**`/etc/smartd.conf`** tells `smartd` which disks to watch. It is smartmontools' own file,
installed unchanged. Its one active line is `DEVICESCAN`, which means: watch every disk smartd can
find, with the default checks, every thirty minutes.

The port's configure line, from `ports/core/disk/smartmontools/build.sh`:

<!-- kfs:include ports/core/disk/smartmontools/build.sh lines=12-23 pin=b0c001196f6b -->

What the flags mean for you:

- `--with-nvme-devicescan` makes `DEVICESCAN` include NVMe drives.
- `--without-update-smart-drivedb` installs no `update-smart-drivedb`, so the drive database is
  the one built into this release of smartmontools.
- `--with-initscriptdir=no` and the `systemd` switches install none of upstream's service files.
  KDOS's own boot script starts the daemon.

**[`/etc/init.d/52_smartd.sh`]{.idx}** is the boot script that starts `smartd`. This is its start
step, from `fs/etc/init.d/52_smartd.sh`:

<!-- kfs:include fs/etc/init.d/52_smartd.sh lines=21-30 pin=e006444ce1da -->

`-n` keeps `smartd` in the foreground, where the supervisor needs it. The three `--final-exit`
codes are the exits a restart cannot fix, so the supervisor does not retry them.

**[`/etc/init.d/53_xfs_healer.sh`]{.idx}** is the boot script that starts the healers. This part
of it, from `fs/etc/init.d/53_xfs_healer.sh`, walks the mount table once at boot. The mount table
is the kernel's list of the filesystems in use, which the script reads from `/proc/self/mounts`:

<!-- kfs:include fs/etc/init.d/53_xfs_healer.sh lines=34-57 pin=f1f26584457b -->

**The `autofsck` property** of each XFS filesystem decides what its healer does. You read and set
it with `xfs_property`. The manual page `xfs_healer(8)` describes it.

| `autofsck` | `xfs_healer` |
|---|---|
| `repair` | Has the kernel repair damaged metadata online |
| `check`, `optimize` | Logs the damage |
| `none` | Exits; the boot script skips that filesystem |
| not set | Logs the damage when the filesystem has back-reference metadata, and exits when it has none |

## Usage

Every command that reads a disk needs root, because SMART is read from the raw block device. That
is why those commands start with `sudo` below. The desktop's tools are the exception: udisks2, the
system service that handles disks for the desktop, reads the disk on their behalf.

The examples use `/dev/sda`, `/dev/sdb` and `/dev/nvme0` as the disk, and `/srv/data` as a mounted
XFS filesystem. Put your own names in their place.

In a virtual machine the disks answer no SMART, and every command below reports that it cannot:

- `smartctl --scan` lists nothing;
- a virtio disk answers `Unable to detect device type`;
- an emulated USB stick answers `Unknown USB bridge`.

### Reading a disk's health

1. List the disks smartctl can reach:

   ```bash
   sudo smartctl --scan
   ```

2. Ask one for its verdict, and for everything it reports:

   ```bash
   sudo smartctl -H /dev/sda
   sudo smartctl -x /dev/sda
   ```

   `-H` prints `PASSED` or `FAILED!` for an ATA or NVMe drive, and `SMART Health Status: OK` for
   a SCSI or SAS one. `-x` prints the full report. In it, look at the reallocated, pending and
   uncorrectable sector counts, and at the error log. They show a drive in decline before the
   verdict changes.

You can also read a disk's health from the desktop:

- The disk-health applet in the tray, from [plasma-disks](#port-plasma-disks), warns when a
  drive's SMART reports a failure.
- System Settings → **Storage Device Health** lists every drive with its verdict.
- KDE Partition Manager's properties and GNOME Disks show the whole report.

### Running a self-test

A self-test is a check the drive runs on itself. You start it, and read the result later.

1. Start a short test; the drive runs it in the background:

   ```bash
   sudo smartctl -t short /dev/sda
   ```

   `smartctl` prints how long it will take. `-t long` reads the whole surface and takes hours.

2. When it is done, read the self-test log:

   ```bash
   sudo smartctl -l selftest /dev/sda
   ```

### Checking an NVMe drive

An NVMe drive keeps its own logs, and the `nvme` command reads them. The first command lists the
NVMe drives, the second prints a drive's health log and the third its error log:

```bash
sudo nvme list
sudo nvme smart-log /dev/nvme0
sudo nvme error-log /dev/nvme0
```

`smart-log` reports the drive's spare capacity, the percentage of its rated endurance used, its
temperature and its media errors. `sudo smartctl -x /dev/nvme0` reports the same through
smartmontools.

### Reading what smartd found

`smartd` logs through syslog, the system's logging service, under its own name. Its supervisor
keeps its output in `/run`. The first command below picks smartd's lines out of the system log,
and the second prints the output the supervisor kept:

```bash
sudo grep smartd /var/log/messages
sudo cat /run/kdos-svc.smartd.log
```

`smartd` logs each of these:

- a failing health check;
- a growing count of pending or uncorrectable sectors;
- a new entry in the drive's error log;
- a failed self-test.

The supervisor's own lines go to the system log as well, tagged `smartd:`. So the first grep also
shows when the daemon started and how it exited.

### Sending smartd's warnings somewhere else

The system log is the only route on the image. To add one, give the `DEVICESCAN` line in
`/etc/smartd.conf` a `-m` address and an `-M exec` program. smartd runs that program with the
warning in its environment, as `smartd.conf(5)` describes.

1. Edit the line with `sudoedit /etc/smartd.conf`, for example to
   `DEVICESCAN -m root -M exec /usr/local/sbin/disk-warning`, and write that program.
2. Check the file and the disks once, without leaving a daemon running:

   ```bash
   sudo smartd -q onecheck
   ```

   It prints how it read each line (`Drive: DEVICESCAN, implied '-a' Directive on line 18 of file
   /etc/smartd.conf` for the shipped one) and what it found. It exits with the code the daemon
   would: 17 when no disk answers SMART.

3. Restart the daemon:

   ```bash
   sudo service restart smartd
   ```

`-m` alone delivers nothing. smartd's own warning script, [`/etc/smartd_warning.sh`]{.idx}, sends
`-m` mail with the `mail` command, which the image does not carry. `-M exec` with a program of
your own is the route that works.

### Repairing XFS online

Whether a healer repairs a filesystem depends on that filesystem's `autofsck` property, described
under [Configuration](#configuration).

A filesystem made by this `mkfs.xfs` with its default reverse-mapping and parent-pointer metadata
already carries `autofsck=repair`; `sudo xfs_property /srv/data get autofsck` says so. For one
made elsewhere, or set otherwise:

1. Set the property on the mounted filesystem:

   ```bash
   sudo xfs_property /srv/data set autofsck=repair
   ```

2. Restart the healers so the boot script reads it again, then ask for their status:

   ```bash
   sudo service restart xfs_healer
   service status xfs_healer
   ```

   The restart prints `[KDOS] Starting xfs_healer for /srv/data...`. The status lists one
   healer per filesystem, `[ OK ] xfs_healer-17  (pid …)`; the number is the filesystem's line
   in `/proc/self/mounts`.

   The output goes to these places:

   - A restart prints its output to the terminal and leaves
     `/run/kdos-init.xfs_healer.log` holding what the boot printed.
   - Each healer's own output is in `/run/kdos-svc.xfs_healer-N.log`, root only, and in the
     system log tagged `xfs_healer-N`.

`sudo xfs_scrub /srv/data` checks the same filesystem on demand, and ends with what it found and
what it changed (`/srv/data: optimizations made: 3.`).

An XFS filesystem mounted after boot, by hand or by udisks2, has no healer until the service is
restarted.

### Setting a drive's power behaviour

`hdparm` sets an ATA drive's power management and its spindown. Spindown is a hard disk stopping
its platters after it has been idle for a set time. For an ATA drive, as root:

```bash
sudo hdparm -I /dev/sda          # what the drive supports
sudo hdparm -B 254 /dev/sda      # advanced power management: 128 to 254 never spin down, 1 to 127 may
sudo hdparm -S 120 /dev/sda      # spin down after 120 × 5 seconds idle
```

No boot script applies either setting; `hdparm(8)` describes each value.

### Copying data off a failing disk

Every read can make a failing disk worse, so read it as little as possible, and only once. Copy it
whole to an image on another disk with `ddrescue`, and keep the map file. The map file lets the
copy stop and resume. `ddrescue`'s manual is `info ddrescue`.

1. Copy everything that reads easily, skipping the hard areas:

   ```bash
   sudo ddrescue -n /dev/sdb /srv/rescue/disk.img /srv/rescue/disk.map
   ```

2. Go back over the bad areas, with direct access and three retries:

   ```bash
   sudo ddrescue -d -r3 /dev/sdb /srv/rescue/disk.img /srv/rescue/disk.map
   ```

   Each run ends `Finished`. The second reads the map first (`Initial status (read from
   mapfile)`) and goes over only what the first could not read.

3. Work on the image, never the disk, so that the failing disk is not read again. Check and mount
   the image file as a loop device, which lets the system treat a file as if it were a disk. For
   example, when the image holds a filesystem without a partition table, the command is
   `sudo mount -o loop,ro /srv/rescue/disk.img /mnt`.

For a healthy disk, `partclone` images an unmounted filesystem by its used blocks only; see
[Imaging a whole filesystem](backups.md#imaging-a-whole-filesystem).

## Tips

- A `PASSED` verdict says only that no attribute has crossed the maker's own threshold. A non-zero
  count of pending or reallocated sectors in `smartctl -x` is the earlier sign, and the one smartd
  logs.
- A disk behind a USB bridge may answer SMART only when told the bridge's type, for example
  `sudo smartctl -d sat -H /dev/sdb`. A bridge that passes no ATA commands answers even that with
  `Read Device Identity failed: scsi error unsupported scsi opcode`, and has no SMART to read.
- `smartd` in a virtual machine logs `In the system's table of devices NO devices found to scan`,
  then `Unable to monitor any SMART enabled devices. Exiting.`, and stops. That is expected, and
  `service status smartd` reports it as `[DOWN] smartd`.
- Test a new stick or card with `f3` before trusting data to it; see
  [Storage and removable media](storage-and-removable-media.md#checking-that-a-stick-is-genuine).

## Troubleshooting

**`service status smartd` says it is not running.** Read the boot's output and the supervisor's
log:

```bash
cat /run/kdos-init.smartd.log
sudo cat /run/kdos-svc.smartd.log
```

The exit code in the log says why it stopped:

- `[KDOS] (smartd) Exited with code 17, a final status: not restarting` means no disk answered
  SMART, which is the case in a virtual machine and for some USB bridges.
- Code 2 is a line in `/etc/smartd.conf` it cannot parse; `sudo smartd -q onecheck` names it.
- Code 6 is a file it cannot read.

**`smartctl` reports `Unable to detect device type` or `Unknown USB bridge`.** Give the type with
`-d`, as in [Tips](#tips); `smartctl --scan` lists what it detected.

**`service status xfs_healer` says `not watching any filesystem`.** No XFS filesystem was mounted at
boot, or each was skipped. `/run/kdos-init.xfs_healer.log`, and the output of a
`sudo service restart xfs_healer`, give the reason per mount point:

- `[SKIP] xfs_healer: /srv/data: no health monitor, or autofsck=none` is a kernel without the XFS
  health monitor or a property set to `none`.
- `[SKIP] xfs_healer: no XFS filesystem to watch` follows when nothing was left.

**smartd logs errors on a disk that seems fine.** Back up the disk first; see
[Backups](backups.md). Then run a long self-test as in
[Running a self-test](#running-a-self-test).

## Known gaps

- [`kdos doctor` cannot check hardware a machine does not have](../../kdos/06-reference/known-gaps.md#kdos-doctor-cannot-check-hardware-a-machine-does-not-have):
  neither can smartd, which in a virtual machine stops at boot
- [The native applications have been opened, not used](../../kdos/06-reference/known-gaps.md#the-native-applications-have-been-opened-not-used),
  among them GNOME Disks, the one that draws udisks2's SMART data

## See also

- [Services that skip themselves](../../kdos/02-user-guide/administration.md#services-that-skip-themselves): final exits and the supervisor
- [Services](../../kdos/02-user-guide/administration.md#services): `52_smartd` and `53_xfs_healer` among the boot scripts
- [Supervision and logging](../../kdos/04-programs/daemons.md#supervision-and-logging): the `/run/kdos-svc.*.log` files
- [Logs](../../kdos/02-user-guide/administration.md#logs): where the system log is kept
- [Filesystems and fstab](filesystems-and-fstab.md), [LVM and RAID](lvm-and-raid.md), [Storage and removable media](storage-and-removable-media.md), [Backups](backups.md), [Services](services.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 405.* Previous: [404. LVM and RAID](lvm-and-raid.md) · [Contents](../README.md) · Next: [406. Backups](backups.md)
