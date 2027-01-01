# A/B slots and rollback

A/B slots let you try a system update and still have the system you were running to go back to.
An installed KDOS machine can keep two complete copies of the system, called **slot A** and
**slot B**. An update is written into the slot you are not running, and the machine then starts
that slot on trial. If that boot is not confirmed, the next boot starts the old slot again,
exactly as it was. Your files in `/home` are shared by both slots.

This page is for anyone who administers an installed machine. It covers:

- how to read which slot is running;
- what the installer sets up;
- how to put an update on trial;
- how to roll an update back;
- what to check when a slot will not boot or will not be kept.

This page gives the procedures. The mechanism behind them is explained in the architecture book:

- [A/B slot selection](../../kdos/03-architecture/boot-and-init.md#ab-slot-selection) explains
  how the initramfs (the small system that runs before the root filesystem is mounted) counts
  attempts.
- [One kernel per slot](../../kdos/03-architecture/boot-and-init.md#one-kernel-per-slot) explains
  why each slot has its own kernel.
- [One boot through BootNext](../../kdos/03-architecture/boot-and-init.md#one-boot-through-bootnext)
  explains how a UEFI trial uses `BootNext`. UEFI is the firmware that starts a modern PC, and
  `BootNext` is the UEFI setting that names what to start on the next boot only.

## Installation

This section says which program does what, and what the installer prepares on the disk.

### The programs

- **[`kdos-bootctl`]{.idx}** is the command everything here belongs to. It is one of the names of
  the `ksvc` binary in [kdos-tools](#port-kdos-tools) (`/usr/bin/kdos-bootctl` is a link to
  `/usr/sbin/ksvc`). The image build copies it into the initramfs, where `kdos-bootctl select`
  decides which root to boot. A root here is a root filesystem, the one that holds a whole
  system, so each slot has its own.
- **`kdos update apply`**, from the same port, is what writes the inactive slot, the one you are
  not running.
- **[kdos-sysupdated](#port-kdos-sysupdated)** is the root daemon (a background program) that
  confirms a boot and serves the slots to the desktop. Discover, the desktop's software centre,
  installs an update through it.
- **System Versions**, a page of System Settings from [kcm-kdos-system](#port-kcm-kdos-system),
  uses the same daemon to show both slots and to start the other one next time.

### What the installer sets up

The installer, [kdos-installer](#port-kdos-installer), sets a machine up for slots whenever the
install has an [ESP]{.idx term="EFI system partition"}. The ESP is the
[EFI system partition](../../kdos/06-reference/glossary.md#esp), the partition that holds the
files the machine boots from. On it the installer writes:

- slot A's kernel and initramfs, into `EFI/kdos/a/`;
- the first boot state, the file that records the slots (see [The boot state](#the-boot-state));
- `kdos_slot=a` and `bootstate=UUID=<esp>` on each `/KDOS` entry of the boot menu.

On the **A/B layout** it makes the second slot as well. That layout is what the erase plan (the
installer's plan that erases the whole disk) under LVM gives a disk with room for it. LVM (the
Logical Volume Manager) divides disk space into named volumes, collected in a volume group. The
layout is one volume group, `kdos`, holding:

- `root_a` and `root_b`, one root for each slot;
- a `swap` volume, when swap was asked for;
- `home`, the rest, which both slots mount at `/home`.

Each slot is sized at the largest of three figures, rounded up to a whole GiB:

- the size of the install and half as much again, so an update has room to grow;
- 30 per cent of the space left after the swap;
- 11 GiB, room for the next release with the largest native group (see
  [The A/B layout](../../kdos/04-programs/kinstall.md#the-ab-layout)).

The home takes the rest and is at least 4 GiB. Two slots therefore need a disk of about 26.5 GiB
with no swap and 30.5 GiB with the default 4 GiB swap.

The installer then prepares slot B:

1. It fills slot B with a copy of slot A as it stands at the end of the install, accounts and
   accent included.
2. It gives slot B its own kernel pair under `EFI/kdos/b/`.
3. It writes each slot's `release` record beside its kernel.
4. It records both slots in the boot state.

A disk too small for two slots gets `root_a` alone, holding the home as well, and no second slot.

### When the slot commands run

A boot's decision has two halves, and each runs at a set point of every boot. `select` runs in the
initramfs and chooses the root. `mark-good` runs once the boot has been confirmed.
`/etc/init.d/46_sysupdated.sh` supervises kdos-sysupdated, which runs `mark-good`.

The live medium has no slots and no boot state. Everything on this page applies to an installed
machine only.

## Configuration

### The boot state

The boot state is the record of which slot the machine starts, which slot is on trial and what
happened to the last trial. It is one file on the ESP, `EFI/kdos/bootstate`, which is
`/boot/efi/EFI/kdos/bootstate` on the running system. No file in the tree ships it; the installer
writes the first version:

<!-- kfs:include src/system/kinstall-core/install.c lines=4985-4998 pin=b1dc957c4373 -->

`slot_b` is empty unless the installer made the A/B layout. `kdos-bootctl` writes every later
version, under a header of its own
(`Written by kdos-bootctl; the initramfs reads it before it mounts a root filesystem.`), and adds
five keys:

| Key | Holds |
|---|---|
| `bootnext` | Empty except during a UEFI trial, when it reads `yes` |
| `armed` | The kernel's boot id of the boot that armed the trial |
| `failed` | The slot whose last trial ended without being confirmed, until the next `try`, a confirmation or an `unfill` of that slot clears it |
| `abandoned` | The slot whose trial was set aside by picking the confirmed slot at the boot menu; cleared the same way and never reported as a failure |
| `unfilled` | The slot an update has begun writing and not yet deployed, until `kdos-bootctl deploy` into it clears it |

A state file with all of its keys looks like this:

```text
slot_a   = c55c90d8-b72a-4e05-b729-bbd60388a06a
slot_b   = a5549778-64ed-4a32-88a1-bde080ddba46
crypt_a  =
crypt_b  =
active   = a
try      = b
attempts = 1
bootnext = yes
armed    = 1b0e4c52-6c8f-4b8e-9a51-2f1d7b0c9e3a
failed   =
abandoned =
unfilled =
```

The keys are described in
[A/B slot selection](../../kdos/03-architecture/boot-and-init.md#ab-slot-selection).

Edit the file only through `kdos-bootctl`, because a save from a text editor can be lost in a
power cut. The ESP is FAT and has no journal, so `kdos-bootctl` takes each step itself: it writes
a temporary file, `fsync`s it (asks the kernel to put it on the disk), renames it, then `fsync`s
the renamed file and `syncfs`es the ESP. A directory `fsync` alone is not enough there: on Linux's
vfat the entry a rename reuses is written through the renamed file's inode, so an editor's save
can reach the disk as a zero-length file after a power cut.

A file `kdos-bootctl` cannot parse is treated as absent, which boots the `root=` of the menu
entry.

### The ESP layout

Each slot has a directory of its own on the ESP, and a few other files there are shared by both
slots. This table lists what each path holds and which program writes it.

| Path on the ESP | Holds | Written by |
|---|---|---|
| `EFI/kdos/a/vmlinuz`, `EFI/kdos/a/initramfs.cpio.gz` | Slot A's kernel and initramfs | [`kinstall`]{.idx}, then `kdos-bootctl deploy` |
| `EFI/kdos/b/…` | Slot B's | `kinstall` on the A/B layout, then `kdos-bootctl deploy` |
| `EFI/kdos/<slot>/release` | The identity of the root that slot holds: `VERSION`, `BUILD_ID`, `BUILD_DATE`, `TREE` and `TREE_TIME` from its `/etc/kdos-release`. The other slot is not mounted when a session asks what it holds, so `kdos-bootctl status`, System Versions and the rollback notice read this file | `kinstall` for each slot it fills, then `kdos-bootctl deploy` |
| `EFI/kdos/bootstate` | The boot state | `kinstall`, then `kdos-bootctl` |
| `limine.conf` | The menu; its `/KDOS` entries follow the state | `kinstall`, then `kdos-bootctl` |
| `EFI/kdos/trial/` | A copy of the ESP's `BOOTX64.EFI` (`BOOTIA32.EFI` on 32-bit firmware) and a trial `limine.conf`, during a UEFI trial only; removed when the trial ends | `kdos-bootctl try` |
| `EFI/kdos/keymap` | One line: the console map (`/etc/keymap`) that the initramfs loads before the disk passphrase prompt, shared by both slots | `kinstall`, then kdos-settingsd when the keymap changes and at its start |
| `EFI/kdos/memtest.efi`, `EFI/kdos/wallpaper.png`, `EFI/kdos/font.bin` | The memory test, the menu's backdrop and its typeface, shared by both slots; each only when the installer finds its source | `kinstall` |

Which lines of the menu `kdos-bootctl` rewrites is covered on
[Boot menu and kernel parameters](boot-menu-and-kernel-parameters.md#what-kdos-bootctl-rewrites).

### Where each half runs

The first half of the decision, choosing the root, runs in the initramfs. Its `BOOT SLOT` stage
does five things:

1. It mounts the ESP.
2. It asks `select` for the root, and `crypt` for that root's container (the encrypted volume the
   root is inside, when there is one).
3. It asks `kdos-bootctl hibernate claim` whether a hibernated session is waiting for this slot and
   kernel, and drops the note of one that is not.
4. It reads the console map for the passphrase prompt from `EFI/kdos/keymap`.
5. It unmounts the ESP again.

The `\$` in this excerpt is the generator's escaping:
the init is written by a heredoc (a block of text inside a shell script), and the generated script
has a plain `$`.

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=923-1004 pin=43d3eabd9515 -->

The second half, confirming the boot, runs in the started system. A boot is **confirmed** (kept as
the slot to start from now on) by two marks, both files owned by root under `/run/kdos/bless/`.

`rcS` is the script that starts the system's services at boot. The end of `rcS`, after every
service script has run, writes the first, `userspace`:

<!-- kfs:include fs/etc/init.d/rcS lines=243-267 pin=3289d07c7bfa -->

The second, `graphical`, is written by kdos-sysupdated once the desktop has been up for a minute.
What counts as the desktop being up depends on the machine:

- **After a login.** `/etc/xdg/autostart/kdos-session-good.desktop` runs `kdos-notice --bless`
  in the last autostart phase. Once the Plasma shell (the program that draws the desktop) has
  answered for a minute, it calls
  `io.kdos.Slots1.Bless`. polkit, the service that decides who may ask a root daemon for what,
  grants that call to the active local session only.
- **At the login screen.** On a machine where SDDM (the login screen) logs nobody in
  automatically, the login screen staying up for a minute earns the same mark. A desktop that
  breaks only after someone logs in is therefore kept; the way back is
  **System Versions > Start This Version Next Time** on the other slot.
- **Once someone has logged in to a graphical session during a boot,** only the session's own
  `Bless` counts, so a login screen that came back because the session crashed confirms nothing.
  A console login, on a text or serial terminal, is not a graphical session: the login screen
  still earns the mark after one, so checking a trial from the console does not roll it back.
- **With no display manager** (the program that shows the login screen) started by
  `/etc/inittab`, there is no graphical half to wait for, and the first mark alone is enough.

With both marks present, kdos-sysupdated runs `kdos-bootctl mark-good` once and writes
`/run/kdos/bless/confirmed`. Otherwise one mark alone confirms nothing: a slot whose services
start but whose desktop does not still spends its attempt and is rolled back.

A `mark-good` in the same boot that armed a trial leaves the trial as it is. An update applied
within the first minute of a boot has already called `try`, and `mark-good` recognises that case
by the `armed` boot id.

## Usage

This section shows how to read the slots, add a second slot, take an update, try a slot by hand
and go back to the slot you had.

Every `kdos-bootctl` command below that changes the state needs root, so run it with `sudo`. The
reason is that the ESP is mounted with `umask=0077`, which lets only root read and write its
files.

Run as an ordinary user, `kdos-bootctl status` and `kdos-bootctl status --json` print copies of
the state instead. kdos-bootctl publishes those copies in `/run/kdos` (`bootstate.txt` and
`bootstate.json`) each time it writes the state. With no copy there, `status` says the boot state
is readable by root alone.

### Reading the state

These two commands print which slot is running, what the other slot holds and whether a trial is
in progress. The first prints text; the second prints the same state as JSON:

```bash
sudo kdos-bootctl status
sudo kdos-bootctl status --json
```

The text form prints, in order:

1. One `slot <x>` line for each slot that has a root: the version it holds and its state, one of
   `running`, `confirmed`, `armed`, `trial`, `visiting`, `incomplete`, `failed`, `abandoned` or
   `inactive`. `visiting`, printed `visiting (this boot only)`, is a slot picked at the boot menu
   when it is neither confirmed nor on trial.
2. A line for each problem recorded:
   - `failed` when a trial ended without being confirmed;
   - `abandoned <x>: set aside at the boot menu` when a trial was left by picking the confirmed
     slot;
   - ``unfilled <x>: an update stopped while writing this slot. The next update writes it again; to
     write it at once, run kdos update apply --mount as root`` when an update began writing a slot
     and did not finish. That slot's state is `incomplete`, whatever else is recorded for it.
3. The active slot and its filesystem UUID, then the other slot. On a machine installed with one
   root, the `other` line reads `other    none: this machine has one root and no rollback`.
4. The [LUKS]{.idx} (encrypted disk) container of each slot that has one.
5. The kernel version each slot boots from the ESP.
6. The trial in progress, if any. With none, the last line is
   `trying   nothing — this slot is confirmed good`, or
   `trying   nothing — this boot was picked from the menu; the next boot starts <active>` when
   the running slot is visiting.

A third command lists the boot entries:

```bash
kdos-bootctl list --json        # the boot entries, one per slot, in the shape `bootctl list --json` prints
```

The same state is on the System Versions page in System Settings, which lists both slots with the
version, build date, tree commit and kernel each holds.

The JSON form carries the same state as one object, starting
`{"configured": true, "active": "a", "trying": null, "attempts": 0, "bootnext": false, …}`, with
`"failed"`, `"abandoned"` and `"unfilled"` each naming a slot or `null`. A machine installed with
one root is `"configured": true` with `"slot_b": ""`.

When there is no state to print, `status` says why:

- **No boot state.** The text form prints
  `no boot state at /boot/efi/EFI/kdos/bootstate — this machine has one root and no rollback`, the
  JSON form prints `{"configured": false}`, and both exit 1.
- **The ESP not mounted at `/boot/efi`,** as in the emergency shell. The text form prints
  `the ESP is not mounted at /boot/efi,
  so the boot state cannot be read; mount /boot/efi` instead.
- **On the live medium,** where `/` is an overlay. The text form prints
  `this is the live medium — it has no boot state and no slots; install
  KDOS for A/B updates and rollback` and the JSON form `{"configured": false, "live": true}`.

### Adding slot B to a machine installed with one root

The installer makes slot B itself on the A/B layout. A machine installed with one root can be given
a second on another disk or partition by hand. You make a filesystem, copy the system into it and
record it in the boot state.

1. Make slot B's filesystem, on a partition or logical volume at least the size of the running
   root, for example:

   ```bash
   sudo mkfs.ext4 /dev/<partition>
   ```

2. Mount it, for example at `/mnt/b`, and copy the running system into it:

   ```bash
   sudo mkdir -p /mnt/b
   sudo mount /dev/<partition> /mnt/b
   sudo rsync -aHAX -x --numeric-ids / /mnt/b/
   ```

   `rsync` copies a directory tree, and these are the flags of the installer's own copy into slot B
   (`do_slotb` in `src/system/kinstall-core/install.c`). `-x` keeps the copy on the root
   filesystem, so `/boot/efi`, `/proc`, `/sys`, `/dev`, `/run`, `/tmp` and `/mnt/b` itself stay
   out. A `/home` on a filesystem of its own stays out too, and both slots then mount it.
3. Correct the copy's mount table. The copy carries slot A's `/etc/fstab`, the file that lists the
   filesystems to mount at boot, and its root line names slot A's filesystem by UUID and type.
   Edit `/mnt/b/etc/fstab` so that line names slot B's filesystem, and its type if it differs.
4. Read the UUIDs and record the slot. A UUID is the identifier a filesystem or container is found
   by, and `blkid` prints it. The second UUID is needed only when slot B is inside its own LUKS
   container; the first is always the filesystem's:

   ```bash
   sudo blkid -s UUID -o value /dev/<partition>
   sudo kdos-bootctl set-slot b <filesystem-uuid> [<luks-uuid>]
   ```

5. Put slot B's kernel on the ESP: `sudo kdos-bootctl deploy /mnt/b b`.

Three things about `set-slot` are useful to know:

- With fewer arguments it prints `usage: kdos-bootctl set-slot <a|b> <uuid> [<luks-uuid>]` and
  exits 2.
- It rewrites the slot's container every time it runs, so running it again without the LUKS UUID
  records the slot as unencrypted.
- It also regenerates the menu. The menu gains a `KDOS <version> (slot B)` entry, commented
  `The other version, for one boot; nothing changes`, once slot B has a kernel
  and the release record `deploy` writes beside it on the ESP.

`deploy` reports that kernel as `slot b boots 7.3.9 from EFI/kdos/b`. Until then, `try b`
refuses with
`` bootctl: slot b has no kernel on the ESP — run `kdos-bootctl deploy <its root> b` first ``.

This procedure is untested: no machine has been given its second slot by hand this way, and a
second slot inside a LUKS container of its own has not been booted. Keep the live medium at hand
the first time you try it.

### Updating through the inactive slot

An update goes into the inactive slot, the one you are not running, so the running system stays
as it is while the new version is written and tried.

From the desktop, Discover shows a KDOS update beside the applications' and installs it into the
inactive slot; its **Restart to update** button reboots into it. The same from a terminal:

1. Fetch and see what is offered: `sudo kdos update fetch`, then `kdos update check`.
2. Run `sudo kdos update apply --mount`. `--mount` mounts the inactive slot at
   `/run/kdos/slot-<x>` for this run and unmounts it when the run ends, Ctrl-C included. Without
   it, `apply` uses the slot where it is already mounted and refuses when it is not. The notes
   under this list say what `apply` does in each case.
3. Reboot. The candidate (the slot on trial) boots; once the boot is confirmed, `mark-good` makes
   it the active slot.
4. Check the outcome: `sudo kdos-bootctl status`.

**How `apply` fills the slot.** `apply` fills the slot in one of three ways, called **lanes**:

- the signed **slot image** of the newer release, when one is published;
- otherwise the prebuilt packages of the signed **binhost** (the KDOS package server);
- with `--source`, a **build** from source on this machine.

It then finishes the slot in five steps:

1. It checks the slot with `kpkg check --all`; `kpkg` is the KDOS package manager.
2. It carries this machine's configuration into it (see below).
3. It records its version.
4. It runs `kdos-bootctl deploy` to put its kernel on the ESP.
5. It runs `kdos-bootctl try` to put the slot on trial.

When nothing is out of date it prints
`nothing to take: everything installed matches the ports tree` and puts nothing on trial.

**A slot that is being written.** Before any lane writes the slot, `apply` cancels a trial armed
on it and runs `kdos-bootctl unfill <x>`. A slot left half-written by a power cut or a cancel is
then recorded as `incomplete`, loses its boot menu entry, and is refused by `try` until an update
writes it again. When that mark cannot be written, `apply` stops with
`slot <x> could not be marked as being written` and records `build-failed`.

A slot that fails its `kpkg check` is marked `incomplete` the same way, and `apply` records
`slot-check-failed` with the packages the check found damaged. The next `apply` in the binhost or
source lane checks an incomplete slot before it writes anything and installs every damaged package
again, so a slot is never taken as it is and refused on every retry.

**An incomplete slot with nothing left to update.** When nothing is out of date but the slot is
still marked incomplete, `apply` finishes it without a trial:

1. It prints `slot <x> holds every package of <version> but was left incomplete; finishing it`.
2. It installs again any package the first check finds damaged, then checks the slot, carries
   the configuration, records the version and deploys its kernel (which clears the mark and brings
   back its boot menu entry).
3. It ends with
   `slot <x> is complete again and holds <version>, the version running; nothing is tried`.

In both lines `<version>` is the version the slot records, the name System Versions and
`kdos-bootctl status` show.

**A dry run.** `kdos update apply --dry-run --mount` on an unmounted slot says what it would do
without mounting it. When the boot state marks that slot unfilled, it says `an update stopped while
writing it` and that `--mount` finishes it; a plain `--dry-run` refusal says the same.

**What the slot receives from this machine.** A slot is a whole root, and only `/home` (with the
pack store bound from it onto `/var/lib/kdos/packs`) is shared. Before a slot is armed, `apply`
carries the running root's configuration into it, file by file under `/etc`. A slot too small for the
image is refused before anything is written.

| The file in the running root | What the slot gets |
|---|---|
| Never edited: installed by a package, or shipped by a KDOS release that no package installed (`os-release`, `inittab`, the service scripts, the CA bundle), with the bytes the package database or the release's list in `/usr/share/kdos/etc-pristine/` gives | The slot's own copy, which is the newer default |
| Edited, or named by neither (the hostname as the installer wrote it, host keys, network profiles) | The running root's copy; a different copy the slot held is kept beside it as `<file>.kdos-new`, or as the hidden `.<file>.kdos-new` inside a directory whose name ends in `.d`, since a program that reads such a directory whole, as SDDM reads `sddm.conf.d`, would read a visible copy as configuration too |
| `passwd`, `group`, `shadow`, `gshadow`, `subuid`, `subgid` | Merged by name: every running entry, then every entry only the slot has, less the accounts the machine removed: those a list in `/usr/share/kdos/accounts-pristine/` names and the running root lacks. A slot armed by KDOS 0.2, which reads no list, gets no `kdos` back, because the slot image's account files leave out the live account; a system account the owner removed comes back through 0.2's carry, locked |
| `/etc/service.disabled/sshd`, deleted because you switched the SSH server on | Deleted there too, so the server stays on |
| `fstab` | The running root's, with the slot's own root line; every absolute mount point it names, `/boot/efi` among them, is created in the slot where it is missing (mode 0755, owned by root), so the slot mounts the ESP and can confirm its boot |
| `kdos-release`, `mtab`, `ld.so.cache`, `udev/hwdb.bin` | The slot's own, never carried |

Machine state under `/var` follows as whole trees:

- the world set;
- the origin of each package (`/var/lib/kdos/origin`);
- the installer's records of boxed applications still to build and groups still to install
  (`apps-pending`, `groups-pending`);
- D-Bus's machine ID;
- Bluetooth pairings;
- AccountsService;
- SDDM's state;
- the ALSA mixer;
- NetworkManager's leases;
- the users' crontabs;
- `/root`.

A `carry = <path>` line in `/etc/kdos/update.conf` adds a path of your own. After the switch,
`kdos update notes` lists every file where the new version's default and this machine's copy
differ, and so does `find /etc -name '*.kdos-new'`.

A slot armed by KDOS 0.2, whose carry reads no release list, holds 0.2's copy of every file under
`/etc` that no package installed, with the new one beside it. Its initramfs settles it on the first boot, before
init starts: each kept file that is still 0.2's default takes the new copy, and only the rest stay
as pairs (see
[Settling a slot's `/etc`](../../kdos/03-architecture/boot-and-init.md#settling-a-slots-etc)).

The record of grafted data packs is not carried. It is `pack-manifest` in the shared pack store,
and kdos-packd grafts what it names into the slot it starts in (see [Packs](packs.md)).

`kdos update apply --in-place` updates the running root instead and gives up the rollback. The
whole update procedure, its tree and its keys are on [Updating](updating.md#applying-an-update).
No published release's update has yet been applied to an installed machine
([Known gaps](../../kdos/06-reference/known-gaps.md#no-published-releases-update-has-been-applied-to-an-installed-machine)).

### Putting a slot on trial by hand

A trial starts a slot without yet making it the one the machine keeps. `kdos update apply` arms
one for you; this command arms one yourself, here for slot B:

```bash
sudo kdos-bootctl try b        # or: try b 2, on a menu-led trial
```

A trial runs in one of two ways, depending on whether `try` can write UEFI variables, the settings
the firmware stores.

**With UEFI variables available,** `try` arms one boot through `BootNext` and prints
`will boot slot b once, through UEFI BootNext; any boot after that one that has not confirmed it rolls back to a`.
What follows:

- The firmware starts a load option labelled `KDOS update trial`, which loads
  `EFI/kdos/trial/BOOTX64.EFI` and its trial menu, whose `default_entry` is
  `KDOS <version> (slot B)`.
- The main menu's `default_entry` stays on the confirmed slot.
- The main menu's `KDOS <version> (slot B)` entry is commented
  `The update, for one boot; then the confirmed version again` when slot B is newer than the
  confirmed slot. Newer means a later `TREE_TIME` in its `EFI/kdos/b/release`, or, where either
  record has no tree time, a version that sorts above. The entry is commented
  `This version, for one boot; then the confirmed version again` when slot B is older or equal.
- The candidate's entry ends in `panic=10`, unless the command line already sets `panic=`, so a
  candidate whose kernel panics restarts on its own.
- While the trial is armed, `status` reads
  `trying   b once, through UEFI BootNext — any boot after that one starts a`.
- When the candidate's boot reaches `mark-good`, it becomes the active slot, `EFI/kdos/trial/` is
  removed and the firmware is back on its usual boot order.

**Without UEFI variables,** `try` leads the trial from the menu, and the candidate gets a number
of attempts:

- On a [BIOS]{.idx} boot (the older PC firmware, which has no such variables) it prints one line,
  `will boot slot b up to 3 time(s), then roll back to a; a kernel that dies before its initramfs is left by picking the slot A entry at the boot menu`.
- On a UEFI boot whose firmware variables cannot be written, which includes one with `efivarfs`
  not mounted, that line follows `bootctl: no UEFI BootNext — slot b is led by the menu instead`.
  `efivarfs` is the filesystem through which Linux reads and writes UEFI variables. With
  `efivarfs` not mounted both are preceded by
  `bootctl: cannot write Boot0000: No such file or directory`.
- The menu's first entry is then commented `Try the update (slot B, KDOS <version>)`, or
  `Try this version (slot B, KDOS <version>)` for an older or equal slot, and `status` counts down
  `trying   b, 3 attempt(s) left`.

**What `try` refuses.** Each of these exits 1:

- the active slot (`bootctl: slot a is already active`);
- a slot with no root (`bootctl: slot b has no root filesystem`);
- a slot with no kernel on the ESP;
- an incomplete slot (``bootctl: slot b is incomplete — an update stopped while writing it; `kdos update apply`
  writes it again``).

**Cancelling a trial.** `sudo kdos-bootctl cancel` forgets a trial that has not had its boot yet,
the firmware's one-shot first and then the boot state, so the next boot starts the confirmed slot.
A trial the running boot is
part of is not cancelled: it ends by its confirmation or its rollback.

**From the desktop.** The System Versions page's **Start This Version Next Time** button arms the
same one-boot trial of the other slot, through kdos-sysupdated and polkit (`io.kdos.slots.try`).
Going back to an older or equal slot this way is no update, and the menu calls it this version.

### Rolling back

Rolling back means returning to the confirmed slot, the one the machine ran before the trial. A
trial that does not confirm rolls itself back.

On UEFI, the candidate gets one boot. That boot can fail to confirm in several ways: a panic, a
hang and a reset, a service that wedges `rcS`, a desktop that never comes up. When it is not
confirmed:

- the next boot starts the confirmed slot;
- the initramfs drops the candidate;
- the state records it as `failed`;
- the next session shows a notice that the update was rolled back.

On a menu-led trial, the boot after the last attempt starts the confirmed slot.

You can also set a trial aside yourself. To set a UEFI trial aside at its one boot, stop the trial
menu's countdown and pick its first entry, `KDOS <version>`, whose comment reads
`The confirmed version: picking it sets the update aside`
(`… sets the trial aside` when the candidate is older or equal).
That entry and the two below it carry `kdos_menu=trial`, which tells the initramfs the person
chose the confirmed slot. The state then records the candidate as `abandoned`, not `failed`, and
`kdos-bootctl status` and System Versions report it as in step 3 below.

To leave a menu-led trial before its attempts are spent:

1. Reboot and stop the menu's countdown.
2. Pick `KDOS <version> (slot <X>)`, where `<X>` is the confirmed slot. Its comment reads
   `The confirmed version: picking it sets the update aside`, or `… sets the trial aside` when the
   candidate is older or equal.
3. After the boot, `sudo kdos-bootctl status` reports
   `abandoned <x>: set aside at the boot menu` and
   `trying   nothing — this slot is confirmed good`. No notice says the update did not start, and
   System Versions shows the slot as "Set aside: you started the other version from the boot
   menu", with no banner.

A candidate that has already confirmed is the active slot. To go back to the other one, put it on
trial: `sudo kdos-bootctl try a`.

### Booting the other slot once

You can start the other slot for a single boot without putting it on trial. At the boot menu, pick
`KDOS <version> (slot <X>)` with no trial in progress. Its title names the release that slot
holds, and its comment reads `The other version, for one boot; nothing changes`. No attempt is
spent and the active slot does not change.

A slot recorded as `unfilled` has no such entry until an update writes it again.

## Tips

- **Check `efivarfs` before a `try` on UEFI.** `findmnt /sys/firmware/efi/efivars` shows whether
  `rcS` mounted `efivarfs`. Without it, `try` cannot arm `BootNext` and falls back to a menu-led
  trial.
- **A small ESP may not hold a second kernel.** The ESP the installer's erase plan creates holds
  several kernel and initramfs pairs. On a smaller ESP kept by the reuse plan, `deploy` refuses
  before writing anything when the pair will not fit. The installer measures this at install time:
  its log records the free space, and it warns when a second slot's kernel would not fit.
- **`deploy` checks the initramfs against the kernel.** It refuses an initramfs that carries no
  modules for the kernel beside it, and the slot keeps the kernel it had. The `linux` package's
  postinstall is what builds a root's `/boot/initramfs-kdos.cpio.gz`; see
  [A new kernel on an installed machine](initramfs-and-rescue.md#a-new-kernel-on-an-installed-machine).
- **A hand-added kernel parameter survives on the first entry only.** A word added by hand to the
  first `/KDOS` entry's command line survives every regeneration of the menu, and a word added to
  any other entry is dropped; see
  [What kdos-bootctl rewrites](boot-menu-and-kernel-parameters.md#what-kdos-bootctl-rewrites).
- **The two slots can hold different settings.** On the A/B layout `/home` and the pack store are
  shared, and everything else is per slot. An update carries `/etc` and the machine state forward
  when it arms a slot. Booting the other slot by hand, with no update between, boots that slot's
  own `/etc`, so a setting changed in one since the last update is not in the other.

## Troubleshooting

**`kdos-bootctl status` says there is no boot state.** Run it with `sudo`. If root sees none
either, check `findmnt /boot/efi`, which shows whether the ESP is mounted. A machine installed
without an ESP has one root and no slots.

**`kdos update apply` refuses: the slot is not mounted.** Any one of these gets past it:

- pass `--mount`;
- mount the inactive slot's filesystem (the UUID is in the message) and run it again;
- pass `--in-place`.

**`kdos update apply` refuses: this boot runs the slot on trial.** While a trial is running, the
other slot is the confirmed way back, and neither is written until the trial is confirmed or rolled
back. Wait for the confirmation:

- a minute into the session;
- or, on a machine SDDM does not log in automatically and before anyone has logged in to a
  graphical session, a minute at the login screen. A console login does not count as one.

If the refusal stays, check `ls /run/kdos/bless/`: `userspace` and `graphical` both present and no
`confirmed` means kdos-sysupdated has not run; see `service status sysupdated`.

**A trial is rolled back although the system worked.** The boot was not confirmed. Each of these
has to hold for a confirmation:

- The session must stay up for a minute with `kdos-session-good.desktop` in `/etc/xdg/autostart`,
  or, on a machine SDDM does not log in automatically and before any graphical login in that boot,
  the login screen must. A console login on a text or serial terminal does not stop it counting.
- kdos-sysupdated must be running.
- The ESP must be mounted too. With `bootstate=` on the command line and no readable state,
  `kdos-bootctl mark-good` exits 1 with
  `bootctl: the command line names a boot state and <path> cannot be read — is the ESP mounted?`,
  and `findmnt /boot/efi` shows whether it is.

`/run/kdos/bless/` after a minute shows which mark is missing.

**A slot reads `incomplete`.** An update began writing it and did not finish. Run
`sudo kdos update apply --mount` again; the next lane to write the slot clears the mark when it
deploys the kernel.

**`try` refuses: slot has no kernel on the ESP.** Run `sudo kdos-bootctl deploy <its root> <slot>`
with the slot's root mounted, then `try` again.

**An update was rolled back.** Three places report it:

- `sudo kdos-bootctl status` shows `trying   nothing — this slot is confirmed good` with the old
  slot active, and the candidate `failed`.
- `kdos update notes` then begins `KDOS <old>, went back from <new>`.
- `plasma-welcome --pages 90-WhatsNew.qml`, which **Release Notes** in the application menu runs,
  says `KDOS went back to <old>; <new>, in the other slot,
  did not start or was not kept.`

What's New does not open by itself here: no login on `<new>` was confirmed, so this account's
recorded version is still `<old>`.

To find out why the candidate failed, read its logs from that boot. They exist only if the
candidate reached its own root; in that case, mount the candidate. `/run` is a tmpfs (a filesystem
kept in memory), so the `/run/kdos-init.<name>.log` files of that boot are gone; its system log is
in `<mount>/var/log/messages`. A boot that never reached the root left nothing on disk. For that
case, boot the candidate's `KDOS <version> (slot <x>)` entry and watch the splash, or use the
verbose entry, to see where it stops.

**A candidate kernel dies before its initramfs on a BIOS machine, and the menu keeps leading with
it.** Limine, the boot loader that shows the menu, counts nothing, so no attempt is spent. Pick
the confirmed slot's `KDOS <version> (slot <x>)` entry by hand.

**The boot stops at `UNLOCKING` after a switch of slot.** The slot's container is recorded in the
state as `crypt_a` or `crypt_b`. Check it against `blkid -t TYPE=crypto_LUKS` from the rescue shell
or the live medium, and record it again with both UUIDs:
`sudo kdos-bootctl set-slot <x> <filesystem-uuid> <luks-uuid>`.

## Known gaps

- [Per-slot kernels have been booted on virtual firmware only](../../kdos/06-reference/known-gaps.md#per-slot-kernels-have-been-booted-on-virtual-firmware-only)
- [No published release's update has been applied to an installed machine](../../kdos/06-reference/known-gaps.md#no-published-releases-update-has-been-applied-to-an-installed-machine)
- [A root filesystem on LVM has been booted only in a virtual machine](../../kdos/06-reference/known-gaps.md#a-root-filesystem-on-lvm-has-been-booted-only-in-a-virtual-machine)
- [A disk-encryption key is typed, not sealed in the TPM](../../kdos/06-reference/known-gaps.md#a-disk-encryption-key-is-typed-not-sealed-in-the-tpm)

## See also

- [A/B slot selection](../../kdos/03-architecture/boot-and-init.md#ab-slot-selection): counting,
  confirming, one kernel per slot, `BootNext`
- [A/B root slots](../../kdos/02-user-guide/installation.md#ab-root-slots): what the installer
  sets up
- [Discover](../../kdos/04-programs/discover.md): installing a system update from the desktop
- [kdos update](../../kdos/04-programs/kdos-command.md#kdos-update) and
  [kdos-bootctl](../../kdos/04-programs/kdos-command.md#kdos-bootctl)
- [Keeping it current](../../kdos/02-user-guide/administration.md#keeping-it-current)
- [Boot menu and kernel parameters](boot-menu-and-kernel-parameters.md): the `KDOS <version> (slot <x>)`
  entry and what `kdos-bootctl` rewrites in `limine.conf`
- [The initramfs and the rescue shell](initramfs-and-rescue.md): the initramfs each slot boots,
  and the shell it opens when a slot's root cannot be found
- [Recovering an unbootable system](recovering-an-unbootable-system.md): finding where a boot
  stopped and repairing it from the live medium
- [Updating](updating.md): checking, fetching and applying an update into the inactive slot
- [Encrypted root](encrypted-root.md): a LUKS root, and an encrypted second slot
- [LVM and RAID](lvm-and-raid.md): volume groups and arrays, and the slots' logical volumes

<!-- book-nav -->
---

*Part XVI. System administration, chapter 402.* Previous: [401. Microcode and firmware](microcode-and-firmware.md) · [Contents](../README.md) · Next: [403. Live persistence](live-persistence.md)
