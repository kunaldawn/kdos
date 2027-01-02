# Recovering an unbootable system

Use this page when an installed KDOS machine does not reach the desktop. Find where the boot
stopped, get a shell in one of the ways below, and repair the cause. Why the boot runs as it does is in
[Boot and init](../../kdos/03-architecture/boot-and-init.md#when-a-boot-stops).

## Installation

Every way in is on the image already:

| Way in | How you reach it |
|---|---|
| The recovery console, a login on `tty2` | `Ctrl+Alt+F2` from the desktop, `Alt+F2` from a text console |
| The [rescue shell]{.idx} | It opens by itself when the [initramfs](../../kdos/06-reference/glossary.md#initramfs) cannot find, unlock or mount the root |
| [Single-user]{.idx term="single-user mode"} mode | The `KDOS <version> (single user)` menu entry |
| Emergency mode | The word `emergency`, added to an entry in the menu's editor |
| The live medium, with the installer's [Repair](../../kdos/02-user-guide/installation.md#repairing-an-installed-kdos) | Your KDOS stick, from the firmware's boot menu |
| A memory test | The `Memory Test (memtest86+)` menu entry, on UEFI |

## Configuration

**Set a root password before you need it.** Single-user and emergency mode ask for root's password, not
yours, and the installer locks root unless you gave it one:

```bash
sudo passwd root
```

With root locked, [`sulogin`]{.idx} prints
`Cannot open access to console, the root account is locked.`, waits for Enter, and the boot goes on to
the normal system.

## Usage

### Finding where it stopped

The splash names each stage as it runs, so the last name on it is where the boot stopped.

| Stopped at | Go to |
|---|---|
| Nothing on screen, or the firmware reports no boot device | [Putting the boot loader back](#putting-the-boot-loader-back) |
| The menu appears, and the chosen entry stops at once | [Putting a kernel back on the ESP](#putting-a-kernel-back-on-the-esp) |
| An initramfs stage, then a shell on `tty1` | [The rescue shell](#the-rescue-shell) |
| `ROOT FILESYSTEM HAS ERRORS - RUN e2fsck` | [Repairing from the live medium](#repairing-from-the-live-medium) |
| A service stage marked failed, or one that never ends | [A service that fails or hangs](#a-service-that-fails-or-hangs) |
| The splash finishes, then a black screen | [The desktop does not start](#the-desktop-does-not-start) |
| The first boot after an update | [After an update](#after-an-update) |

### The desktop does not start

1. Press `Ctrl+Alt+F2` and log in on `tty2`.
2. Run `kdos doctor`, and read its Session and Desktop sections.
3. Read this boot's logs: `/run/kdos-init.<name>.log` for each service script and
   `/run/kdos-svc.<name>.log` for each supervised daemon.
4. Read the login screen's logs: `/var/log/sddm.log`, and `sudo grep kdos-dm /var/log/messages`.
5. Go on with [Desktop troubleshooting](desktop-troubleshooting.md).

### A service that fails or hangs

A script that fails does not stop the boot. Its stage is marked failed and its output is in
`/run/kdos-init.<name>.log`. A script that never returns stops the boot there, and no login prompt
appears. In both cases, switch the script off and repair it from the running system:

1. Log in on `tty2`. If the boot hangs, start in [emergency mode](#emergency-mode) instead.
2. As root, create a marker named after the script, without its number and `.sh`. For `45_avahi.sh` the
   name is `avahi`:

   ```bash
   touch /etc/service.disabled/<name>
   ```

3. Reboot, or leave the emergency shell. The boot skips the script.
4. Repair the service, then delete the marker.

### Single-user mode

1. Press Down to stop the menu's countdown, and choose `KDOS <version> (single user)`.
2. Every enabled service starts and everything in `/etc/fstab` is mounted. Then type root's password.
3. Work in the root shell, and leave it to go on to the normal system.

On a running system, `sudo telinit S` ends every session and gives you the same shell.

### Emergency mode

Use this when a service hangs the boot. The shell opens before any service runs.

1. Stop the countdown, highlight `KDOS <version>` and press `E`.
2. Add `emergency` to the `cmdline:` line and press `F10`. See
   [Adding a parameter for one boot](boot-menu-and-kernel-parameters.md#adding-a-parameter-for-one-boot).
3. Type root's password. Only the root, `/proc`, `/sys` and `/dev` are mounted. Run `exec bash -l` first
   if you need the `kdos` command.
4. Leave the shell to go on with the boot.

### The rescue shell

The reason is printed above the prompt, and explained on
[The initramfs and the rescue shell](initramfs-and-rescue.md#using-the-rescue-shell).

`exit` opens a fresh shell. To restart, run `sync`, then press `Ctrl+Alt+Del`, which restarts at once and
writes nothing out by itself.

### Repairing from the live medium

You need no password here, except the passphrase of an encrypted disk. Try the
installer's **Repair…** first: it checks the filesystems, puts the boot loader back and sets a forgotten
password. It also drops a hibernated session and its unsaved work. By hand:

1. Boot the KDOS stick and open a terminal. The password of `kdos` and of root is `kdos`.
2. Find the partitions with `sudo lsblk -f`.
3. Open an encrypted root, the partition that `lsblk` shows as `crypto_LUKS`:

   ```bash
   sudo cryptsetup open <encrypted partition> kdosroot
   ```

4. Activate LVM volumes with `sudo vgchange -aay`. The installer's two slots are then
   `/dev/kdos/root_a` and `/dev/kdos/root_b`.
5. If the machine was hibernated, drop its saved session. Resuming it over filesystems you have changed
   damages them. Whatever it had not saved to a file is lost:

   ```bash
   sudo mkdir -p /mnt/target
   sudo mount <esp device> /mnt/target
   sudo rm -f /mnt/target/EFI/kdos/hibernate
   sudo umount /mnt/target
   ```

6. Check the filesystems before you mount them: `sudo e2fsck -f <root device>` for ext4 and
   `sudo fsck.fat -a <esp device>` for the [ESP]{.idx term="EFI system partition"}. btrfs, xfs and f2fs
   check themselves as they are mounted.
7. Mount the root and its ESP:

   ```bash
   sudo mount <root device> /mnt/target
   sudo mount <esp device> /mnt/target/boot/efi
   ```

8. Repair the cause. Read `/mnt/target/var/log/messages`, disable a service with
   `sudo touch /mnt/target/etc/service.disabled/<name>`, or follow one of the next two sections.
9. Unmount, close the container if you opened one, and reboot without the stick:

   ```bash
   sync
   sudo umount /mnt/target/boot/efi /mnt/target
   sudo vgchange -an kdos               # only with LVM
   sudo cryptsetup close kdosroot       # only with encryption
   ```

### Putting a kernel back on the ESP

Each [slot](../../kdos/06-reference/glossary.md#root-slot) starts the kernel in `EFI/kdos/<slot>/` on the
ESP, a copy of the one in that root's `/boot`. With slot A's root and the ESP mounted as above, copy it
again:

```bash
sudo KDOS_BOOTSTATE=/mnt/target/boot/efi/EFI/kdos/bootstate kdos-bootctl deploy /mnt/target a
```

For slot B, mount its root instead and write `b`.

It prints `slot a boots <kernel version> from EFI/kdos/a` and rewrites the menu's KDOS entries. It
refuses, and writes nothing, when the ESP has no room or the initramfs has no modules for that kernel.

If `EFI/kdos/bootstate` itself is gone from the ESP, record the slots again first:

```bash
sudo KDOS_BOOTSTATE=/mnt/target/boot/efi/EFI/kdos/bootstate kdos-bootctl set-slot a <filesystem-uuid>
```

The first slot recorded becomes the active one. Record a second with `set-slot b <uuid>`. For an
encrypted root, add the container's UUID as a third word. `sudo blkid <device>` prints both kinds.

### Putting the boot loader back

The installer does this for you: **Repair…**, then **Make it start again**.

By hand, mount the root and the ESP as above. `/dev/sdX` is the whole disk:

1. Copy the UEFI loaders:

   ```bash
   sudo mkdir -p /mnt/target/boot/efi/EFI/BOOT
   sudo cp /usr/share/limine/BOOTX64.EFI /usr/share/limine/BOOTIA32.EFI /mnt/target/boot/efi/EFI/BOOT/
   ```

2. For a machine that starts through BIOS, install Limine's two stages. The `2` is the BIOS boot partition
   of the installer's erase plan. Leave it out on an MBR disk:

   ```bash
   sudo cp /usr/share/limine/limine-bios.sys /mnt/target/boot/efi/
   sudo limine bios-install /dev/sdX 2
   ```

   A GPT disk with no BIOS boot partition is refused. It starts through UEFI only.

3. On UEFI, add the firmware's entry, with the ESP's partition number:

   ```bash
   sudo efibootmgr --create --disk /dev/sdX --part <n> --loader '\EFI\BOOT\BOOTX64.EFI' --label KDOS
   ```

4. Check that `limine.conf` is at the root of the ESP. If it is gone, use the installer's **Repair…**,
   which writes it again.

### After an update

An update of a two-slot machine starts on trial, and a boot that does not finish goes back by itself. To
go back sooner, choose `KDOS <version> (slot <x>)` in the menu. See
[A/B slots and rollback](ab-slots-and-rollback.md).

An update applied with `--in-place` has no second slot. Repair the root from the live medium.

## Tips

- `/run` is emptied at every boot. `/var/log/messages` stays.
- There is no `init=/bin/sh`: the initramfs ignores `init=`. Use emergency mode.
- If programs crash at random or a filesystem keeps getting errors, run the memory test first.

## Troubleshooting

**`sulogin` says the root account is locked.** Mount the root from the live medium as above, and set
root's password in it:

```bash
sudo mount --bind /dev /mnt/target/dev
sudo chroot /mnt/target passwd root
sudo umount /mnt/target/dev
```

**The firmware finds no bootable device.** On UEFI, turn Secure Boot off, because KDOS's loader is not
signed. Then [put the boot loader back](#putting-the-boot-loader-back).

**Every menu entry fails at once.** The kernel or initramfs is missing from `EFI/kdos/<slot>/`.
[Put a kernel back](#putting-a-kernel-back-on-the-esp).

**`fsck: errors left uncorrected` on the splash.** A filesystem other than the root has errors, listed in
`/run/kdos-fsck.log`. Repair the ESP with `fsck.fat` from the live medium.

**The power button does nothing in emergency mode.** elogind is not running yet. Use `sync`, then
`reboot -f`. At a text console and the login screen, the button powers the machine off.

## Known gaps

- [Secure Boot is not supported](../../kdos/06-reference/known-gaps.md#secure-boot-is-not-supported)
- [A root filesystem on LVM has been booted only in a virtual machine](../../kdos/06-reference/known-gaps.md#a-root-filesystem-on-lvm-has-been-booted-only-in-a-virtual-machine)
- [Per-slot kernels have been booted on virtual firmware only](../../kdos/06-reference/known-gaps.md#per-slot-kernels-have-been-booted-on-virtual-firmware-only)

## See also

- [Single-user and emergency mode](../../kdos/03-architecture/boot-and-init.md#single-user-and-emergency-mode)
- [Repairing an installed KDOS](../../kdos/02-user-guide/installation.md#repairing-an-installed-kdos)
- [Encrypted root](encrypted-root.md), [Services](services.md) and [Logs](logs.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 453.* Previous: [452. Desktop troubleshooting](desktop-troubleshooting.md) · [Contents](../README.md) · Next: [Part XVII. Appendices](../17-appendices/intro.md)
