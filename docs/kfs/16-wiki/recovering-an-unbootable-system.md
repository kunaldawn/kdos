# Recovering an unbootable system

This page is for an installed KDOS machine that does not reach a working desktop. It helps you do
three things:

- Tell where the boot stopped.
- Choose the way in that each case leaves you: the recovery console, the [rescue shell]{.idx},
  [single-user]{.idx term="single-user mode"} and emergency mode, or the live medium (the KDOS USB
  stick).
- Repair the common causes from there: a failing service, a damaged filesystem, a kernel missing
  from the EFI system partition ([ESP]{.idx term="EFI system partition"}), a boot loader that is
  gone, or an update that will not boot.

Firmware is the software built into the machine that runs when you switch it on. The ESP is the
small partition that UEFI firmware loads its boot program from, and the boot loader is the program
that shows the boot menu and starts the kernel. On KDOS the boot loader is Limine.

The boot path itself is explained in
[Boot and init](../../kdos/03-architecture/boot-and-init.md#when-a-boot-stops); this page gives
the procedures.

## Installation

Every way in ships on the image, so you do not have to install anything beforehand. One thing does
have to be set up in advance: a password for root, the administrator account. Single-user and
emergency mode ask for it.

The table lists each way in, the part of the system that provides it, and how you reach it. Two
terms in it need a word of explanation. A `tty` is one of the machine's text consoles. The
[initramfs](../../kdos/06-reference/glossary.md#initramfs) is the small archive the kernel unpacks
into memory and runs first, whose job is to get the real system (the root) mounted.

| Way in | Provided by | Reached |
|---|---|---|
| The recovery console, a plain login on `tty2` | `fs/etc/inittab`, [`agetty`]{.idx} from [util-linux](#port-util-linux) | `Ctrl+Alt+F2` from the desktop, `Alt+F2` from a text console |
| The rescue shell | The initramfs `init` (`script/phases/70_image/090_initramfs.sh`) | By itself, when the initramfs cannot find, unlock or mount the root |
| Single-user mode | [sysvinit](#port-sysvinit) and [`sulogin`]{.idx} from util-linux | The `KDOS <version> (single user)` menu entry |
| Emergency mode | The same | `emergency` added to an entry in Limine's editor |
| The live medium, whose installer has a [repair](../../kdos/02-user-guide/installation.md#repairing-an-installed-kdos) | The KDOS stick the machine was installed from, or any later one | The firmware's boot menu |
| A memory test | [memtest86plus](#port-memtest86plus) | The `Memory Test (memtest86+)` menu entry, UEFI only |

The live medium carries every tool the procedures below use: `cryptsetup`, `lvm` and `vgchange`,
`mdadm`, `e2fsck`, [`fsck.fat`]{.idx}, `limine`, `efibootmgr` and `kdos-bootctl`.

## Configuration

There are three things to know here: where the consoles come from, why you want a root password
before anything goes wrong, and how a service script can be switched off.

`/etc/inittab` is the file that tells init, the program that starts everything else on the
system, what to run. The consoles and single-user mode are entries of `/etc/inittab`, shipped from
`fs/etc/inittab`:

<!-- kfs:include fs/etc/inittab lines=11-53 pin=b2afe32aa3ef -->

`sulogin` is the program that guards single-user and emergency mode. It asks for **root's**
password, not yours. The installer locks root unless it was asked to set a root password
(`root_locked` in an answer file, see
[The keys](../../kdos/02-user-guide/installation.md#the-keys)). A locked root leaves single-user
and emergency mode with no shell:

- `sulogin` prints `Cannot open access to console, the root account is locked.` and
  `Press Enter to continue.`
- After Enter the boot carries on to runlevel 3, which is the normal running system.

Set a root password while the machine works. Changing root's password is done as root, so the
command starts with `sudo`:

```bash
sudo passwd root
```

The last piece is the way services start. [`rcS`](../../kdos/06-reference/glossary.md#rcs) is the
script that brings the system up at boot. The service scripts are run by this loop in `rcS`, which
writes each script's output to a log and skips any script with a marker under
`/etc/service.disabled/`:

<!-- kfs:include fs/etc/init.d/rcS lines=199-239 pin=5e326058e8e1 -->

## Usage

### Finding where it stopped

Start here. The splash is the boot animation, and it names each stage as it runs, so the last name
on it says where the boot stopped. Find what you see in the left column and follow the link beside
it.

| Stopped at | Go to |
|---|---|
| Nothing on screen, or the firmware reports no boot device | [Putting the boot loader back](#putting-the-boot-loader-back) |
| The menu appears; the chosen entry stops at once | [Putting a kernel back on the ESP](#putting-a-kernel-back-on-the-esp) |
| An initramfs stage, then a shell on `tty1` | [The rescue shell](#the-rescue-shell) |
| `ROOT FILESYSTEM HAS ERRORS - RUN e2fsck` | [Repairing from the live medium](#repairing-from-the-live-medium), step 6 |
| A service stage marked failed, or a stage that never ends | [A service that fails or hangs](#a-service-that-fails-or-hangs) |
| The splash finishes; then a black screen | [The desktop does not start](#the-desktop-does-not-start) |
| The first boot after an update | [After an update](#after-an-update) |

The full table of stages and their logs is in
[When a boot stops](../../kdos/03-architecture/boot-and-init.md#when-a-boot-stops).

### The desktop does not start

Use this procedure when the boot finishes but you are left with a black screen. It gets you a
text login beside the broken desktop, so that you can read what failed.

1. Press `Ctrl+Alt+F2` (`Alt+F2` if the screen is a text console) and log in on `tty2`.
2. Run `kdos doctor`, and read its Session and Desktop sections.
3. Read the service logs of this boot. `ls /run/kdos-init.*.log` lists them. A supervised daemon
   is a background program that [`ksvc`](../../kdos/06-reference/glossary.md#ksvc) watches and
   starts again if it stops. Each one has its own log, `/run/kdos-svc.<name>.log`; elogind's is
   among them.
4. Read the log of the display manager, SDDM, which is the program that shows the graphical login
   screen. Its log is `/var/log/sddm.log`. `sudo grep kdos-dm /var/log/messages` shows what
   `kdos-dm`, the script that starts SDDM, wrote to the system log. SDDM that cannot run leaves a
   text password prompt on `tty1` instead of a black screen.
5. The procedures for each stage from the greeter (the login screen) to the desktop are on
   [Desktop troubleshooting](desktop-troubleshooting.md).

### A service that fails or hangs

Each service is started at boot by its own script. A script can go wrong in two ways, and they
look different:

- **The script fails.** A failed script does not stop the boot. Its stage is marked failed, the
  last lines of its output are on the splash, and the whole output is in
  `/run/kdos-init.<name>.log`.
- **The script never returns.** This stops the boot at its stage. No login prompt appears,
  because the consoles start only after `rcS` finishes.

In either case, the repair is to switch the script off, boot, and fix the service from the running
system:

1. If a login prompt appears, log in on `tty2` and read `/run/kdos-init.<name>.log`.
2. If the boot hangs, reboot into emergency mode (below), which opens a root shell before `rcS`
   runs.
3. Disable the script by creating an empty marker file named after it. `touch` creates the file.
   The name is the script's name without the number and the `.sh`; for `45_avahi.sh` that is
   `avahi`:

   ```bash
   touch /etc/service.disabled/<name>
   ```

4. Leave the shell, if you are in emergency mode, or reboot. `rcS` skips the script, prints
   `[KDOS] Skipping disabled service: <name>` on the console, and writes no
   `/run/kdos-init.<name>.log` for it. On the live medium the console is the serial line, which is
   the machine's serial port. On an installed machine it is the screen, and the line does not
   reach `/var/log/messages`.
5. Repair the service from the running system, then remove the marker to enable it again.

### Single-user mode

Single-user mode boots the whole system and then gives you a root shell instead of the consoles
and the desktop. It needs root's password.

1. Stop the boot menu's countdown and choose `KDOS <version> (single user)`.
2. `rcS` runs as on every boot, so every enabled service starts and every mount in `/etc/fstab`,
   the ESP included, is made.
3. `sulogin` asks for root's password on the console:
   `Enter root password for system maintenance` and `(or press Control-D to continue):`. A root
   login shell opens. `PATH` is the list of directories the shell searches for a command. This
   shell has `/usr/local/bin` on its `PATH`, so the `kdos` command works by name. There is no
   getty (login prompt) on any console and no desktop, and `runlevel` prints `N S`.
4. Leaving the shell continues to the running system: init prints `INIT: Entering runlevel: 3`
   and the consoles start.

From a running system, `sudo telinit S` reaches the same state after ending the consoles and the
session.

### Emergency mode

Emergency mode gives you a root shell earlier than single-user mode does, before any service has
run. Use it when a service hangs the boot. It also needs root's password.

1. Stop the countdown, highlight `KDOS`, and press `E`.
2. Add `emergency` to the `cmdline:` line, and press `F10` to boot it. The editor is described
   in [Adding a parameter for one boot](boot-menu-and-kernel-parameters.md#adding-a-parameter-for-one-boot).
3. `sulogin` runs before `rcS`, with the same prompt as single-user mode. The shell it opens is
   in a system that has barely started:
   - Only the initramfs's mounts exist, which are the root, `/proc`, `/sys`, `/dev` with
     `/dev/pts` and `/dev/shm`.
   - No service has run (`/run/kdos-init.*.log` does not exist yet; `runlevel` prints `unknown`).
   - The initramfs has stopped the splash, so the prompt is on the screen as well as on the
     serial line.
   - The shell keeps init's `PATH`, which does not reach `/usr/local/bin`: run `kdos` as
     `/usr/local/bin/kdos`, or `exec bash -l` first.
4. Leaving the shell continues the boot with `rcS`, and from there as on any boot.

### The rescue shell

You do not choose the rescue shell; it appears by itself. The initramfs opens it when it cannot
find the root, cannot unlock its container (the encrypted volume that holds it), or finds no
`/sbin/init` on it. The reason is printed above the prompt. What each reason means, the tools the shell has and how to restart from it are
on [The initramfs and the rescue shell](initramfs-and-rescue.md#using-the-rescue-shell).

Keep two facts in mind while you are in it:

- Leaving the shell with `exit` panics the kernel, which means the kernel halts with an error.
- `sync; echo b > /proc/sysrq-trigger` restarts the machine.

### Repairing from the live medium

This is the way in that needs no password on the machine and works whatever state the installed
system is in. You boot the KDOS stick, then reach the installed disk from it.

Steps 3 and 4 apply only to a root that is encrypted or on LVM (a layer that divides disks into
logical volumes); skip the ones that do not match your disk. The commands use `sudo` because
opening, checking and mounting a disk are done as root.

1. Boot the KDOS stick and open a terminal. On the live medium root's password is `kdos`, and the
   `kdos` account can use `sudo` with its own password, which is also `kdos`.
2. Find the disk and its partitions: `lsblk -f`, or `sudo blkid`. Both list the partitions with
   the filesystem on each.
3. Open an encrypted root under the name the initramfs uses:

   ```bash
   sudo cryptsetup open /dev/sdX2 kdosroot
   ```

4. Activate any volume groups: `sudo vgchange -aay`. On a machine installed with two slots on
   LVM it reports `2 logical volume(s) in volume group "kdos" now active`.
5. If the machine was hibernated, drop its saved session first, because waking it over filesystems
   you have changed damages them. Anything it had not saved to a file is lost. The session is
   noted in one file on the ESP; on a machine that was shut down the file is not there:

   ```bash
   sudo mkdir -p /mnt/target
   sudo mount <esp device> /mnt/target
   sudo rm -f /mnt/target/EFI/kdos/hibernate
   sudo umount /mnt/target
   ```

6. Check the filesystems while they are not mounted: `sudo e2fsck -f <root device>` for an ext
   root, `sudo fsck.fat -a <esp device>` for the ESP. btrfs, xfs and f2fs check themselves at mount
   time.
7. Mount the root and its ESP, which makes their files appear under `/mnt/target`:

   ```bash
   sudo mount <root device> /mnt/target
   sudo mount <esp device> /mnt/target/boot/efi
   ```

8. Repair what the logs point at: read `/mnt/target/var/log/messages`, disable a service with
   `sudo touch /mnt/target/etc/service.disabled/<name>`, or follow the two procedures below.
9. Flush and unmount: `sync`, then `sudo umount /mnt/target/boot/efi /mnt/target`, and
   `sudo cryptsetup close kdosroot` if you opened one. Reboot without the stick.

### Putting a kernel back on the ESP

Use this when the boot menu appears but the entry you choose stops at once. A
[slot](../../kdos/06-reference/glossary.md#root-slot) is one of the two root filesystems, A and B,
on an installed disk. Each slot boots the kernel in `EFI/kdos/<slot>/` on the ESP, copied from that
root's `/boot`.

`kdos-bootctl` is the tool that selects slots and looks after those files. With the root and its
ESP mounted as above, it can be pointed at them through the `KDOS_BOOTSTATE` variable, from which
it also takes the ESP and `limine.conf`. This command deploys slot A's kernel from the mounted
root:

```bash
sudo KDOS_BOOTSTATE=/mnt/target/boot/efi/EFI/kdos/bootstate kdos-bootctl deploy /mnt/target a
```

It prints `slot a boots 7.3.9 from EFI/kdos/a` and regenerates the `/KDOS` entries of the ESP's
`limine.conf`. With `KDOS_BOOTSTATE` redirected and `KDOS_EFIVARS` unset, it writes no firmware
variable. It refuses, and writes nothing, when the ESP has no room for both files or the
initramfs carries no modules for the kernel.

The boot state is the file `EFI/kdos/bootstate` on the ESP, in which `kdos-bootctl` records the
slots. When the boot state itself is gone, the same variable recreates it:

- `kdos-bootctl status` reports `no boot state at …` and exits 1. When the target's ESP is not
  mounted it reports `the ESP is not mounted at …` instead; in that case mount the ESP first.
- `set-slot a <filesystem-uuid>` writes a fresh state with slot A active. `set-slot b <uuid>` then
  records a second slot.

Run each with the same `KDOS_BOOTSTATE=` prefix as the `deploy` above. `sudo blkid <root device>`
prints the filesystem UUID, the identifier the filesystem is found by. An encrypted root sits
inside a LUKS container, LUKS being the Linux format for an encrypted partition. For such a root,
give the LUKS container's UUID as a third word (`sudo blkid /dev/sdX2`);
`kdos-bootctl crypt <fs-uuid>` prints it once the container is open.

### Putting the boot loader back

Use this when nothing appears on screen, or the firmware reports no boot device. The installer on the
live medium does it all, the menu, the boot state and the kernels included: **Repair…** on its first
page, with **Make it start again** ticked (see [Repairing an installed
KDOS](../../kdos/02-user-guide/installation.md#repairing-an-installed-kdos)).

By hand, the steps below install Limine again from the copy on the live medium. Start with the ESP mounted at
`/mnt/target/boot/efi`, and the whole disk as `/dev/sdX`:

1. The UEFI loaders, at the path the firmware falls back to:

   ```bash
   sudo mkdir -p /mnt/target/boot/efi/EFI/BOOT
   sudo cp /usr/share/limine/BOOTX64.EFI /usr/share/limine/BOOTIA32.EFI /mnt/target/boot/efi/EFI/BOOT/
   ```

2. The BIOS second stage, at the root of the ESP, and the BIOS boot code:

   ```bash
   sudo cp /usr/share/limine/limine-bios.sys /mnt/target/boot/efi/
   sudo limine bios-install /dev/sdX 2
   ```

   GPT and dos (also called MBR) are the two formats of a disk's partition table. The `2` is the
   BIOS boot partition, where Limine's stage goes on a GPT disk. It is partition 2 of the layout
   the installer's erase plan writes. The other cases:

   - Without the number, Limine finds a BIOS boot partition by its type itself
     (`Autodetected partition 2 as BIOS boot partition.`).
   - On a dos (MBR) disk it needs none.
   - A GPT disk with no BIOS boot partition gets
     `error: Installing to a GPT device, but no BIOS boot partition specified or detected.`, the
     command undoes its work, and the disk starts only through UEFI.

3. On a UEFI machine, the firmware entry the installer writes, naming the ESP's partition number:

   ```bash
   sudo efibootmgr --create --disk /dev/sdX --part <n> --loader '\EFI\BOOT\BOOTX64.EFI' --label KDOS
   ```

   The firmware's removable-media fallback starts `EFI/BOOT/BOOTX64.EFI` without an entry.
4. `limine.conf`, the file that holds the boot menu, must still be at the root of the ESP. If it
   is gone, only the installer's repair writes it from nothing; its shape is on
   [Boot menu and kernel parameters](boot-menu-and-kernel-parameters.md#the-installed-machines-menu).
   Writing the three `/KDOS` entries by hand, with the right `kdos_slot=`, `bootstate=UUID=` and
   `root=UUID=` words, is enough. The tools then fill in the rest:

   - The next `kdos-bootctl` write (a `set-slot`, a `deploy`, the `mark-good` that confirms a
     boot) regenerates the other entries.
   - Once the machine runs again, `kdos theme <accent>` (or `sudo kdos-bootctl theme <accent>`)
     puts the theme keys back.

These are the installer's own steps (`src/system/kinstall-core/install.c`), run by hand. Steps 1,
3 and 4 make the disk start through UEFI; step 2 makes it start on a BIOS machine.

### After an update

An A/B update is written into the slot you are not running and booted on trial. If that boot does
not finish, the update rolls itself back. To leave it sooner, pick the confirmed slot's
`KDOS <version> (slot <x>)` entry in the boot menu; see
[A/B slots and rollback](ab-slots-and-rollback.md).

An update applied with `--in-place` has no second slot to fall back to. Boot the live medium and
repair the root as above.

## Tips

- `tty2` is a plain `agetty` with no automatic login, and nothing on the desktop's path can
  change that. It is there whenever `rcS` has finished, whatever state the desktop is in.
- With a root password set, most repairs can be made in single-user or emergency mode without the
  live medium. Set one before you need it.
- The machine's own boot logs under `/run` are gone at every reboot. `/var/log/messages` keeps the
  system log across boots.
- The initramfs ignores `init=`, so there is no `init=/bin/sh` shortcut. Emergency mode is the
  nearest equivalent.
- Random crashes and a filesystem that keeps acquiring errors are a reason to run the memory test
  before anything else.

## Troubleshooting

**`sulogin` says the root account is locked.** Root has no password. Boot the live medium and
mount the root as in [Repairing from the live medium](#repairing-from-the-live-medium). Then give
the mounted root the live system's devices and set a password inside it. `chroot` runs one command
with `/mnt/target` as its root directory, so `passwd` changes the installed system's password and
not the stick's:

```bash
sudo mount --bind /dev /mnt/target/dev
sudo chroot /mnt/target passwd root
sudo umount /mnt/target/dev
```

`passwd` asks `New password:` and `Re-enter new password:` on the terminal and prints
`passwd: password changed.`. To check the result, `sudo chroot /mnt/target passwd -S root` reads
`root L …` before and `root P …` after. Single-user and emergency mode then ask for that password
and open a root shell.

**The `KDOS <version> (single user)` entry boots straight to the normal system.** `sulogin` gave
up for the reason above, and after Enter init printed `INIT: Entering runlevel: 3` and carried on.

**The machine powers on, and the firmware says there is no bootable device.** On UEFI, check that
Secure Boot is off. Secure Boot is a firmware setting that refuses to start an unsigned boot
program, and Limine's loader is unsigned. Otherwise
[put the boot loader back](#putting-the-boot-loader-back).

**The menu appears and every entry fails at once.** The kernel or initramfs the entry names is
missing from `EFI/kdos/<slot>/`. Mount the ESP from the live medium and look; then
[put a kernel back](#putting-a-kernel-back-on-the-esp).

**`fsck: errors left uncorrected` on the splash.** A filesystem other than the root has errors.
The report is in `/run/kdos-fsck.log`. On the ESP, repair it with `fsck.fat` from the live medium.

**The power button turns the machine off at a text console.** That is the setting outside a
desktop session. It comes from elogind, the service that keeps track of who is logged in and
handles the power button:

- elogind's `HandlePowerKey=poweroff` in `/etc/elogind/logind.conf.d/50-kdos.conf` applies at the
  login screen and on a console login.
- Inside a Plasma session PowerDevil handles it, and KDOS's default there is to shut down too.
- In emergency mode elogind has not started, and the button does nothing.

To shut down from a prompt on purpose, use `sudo poweroff`.

## Known gaps

- [Secure Boot is not supported](../../kdos/06-reference/known-gaps.md#secure-boot-is-not-supported)
- [A disk-encryption key is typed, not sealed in the TPM](../../kdos/06-reference/known-gaps.md#a-disk-encryption-key-is-typed-not-sealed-in-the-tpm)
- [A root filesystem on LVM has been booted only in a virtual machine](../../kdos/06-reference/known-gaps.md#a-root-filesystem-on-lvm-has-been-booted-only-in-a-virtual-machine)
- [Per-slot kernels have been booted on virtual firmware only](../../kdos/06-reference/known-gaps.md#per-slot-kernels-have-been-booted-on-virtual-firmware-only)

## See also

- [When a boot stops](../../kdos/03-architecture/boot-and-init.md#when-a-boot-stops) and
  [Single-user and emergency mode](../../kdos/03-architecture/boot-and-init.md#single-user-and-emergency-mode)
- [Diagnosing](../../kdos/02-user-guide/administration.md#diagnosing) and
  [Services](../../kdos/02-user-guide/administration.md#services)
- [What the installer writes](../../kdos/02-user-guide/installation.md#what-the-installer-writes)
- [The initramfs and the rescue shell](initramfs-and-rescue.md): the rescue shell's messages and
  what each one means
- [A/B slots and rollback](ab-slots-and-rollback.md): rolling an update back and booting the
  other slot once
- [Boot menu and kernel parameters](boot-menu-and-kernel-parameters.md): reaching the menu and
  adding a parameter for one boot
- [Live persistence](live-persistence.md): booting the live medium past its persistence store
- [Init and runlevels](init-and-runlevels.md): `/etc/inittab`, the recovery console and
  single-user mode
- [Services](services.md): finding out why a service did not start, and keeping one from starting
- [Logs](logs.md): what a boot printed, and the system log across boots
- [Encrypted root](encrypted-root.md): opening an encrypted root by hand from the live medium

<!-- book-nav -->
---

*Part XVI. System administration, chapter 451.* Previous: [450. Desktop troubleshooting](desktop-troubleshooting.md) · [Contents](../README.md) · Next: [Part XVII. Appendices](../17-appendices/intro.md)
