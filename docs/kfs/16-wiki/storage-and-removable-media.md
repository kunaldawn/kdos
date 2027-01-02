# Storage and removable media

Plug in a stick, a card, an external disk or a phone, and it appears in Dolphin and in the Device Notifier in the
tray. This page shows how to mount and eject it, unlock an encrypted one, format it, write an image to it and test
that it is genuine. A disk that stays in the machine belongs in
[`/etc/fstab`](filesystems-and-fstab.md#adding-a-disk-to-fstab).

## Installation

Every desktop tool and the command `udisksctl` ask one service, [udisks2](#port-udisks2), which starts on the first
request.

| Port | Provides |
|---|---|
| [dolphin](#port-dolphin), [plasma-workspace](#port-plasma-workspace) | The Places panel and the Device Notifier |
| [partitionmanager](#port-partitionmanager) | Partitioning and formatting |
| [isoimagewriter](#port-isoimagewriter) | Writing a disk image |
| [kio-extras](#port-kio-extras), [kdeconnect](#port-kdeconnect) | A phone, by cable or over the network |
| [gnome-disk-utility](#port-gnome-disk-utility) | GNOME Disks |
| [caligula](#port-caligula) | Writing a disk image from a terminal |
| [f3](#port-f3) | Testing a stick's real size |
| [android-file-transfer](#port-android-file-transfer) | A phone in a window or a directory of its own |

The last four are not on the base image. Add one with `sudo kdos update install <port>`.

## Configuration

### Who may do what

At the machine, anyone may mount, unlock and eject a removable drive without a password. A member of `wheel` may also
mount an internal disk, unmount what someone else mounted, and open a whole disk for writing. Everyone else,
and a `wheel` member who came in over SSH, needs an administrator's password for those. The rules are in
[What 50-kdos.rules changes](../../kdos/03-architecture/security-model.md#what-50-kdosrules-changes).

### Where a device is mounted

A device is mounted at `/run/media/<user>/<label>`, or under its UUID if it has no label, with the options
`nosuid,nodev`. On FAT, exFAT and NTFS every file belongs to whoever mounted it. ext4 and btrfs keep the owners they
have stored.

A device named in `/etc/fstab` uses that line instead. The options for NTFS are in
`/etc/udisks2/mount_options.conf`.

### Mounting automatically

Choose in System Settings → **Disks & Cameras** → **Device Auto-Mount** whether a device is mounted when you plug it
in, at login, or only when you open it.

## Usage

### Mounting a stick from the desktop

Click the device in the Device Notifier or in Dolphin's Places panel.

### Mounting from a terminal

```bash
udisksctl status                         # the drives
udisksctl mount -b /dev/sdb1             # prints where it mounted
udisksctl unmount -b /dev/sdb1
udisksctl power-off -b /dev/sdb          # the whole drive, once nothing on it is mounted
```

### Ejecting

Click the eject arrow in the Device Notifier or in Dolphin before you pull the drive out. A drive still in use is
refused, and the message says why.

### Unlocking an encrypted stick

Click the [LUKS]{.idx} device in Dolphin and type its passphrase. Ejecting locks it again. From a terminal:

```bash
udisksctl unlock -b /dev/sdb2            # asks for the passphrase, prints the unlocked device
udisksctl mount -b /dev/dm-0
udisksctl unmount -b /dev/dm-0
udisksctl lock -b /dev/sdb2
```

### Formatting a stick

**Formatting erases everything on it.** Open **KDE Partition Manager**, choose the stick and a filesystem, and press
**Apply**. From a terminal, unmount it first:

```bash
sudo mkfs.vfat -F 32 -n STICK /dev/sdb1      # FAT32, for any machine, files up to 4 GiB
sudo mkfs.exfat -L stick /dev/sdb1           # exFAT, for larger files
```

### Partitioning a stick

KDE Partition Manager makes your changes when you press **Apply**. In a terminal, use
[`cfdisk`]{.idx} on the whole disk: `sudo cfdisk /dev/sdb`.

### Writing a disk image to a stick

**This replaces everything on the stick, its partitions included.**

- **ISO Image Writer**: choose the image and the stick, press **Create**, and check the name and size of the disk it
  asks you to confirm. It does not check what it wrote.
- **[`caligula`]{.idx}**, in a terminal, checks what it wrote:

  ```bash
  caligula burn image.iso
  ```

- **`kdos clone`** copies the KDOS medium you started from. See
  [`kdos clone`](../../kdos/04-programs/kdos-command.md#kdos-clone).

### Checking that a stick is genuine

A counterfeit stick reports more space than it has and overwrites your files without a word. To test one
without losing its files, fill the free space and read it back, which takes long:

```bash
f3write /run/media/$USER/<label>
f3read  /run/media/$USER/<label>
```

`f3read` reports what came back `Corrupted` or `Overwritten`. A faster test, which **destroys everything on the
unmounted stick**:

```bash
sudo f3probe --destructive --time-ops /dev/sdb
```

### A phone

Unlock the phone, allow file transfer on it, and open it in Dolphin's Places panel. KDE Connect reaches a paired phone
over the network. With android-file-transfer you can mount it as a directory:

```bash
mkdir -p ~/Phone
aft-mtp-mount ~/Phone
fusermount3 -u ~/Phone
```

## Tips

- Give a backup disk a label, so that it is always mounted at the same path.

## Troubleshooting

**A stick is not listed.** See whether the kernel found it, with `sudo lsblk -f` and `sudo dmesg | tail`. A stick with
no filesystem appears in Partition Manager only.

**`Not authorized to perform operation`.** The request came from outside the session at the machine, over SSH for
example, or the password prompt was cancelled.

**A Windows disk is read-only.** Windows left it in use. See
[Checking a filesystem by hand](filesystems-and-fstab.md#checking-a-filesystem-by-hand).

**`unknown filesystem type`.** Its module did not load. `sudo modprobe ntfs`, or the type it named, says why.

**A program on a stick says `Permission denied`.** FAT, exFAT and NTFS keep no execute permission. Run a script with
`sh <script>`, or copy the program to your home.

For more detail, run `sudo grep udisksd /var/log/messages`.

## Known gaps

- [Burning a disc and writing an image are unproved on hardware](../../kdos/06-reference/known-gaps.md#burning-a-disc-and-writing-an-image-are-unproved-on-hardware)

## See also

- [Storage](../../kdos/02-user-guide/administration.md#storage) in the user guide
- [Filesystems and fstab](filesystems-and-fstab.md), [Disk health](disk-health.md) and [Backups](backups.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 407.* Previous: [406. Filesystems and fstab](filesystems-and-fstab.md) · [Contents](../README.md) · Next: [408. Encrypted root](encrypted-root.md)
