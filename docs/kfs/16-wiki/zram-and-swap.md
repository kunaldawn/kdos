# zram and swap

Swap is storage the kernel moves idle memory to when RAM runs short, so that programs keep
running. It moves memory a page at a time; a page is the fixed-size unit the kernel manages
memory in. A KDOS machine swaps first to [zram]{.idx}, a compressed block device held in RAM. A
block device is one the kernel reads and writes in blocks, as it does a disk. Once zram is full
the machine uses any [swap]{.idx} partition or swap file listed in [`/etc/fstab`]{.idx}, the file
that names the filesystems to mount and the swap areas to turn on at boot.

Read this page if your machine runs short of memory, or if you want to change how much swap it
has. It shows:

- where zram and disk swap are set up;
- how to see what is in use;
- how to resize zram or turn it off;
- how to add or remove a swap file on an installed system.

While zram is in use, KDOS turns off two kernel features. One is zswap, a compressed cache the
kernel keeps in front of swap. The other is swap read-ahead, which reads several pages back from
swap at once. The reason is explained in the KDOS book's
[Storage](../../kdos/02-user-guide/administration.md#storage) section.

## Installation

Nothing needs installing. Every part is already on the image:

- **The script.** [`/etc/init.d/12_zram.sh`]{.idx} makes the zram device. It comes from the tree's
  `fs/` overlay rather than from a [port](../17-appendices/glossary.md#port).
- **The programs.** The script and the commands on this page use programs from
  [util-linux](#port-util-linux): [`swapon`]{.idx}, [`swapoff`]{.idx}, `mkswap`,
  [`zramctl`]{.idx}, `findmnt` and [`fallocate`]{.idx}. A swap file on btrfs is made with `btrfs`
  from [btrfs-progs](#port-btrfs-progs).
- **The driver.** `zram` is a kernel module, a part of the kernel that is loaded when it is
  needed. It belongs to the [linux](#port-linux) port, and the script loads it itself.

The service is enabled on the image. A service is turned off by a marker file in
`/etc/service.disabled/`, and that directory holds no `zram` marker. The boot script `rcS`
therefore runs the zram script at every boot, on the live medium and on an installed system
alike. A daemon is a program that keeps running in the background; this is one of the scripts
that start no daemon. See
[Services with no daemon](../../kdos/02-user-guide/administration.md#services-with-no-daemon).

Disk swap is the installer's choice:

- On the erase plan, which gives the whole disk to KDOS, and the beside plan, which gives it the
  free space, the installer offers a swap file, a swap
  partition or none (see [Swap](../../kdos/02-user-guide/installation.md#swap)). It writes the
  `/etc/fstab` line for the swap it makes.
- The reuse plan, which installs into partitions that already exist, shows no swap choice. It
  installs with the erase plan's last setting, which is a 4096 MiB swap file unless it was
  changed. A swap *partition* setting installs no swap there, since that plan makes no
  partitions.
- The live medium has no disk swap.

## Configuration

Swap is set up in three files: the zram settings, the script that reads them, and `/etc/fstab`
for disk swap. Two boot files then turn disk swap on and off.

**`/etc/kdos/zram.conf`**, from `fs/etc/kdos/zram.conf`, holds the zram settings. Both keys are
optional; a missing file means the defaults. Every key, its range and when it applies are in
[`/etc/kdos/zram.conf`](../../kdos/06-reference/configuration.md#etckdoszramconf).

<!-- kfs:include fs/etc/kdos/zram.conf -->

**`/etc/init.d/12_zram.sh`**, from `fs/etc/init.d/12_zram.sh`, reads that file. The part of `start`
that sizes the device, makes it swap at priority 100 and then changes the two kernel settings:

<!-- kfs:include fs/etc/init.d/12_zram.sh lines=69-98 pin=4b429f69db28 -->

**`/etc/fstab`** carries any disk swap. The image's own `fs/etc/fstab` has no swap line. The
installer writes its own lines, swap among them, ahead of the image's. A swap line takes one of
these two forms, from `src/system/kinstall-core/install.c`:

<!-- kfs:include src/system/kinstall-core/install.c lines=3775-3784 pin=62a1ee6651cc -->

The first form is a swap partition, or on the A/B layout the `swap` volume beside the two root
slots. A [slot](../17-appendices/glossary.md#slot) is one of the two copies of the system that an
update switches between.

The second form is a swap file. It is written only on a single-root layout. A file inside one
slot's root would be missing from the other slot after an update switches to it (see
[A/B slots and rollback](ab-slots-and-rollback.md)).

The installer's `make_swapfile()` makes the file before the table is written, and the line is
written only when the file was made whole. A file that could not be made is deleted and never
`mkswap`ped. The install then warns that the machine has no swap and goes on.

`rcS` turns on every swap line of `/etc/fstab` once the filesystems are mounted, from
`fs/etc/init.d/rcS`:

<!-- kfs:include fs/etc/init.d/rcS lines=164-167 pin=99061a33a0a0 -->

`/etc/inittab`, from `fs/etc/inittab`, turns all swap off again at power-off and reboot. It does
so after the services are stopped, and before the persistence store is made read-only and the
filesystems are unmounted. The persistence store is the filesystem that keeps a live medium's
changes across a reboot (see [Live persistence](live-persistence.md)):

<!-- kfs:include fs/etc/inittab lines=80-85 pin=a753ee32329a -->

## Usage

### Seeing what swap is in use

1. List every active swap area with its priority:

   ```bash
   swapon --show
   ```

   [`/dev/zram0`]{.idx} is listed at priority 100. A swap file or partition from `/etc/fstab`
   follows it at a lower priority, so the kernel uses it only once zram is full.

2. Show how much the zram device holds and how well it compresses:

   ```bash
   zramctl
   ```

   The columns mean:

   - `DISKSIZE` is the size the script worked out from `size` in `zram.conf`.
   - `DATA` is what has been swapped to the device.
   - `COMPR` is the space that data takes once compressed.
   - `TOTAL` is the RAM the device occupies, its own bookkeeping included.

3. Ask the service itself:

   ```bash
   service status zram
   ```

   It prints `zram: /dev/zram0 active, <bytes> bytes nominal`. In two other cases it exits with
   status 1:

   - `zram: /dev/zram0 present but not swap` when the device exists but is not swap, as after
     `service stop zram`;
   - `zram: no zram device` when the module is not loaded.

### Changing the size or the compression algorithm

1. Edit the file. It needs `sudoedit` because only root may change a file under `/etc`:

   ```bash
   sudoedit /etc/kdos/zram.conf
   ```

2. Apply it by rebooting, or at once by restarting the service:

   ```bash
   sudo service restart zram
   ```

   A restart runs `stop` and then `start`. `stop` runs `swapoff` on the device, which has to
   bring every page held in it back into RAM before the device can be reset. On a machine that
   is short of memory, reboot instead. If that `swapoff` fails, the restart keeps the old device,
   prints `[FAIL] zram: swapoff /dev/zram0 — it is still swap` and then
   `[KDOS] zram: /dev/zram0 is already swap` (see [Troubleshooting](#troubleshooting)).

3. Check the result with `zramctl`. An algorithm the kernel does not carry, or a `size` outside
   1–90, is reported in the script's output and replaced (see
   [Troubleshooting](#troubleshooting)).

On the live medium the edit lasts until power-off, like every other change to `/etc`, unless the
medium has a persistence store ([kdos persist](../../kdos/04-programs/kdos-command.md#kdos-persist)).

### Turning zram off

1. Stop it at once. As the service stops, it puts zswap and the kernel's swap read-ahead back:

   ```bash
   sudo service stop zram
   ```

2. Keep it off at boot:

   ```bash
   sudo service disable zram
   ```

   This creates [`/etc/service.disabled/zram`]{.idx}, the marker that tells `rcS` to skip the
   script. `sudo service enable zram` removes it again. Type the name exactly; see
   [`/etc/service.disabled/<name>`](../../kdos/06-reference/configuration.md#etcservicedisabledname).

### Adding a swap file on an installed system

An installed machine may already have a swap file. The installer's swap file is `/swapfile`, and
`swapon --show` lists it. The commands below use that name. To add a second file, pick another
name and use it in every step.

The way the file is made depends on the root filesystem. `swapon`
refuses a file made the wrong way, and at boot `rcS` throws that error away. A wrong file in
`/etc/fstab` therefore leaves the machine with no disk swap and no message on the screen.

1. Find the filesystem type of `/`:

   ```bash
   findmnt -no FSTYPE /
   ```

2. Create the file, here 4 GiB, with the command for that filesystem.

   On **ext4**, reserve the space, make the file readable by root alone, and format it as swap:

   ```bash
   sudo fallocate -l 4G /swapfile
   sudo chmod 600 /swapfile
   sudo mkswap /swapfile
   ```

   On **xfs** and **f2fs** the installer writes the file out in full, and the `dd` command below
   does the same. The KDOS kernel's `swapon` also accepts a file `fallocate` made on either, so
   the ext4 commands work there too; `dd` is the form that works whatever the kernel:

   ```bash
   sudo dd if=/dev/zero of=/swapfile bs=1M count=4096
   sudo chmod 600 /swapfile
   sudo mkswap /swapfile
   ```

   **btrfs** needs a file that is neither copy-on-write nor compressed, and answers
   `swapon failed: Invalid argument` for one `fallocate` made. Copy-on-write means the filesystem
   writes changed data to a new place instead of over the old data. This one command makes the
   file and formats it as swap:

   ```bash
   sudo btrfs filesystem mkswapfile -s 4G /swapfile
   ```

   These are the three ways the installer uses, chosen per filesystem in
   `src/system/kinstall-core/conf.c`.

3. Turn it on:

   ```bash
   sudo swapon /swapfile
   ```

4. Add it to `/etc/fstab` so that `rcS` turns it on at every boot. This command appends a line
   in the form the installer writes:

   ```bash
   printf '/swapfile\tnone\tswap\tdefaults\t0 0\n' | sudo tee -a /etc/fstab
   ```

5. Check with `swapon --show`.

### Removing a swap file

1. Turn the file off as swap: `sudo swapoff /swapfile`
2. Delete its line from `/etc/fstab` with `sudoedit /etc/fstab`.
3. Delete the file: `sudo rm /swapfile`

## Tips

- zram's `size` is the most the device may claim to hold, not the memory it occupies. Raising it
  does not reserve RAM; the compressed pages take RAM only as they arrive.
- A full swap is not what [kdos-oomd](out-of-memory.md) watches. It acts when the machine spends
  time stalled on memory, which is what the desktop feels, and `MemAvailable` is at most a tenth
  of `MemTotal` as well ([how it decides](../../kdos/04-programs/daemons.md#how-it-decides)).
  That holds whether or not swap is full.
- `kdos explain swapfile` prints the reasoning behind the three ways of making a swap file.

## Troubleshooting

**`swapon --show` lists no `/dev/zram0`.** Read the script's boot output:

```bash
cat /run/kdos-init.zram.log
```

What the log says tells you the cause:

- `[SKIP] zram: the zram module will not load`: the kernel has no `zram` module, or the modules of
  the running kernel are not installed. Check that `/usr/lib/modules/$(uname -r)` exists, then try
  `sudo modprobe zram` and read its error.
- `[FAIL] zram: the kernel refused a N% disksize`, `mkswap /dev/zram0` or `swapon /dev/zram0`: the
  step named failed. `sudo dmesg | tail` usually says why. It needs `sudo` because the kernel
  lets only root read its log.
- No log at all: the service is disabled. `ls /etc/service.disabled/` shows a `zram` marker;
  `sudo service enable zram` removes it.

**The log says `no '<name>' backend in this kernel — keeping the default`.** The algorithm in
`zram.conf` is not one this kernel offers. The KDOS kernel carries all six that `zram.conf` lists,
so on it this is usually a misspelt name. The script reads a value only up to its first character
that is not a letter or a digit, so `lzo-rle` is read as `lzo`. This command lists the algorithms
the kernel offers; the bracketed name is in use:

```bash
cat /sys/block/zram0/comp_algorithm
```

**The log says `size N is outside 1-90, using 50`.** `size` is a percentage of RAM, not a byte
count. A value with a letter in it, such as `4G`, is ignored without a message and the device is
made at 50 per cent; `zramctl` shows the size it got.

**`/etc/fstab` lists a swap file, but after a boot there is no disk swap.** Turn it on by hand to
see the error the boot threw away:

```bash
sudo swapon /swapfile
```

On btrfs, `swapon failed: Invalid argument` means the file is copy-on-write or compressed, which
is what `btrfs filesystem mkswapfile` avoids. Remove the file and make it again as
[above](#adding-a-swap-file-on-an-installed-system).

**`service restart zram` hangs, or prints `[FAIL] zram: swapoff /dev/zram0 — it is still swap`.**
`swapoff` could not bring the pages held in zram back into RAM. `stop` exits 1 at that point and
touches nothing else: the device keeps its old size and algorithm, zswap stays off and
`vm.page-cluster` stays 0. `restart` runs `start` anyway, which finds the device still in use and
prints `[KDOS] zram: /dev/zram0 is already swap` after the failure. Close some programs and run the
restart again, or reboot.

## Known gaps

zram never holds a hibernated session, because a power-off empties it. Hibernation needs a swap area
on a disk as large as memory. See
[Hibernation needs a disk swap as large as memory](../../kdos/06-reference/known-gaps.md#hibernation-needs-a-disk-swap-as-large-as-memory)
in Known gaps and [What happens around a suspend](../../kdos/04-programs/daemons.md#what-happens-around-a-suspend).

## See also

- [Storage](../../kdos/02-user-guide/administration.md#storage): zram, zswap, `vm.page-cluster` and the boot-time swap
- [`/etc/kdos/zram.conf`](../../kdos/06-reference/configuration.md#etckdoszramconf): the keys, their ranges and when they apply
- [Swap](../../kdos/02-user-guide/installation.md#swap): what the installer offers
- [Shutdown](../../kdos/03-architecture/boot-and-init.md#shutdown): where swap is turned off
- [The live medium and persistence](../../kdos/03-architecture/boot-and-init.md#the-live-medium-and-persistence): why a change on the live medium does not last
- [Out of memory](out-of-memory.md): what acts when swap is not enough
- [Services](services.md): `service` and the disable markers
- [Filesystems and fstab](filesystems-and-fstab.md): the rest of `/etc/fstab`
- [Live persistence](live-persistence.md): keeping a change on the live medium

<!-- book-nav -->
---

*Part XVI. System administration, chapter 394.* Previous: [393. Modules and sysctl](modules-and-sysctl.md) · [Contents](../README.md) · Next: [395. Out of memory](out-of-memory.md)
