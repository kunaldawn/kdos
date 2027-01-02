# Encrypted root

An installed KDOS machine can keep its root filesystem in a [LUKS]{.idx}
[container]{.idx term="LUKS container"}, which opens with a passphrase at every boot. This page covers
choosing it at install, managing the passphrases, saving the header, and opening the disk from the live
medium.

## Installation

Nothing needs installing. [cryptsetup](#port-cryptsetup) makes and opens the container, and the
[initramfs](../../kdos/06-reference/glossary.md#initramfs) carries a copy to unlock the root.

KDOS reads no `/etc/crypttab`, and no service script takes part. A removable encrypted disk is a different
matter: see [Storage and removable media](storage-and-removable-media.md#unlocking-an-encrypted-stick). To
encrypt one directory instead, use [gocryptfs](#port-gocryptfs).

## Configuration

The installer records the container in two places on the
[ESP](../../kdos/06-reference/glossary.md#esp), and you do not normally edit either:

| File | Entry |
|---|---|
| `/boot/efi/EFI/kdos/bootstate` | `crypt_a` and `crypt_b`: the container of each [slot](../../kdos/06-reference/glossary.md#root-slot). This one is used first |
| `/boot/efi/limine.conf` | `cryptdevice=UUID=<container>:kdosroot` on each KDOS entry, used when the slot records none |

`root=UUID=` names the filesystem inside, which exists only once the container is open as
`/dev/mapper/kdosroot`. `/etc/fstab` uses that UUID too.

With two slots, the container holds the whole LVM group: both slots, the swap and `/home`. One passphrase
opens them all.

`/boot/efi/EFI/kdos/keymap` names the keyboard layout of the passphrase prompt. `kdos keymap <map>`
changes it.

## Usage

### Encrypting the root at install

**Encrypting erases what is on the partition, and there is no recovery key.** Without the passphrase
nothing on the disk can be read again. An existing installation cannot be encrypted in place.

1. In the installer, open the **Encryption** page and tick **Encrypt the system disk**. In the text
   installer, tick `Encrypt the root filesystem (LUKS2)` on the **Layout** page.
2. Type the passphrase twice, at most 127 bytes and with no space at either end. Choose one you can type on
   the prompt's keyboard layout. Plain Latin letters and digits are the safe choice.
3. Check the **Summary** page before you install.

In the text installer the tick stays when you switch to existing partitions, and the root you choose there
is then erased and encrypted. Untick it first if you do not want that. The choices are explained in
[Encryption](../../kdos/02-user-guide/installation.md#encryption).

### Unlocking at boot

The splash shows `DISK PASSPHRASE (attempt 1 of 3)`. Type the passphrase and press Enter. Nothing is drawn
as you type. The verbose and single-user entries ask the same question in plain text.

After three wrong attempts the boot stops in a [rescue shell]{.idx}. Press `Ctrl+Alt+Del` to restart and try
again.

### Finding the container

The tasks below need the partition that holds the container, written `/dev/<part>`. The `device:` line of
this command names it:

```bash
sudo cryptsetup status kdosroot
```

From the live medium, where the container is not open, use `sudo blkid -t TYPE=crypto_LUKS`.

### Adding a second passphrase

A second passphrase, kept somewhere safe, serves as a recovery key. cryptsetup asks for an existing one,
then twice for the new one:

```bash
sudo cryptsetup luksAddKey /dev/<part>
sudo cryptsetup luksDump /dev/<part>      # Keyslots: one entry for each passphrase
```

Either passphrase opens the root at boot.

### Changing a passphrase

```bash
sudo cryptsetup luksChangeKey /dev/<part>
```

It asks for the old passphrase, then twice for the new one. `sudo cryptsetup luksRemoveKey /dev/<part>`
removes one. **Never remove the last one**: nothing opens the container after that.

### Keeping a copy of the header

The LUKS header holds the keyslots. If it is damaged, no passphrase opens the container, so keep a copy off
the machine:

```bash
sudo cryptsetup luksHeaderBackup /dev/<part> --header-backup-file kdosroot-header.img
```

The file is 16 MiB. This writes it back:

```bash
sudo cryptsetup luksHeaderRestore /dev/<part> --header-backup-file kdosroot-header.img
```

**Keep the file as safe as the passphrase.** It opens the container with any passphrase that was valid when
you made it, even one you have removed since.

### Opening the root from the live medium

1. Boot the KDOS stick, open the container and type the passphrase:

   ```bash
   sudo cryptsetup open /dev/<part> kdosroot
   ```

2. With [LVM]{.idx}, activate the group inside it:

   ```bash
   sudo vgchange -aay
   ```

   The root is then `/dev/kdos/root_a` or `/dev/kdos/root_b`. Use that name in the next step, in place of
   `/dev/mapper/kdosroot`.

3. Check an ext4 root, then mount it. Do not mount it on `/mnt` itself: that hides the live session's medium
   at `/mnt/iso`. If the machine was hibernated, drop its session first, as step 5 of
   [Repairing from the live medium](recovering-an-unbootable-system.md#repairing-from-the-live-medium)
   shows.

   ```bash
   sudo e2fsck -f /dev/mapper/kdosroot
   sudo mkdir -p /mnt/target
   sudo mount /dev/mapper/kdosroot /mnt/target
   ```

4. When you are done, undo it:

   ```bash
   sudo umount /mnt/target
   sudo vgchange -an kdos          # only with LVM
   sudo cryptsetup close kdosroot
   ```

### A slot in a container of its own

If you make a second slot by hand in its own container, record both UUIDs:

```bash
sudo kdos-bootctl set-slot b <filesystem-uuid> <luks-uuid>
```

The rest is on [A/B slots and rollback](ab-slots-and-rollback.md).

## Tips

- On a layout that is not Latin, add a passphrase that a US keyboard can type. Layouts with no console
  keymap, such as Arabic and the Asian scripts, get the US one at the prompt.
- Never put a passphrase on a command line, where every process can read it. Let cryptsetup ask.
- Encryption protects the disk while the machine is off. While it runs, every process reads files as usual;
  see [What is not protected](../../kdos/03-architecture/security-model.md#what-is-not-protected).

## Troubleshooting

After you change a disk in the rescue shell, run `sync` before `Ctrl+Alt+Del`, which restarts at once and
writes nothing out. More on that shell is on
[The initramfs and the rescue shell](initramfs-and-rescue.md#using-the-rescue-shell).

**`Wrong passphrase three times.`** If you are sure of it, the prompt may have another keyboard layout.
Restart and type it by its US key positions. Or open the root from the live medium, where you can set the
layout, and add a simpler passphrase.

**`cryptdevice: no device for UUID=…:kdosroot`.** The disk is not connected, or the container was made again
and has a new UUID. Compare `cat /proc/cmdline` with `blkid` in the rescue shell. To correct the record:

1. Boot the live medium and mount the ESP with `sudo mkdir -p /mnt/esp` and `sudo mount /dev/<esp> /mnt/esp`.
2. Write the UUID that `sudo blkid -t TYPE=crypto_LUKS` prints into `cryptdevice=` in
   `/mnt/esp/limine.conf`, and into `crypt_a` (and `crypt_b`) in `/mnt/esp/EFI/kdos/bootstate`.
3. Run `sudo umount /mnt/esp`.

**`cryptdevice: cannot parse '…'`.** The word must be `UUID=<uuid>:<name>` or `/dev/<node>:<name>`. Correct it
in the same way.

**`UNLOCKED`, then `Disk boot failed: no root at UUID=… with /sbin/init on it`.** The container opened, but
the root is not in it. Compare `root=` with `blkid`. With LVM, look whether the `VOLUME GROUPS` stage failed;
see [LVM and RAID](lvm-and-raid.md#troubleshooting).

## Known gaps

- [A disk-encryption key is typed, not sealed in the TPM](../../kdos/06-reference/known-gaps.md#a-disk-encryption-key-is-typed-not-sealed-in-the-tpm)
- [An encrypted root has been booted only on the two-slot layout in a virtual machine](../../kdos/06-reference/known-gaps.md#an-encrypted-root-has-been-booted-only-on-the-two-slot-layout-in-a-virtual-machine)
- [Only an LVM erase install gets a second root slot](../../kdos/06-reference/known-gaps.md#only-an-lvm-erase-install-gets-a-second-root-slot)

## See also

- [Encrypting the root](../../kdos/02-user-guide/installation.md#encrypting-the-root): the cipher, and the
  memory an unlock needs
- [Unlocking an encrypted root](../../kdos/03-architecture/boot-and-init.md#unlocking-an-encrypted-root)
- [LVM and RAID](lvm-and-raid.md) and [Backups](backups.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 408.* Previous: [407. Storage and removable media](storage-and-removable-media.md) · [Contents](../README.md) · Next: [409. LVM and RAID](lvm-and-raid.md)
