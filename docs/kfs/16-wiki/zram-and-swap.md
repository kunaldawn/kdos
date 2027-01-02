# zram and swap

When memory runs short, KDOS swaps first to [zram]{.idx}, a compressed disk held in memory, and then to any
[swap]{.idx} partition or file in [`/etc/fstab`]{.idx}. This page shows how to see, resize and turn off zram, and how
to add or remove a swap file.

## Installation

Nothing needs installing. [`/etc/init.d/12_zram.sh`]{.idx} makes the zram swap at every boot, on the live medium and on
an installed machine.

The installer sets up swap on the disk; see [Swap](../../kdos/02-user-guide/installation.md#swap). A machine with one
root usually has the file `/swapfile`. One with two [slots](../../kdos/06-reference/glossary.md#root-slot) has the
volume `/dev/kdos/swap`, because a file would be missing from the other slot. The live medium has none.

## Configuration

**`/etc/kdos/zram.conf`** sets the size and the compression:

<!-- kfs:include fs/etc/kdos/zram.conf -->

zram has priority 100, above any swap on the disk. While it is on, KDOS turns zswap and swap read-ahead off. The reason
is in [Storage](../../kdos/02-user-guide/administration.md#storage).

**`/etc/fstab`** lists the swap on the disk, in one of these forms:

```text
UUID=<uuid>   none   swap   defaults   0 0
/swapfile     none   swap   defaults   0 0
```

## Usage

### Seeing what swap is in use

```bash
swapon --show          # every swap area, with its priority
zramctl                # DATA is what was swapped, TOTAL the memory it takes
```

### Changing the size or the compression algorithm

1. Edit the file: `sudoedit /etc/kdos/zram.conf`.
2. Reboot, or restart the service:

   ```bash
   sudo service restart zram
   ```

   The restart first brings everything in zram back into memory. If memory is short, reboot instead.

3. Check the result with `zramctl`.

### Turning zram off

```bash
sudo service stop zram
sudo service disable zram        # and keep it off at the next boot
```

`sudo service enable zram` brings it back.

### Adding a swap file on an installed system

First run `swapon --show`. If `/swapfile` is there already, use another name in every step. On a machine with two slots
this helps only until the next update, which leaves the file behind in the old slot.

1. Find the filesystem of `/`:

   ```bash
   findmnt -no FSTYPE /
   ```

2. Make the file, here 4 GiB. On **ext4**, **xfs** and **f2fs**:

   ```bash
   sudo dd if=/dev/zero of=/swapfile bs=1M count=4096
   sudo chmod 600 /swapfile
   sudo mkswap /swapfile
   ```

   **btrfs** needs a file of its own kind:

   ```bash
   sudo btrfs filesystem mkswapfile -s 4G /swapfile
   ```

3. Turn it on, and add it to `/etc/fstab`:

   ```bash
   sudo swapon /swapfile
   printf '/swapfile\tnone\tswap\tdefaults\t0 0\n' | sudo tee -a /etc/fstab
   ```

### Removing a swap file

1. Run `sudo swapoff /swapfile`.
2. Delete its line with `sudoedit /etc/fstab`.
3. Run `sudo rm /swapfile`.

## Tips

- `size` in `zram.conf` is the most the swap may hold, not the memory it takes. Raising it reserves nothing.
- On ext4, `sudo fallocate -l 4G /swapfile` makes the file faster than `dd`.
- What happens when swap is not enough is on [Out of memory](out-of-memory.md).

## Troubleshooting

**`swapon --show` lists no `/dev/zram0`.** Read `/run/kdos-init.zram.log`:

- `[SKIP] zram: the zram module will not load`: run `sudo modprobe zram` and read its error.
- `[FAIL] zram: …`: the step it names failed. `sudo dmesg | tail` usually says why.
- No such file: the service is disabled. Run `sudo service enable zram`.

**The log says `no '<name>' backend in this kernel`.** The algorithm is misspelt, and the kernel's default is used. This
lists the names: `cat /sys/block/zram0/comp_algorithm`.

**The size is not the one you set.** `size` is a percentage from 1 to 90. Another number, or a value such as `4G`, gives
50.

**A swap file in `/etc/fstab` is not used after a boot.** The boot hides the error. `sudo swapon /swapfile` shows it. On
btrfs, `Invalid argument` means the file was not made with `mkswapfile`.

**`service restart zram` prints `[FAIL] zram: swapoff /dev/zram0`.** Memory is too short to empty zram, which stays as it
was. Close some programs and try again, or reboot.

## Known gaps

- [Hibernation needs a disk swap as large as memory](../../kdos/06-reference/known-gaps.md#hibernation-needs-a-disk-swap-as-large-as-memory).
  zram does not count.

## See also

- [`/etc/kdos/zram.conf`](../../kdos/06-reference/configuration.md#etckdoszramconf) in the configuration reference
- [Hibernation](../../kdos/03-architecture/boot-and-init.md#hibernation)
- [Filesystems and fstab](filesystems-and-fstab.md) and [Services](services.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 396.* Previous: [395. Modules and sysctl](modules-and-sysctl.md) · [Contents](../README.md) · Next: [397. Out of memory](out-of-memory.md)
