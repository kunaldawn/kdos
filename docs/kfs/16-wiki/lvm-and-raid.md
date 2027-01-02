# LVM and RAID

[LVM]{.idx} pools disks into volume groups, and the volumes in a group can grow without repartitioning.
Software [RAID]{.idx} mirrors or stripes partitions across disks. This page covers the everyday tasks of both.
How the boot brings them up is in
[Activating volume groups](../../kdos/03-architecture/boot-and-init.md#activating-volume-groups).

## Installation

Nothing needs installing. The live medium and an installed system have
[lvm2](#port-lvm2), [thin-provisioning-tools](#port-thin-provisioning-tools) for thin pools and cached volumes,
and [mdadm](#port-mdadm).

The [initramfs](../../kdos/06-reference/glossary.md#initramfs) assembles the arrays and activates the volume
groups it finds. Two boot scripts then do the rest:

| Script | Does |
|---|---|
| [`/etc/init.d/03_lvm.sh`]{.idx} | Activates the groups of disks that appeared later, and on the live medium all of them. Checks and mounts their `/etc/fstab` entries and turns on their swap |
| [`/etc/init.d/51_mdmonitor.sh`]{.idx} | Runs `mdadm --monitor`, which writes a failed disk, a degraded array or a missing spare to the system log. Skips itself when there is no array |

**Plugging in a disk later is different for the two.** An array is assembled by itself. A volume group is not
activated: do it [by hand](#bringing-up-a-volume-group-plugged-in-later).

## Configuration

**[`/etc/lvm/lvm.conf`]{.idx}** is lvm2's own file with every setting commented out, so the defaults apply.

**[`/etc/mdadm.conf`]{.idx}** tells mdadm to scan every partition. It needs no `ARRAY` line, because arrays are
found by the record on their members. Add a `MAILADDR` or `PROGRAM` line to send the monitor's events somewhere
besides the system log.

## Usage

On the live medium, volumes and arrays you make are real, but your `/etc/fstab` edit lasts only as long as the
session, unless there is a [persistence store](live-persistence.md).

### Bringing up a volume group plugged in later

```bash
sudo vgchange -aay                    # activate every group
sudo lvs                              # list the volumes
sudo mkdir -p /data
sudo mount /dev/data/files /data      # each is /dev/<group>/<volume>
```

`sudo service status lvm` also lists the volumes.

### Making a volume group on a new disk

This erases the partition, so check with `sudo lsblk -f` that it is the right one.

1. Hand the partition to LVM, and make a group and a volume:

   ```bash
   sudo pvcreate /dev/sdb1
   sudo vgcreate data /dev/sdb1
   sudo lvcreate -n files -L 200G data
   ```

2. Make a filesystem on the volume:

   ```bash
   sudo mkfs.ext4 -L files /dev/data/files
   ```

3. Add it to `/etc/fstab`, as in
   [Adding a disk to fstab](filesystems-and-fstab.md#adding-a-disk-to-fstab).

Do not name the group `kdos`. That is the installer's name, and it refuses to install while another disk has a
group called that.

### Growing a volume and its filesystem

```bash
sudo vgs                                  # VFree is the space left in the group
sudo lvextend -r -L +50G data/files
```

`-r` grows the filesystem too. A mounted ext4 or xfs grows while in use. `lvreduce -r` shrinks ext4. xfs cannot
be shrunk.

On a machine installed with two slots the group `kdos` has no space left, because `/home` takes the rest. What
each volume holds is in [LVM](../../kdos/02-user-guide/installation.md#lvm).

### Building a mirror

1. Pick two partitions of the same size on two disks. What they hold is lost.
2. Create the array, and answer `y` to `Continue creating array`:

   ```bash
   sudo mdadm --create /dev/md0 --level=1 --raid-devices=2 /dev/sdb1 /dev/sdc1
   ```

   It also offers a write-intent bitmap, which makes the resynchronisation after a crash faster.

3. Follow the first synchronisation with `cat /proc/mdstat`, or wait for it with
   `sudo mdadm --wait /dev/md0`.
4. Make a filesystem on `/dev/md0` and add it to `/etc/fstab` by its UUID.
5. Start the monitor now. From the next boot it starts by itself:

   ```bash
   sudo service start mdmonitor
   ```

The installer cannot install onto an array.

### Checking an array

```bash
cat /proc/mdstat                # [UU] is a whole mirror, [U_] one without a member
sudo mdadm --detail /dev/md0
```

### Replacing a failed disk

1. Find the member marked `faulty` in `sudo mdadm --detail /dev/md0`, and remove it:

   ```bash
   sudo mdadm /dev/md0 --fail /dev/sdc1 --remove /dev/sdc1
   ```

2. Fit the new disk, give it a partition at least as large, and add it:

   ```bash
   sudo mdadm /dev/md0 --add /dev/sdd1
   ```

3. Follow the rebuild with `cat /proc/mdstat`, until the mirror reads `[UU]`.

### Starting an array that is missing a member

An array plugged in after the boot with a member missing stays inactive. `/proc/mdstat` shows its name. Start it
without the missing disk:

```bash
sudo mdadm --run /dev/md0
```

It is read-only until the first write.

## Tips

- `sudo lsblk -f` shows how disks, partitions, arrays and volumes stack.
- A thin pool does not grow by itself, and an LVM RAID volume does not repair itself, until you turn monitoring
  on with `sudo vgchange --monitor y <group>`. The boot activates groups without it.
- With encryption, the group `kdos` is inside the encrypted container, and so is every volume you make in it.

## Troubleshooting

**A disk with LVM shows no volumes.** Run `sudo vgchange -aay`.

**A filesystem on a volume is not mounted after boot.** Read `/run/kdos-init.lvm.log` for the error of `mount`,
and `/run/kdos-fsck.log` for errors the check left. Repair those by hand, with the volume unmounted.

**The splash marks `VOLUME GROUPS` failed.** The boot goes on, and stops in the rescue shell if the root was in
that group. Run `lvm vgchange -aay` there to see why.

**`lvextend -r` prints only `Command failed with status code 5`.** lvm cannot open `/etc/mtab`. Put the link back
and try again:

```bash
sudo ln -s ../proc/self/mounts /etc/mtab
```

**A thin pool or cached volume does not activate.** Its check, [`thin_check`]{.idx} or
[`cache_check`]{.idx}, failed. `sudo lvchange -ay <group>/<pool>` prints the reason.

**`service status mdmonitor` says it is not running.** There was no array at boot, or every array is RAID0, which
has nothing to watch. After you make one with redundancy, start it with `sudo service start mdmonitor`. Otherwise
read `/run/kdos-svc.mdmonitor.log`.

**An array is degraded.** `sudo grep mdadm /var/log/messages` names the member.
[Replace it](#replacing-a-failed-disk).

## Known gaps

- [LVM volume groups are activated only at boot](../../kdos/06-reference/known-gaps.md#lvm-volume-groups-are-activated-only-at-boot)
- [A root filesystem on LVM has been booted only in a virtual machine](../../kdos/06-reference/known-gaps.md#a-root-filesystem-on-lvm-has-been-booted-only-in-a-virtual-machine)

## See also

- [A root on LVM](../../kdos/04-programs/kinstall.md#a-root-on-lvm): the installer's layout
- [Encrypted root](encrypted-root.md) and [A/B slots and rollback](ab-slots-and-rollback.md)
- [Disk health](disk-health.md) and [Services](services.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 409.* Previous: [408. Encrypted root](encrypted-root.md) · [Contents](../README.md) · Next: [410. Disk health](disk-health.md)
