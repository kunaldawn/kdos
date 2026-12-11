# Storage and removable media

This page is for when you plug something in: a USB stick, an SD card, an external disk, an optical
disc or a phone. It covers these tasks:

- mounting and ejecting a device, from the desktop and from a terminal
- unlocking an encrypted stick
- formatting and partitioning a stick
- writing a disk image to a stick
- checking that a stick holds as much as it claims
- reaching the files on a phone

A filesystem is the structure in which a device stores its files and directories. Mounting
attaches a device's filesystem to a directory so that you can open its files.

On KDOS, USB sticks, SD cards, external disks and optical discs are mounted by [udisks2]{.idx}.
It is the storage service on the system bus, the channel that programs use to send requests to
system services. Dolphin, the Device Notifier in the system tray, the file dialogs, KDE Partition
Manager and GNOME Disks all ask udisks2 to do the work. A second service, polkit, decides what
each request may do: it answers whether the person asking is allowed, and whether a password is
needed first.

The page also shows which ports provide each of these routes, and the KDOS rule that changes what
an administrator may do without a password.

## Installation

Each row names the [ports](../17-appendices/glossary.md#port) behind one part of storage handling,
and what they give you. A port is one piece of software as the KDOS source tree describes it.

| Port | Provides |
|---|---|
| [udisks2](#port-udisks2), with [libblockdev](#port-libblockdev) | The daemon `udisksd`, at `/usr/lib/udisks2/udisksd`, and its command-line client `udisksctl`. It has no service script; the system bus starts it on the first request |
| [plasma-workspace](#port-plasma-workspace) | The Device Notifier in the system tray, which offers each new device and unmounts and ejects it |
| [plasma-desktop](#port-plasma-desktop) | The device automounter, and System Settings → **Disks & Cameras** → **Device Auto-Mount** |
| [dolphin](#port-dolphin) | The file manager, whose Places panel lists every device |
| [partitionmanager](#port-partitionmanager), [gnome-disk-utility](#port-gnome-disk-utility) | Partitioning, formatting and SMART, through udisks2 or as root |
| [isoimagewriter](#port-isoimagewriter), [caligula](#port-caligula) | Writing a disk image to a stick, from a window and from a terminal |
| [f3](#port-f3) | Testing whether a stick holds as much as it reports |
| [kio-extras](#port-kio-extras), [kdeconnect](#port-kdeconnect), [android-file-transfer](#port-android-file-transfer) | A phone over MTP in Dolphin, over KDE Connect, and a window of its own |
| [kdos-tools](#port-kdos-tools) | `kdos clone`, which copies the KDOS medium itself onto another stick |

A daemon is a program that runs in the background and waits for requests. SMART is the health
record a disk keeps about itself.

Four of these ports are not in the base the ISO carries: gnome-disk-utility, caligula, f3 and
android-file-transfer. Add one with `sudo kdos update install <port>`; see
[Installing software](updating.md#installing-software). Every other port in the table is in the
base, the live medium included.

## Configuration

### Who may do what

Two sets of rules decide whether a storage request needs a password.

The first is udisks2's own policy. It lets the person in the active session at the machine mount,
unlock, unmount, eject and power off a removable drive with no password. It asks for an
administrator's password for an internal disk, for another user's mount and for a raw device. A
raw device is the whole device read or written directly, beneath any filesystem on it.

The second is KDOS's rule `/etc/polkit-1/rules.d/50-kdos.rules`, which comes from `fs/` in the
source tree. It grants a member of the `wheel` group, the administrators' group, at the machine
those three as well, without a password:

<!-- kfs:include fs/etc/polkit-1/rules.d/50-kdos.rules lines=103-125 pin=abfdaaae8881 -->

For everyone else, and for a member of `wheel` logged in over SSH (a login from another machine),
udisks2's own policy applies.
Where that policy asks for a password, Plasma's authentication agent shows the prompt. The whole
rule file is explained in
[What 50-kdos.rules changes](../../kdos/03-architecture/security-model.md#what-50-kdosrules-changes).

### Where a device is mounted

udisks2 mounts a device at `/run/media/<user>/<label>`. A device that has no label is mounted
under its UUID, the unique identifier stored in its filesystem.

The mount carries the options `nosuid,nodev`. With `nosuid`, the system ignores the setuid bit, a
file permission that lets a program run with its owner's rights. With `nodev`, it ignores device
files found on the device. A device file is a special file that stands for a piece of hardware.

Who owns the files depends on the filesystem:

- FAT, exFAT and NTFS have no ownership of their own, so every file belongs to the user who
  mounted the device.
- ext4 and btrfs keep the ownership stored on them.

### Mounting automatically

You can choose when a device is mounted: when it is plugged in, at login, or only when you open
it. Set this in System Settings → **Disks & Cameras** → **Device Auto-Mount**, per device or for
all devices. The settings are your own, in `~/.config/kded_device_automounterrc`.

## Usage

The disk the system runs from is never offered for unmounting or formatting: udisks2 marks it a
system device.

The examples below use device names such as `/dev/sdb` for a whole drive and `/dev/sdb1` for a
partition on it. Use the names your own machine reports.

### Mounting a stick from the desktop

1. Plug it in. The Device Notifier in the tray opens with the device and its actions: **Open
   with File Manager**, and any other the device's content offers.
2. Or open Dolphin and click the device in the Places panel, which mounts it.
3. To unmount, click the eject arrow beside it in the Device Notifier or in Dolphin's Places
   panel.

### Mounting from a terminal

`udisksctl` is udisks2's command-line client. It makes the same requests as the desktop does, so
the same password rules apply. The comments say what each command does or prints:

```bash
udisksctl status                         # the drives udisks2 sees
lsblk -f                                 # the block devices and their filesystems
udisksctl mount -b /dev/sdb1             # prints where it mounted
udisksctl unmount -b /dev/sdb1
udisksctl power-off -b /dev/sdb          # the whole drive, after every partition is unmounted
```

A block device is a storage device the kernel presents as numbered blocks of data, such as a
disk or one of its partitions.

### Ejecting

Click the eject arrow in the Device Notifier or in Dolphin. It unmounts every partition of the
drive and then powers the drive down. On an optical drive it opens the tray instead.

A drive that something still holds is refused, and the message gives the reason. An open file
holds a drive, and so does an unlocked mapping (see the next section).

### Unlocking an encrypted stick

[LUKS]{.idx} is the Linux format for an encrypted disk or partition. The encrypted area is called
a container, and it opens with a passphrase.

1. Plug it in, or click it in Dolphin's Places panel. A LUKS device asks for its
   passphrase in a dialog.
2. Type it. udisks2 opens the container and mounts the filesystem inside.
3. Ejecting unmounts it and closes the container again.

From a terminal, unlocking gives you a mapping: a second device, such as `/dev/dm-0`, through
which the unlocked contents are read and written. You mount the mapping, not the encrypted
partition:

```bash
udisksctl unlock -b /dev/sdb2            # asks for the passphrase, prints the mapping
udisksctl mount -b /dev/dm-0
udisksctl lock -b /dev/sdb2              # after unmounting
```

The machine's own encrypted root is a different matter; see [Encrypted root](encrypted-root.md).

### Formatting a stick

Formatting writes a new, empty filesystem onto a partition or a whole device.

1. Open **KDE Partition Manager** (or **Disks**, GNOME's), select the stick, and format a
   partition or the whole device with the filesystem you want. It asks for an administrator's
   password before it writes.
2. Or from a terminal as root, the administrator account, on the unmounted partition. `sudo` runs
   each command as root:

   ```bash
   sudo mkfs.vfat -F 32 -n STICK /dev/sdb1      # FAT32, for any machine
   sudo mkfs.exfat -L stick /dev/sdb1           # exFAT, for files over 4 GiB
   ```

Dolphin's context menu on a device offers **Format** as well, through Partition Manager.

### Partitioning a stick

Partitioning divides a disk into separate areas, recorded in its partition table.

KDE Partition Manager shows every disk, its partition table and its free space. It collects your
changes in a queue and applies them when you press **Apply**.

From a terminal, [`cfdisk`]{.idx} does the same. Run it as root on the whole disk:
`sudo cfdisk /dev/sdb`. It asks before it writes.

### Writing a disk image to a stick

A disk image is a file that holds the complete contents of a disk, such as an `.iso` download.
Every way of writing one replaces the whole disk, partition table and all. Choose one:

- **ISO Image Writer**: pick the image and the stick, press **Create**, and confirm the stick it
  names by its `/dev` node and size. Some things to know about it:
    - It lists removable and USB disks.
    - It does not list the stick a live session is running from, when the image was written to
      that stick. A live session is KDOS started from the installation medium.
    - A Ventoy stick is listed, because the session holds its `/dev/mapper/ventoy` mapping rather
      than the disk. Opening it fails because it is in use. Ventoy is a tool that starts a
      machine from image files copied onto a stick.
    - It opens the disk through udisks2. polkit allows that for a `wheel` member and asks anyone
      else for an administrator's password.
    - It does not read back what it wrote.
- **[`caligula`]{.idx}**, in a terminal. It lists only removable disks unless given
  `--show-all-disks`. It offers to become root through `sudo` when it cannot open the disk. It
  verifies what it wrote:

  ```bash
  caligula burn image.iso
  ```

- **`kdos clone`**, to copy the KDOS medium the machine booted from; see
  [`kdos clone`](../../kdos/04-programs/kdos-command.md#kdos-clone).

### Checking that a stick is genuine

A counterfeit stick reports more space than it has and silently overwrites earlier data. Two ways
to test one:

1. Without losing what is on it, fill its free space and read it back, on the mounted stick:

   ```bash
   f3write /run/media/$USER/<label>
   f3read  /run/media/$USER/<label>
   ```

2. Faster, and destroying everything on it, as root on the unmounted whole disk:

   ```bash
   sudo f3probe --destructive --time-ops /dev/sdb
   ```

What to expect from each:

- `f3write` writes at the stick's own sequential speed until the filesystem is full. On a slow
  stick the first way therefore takes as long as filling it does.
- `f3read` then reports how much came back `Corrupted`, `Slightly changed` or `Overwritten`.
- `f3probe` ends with the probe time and the time each operation took.

`kdos clone` runs `f3probe` itself before it writes, when f3 is installed.

### A phone

A phone that shares its files over MTP (Media Transfer Protocol, a way of transferring files
with a device over USB) is not a block device, so udisks2 does not list it. There are three ways
to reach it:

- **Dolphin.** Plugged in and unlocked, the phone appears in Dolphin's Places panel and the Device
  Notifier through kio-extras' `mtp:/`.
- **KDE Connect.** It reaches the phone over the network instead, once paired.
- **A terminal.** Mount the phone's storage as a directory, which must exist first, and take it
  away again when done:

```bash
mkdir -p ~/Phone
aft-mtp-mount ~/Phone
fusermount3 -u ~/Phone
```

The first command makes the directory, the second mounts the phone there, and the third unmounts
it.

## Tips

- Give a backup disk a label. The mount point is named after it, so `/run/media/<user>/<label>` is
  the same path every time it is plugged in.
- `udisksctl info -b /dev/sdb1` shows everything udisks2 knows about a device, its mount points
  and whether it counts as a system device.
- Check a removable filesystem from a terminal, unmounted, as on
  [Filesystems and fstab](filesystems-and-fstab.md#checking-a-filesystem-by-hand).
- SMART health for a disk is in KDE Partition Manager's properties, in Disks, and from the tray
  through plasma-disks; see [Disk health](disk-health.md).

## Troubleshooting

**A plugged-in stick is not listed.** Check what the kernel sees with `lsblk -f` and `dmesg | tail`.
`dmesg` prints the kernel's messages, and `tail` keeps the last few. A stick with no filesystem
udisks2 recognises is listed by Partition Manager but not offered for mounting. A device named in
`/etc/fstab`, the file that lists filesystems and where to mount them, follows that line instead.

**`Not authorized to perform operation`.** polkit refused the request. Either it came from
outside the active session at the machine (an SSH login, a session switched away from), or the
password prompt was cancelled. `udisksctl` from Konsole, the terminal program, in the session asks
through Plasma's agent.

**`Error mounting … unknown filesystem type`.** The driver for that filesystem is a kernel module,
a part of the kernel loaded when it is needed, and it is not loaded or not installed.
`sudo modprobe ntfs3` (or the type named) says which.
`modprobe` loads a module into the running kernel, which is why it needs `sudo`.

**A program on a stick will not run: `Permission denied`.** udisks2 mounts removable media
`nosuid,nodev` and lets a program run only where the filesystem keeps an execute bit, the
permission that marks a file as a program. On FAT, exFAT and NTFS none is kept. Run a script
through its interpreter, the program that reads and runs it, instead:
`sh /run/media/$USER/<label>/script.sh`.

**More detail is needed.** udisks2 logs to the system log: `sudo grep udisksd /var/log/messages`.
The command prints the lines of the log that mention `udisksd`.

## Known gaps

- [Burning a disc and writing an image are unproved on hardware](../../kdos/06-reference/known-gaps.md#burning-a-disc-and-writing-an-image-are-unproved-on-hardware)
- [A USB modem that first appears as a storage device is not switched into a modem](../../kdos/06-reference/known-gaps.md#a-usb-modem-that-first-appears-as-a-storage-device-is-not-switched-into-a-modem)

## See also

- [Storage](../../kdos/02-user-guide/administration.md#storage): removable media in the user guide
- [Encrypted root](encrypted-root.md), [Filesystems and fstab](filesystems-and-fstab.md),
  [Disk health](disk-health.md), [Backups](backups.md), [sudo, PAM and polkit](sudo-pam-polkit.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 402.* Previous: [401. Filesystems and fstab](filesystems-and-fstab.md) · [Contents](../README.md) · Next: [403. Encrypted root](encrypted-root.md)
