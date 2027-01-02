# Live persistence

A live session, KDOS running straight from its USB stick, keeps your changes in memory and loses them at
power-off. A [persistence store]{.idx} keeps them: a partition labelled `KDOS_PERSIST`, which the next
start uses as the writable layer of the live system's [overlay]{.idx}. This page shows how to make a store,
start past it, empty it and remove it.

How the boot uses the store is in
[The live medium and persistence](../../kdos/03-architecture/boot-and-init.md#the-live-medium-and-persistence).

## Installation

Persistence is part of the live medium. The command is `kdos persist`, from [kdos-tools](#port-kdos-tools).
An installed machine never looks for a store.

## Configuration

There is no file to edit. The boot finds the store by its label, `KDOS_PERSIST`, on any disk of the machine.
On the store, `upper/` holds what you changed and `work/` belongs to the overlay.

Keep only one store attached. With two, either may be used. `kdos persist` lists every one it finds.

## Usage

### Making a store on the boot stick

1. Boot `KDOS Live`.
2. Make the store in the free space after the image:

   ```bash
   sudo kdos persist create
   ```

   It shows the disk and asks you to type `yes` (`--yes` skips the question). It adds one
   [ext4]{.idx} partition after the last one, and changes nothing already on the stick:

   ```text
     disk       /dev/sda  (24G)
     partitions 3 now; the store is added after the last
     filesystem ext4, labelled KDOS_PERSIST
   ```

3. Reboot. The store is used from the next start, not in the session that made it.
4. Check it:

   ```bash
   kdos persist
   ```

   It says `in use by this session` and shows the free space.

A disc and a Ventoy stick cannot hold a store. If you started KDOS from one of them, name another disk, as
below.

### Making a store on another device

The store may be on a second stick or on an internal disk. Name the whole disk, not a partition:

```bash
sudo kdos persist create /dev/sdb
```

The store goes into the free space after the last partition. A disk with no partition table gets a GPT holding
only the store. A disk that is one whole filesystem is refused.

You can also use a partition you have already made. This erases what is on it:

```bash
sudo mkfs.ext4 -L KDOS_PERSIST /dev/sdb1
```

The filesystem must have extended attributes and hard links, so use ext4. The boot refuses vfat, exfat, ntfs,
iso9660 and squashfs.

Reboot with the device attached. While USB storage is still appearing, the boot waits for the store for up to
ten seconds, and then starts in memory.

### Booting without the store

Use this when a saved change stops the desktop from starting. Stop the boot menu's countdown and choose
`KDOS Live (clean session)`. That session runs in memory and leaves the store as it is.

### Undoing what the store holds

1. Boot `KDOS Live (clean session)`. `reset` refuses while the session is using the store.
2. Delete the saved changes. It asks you to type `yes`:

   ```bash
   sudo kdos persist reset            # everything
   sudo kdos persist reset --home     # your home directories only
   sudo kdos persist reset --system   # everything but the home directories
   ```

3. Reboot normally. What you reset is again as the image shipped it, files you had deleted included.

### Removing the store

1. Boot `KDOS Live (clean session)`.
2. Find the store, for example `/dev/sdb2`:

   ```bash
   sudo blkid -L KDOS_PERSIST
   ```

3. Take its label off. Without it, the boot does not find the store:

   ```bash
   sudo e2label /dev/sdb2 ""
   ```

4. To free the space too, delete the partition, naming the disk and the partition's number:

   ```bash
   sudo sfdisk --delete /dev/sdb 2
   ```

## Tips

- Shut down with `poweroff` or `reboot` and do not pull the stick out. The shutdown makes the store read-only
  first, which leaves it clean.
- Software you install with `kdos update install` goes into the store with everything else, and takes room
  there.

## Troubleshooting

**`create` says `a store already exists on …`.** Use that one, or
[remove it](#removing-the-store) first.

**`kdos persist` says `present, NOT in use by this session`.** You made the store in this session, or chose the
clean session, or the device took more than ten seconds to appear. Reboot with `KDOS Live`. For a slow
device, put the store on the boot stick, on an internal disk, or on a port that is not behind a hub.

**`kdos persist` says `refused: ntfs cannot hold an overlay upper`.** The filesystem is one the boot refuses.
Make it again with `sudo mkfs.ext4 -L KDOS_PERSIST <partition>`, which erases it. If it is on the stick you
started from, do that in another system.

**Every boot starts clean although the store is there.** Start `KDOS Live (verbose)`, which shows the reason on the
screen, such as `persistence store … would not mount` or a filesystem type it refuses.

**`create` says `sfdisk would not add a partition`.** There is no free space after the last partition, or the
disk has an MBR table with four primary partitions. Name another disk, or make a partition yourself.

**`create` says the new partition `did not appear and was not formatted`.** The partition exists but has no
filesystem yet. Do not run `create` again: it would add a second one. Start another system, not from this
stick, because KDOS cannot format a partition of the stick it runs from by name. There, find the stick's last
partition with `lsblk` and format it:

```bash
sudo mkfs.ext4 -m 0 -L KDOS_PERSIST /dev/sdX<n>
```

**Writes fail with `No space left on device`.** The store is full. `kdos persist` shows the free space. Reset
it, or make a larger one on another device.

## Known gaps

- [A live session cannot create a persistent box](../../kdos/06-reference/known-gaps.md#a-live-session-cannot-create-a-persistent-box)

## See also

- [kdos persist](../../kdos/04-programs/kdos-command.md#kdos-persist)
- [Keep what you change](../../kdos/02-user-guide/getting-started.md#keep-what-you-change)
- [Boot menu and kernel parameters](boot-menu-and-kernel-parameters.md)
- [The initramfs and the rescue shell](initramfs-and-rescue.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 405.* Previous: [404. A/B slots and rollback](ab-slots-and-rollback.md) · [Contents](../README.md) · Next: [406. Filesystems and fstab](filesystems-and-fstab.md)
