# Encrypted root

This page is for anyone who encrypted, or wants to encrypt, the disk of an installed KDOS machine.

An installed KDOS machine can keep its root filesystem, the one mounted at `/` that holds the
system, inside a [LUKS]{.idx} [container]{.idx term="LUKS container"}. LUKS (Linux Unified Key
Setup) is the standard Linux disk encryption format. Without the passphrase, nothing in the
container can be read.

You open the container at every boot by typing the passphrase:

- at the boot splash, on the usual boot entry;
- at a prompt on the screen, on the verbose and single-user boot entries, which show no splash.

This page covers three things:

- which pieces of the system do the encryption;
- the files that carry the container's identity from the [installer]{.idx} to the boot;
- the tasks that come after an install: unlocking, adding and changing passphrases, keeping a
  copy of the header, and opening the root by hand from the live medium.

The [initramfs]{.idx} is the small archive the kernel unpacks into memory and runs first, to get
the real system mounted (see the [glossary](../../kdos/06-reference/glossary.md#initramfs)). How it
finds, unlocks and mounts the root, and why the prompt is drawn the way it is, is in the KDOS
book's
[Unlocking an encrypted root](../../kdos/03-architecture/boot-and-init.md#unlocking-an-encrypted-root);
this page does not repeat it.

## Installation

An encrypted root needs nothing installed by hand. This section names the pieces that do the work.

The [cryptsetup](#port-cryptsetup) port provides the [`cryptsetup`]{.idx} command and the
`libcryptsetup` library. Both work through the kernel's device mapper, the part of the kernel that
presents one disk-like device on top of another. The port is on the live medium as well as on an
installed system, because three programs use it:

- **The installer.** [kdos-installer](#port-kdos-installer) (built first in
  [130_kinstall](../03-bootstrap/130-kinstall.md)) and its graphical front end
  [kdos-installer-gui](#port-kdos-installer-gui) share one backend. That backend creates the
  container and opens it while it installs.
- **The initramfs.** It carries its own copy of `cryptsetup` and its libraries, put there by
  `script/phases/70_image/090_initramfs.sh`; see [The initramfs](../15-image/090-initramfs.md). An
  image built without it prints `Note: cryptsetup not installed — the initramfs cannot unlock a LUKS
  root` during that step.
- **[udisks2](#port-udisks2).** It unlocks an encrypted removable disk for the desktop, through
  libblockdev's crypto plugin, when Dolphin or the Device Notifier asks it to. That task is on
  [Storage and removable media](storage-and-removable-media.md).

The kernel side is the `dm-crypt` and `dm-mod` modules of the [linux](#port-linux) port, which the
initramfs carries and loads.

No service script is involved. The initramfs unlocks the root before `/sbin/init` runs, and
nothing after [`switch_root`]{.idx}, the step that hands the boot over to the real root, touches
the container again. There is no `/etc/crypttab` and nothing reads one. The live medium has no
[encrypted root]{.idx} and never shows the prompt.

Two other ports encrypt at a different level:

- [gocryptfs](#port-gocryptfs) encrypts a directory file by file, in user space through FUSE.
- [tpm2-tss](#port-tpm2-tss) is installed, and [tpm2-tools](#port-tpm2-tools) is not in the base
  (`sudo kdos update install tpm2-tools`; see
  [Installing software](updating.md#installing-software)).

Nothing in the boot path uses either of the two TPM ports; see [Known gaps](#known-gaps).

## Configuration

Nothing is configured by hand. The installer writes the container's identity into two places on
the EFI system [partition]{.idx}, and the initramfs reads both. The EFI system partition, or
[ESP](../../kdos/06-reference/glossary.md#esp), is the partition the machine's firmware loads its
boot program from. This section shows each place, then the code that uses them.

**The kernel command line**, in the boot entries of `/boot/efi/limine.conf`. The kernel command
line is the list of options the bootloader passes to the kernel. The installer adds a
`cryptdevice=` option that names the container, beside the `root=` option that names the
filesystem inside it. The code is in `src/system/kinstall-core/install.c`:

<!-- kfs:include src/system/kinstall-core/install.c lines=4647-4665 pin=e0a09f9a5198 -->

A UUID is a unique identifier stored on a partition or filesystem. The two UUIDs here are
different:

- `cryptdevice=UUID=<container>:kdosroot` is the LUKS container on the partition.
- `root=UUID=<filesystem>` is the filesystem that appears only once the container is open as
  `/dev/mapper/kdosroot`.

The shape of the whole entry is in
[What the bootloader step writes](../../kdos/04-programs/kinstall.md#what-the-bootloader-step-writes),
and how to change a kernel option is on
[Boot menu and kernel parameters](boot-menu-and-kernel-parameters.md).

**The boot state**, `/boot/efi/EFI/kdos/bootstate`, records the container again as `crypt_a`, beside
slot A's filesystem. The code is in the same file:

<!-- kfs:include src/system/kinstall-core/install.c lines=4985-4998 pin=b1dc957c4373 -->

A [root slot](../../kdos/06-reference/glossary.md#root-slot) is one of the two root filesystems, A
and B, on an installed disk. On the A/B layout both root slots are volumes of one LVM group inside
the one container. So `crypt_b` names the same container as `crypt_a`, and one passphrase opens
either slot.

The initramfs asks `kdos-bootctl crypt` for the container of the slot it chose. It uses
`cryptdevice=` only when the slot records none; see
[A slot knows its own container](../../kdos/03-architecture/boot-and-init.md#a-slot-knows-its-own-container).

**The unlock in the initramfs.** The generated init runs the block below when a container has been
named, by the chosen slot's `crypt_` entry or by `cryptdevice=`. The block comes from
`script/phases/70_image/090_initramfs.sh` (the `\$` is the escape of the heredoc the init is
written from):

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1076-1096 pin=758c5dbefd1e -->

`unlock_root`, the function it calls, is walked through on
[The initramfs init](../15-image/091-initramfs-init.md#the-unlock-function).

**`/etc/fstab`**, the table of filesystems to mount, names the root by the UUID of the filesystem
inside the container, never by the container; see
[Filesystems and fstab](filesystems-and-fstab.md).

## Usage

### Encrypting the root at install

You choose encryption while installing. Three things to know before you start:

- Encrypting a partition erases what is on it.
- The installer does not encrypt an existing installation in place.
- There is no recovery key. Choose the passphrase with care, because without it nothing KDOS
  keeps on the disk can be read again.

In the graphical installer:

1. Start the installer from the live medium and choose the disk and plan on the **Disk** page.
2. On the **Encryption** page, tick **Encrypt the system disk**.
3. Type the passphrase in both fields. They must match, and the passphrase cannot start or end
   with a space. With encryption on, the **Account** page offers to log in straight after the
   disk passphrase, without the login screen.
4. Check the **Summary** page, whose **Encryption** line reads
   *LUKS2, a passphrase at every start*, and install.

On the reuse plan the root partition you chose is encrypted, which erases it. The other partitions
are not touched.

In the text installer:

1. Start the installer from the live medium and go to the **Layout** page.
2. Choose the erase plan, or the beside plan, and tick `Encrypt the root filesystem (LUKS2)`. The
   text installer offers the box on those two plans only.
3. Type the passphrase in both fields. They must match.
4. Optionally tick `Two system slots for safe updates (LVM)` as well. The volume group is then
   made inside the container, so one passphrase opens it; see [LVM and RAID](lvm-and-raid.md).
5. Check the **Summary** page and install. With LVM on, its `root` line says `LVM inside LUKS2`;
   without it, an `encryption` line says `root inside LUKS2`.

In the text installer the tick stays set if you then switch to the reuse plan. It also stays set
if you switch to *Partition it myself first (cfdisk)*, which leads to the reuse plan once cfdisk
closes. The root you choose there is then encrypted, and the Summary's `encryption` line says so.
If you do not want that, untick the box on the erase plan before switching; see
[Encryption](../../kdos/02-user-guide/installation.md#encryption).

Either way, the installer runs `cryptsetup luksFormat --type luks2` on the root partition, which
creates the container, and then opens it as `/dev/mapper/kdosroot`. Both times it passes the
passphrase on standard input; see
[An encrypted root](../../kdos/04-programs/kinstall.md#an-encrypted-root).

### Unlocking at boot

1. Choose the boot entry. The splash shows `DISK PASSPHRASE (attempt 1 of 3)`. The entries
   `KDOS <version> (verbose)` and `KDOS <version> (single user)` carry no `quiet` and run no
   splash, so on them the screen shows `Disk passphrase (attempt 1 of 3): ` instead.
2. Type the passphrase and press Enter. Nothing is drawn as you type, not even asterisks.
3. The splash shows `UNLOCKED` and the boot goes on, or `WRONG PASSPHRASE` and asks again. Without
   the splash the screen shows `Unlocked.` or `Wrong passphrase.`
4. After three wrong attempts the boot stops in a shell whose reason reads
   `Wrong passphrase three times. Ctrl+Alt+Del restarts and asks again.`; see
   [Troubleshooting](#troubleshooting).

### Finding the container

The later tasks on this page need the name of the partition that holds the container. It is the
partition `cryptdevice=` names. On the running system, three commands lead to it:

```bash
cat /proc/cmdline
sudo cryptsetup status kdosroot
sudo blkid -t TYPE=crypto_LUKS
```

- `cat /proc/cmdline` prints the kernel command line the system booted with, including
  `cryptdevice=`.
- `sudo cryptsetup status kdosroot` describes the open container.
- `sudo blkid -t TYPE=crypto_LUKS` lists the partitions that hold a LUKS container.

`cryptsetup status` prints the partition under `device:`, beside the container's type and cipher:

```text
/dev/mapper/kdosroot is active.
  type:    LUKS2
  cipher:  aes-xts-plain64
  keysize: 512 [bits]
  key location: keyring
  device:  /dev/nvme0n1p2
```

The commands below write it as `/dev/<part>`; replace it with that partition. On the running
system and the live medium they start with `sudo`, which runs a command as root, because reading
or writing a disk partition directly needs root.

### Adding a second passphrase

The installer makes one passphrase and no recovery key. A LUKS2 container has several keyslots
(places to store a passphrase). A second passphrase kept somewhere safe serves as a recovery key.

1. Add a keyslot. cryptsetup asks for an existing passphrase, then the new one twice:

   ```bash
   sudo cryptsetup luksAddKey /dev/<part>
   ```

2. List the keyslots in use:

   ```bash
   sudo cryptsetup luksDump /dev/<part>
   ```

   Its `Keyslots:` section has one numbered entry per passphrase, `0: luks2` and now `1: luks2`.

Either passphrase opens the root at the boot prompt. The initramfs hands what you type to
`cryptsetup open`, which tries it against every keyslot.

### Changing a passphrase

This command replaces one passphrase with another:

```bash
sudo cryptsetup luksChangeKey /dev/<part>
```

It asks for the passphrase to replace, then the new one twice.

`sudo cryptsetup luksRemoveKey /dev/<part>` removes a passphrase altogether. Do not remove the
last one: with no passphrase left in any keyslot, none opens the container.

### Keeping a copy of the header

The LUKS header is the area at the start of the container that holds its keyslots and settings. A
damaged LUKS header makes the whole container unreadable, whatever the passphrase. Keep a copy
off the machine:

```bash
sudo cryptsetup luksHeaderBackup /dev/<part> --header-backup-file kdosroot-header.img
```

The command writes the header to the file `kdosroot-header.img`. The file is the size of the
container's header area, 16 MiB for the installer's LUKS2 container, and is made readable by root
alone. To write it back, run
`sudo cryptsetup luksHeaderRestore /dev/<part> --header-backup-file kdosroot-header.img`.

**Keep the file as safe as the passphrase itself.** A header backup opens the container with any
passphrase that was valid when the copy was taken, even one removed since:
`sudo cryptsetup open --test-passphrase --header kdosroot-header.img /dev/<part>` accepts it
(`cryptsetup-luksHeaderBackup(8)`).

### Opening the root from the live medium

Use this to repair or copy an installed system that will not boot:

1. Boot the KDOS live medium on the machine.
2. Open the container. cryptsetup asks for the passphrase:

   ```bash
   sudo cryptsetup open /dev/<part> kdosroot
   ```

3. If the install used [LVM]{.idx}, activate the volume group inside the container. The live boot
   activated its volume groups (`/etc/init.d/03_lvm.sh`) before the container was open, so it did
   not see this one:

   ```bash
   sudo vgchange -aay
   ```

   The root is then `/dev/kdos/root_a`; without LVM it is `/dev/mapper/kdosroot`.

4. Check an ext4 root before mounting it, then mount it on a directory of its own. Do not mount
   it on `/mnt` itself: that would hide the live session's boot medium at `/mnt/iso` and its
   persistence store at `/mnt/persist`. With LVM, use `/dev/kdos/root_a` in place of
   `/dev/mapper/kdosroot`:

   ```bash
   sudo e2fsck -f /dev/mapper/kdosroot
   sudo mkdir -p /mnt/target
   sudo mount /dev/mapper/kdosroot /mnt/target
   ```

   The first command checks the filesystem, the second makes the directory and the third mounts
   the root on it.
   [Repairing from the live medium](recovering-an-unbootable-system.md#repairing-from-the-live-medium)
   goes on from here: the logs to read, and how to reach the installed system's EFI system
   partition.

5. When done, undo the steps in reverse:

   ```bash
   sudo umount /mnt/target
   sudo vgchange -an kdos          # only with LVM
   sudo cryptsetup close kdosroot
   ```

### An encrypted second slot

A second root slot can live in a container of its own. Such a slot is recorded with both UUIDs,
the filesystem's and the container's:
`sudo kdos-bootctl set-slot b <filesystem-uuid> <luks-uuid>`.

The steps for making the slot are on [A/B slots and rollback](ab-slots-and-rollback.md). What is
known about booting one is in
[Only an LVM erase install gets a second root slot](../../kdos/06-reference/known-gaps.md#only-an-lvm-erase-install-gets-a-second-root-slot).

## Tips

- **The prompt uses the console keymap.** A keymap says which character each key types. The
  passphrase prompt uses the one named in `/boot/efi/EFI/kdos/keymap`, which the installer writes
  and `kdos-settingsd` keeps equal to `/etc/keymap`; the initramfs carries `loadkeys` and kbd's
  keymaps for it. A character that console map has no key for cannot be typed there, and a layout
  with no console map (Arabic, the Asian scripts) gets the kernel's US map. For such a layout,
  add with `luksAddKey` a passphrase that a US keyboard can type.
  `cat /boot/efi/EFI/kdos/keymap` shows the map the next boot loads; see
  [Unlocking an encrypted root](../../kdos/03-architecture/boot-and-init.md#unlocking-an-encrypted-root).
- **Do not pass a passphrase as a command-line argument.** Any process can read another's
  arguments through `/proc/<pid>/cmdline`, which is why every KDOS program that feeds
  `cryptsetup` uses standard input. Typed at cryptsetup's own prompt, as in the procedures above,
  it is not exposed.
- **Encryption protects the disk while the machine is off.** Once the root is open, every process
  that can read a file reads it in the clear; see
  [What is not protected](../../kdos/03-architecture/security-model.md#what-is-not-protected).
- **gocryptfs suits a directory that is synchronised or backed up as files.** It keeps one
  encrypted file per plain file, so a changed file changes one file in the copy, not a whole
  container image.
- **The port records its reasons.** `kdos why cryptsetup` prints the reasons recorded
  against the port, including why the prompt is read from `tty1`.

## Troubleshooting

When the initramfs (the small system that runs before the real root is mounted) cannot finish, it
puts the reason on the screen and opens a shell on `tty1`; see
[The rescue shell](../../kdos/03-architecture/boot-and-init.md#the-rescue-shell). That shell runs in
a loop, so `exit` opens a fresh one rather than crashing the kernel.

The initramfs has no `reboot`, and `Ctrl+Alt+Del` restarts at once without writing pending data to
disk. So after changing a disk, restart with the command below. `sync` writes the pending data,
and the `echo` tells the kernel to restart:

```bash
sync; echo b > /proc/sysrq-trigger
```

Each message below is followed by its cause and what to do about it.

**`Wrong passphrase three times. Ctrl+Alt+Del restarts and asks again.`** The container rejected
every attempt. Besides a mistyped passphrase, the keyboard map can cause this (see
[Tips](#tips)): an ESP with no `EFI/kdos/keymap`, or one naming a map without the passphrase's
characters, leaves the US map. There are two ways out:

- Restart and type the passphrase by its US key positions.
- Open the root from the live medium, whose layout you can set, and add a passphrase that types
  the same on both.

**`cryptdevice: no device for UUID=…:kdosroot`.** No partition carries the container UUID the boot
asked for. In the [rescue shell]{.idx}, compare the two. The first command prints the kernel
command line, with its `cryptdevice=` option, and the second lists the UUIDs the partitions carry:

```bash
cat /proc/cmdline
blkid
```

A disk that is not connected, or a container recreated since the install, gives this. To correct
the recorded UUID:

1. Boot the live medium.
2. Mount the installed machine's EFI system partition on a directory of its own with
   `sudo mkdir -p /mnt/esp` and `sudo mount /dev/<esp> /mnt/esp`.
3. Correct the `cryptdevice=` option in the entries of `/mnt/esp/limine.conf`, and `crypt_a` in
   `/mnt/esp/EFI/kdos/bootstate`, to the UUID that `sudo blkid -t TYPE=crypto_LUKS` reports.
4. Unmount it with `sudo umount /mnt/esp`.

**`cryptdevice: this initramfs has no cryptsetup`.** The image was built without cryptsetup, so its
initramfs cannot open a container. The step's `Note:` line is in the `70_image` build log. Build
the image with the [cryptsetup](#port-cryptsetup) port installed.

**`cryptdevice: cannot parse '…'`.** The option is neither `UUID=<uuid>:<name>` nor
`/dev/<node>:<name>`. Correct it in `limine.conf` from the live medium, as above.

**`UNLOCKED`, then the boot stops at `ROOT DEVICE` with `Disk boot failed: no root at UUID=… with
/sbin/init on it`.** The container opened but no filesystem with the `root=` UUID appeared inside
it. In the rescue shell, `blkid` lists `/dev/mapper/kdosroot` with the UUID it carries. On an LVM
install the splash shows whether the `VOLUME GROUPS` stage after the unlock failed; see
[LVM and RAID](lvm-and-raid.md).

**`ROOT FILESYSTEM HAS ERRORS - RUN e2fsck`.** The root opened and its check left errors. Repair it
from the live medium as in
[Opening the root from the live medium](#opening-the-root-from-the-live-medium), running
`e2fsck -f` before you mount.

## Known gaps

- [A disk-encryption key is typed, not sealed in the TPM](../../kdos/06-reference/known-gaps.md#a-disk-encryption-key-is-typed-not-sealed-in-the-tpm)
- [Only an LVM erase install gets a second root slot](../../kdos/06-reference/known-gaps.md#only-an-lvm-erase-install-gets-a-second-root-slot),
  and what it means for an encrypted second slot
- [Secure Boot is not supported](../../kdos/06-reference/known-gaps.md#secure-boot-is-not-supported)
- [Security](../../kdos/06-reference/known-gaps.md#security): disk encryption protects data at rest
  only
- [Status](../../kdos/06-reference/status.md#boot-and-system): how far the unlock path has been
  tested

## See also

- [Unlocking an encrypted root](../../kdos/03-architecture/boot-and-init.md#unlocking-an-encrypted-root): the prompt, the two UUIDs and the order of the boot
- [A slot knows its own container](../../kdos/03-architecture/boot-and-init.md#a-slot-knows-its-own-container): why the container is recorded per slot
- [Encrypting the root](../../kdos/02-user-guide/installation.md#encrypting-the-root): the installer's side, in the user guide
- [An encrypted root](../../kdos/04-programs/kinstall.md#an-encrypted-root): the commands the installer runs
- [Storage and removable media](storage-and-removable-media.md): unlocking a removable disk through udisks2
- [The initramfs init](../15-image/091-initramfs-init.md): every stage of the boot before `switch_root`
- [LVM and RAID](lvm-and-raid.md), [Filesystems and fstab](filesystems-and-fstab.md), [A/B slots and rollback](ab-slots-and-rollback.md), [Boot menu and kernel parameters](boot-menu-and-kernel-parameters.md), [Backups](backups.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 406.* Previous: [405. Storage and removable media](storage-and-removable-media.md) · [Contents](../README.md) · Next: [407. LVM and RAID](lvm-and-raid.md)
