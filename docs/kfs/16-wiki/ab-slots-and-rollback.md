# A/B slots and rollback

An installed KDOS disk with enough room keeps two complete copies of the system, **slot A** and
**slot B**. An update is written into the slot you are not running, and the next restart tries it. If
that start does not prove itself, the machine goes back to the old slot by itself.

This page is what to type. How the slots work is in
[A/B slot selection](../../kdos/03-architecture/boot-and-init.md#ab-slot-selection).

## Installation

[`kdos-bootctl`]{.idx}, from [kdos-tools](#port-kdos-tools), reads and changes the slots.
[kdos-sysupdated](#port-kdos-sysupdated) confirms a start and serves the slots to the desktop. The
**System Versions** page of System Settings comes from [kcm-kdos-system](#port-kcm-kdos-system).

The installer makes two slots when it erases the whole disk under LVM and the disk has room: about
26.5 GiB without swap, and 30.5 GiB with the default 4 GiB swap. It makes the volume group `kdos`:

| Volume | Holds | Size |
|---|---|---|
| `root_a`, `root_b` | One slot each | At least 11 GiB. More when the install, or the disk, is larger |
| `swap` | The swap, when you asked for it | What you chose |
| `home` | `/home`, for both slots | The rest, at least 4 GiB |

Slot B starts as a copy of slot A, with a kernel of its own. A smaller disk gets one slot, and so does
any other layout. Such a machine has no rollback, unless you
[add a slot by hand](#adding-slot-b-to-a-machine-installed-with-one-root). The live medium has no
slots.

## Configuration

### The boot state

The record of the slots is one file on the [ESP]{.idx term="EFI system partition"},
`/boot/efi/EFI/kdos/bootstate`. **Change it with `kdos-bootctl`, never with an editor**: the ESP has
no journal, and a file that was half saved cannot be read at the next start. Its keys are in
[A/B slot selection](../../kdos/03-architecture/boot-and-init.md#ab-slot-selection).

### The ESP layout

| Path on the ESP | Holds |
|---|---|
| `EFI/kdos/a/`, `EFI/kdos/b/` | Each slot's `vmlinuz`, `initramfs.cpio.gz` and `release`, the record of the version it holds |
| `EFI/kdos/bootstate` | The boot state |
| `EFI/kdos/trial/` | The loader and menu of a UEFI trial, while there is one |
| `EFI/kdos/keymap` | The keymap of the disk passphrase prompt, for both slots |
| `limine.conf` | The boot menu. `kdos-bootctl` keeps its `/KDOS` entries in step with the state |

See [What kdos-bootctl rewrites](boot-menu-and-kernel-parameters.md#what-kdos-bootctl-rewrites).

### What both slots share

`/home` and the [packs](packs.md) in it belong to both slots. So do `/opt`, `/srv`, `/var/krb5kdc`, and
the data of servers, virtual machines, root's containers and system-wide Flatpaks under `/var/lib`.
`/usr/share/kdos/shared-data` lists them. They are kept in `/home/.kdos/data`, and each start puts
them in place. You need no `fstab` lines for them.

- A path that is a link, or has a mount or an `fstab` line of its own, is left as it is.
- A machine with one slot shares nothing.
- **Shared data does not go back with a rollback.** A PostgreSQL cluster, for example, opens only
  under its own major version.
  Before an update that changes its major version, [dump it](#port-postgresql).

Everything else belongs to one slot, `/etc` and the accounts included.

### When a start is confirmed

A start on trial is kept after two things: every service script has run, and the desktop has then
stayed up for a minute. On a machine that logs nobody in by itself, a login screen that stays up for a
minute counts instead, until somebody logs in to the desktop. A login on a text console does not
count as one.

A desktop that breaks only after the login is therefore kept on such a machine. Go back yourself, as
[Rolling back](#rolling-back) shows. The marks are in `/run/kdos/bless/`: `userspace`, `graphical`,
and `confirmed` when the slot has been kept.

## Usage

### Reading the state

```bash
kdos-bootctl status
```

It prints the version and the state of each slot, which one is active, and the trial if there is one.
`--json` prints the same for a script. Without root you see a copy that can be half a minute old.

| State | Means |
|---|---|
| `running`, `confirmed` | Known to work. The active slot |
| `armed` | Starts next time, on trial |
| `trial` | Running now, on trial |
| `visiting` | You picked it at the boot menu, for this start only |
| `failed` | Its trial did not succeed |
| `abandoned` | You set its trial aside at the boot menu |
| `incomplete` | An update stopped while writing it. It cannot be started |
| `inactive` | The other slot, with nothing to report |

System Settings → **System Versions** shows the same.

### Updating through the inactive slot

```bash
sudo kdos update fetch
sudo kdos update apply --mount
sudo reboot
```

Discover's **Updates** page does the same. The steps, and what each option does, are in
[Updating](updating.md#applying-an-update).

**`apply` overwrites the slot you are not running.** It refuses while the running one is on trial. It
also refuses while the other slot's data is still being copied to `/home`, and from then until you
restart. A run that stopped half way leaves the slot `incomplete`; run `apply` again to finish it. When
there was nothing left to update, that makes the slot complete and starts no trial.

### What the new slot gets from this machine

| What | What happens |
|---|---|
| A file in `/etc` you never changed | The new version's |
| A file in `/etc` you changed or added | Yours. A different new default is beside it as `<file>.kdos-new`, hidden in a directory ending in `.d` |
| Accounts and groups | Merged. An account you removed stays removed |
| `/etc/fstab` | Yours, with the slot's own root line |
| The ports you installed, `/root`, crontabs, network connections, Bluetooth pairings, fingerprints, trusted Thunderbolt devices, paired phones, the system's TPM keys, and the settings of the login screen and the mixer | Copied |
| Files of your own in `/usr/local` | Copied. Where the release has a file of that name, yours becomes `<file>.kdos-kept`. Your edits to KDOS's own files there are lost |
| The [shared directories](#what-both-slots-share) | The same ones |
| **Anything else in `/var`** | **Stays in the old slot, and a later update erases it** |

To copy one more path outside `/etc` each time, add `carry = <path>` to `/etc/kdos/update.conf`.
`kdos update notes` lists the `.kdos-new` files and anything that could not be copied.

**The first start of a new version** copies into `/home/.kdos/data` what the other slot alone holds in
the shared directories. It can take up to two minutes longer. What is not done by then goes on in the
background, and that directory is used from the next start. A file that was in the way is moved to
`/home/.kdos/data/.kept/`, which nothing empties.

When files are still only in the other slot, copy them now, however long it takes:

```bash
sudo kdos-bootctl carry-data --rescue
```

Files for a shared directory that already holds some go under `/home/.kdos/data/.kept/`. The command prints
each place.
An update that would erase such files refuses until you do. See
[Files only the other slot holds](updating.md#files-only-the-other-slot-holds).

### Putting a slot on trial by hand

```bash
sudo kdos-bootctl try b        # start slot b next time
sudo kdos-bootctl cancel       # forget that, before the restart
```

On UEFI the slot gets one start, through the firmware's `BootNext`. On BIOS, or when the firmware's
variables cannot be written, it gets three, which `try b 2` changes to two. After that the machine
starts the confirmed slot.

`try` refuses the active slot, an `incomplete` one, and one with no root or no kernel on the ESP.

### Rolling back

**A trial that fails** goes back by itself, and a notice says so at the next login.

**To leave a trial yourself**, restart, stop the menu's countdown, and pick the entry whose comment
begins `The confirmed version`. The state then says `abandoned`.

**To go back after the new version was kept**, press *Start This Version Next Time* on the **System
Versions** page, or put the other slot on trial:

```bash
sudo kdos-bootctl try a
sudo reboot
```

You can do this from a console, `Ctrl+Alt+F2`. Files in `/home` and the shared directories stay as
they are. Accounts, passwords and `/etc` are the ones that slot had.

### Booting the other slot once

With no trial going on, pick `KDOS <version> (slot <X>)` in the boot menu. It starts that slot this
once, and changes nothing. An `incomplete` slot has no entry.

### Adding slot B to a machine installed with one root

**This has not been tried.** Keep the live medium at hand.

1. Make a filesystem at least as large as the running root, and copy the system into it. **`mkfs.ext4`
   erases the partition you name:**

   ```bash
   sudo mkfs.ext4 /dev/<partition>
   sudo mkdir -p /mnt/b
   sudo mount /dev/<partition> /mnt/b
   sudo rsync -aHAX -x --numeric-ids / /mnt/b/
   ```

   `-x` leaves other filesystems out. `/home` must be one of its own if both slots are to use it.

2. In `/mnt/b/etc/fstab`, make the root line name the new filesystem, and its type.

3. Record the slot, and put its kernel on the ESP:

   ```bash
   sudo blkid -s UUID -o value /dev/<partition>
   sudo kdos-bootctl set-slot b <filesystem-uuid> [<luks-uuid>]
   sudo kdos-bootctl deploy /mnt/b b
   ```

   Give the LUKS UUID when the slot is in an encrypted container of its own. Running `set-slot`
   again without it records the slot as unencrypted.

`deploy` ends with a line such as `slot b boots 7.4.0 from EFI/kdos/b`. Then
[put slot b on trial](#putting-a-slot-on-trial-by-hand).

## Tips

- `findmnt /sys/firmware/efi/efivars` shows whether `try` can use `BootNext`.
- A word you add to the first `/KDOS` entry of `limine.conf` is kept. One added to another entry is
  lost.
- `deploy` writes nothing when the ESP has no room for a second kernel. The installer's own ESP has; a
  small one you reused may not.
- The two slots keep separate settings. What you change in `/etc` after an update is not in the other
  slot until the next one.

## Troubleshooting

`status` says there is no boot state
: The machine has one root, or `/boot/efi` is not mounted. Check `findmnt /boot/efi`.

A trial is rolled back although the system worked
: The start was not confirmed. Look in `/run/kdos/bless/` a minute after you log in to see which mark
  is missing. `service status sysupdated` must show the daemon running, and `findmnt /boot/efi` the
  ESP.

An update was rolled back, and you want to know why
: Mount the failed slot, whose UUID `kdos-bootctl status` prints, and read
  `<mount>/var/log/messages`. If that start never reached the root, nothing is on the disk: pick the
  slot's entry in the boot menu and watch where it stops.

`try` says the slot has no kernel on the ESP
: Mount its root and run `sudo kdos-bootctl deploy <its root> <slot>`.

On BIOS the menu keeps leading with a kernel that dies at once
: No attempt is counted, because the kernel never reached its initramfs. Pick the confirmed slot's
  entry by hand.

The start stops at `UNLOCKING` after a change of slot
: The slot's container is recorded wrongly. Compare `crypt_a` and `crypt_b` with
  `blkid -t TYPE=crypto_LUKS`, from the rescue shell or the live medium, and record it again:
  `sudo kdos-bootctl set-slot <x> <filesystem-uuid> <luks-uuid>`.

The first start says it cannot read the other slot's data
: That slot is in a closed encrypted container. Open it, then run
  `sudo kdos-bootctl carry-data --rescue`.

## Known gaps

- [Going back does not take shared data back](../../kdos/06-reference/known-gaps.md#going-back-does-not-take-shared-data-back)
- [The first start after an update may not bring every file at once](../../kdos/06-reference/known-gaps.md#the-first-start-after-an-update-may-not-bring-every-file-at-once)
- [Without automatic login, a desktop that breaks only after a login is not rolled back](../../kdos/06-reference/known-gaps.md#without-automatic-login-a-desktop-that-breaks-only-after-a-login-is-not-rolled-back)
- [Per-slot kernels have been booted on virtual firmware only](../../kdos/06-reference/known-gaps.md#per-slot-kernels-have-been-booted-on-virtual-firmware-only)
- [A root filesystem on LVM has been booted only in a virtual machine](../../kdos/06-reference/known-gaps.md#a-root-filesystem-on-lvm-has-been-booted-only-in-a-virtual-machine)

## See also

- [kdos-bootctl](../../kdos/04-programs/kdos-command.md#kdos-bootctl): every verb
- [A/B root slots](../../kdos/02-user-guide/installation.md#ab-root-slots): what the installer sets up
- [Recovering an unbootable system](recovering-an-unbootable-system.md): when neither slot starts
- [Updating](updating.md), [Encrypted root](encrypted-root.md), [LVM and RAID](lvm-and-raid.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 404.* Previous: [403. Microcode and firmware](microcode-and-firmware.md) · [Contents](../README.md) · Next: [405. Live persistence](live-persistence.md)
