# Live persistence

A live KDOS session is the system running straight from the USB stick or disc it was written to,
before anything is installed. This page is for anyone who runs KDOS that way and wants to keep
what they change from one boot to the next.

In a live session the system image is read-only. Everything you change, from a file in your home
directory to a package you install, goes into a separate writable layer placed on top of it. The
two together are an [overlay]{.idx}: a Linux filesystem that shows a writable upper layer and a
read-only lower one as a single tree.

That upper layer is held in RAM, the machine's working memory, so it is lost at power-off. The
exception is a machine with a [persistence store]{.idx}. A store is a filesystem labelled
`KDOS_PERSIST` (`kdos persist create` makes it ext4) that holds the layer instead, so the changes
survive a reboot.

The page covers making a store, checking that the session is using it, booting past it, undoing
what it holds and removing it. It gives the procedures. The overlay is built by the
[initramfs](../../kdos/06-reference/glossary.md#initramfs), the small early-boot system that
mounts the real one. How it builds the overlay and what it requires of the store is explained in
[The live medium and persistence](../../kdos/03-architecture/boot-and-init.md#the-live-medium-and-persistence).

## Installation

Persistence is part of the live medium and needs nothing installed. Three pieces take part:

| Piece | From | Does |
|---|---|---|
| `kdos persist` | [kdos-tools](#port-kdos-tools) | Reports the store, makes one with `sfdisk`, `partx`, `losetup` and `blkid` from [util-linux](#port-util-linux) and `mkfs.ext4` from [e2fsprogs](#port-e2fsprogs), and resets one |
| The live path of the initramfs `init` | `script/phases/70_image/090_initramfs.sh` | Finds the store by its label at boot and uses it as the overlay's upper layer |
| `KDOS Live (clean session)` | `script/phases/70_image/110_iso.sh` | A menu entry that passes `nopersist` and ignores the store for one boot |

There is no service script.

An installed machine has no overlay and never looks for a store. The initramfs reads the label
only on the live path, which it takes when the kernel command line names no `root=UUID=`.

## Configuration

The store is configured by its label and nothing else. A label is a short name stored inside a
filesystem. No file names the store's device, and you do not have to edit anything for a store to
be used. At boot the initramfs asks `blkid`, the tool that reports the label and type of each
filesystem, for one labelled `KDOS_PERSIST`, and uses whichever answers.

The rest of this section shows the code that does each part, for readers who want to see it.

The decision is below, taken from the generated `init`. The `\$` you see is the generator's
escaping: the init is written by a heredoc (a block of text inside a shell script), and the
generated script has a plain `$`:

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1475-1547 pin=534689bd2caa -->

`find_persist` is the lookup. It asks for the label again every tenth of a second while USB storage
is still arriving. A stick is enumerated when the kernel has detected it and set it up, and a
store on a stick that is enumerated after the medium is found is still used:

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1165-1268 pin=4d82dbf65d60 -->

A store can be on the same disk the medium was found on. The medium's whole-disk mount keeps the
kernel from opening any partition on that disk, so such a store is mounted through a loop device
at the partition's offset. A loop device is a kernel device that presents a file, or a region of
a disk, as a disk of its own. `persist_dev` decides which way to mount:

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1270-1292 pin=cbb91ba467b9 -->

The store's mount is moved into the new root as `/mnt/persist`. The running session can then see
it, and the shutdown can remount it read-only by that name before it reboots:

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1614-1623 pin=3877b564d3c6 -->

On the store itself, the overlay uses two directories, which the initramfs creates when they are
missing:

- `upper/` holds the session's files.
- `work/` is overlayfs's own working directory.

`kdos persist create` makes the filesystem with no reserved blocks and the label, through a loop
device when the store is on the boot disk:

<!-- kfs:include src/system/kdos-tools/persist.c lines=1040-1063 pin=79e13633f0f1 -->

The menu entry that skips the store:

<!-- kfs:include script/phases/70_image/110_iso.sh lines=426-431 pin=2aed62e4ba8e -->

## Usage

### Making a store on the boot stick

This is the case where one USB stick carries both KDOS and the changes you make in it. The
`create` command below is run with `sudo`, because `kdos persist create` refuses to work unless it
is run as root.

1. Boot `KDOS Live`.
2. See what is there: `kdos persist`. With no store it prints `no persistence store`, followed
   by a reminder that the session's writes are in RAM and that `kdos persist create` makes a
   store.
3. Make the store in the free space after the image:

   ```bash
   sudo kdos persist create
   ```

   It names the disk, how many [partition]{.idx}s it has and the filesystem, and asks you to
   type `yes`:

   ```text
     disk       /dev/sda  (24G)
     partitions 3 now; the store is added after the last
     filesystem ext4, labelled KDOS_PERSIST

     Nothing already on /dev/sda is moved or rewritten: the store is
     made from the free space AFTER the last partition.

   Type yes to go ahead:
   ```

   Any other answer ends it with `kdos persist: not confirmed` and exit status 1; `--yes` (or
   `-y`) skips the question. After you confirm, the command works through these steps:

   - It appends one partition with `sfdisk --append` and never rewrites the existing entries.
   - It registers the new partition with the kernel, with `partx -a`.
   - It makes [ext4]{.idx} on it through a loop device
     (`making ext4 on /dev/sda4 through /dev/loop1...`).
   - It ends with `store ready on /dev/sda4 (5.0G).` and
     `It becomes the session's upper layer at the next boot.`
4. Run `kdos persist`. Until the next boot it reports `state    present, NOT in use by this session`.
5. Reboot. The store is used from the next boot, not the one that made it.
6. Run `kdos persist` again. It reports `state    in use by this session` and the free space,
   as `free     4.8G of 4.8G`. `findmnt /mnt/persist` shows the loop device the store is
   mounted through (`kdos persist` names the partition behind it), and `/` is an overlay whose
   `upperdir` is `/mnt/persist/upper`. Files written by root and by `kdos` in the session
   are there after the next reboot.

With no device named, `create` picks the disk the live system booted from. Two kinds of boot
medium cannot hold a store:

- **A disc.** A machine that booted the image from an optical drive, as a virtual machine with
  the ISO attached does, has `/dev/sr0` there. `kdos persist` says the boot medium is a disc and
  cannot hold a store, and `create` refuses it:
  `kdos persist: /dev/sr0 is read-only (a disc) — name a USB stick or disk`.
- **A Ventoy stick.** Ventoy runs the image as a file inside its own partition, through
  `/dev/mapper/ventoy`. Booted under UEFI the medium is that mapping. Under BIOS it is the
  stick's second-partition node, which Ventoy points at the same mapping. Under both firmwares
  the report says a Ventoy stick cannot take a KDOS store, and `create` refuses the medium, and
  the physical stick under it, with the same words.

In both cases, name a writable disk instead, as below. The Welcome tour's page offers each
writable USB stick that has nothing mounted and is not the Ventoy stick.

### Making a store on another device

The store can be on a second USB stick or on an internal disk. The label is what the boot looks
for, wherever it is.

1. Make it with `kdos persist`, naming the disk: `sudo kdos persist create /dev/sdb`. The new
   partition goes in the free space after that disk's last partition. A disk with no partition
   table is given a GPT (a GUID partition table) holding only the store
   (`partitions none; a GPT is written holding the store`). A disk formatted whole, with no
   partition table, is refused with its type named.
2. Or make one by hand on a partition you have already made:
   `sudo mkfs.ext4 -L KDOS_PERSIST /dev/sdb1`. Any Linux filesystem with extended attributes, hard
   links and file types in directory entries will do. The boot refuses vfat, exfat, ntfs, iso9660
   and squashfs. A FAT or exFAT label holds at most 11 characters, so `mkfs.vfat` and
   `mkfs.exfat` both fail on `KDOS_PERSIST` before such a store can exist, `mkfs.vfat` with an
   error about the label's length. An NTFS volume takes the label, and the boot refuses it.
3. Reboot with that device attached.

Keep one store attached. With two filesystems labelled `KDOS_PERSIST`, `blkid -L` answers with one
of them, and which one is not settled; `kdos persist` lists every one it finds after
`also`.

The boot may wait for USB storage before it concludes that there is no store. The rest of this
section describes that wait.

The initramfs asks for the label as soon as it has mounted the system image from the medium. It
keeps asking while USB storage is still arriving, which means either of these:

- a hub port holds a device that is not yet configured;
- a USB mass-storage interface has no disk beneath it. A new stick has no disk for about a
  second after it is enumerated, because usb-storage waits that long before it scans it.

A root hub is the hub built into the machine's USB controller. While a hub other than a root hub
is attached, the initramfs also waits until the set of USB devices has stood still for one
second, since a hub shows nothing in the moment before it reports what is plugged into it.

The console shows `Waiting for USB devices to settle before looking for a persistence store...`
while it waits. The wait ends as soon as the store answers, and after 10 seconds at most, with
`USB storage still settling after 10s; no persistence store found`, after which the session runs
in RAM.

A boot with no USB storage pending and no external hub does not wait. It asks once, and
asks again straight away whenever the set of USB disks has changed since the ask before, because
the kernel creates a disk before it has read the disk's partitions.

### Booting without the store

Use this to run one session that does not use the store. It is the way past a change saved in the
store that stops the desktop from starting.

1. Stop the boot menu's countdown.
2. Choose `KDOS Live (clean session)`.

The command line gains `nopersist`, and the console shows
`nopersist: this session will not be saved` and `Mounting OverlayFS...`. The session runs in RAM,
its upper layer on a tmpfs (a filesystem held in memory), as with no store. The store is left
exactly as it was, and `kdos persist` reports it as `present, NOT in use by this session`.

### Undoing what the store holds

You can delete the changes a store has saved and keep the store itself. You can delete all of
them, only those under `/home`, or all but those under `/home`.

1. Boot `KDOS Live (clean session)`. `kdos persist reset` refuses while the session is writing to
   the store (`… is this session's upper layer and cannot be changed under it`).
2. Delete the saved changes, all of them or one part:

   ```bash
   sudo kdos persist reset            # everything in upper/
   sudo kdos persist reset --home     # upper/home only
   sudo kdos persist reset --system   # everything in upper/ but home/
   ```

   It names the store and what it removes, and asks you to type `yes`; `--yes` skips the
   question. It then mounts the store on a private directory under `/run` (through a loop device
   when the store is on the boot stick), empties what was asked and the overlay's `work/`,
   unmounts it and syncs. It ends with `reset /dev/sda4. The next persistent boot starts from it.`
3. Reboot normally. The overlay records a deleted file as a
   [whiteout](../../kdos/06-reference/glossary.md#whiteout), a marker in the upper layer that
   hides the file below it. Deleting a whiteout from `upper/` brings back the image's file it
   hid, so a reset system part is the system as the image shipped it.

### Removing the store

The boot finds a store only by its label, so taking the label off is enough to stop it being
used. Deleting the partition as well gives the space back.

1. Boot `KDOS Live (clean session)`, so that the session is not writing to the store.
2. Find the store's device with `sudo blkid -L KDOS_PERSIST`, for example `/dev/sdb2`.
3. Take the label off: `sudo e2label /dev/sdb2 ""` for an ext store. `kdos persist` then prints
   `no persistence store`, and the next boot shows `Mounting OverlayFS...` with no `(persistent)`
   and runs in RAM.
4. To free the space as well, delete the partition: `sudo sfdisk --delete /dev/sdb 2`, naming the
   disk and the partition's number.

## Tips

- Shut down (`poweroff` or `reboot`) rather than pulling the stick. The shutdown remounts the
  store read-only, which is what leaves it clean.
- `kdos persist create` refuses in each of these cases:
  - a store already exists anywhere the system can see
    (`kdos persist: a store already exists on /dev/sda4` and `remove it first, or use it as it is`,
    exit status 1);
  - no device is named and the system did not boot from a medium;
  - the device named is not a block device, the kind of device file a disk or a partition has;
  - the device named is a partition (it names the disk);
  - the device named is read-only;
  - the device named is one filesystem with no partition table;
  - it is not run as root.
- The console tells you which kind of boot you got. On a persistent boot from a stick holding its
  own store it shows `Persistent session on /dev/sda4 (ext4, through /dev/loop1)` and
  `Mounting OverlayFS (persistent)...`. A store on another disk has no `through` part, and a boot
  in RAM shows `Mounting OverlayFS...` alone.
- Software installed with `kpkg` in a persistent session is kept with everything else the session
  writes, in `upper/`.

## Troubleshooting

**`kdos persist` says `refused: ntfs cannot hold an overlay upper`.** The store's filesystem is one
the boot refuses by name. Remake it as ext4 (`sudo kdos persist create` after taking the label off
it, or `mkfs.ext4 -L KDOS_PERSIST` on the partition).

**`kdos persist` says `present, NOT in use by this session`.** One of three things is true:

- The store was made during this boot.
- The boot was a clean session (the report says so).
- The store is on a device that took more than 10 seconds to appear, which the console
  reports as `USB storage still settling after 10s; no persistence store found` (see
  [Making a store on another device](#making-a-store-on-another-device)).

Reboot with `KDOS Live`. For the last case, put the store on the boot stick, on an internal disk,
or on a port that is not behind a slow hub.

**The store is there, but every boot starts clean.** The initramfs prints why on the console. The
`KDOS Live` entries send it to the serial line, so to read it on the screen boot
`KDOS Live (verbose)`. The messages are `persistence store /dev/vda1 is ntfs, which cannot
hold an overlay upper`, `persistence store … would not mount`, or `nopersist: this session will
not be saved`. Check the type with `sudo blkid -L KDOS_PERSIST` and `sudo blkid <device>`, and remake a
store of the wrong type as ext4. When the overlay itself refuses the store, the session falls back
to RAM, and the console shows `Mounting OverlayFS (persistent)...` followed by
`Mounting OverlayFS...`.

**`kdos persist create` says `sfdisk would not add a partition`.** The lines after it are
`sfdisk`'s own reason. The usual one is no free space after the last partition on that disk, or an
MBR (the older kind of partition table, with room for four primary partitions) whose four primary
entries are taken. Name another device, or make a partition by hand and label it.

**`kdos persist create` says the new partition `did not appear`.** The partition was added to the
table, but the kernel has no device node for it yet, and no filesystem was made. The message names
the disk and tells you to reboot and then format the new partition as `kdos persist create` would
have:

1. Reboot.
2. Find the new partition, the last one on that disk: `lsblk /dev/sdX`.
3. Format it: `sudo mkfs.ext4 -m 0 -L KDOS_PERSIST /dev/sdX<n>`.

Running `kdos persist create` again instead would append a second partition, because the first
has no label for it to find.

**The desktop does not start after a change.** Boot `KDOS Live (clean session)`, then run
`sudo kdos persist reset --home` (a change to your settings) or `--system` (a change to the
system), as in [Undoing what the store holds](#undoing-what-the-store-holds).

**Writes fail with "No space left on device".** The store is full. `kdos persist` shows the free
space. Reset it or make a larger one on another device.

## Known gaps

- [A live session cannot create a persistent box](../../kdos/06-reference/known-gaps.md#a-live-session-cannot-create-a-persistent-box)

## See also

- [The live medium and persistence](../../kdos/03-architecture/boot-and-init.md#the-live-medium-and-persistence)
- [kdos persist](../../kdos/04-programs/kdos-command.md#kdos-persist)
- [Keep what you change](../../kdos/02-user-guide/getting-started.md#keep-what-you-change)
- [Boot menu and kernel parameters](boot-menu-and-kernel-parameters.md): the live medium's menu,
  its clean-session entry, and adding a parameter for one boot
- [The initramfs and the rescue shell](initramfs-and-rescue.md): looking inside the initramfs, and
  the shell it opens when a boot cannot finish

<!-- book-nav -->
---

*Part XVI. System administration, chapter 401.* Previous: [400. A/B slots and rollback](ab-slots-and-rollback.md) · [Contents](../README.md) · Next: [402. Filesystems and fstab](filesystems-and-fstab.md)
