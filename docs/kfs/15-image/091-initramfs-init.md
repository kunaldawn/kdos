# The initramfs init

`init` is the first program the kernel runs, as process 1. It is a bash script that
[the previous step](090-initramfs.md) writes into the initramfs. This page goes through it in the
order it runs. Read it to debug a machine that stops in the [rescue shell]{.idx}, or to change how
KDOS finds its root. The reasons for the order are in
[Boot and init](../../kdos/03-architecture/boot-and-init.md#the-initramfs).

## Reading the excerpts

The excerpts come from the step's script, where every `$` of `init` is written `\$` and every backquote
`` \` `` ([why](090-initramfs.md#the-init-script)). `build/initramfs/init` is the script without them.

`testing/selftest.sh` checks the syntax and runs `esp_keymap`, `unlock_root`, `activate_lvm`,
`find_persist`, `persist_dev` and `rescue` against stub programs. Run it after any edit, before you
build an image.

## The stages at a glance

Each stage shows its name on the splash. A stage you add must also be counted with `sp_total`, or the
progress bar is full too early.

| Stage | Runs when | When it fails |
|:--|:--|:--|
| `DEVICE MANAGER` | always | nothing is checked |
| `RAID` | `mdadm` is carried | ignored: most machines have no array |
| `FILESYSTEM MODULES` | always | a line for each module; the boot goes on |
| `BOOT SLOT` | the command line has `bootstate=UUID=` and `kdos-bootctl` is carried | the `root=` of the command line is kept |
| `VOLUME GROUPS` | a disk boot finds LVM volumes | marked failed; the boot goes on |
| `UNLOCKING` | there is a `cryptdevice=` | rescue shell |
| `HIBERNATED SESSION` | the ESP holds a hibernated session's note | the session is dropped; the boot goes on |
| `ROOT DEVICE` | there is a `root=UUID=` | rescue shell |
| `MOUNTING ROOT` | the root was found | rescue shell when it has no `/sbin/init` |
| `BOOT MEDIA` | there is no `root=UUID=` | rescue shell |
| `SYSTEM IMAGE` | the medium was found | rescue shell |
| `OVERLAY ROOT` | `system.sfs` is mounted | a bad persistence store falls back to a session in memory |
| `SWITCHING ROOT` | last | live medium: rescue shell when there is no `/sbin/init` |

What each message means, and what to do, is in
[the wiki's table](../16-wiki/initramfs-and-rescue.md#troubleshooting).

## The early mounts

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=562-580 pin=142f276345e9 -->

Output goes to [`/dev/console`]{.idx}, the last `console=` on the command line: the serial port on the
live medium's quiet entries, the screen on its verbose entry and on an installed machine.

`/dev` moves into the real root later and is never mounted again. So the [devpts]{.idx} options here
are the ones the running system has.

## The splash

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=582-617 pin=aca8c21c488d -->

The splash runs in the background, and every helper returns 0, so it can never stop a boot. It draws
only with `quiet` on the command line.

Its FIFO is in `/dev`, so nothing sent after `/dev` moves reaches it. Two helpers therefore run just
before the move: `sp_root_release` names the release being booted, and `sp_release` stops the splash on
an `emergency` boot, where it would cover the password prompt.

## The rescue shell

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=619-704 pin=89a4a9e20983 -->

Every failure that stops a boot ends in `rescue MESSAGE [HINT]`. It shows the reason on the splash for
four seconds, writes pending data to the disks, and opens a shell on the screen. When `/dev/console` is
a serial line, a second shell opens there. [Using the rescue shell](../16-wiki/initramfs-and-rescue.md#using-the-rescue-shell)
says what you can do in it.

Three rules hold for changes to this function:

- It must never return, and `init` must never exit. The kernel panics when process 1 ends.
- Open the screen's shell on the terminal itself with `setsid -c`, never on `/dev/console`. A shell
  there has no job control, and Ctrl+C reaches nothing; the one on the serial line has to live with it.
- Keep every line at 80 columns or fewer, which is the width of the screen at that moment.

## Device manager

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=706-729 pin=94024aaa294d -->

`udevd` starts, the kernel replays the events of every device it found before `udevd` ran, and
`udevadm settle` waits until they are handled. `/dev` then has a node for every disk found so far.

`udev_release` stops this `udevd` just before `/dev` moves. A daemon left running would compete with the
one the real root starts.

## RAID

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=731-753 pin=50958f709bd4 -->

Arrays are assembled before anything looks for a root, from the superblocks on the disks.
[RAID]{.idx} needs no configuration file here.

## Filesystem modules

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=755-768 pin=4afab6607b04 -->

These four modules are what the live medium needs.

## The kernel command line

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=770-799 pin=77729ffd3989 -->

The [kernel command line]{.idx} decides the path: with a `root=UUID=` this is a disk boot, and without
one it is a live boot. `single` and `emergency` are handed to the real init at the end. Every word KDOS
reads is in
[Command-line parameters KDOS reads](../../kdos/03-architecture/boot-and-init.md#command-line-parameters-kdos-reads).

## The unlock function

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=801-846 pin=ddbd2f350d11 -->

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=848-858 pin=d34648fbe975 -->

`esp_keymap` takes the keyboard layout for the prompt from the first line of `EFI/kdos/keymap` on the
[ESP](../../kdos/06-reference/glossary.md#esp). Anybody who holds the disk can edit that file, so only a
plain map name is accepted, never a path or an option.

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=860-921 pin=0440d7683092 -->

`unlock_root` takes `UUID=<luks-uuid>:<name>` or `/dev/<node>:<name>`; an empty name becomes
`kdosroot`. It waits up to ten seconds for the device, loads the keyboard layout, and allows three
tries. Without a valid layout the prompt types US. The passphrase is fed to `cryptsetup` on standard
input, never as an argument, because every process can read another's arguments.

It returns 1 when the container cannot be opened at all, and 2 after three wrong passphrases. See
[Unlocking an encrypted root](../../kdos/03-architecture/boot-and-init.md#unlocking-an-encrypted-root).

## Boot slot

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=923-1026 pin=35068706299a -->

On a machine with [A/B slots]{.idx term="A/B slots"}, `bootstate=UUID=` names the ESP. The script mounts
it and asks `kdos-bootctl` three things:

1. `select` prints the filesystem to boot, and counts the attempt.
2. `crypt` prints the encrypted container that filesystem is in, if any.
3. `hibernate claim` says whether a hibernated session may be woken by this slot and this kernel.

The answers replace `root=` and `cryptdevice=`. With no ESP, no state file or no answer, the command line
stands. This block must run before the unlock, because it names the container to open, and it reads
everything it needs while the ESP is mounted. How a slot is chosen is in
[A/B slot selection](../../kdos/03-architecture/boot-and-init.md#ab-slot-selection).

## Volume groups

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1028-1074 pin=bda25eb0d9fd -->

A root on a logical volume has no device until its group is active. `activate_lvm` runs here, again
after the unlock, and on each pass of the wait for the root, because LVM can be inside an encrypted
container or the other way round. It starts `lvm` only when there are physical volumes it has not
activated yet. The live medium never runs it here. See
[Activating volume groups](../../kdos/03-architecture/boot-and-init.md#activating-volume-groups).

## Unlocking

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1076-1096 pin=758c5dbefd1e -->

This runs when the command line or the slot names a container. Three wrong passphrases end in the
rescue shell with a hint to restart, which gives three more. Any other failure ends there with
`Failed to unlock <cryptdevice>`.

## Hibernated session

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1098-1151 pin=830a7018a302 -->

When the kernel wakes a saved session, nothing below this runs. The note on the ESP is deleted before
the attempt, so a session that hangs the machine is tried only once. On a machine whose root is
encrypted, a session is woken only from encrypted swap. A session that is refused or does not wake is
dropped, and its swap area works as swap again. This must stay before the root is checked and mounted,
because either would write to a filesystem the saved session still has open. See
[Hibernation](../../kdos/03-architecture/boot-and-init.md#hibernation).

## The installed root

### Root device

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1153-1173 pin=93a2f192a555 -->

The root is looked up by UUID once a second, for up to ten seconds.

### Mounting and switching root

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1174-1234 pin=f3e7a84ac282 -->

An ext2, ext3 or ext4 root is first checked with `e2fsck -p`. Errors it cannot repair are shown on the
splash, and the boot goes on ([why](../../kdos/03-architecture/boot-and-init.md#checking-the-root)).
The root is then mounted read-write. The test that counts is whether it has an executable `/sbin/init`.

Before the real init reads anything, `kdos-bootctl settle` replaces each `/etc` file an update kept from
an earlier release, if nobody edited it; see
[Settling a slot's `/etc`](../../kdos/03-architecture/boot-and-init.md#settling-a-slots-etc). A failure
there does not stop the boot.

`/dev`, `/proc` and `/sys` then move into the new root, and [`switch_root`]{.idx} starts its
`/sbin/init`.

## The live medium

### Waiting for USB storage

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1237-1340 pin=4d82dbf65d60 -->

These functions look for the persistence store, a filesystem labelled `KDOS_PERSIST`. The store may be
on a second stick that the kernel is still detecting, so `find_persist` looks until USB storage has
settled, for 10 seconds at most. With nothing left to detect it does not wait.

### Boot media

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1366-1517 pin=039fd82e4d08 -->

The script looks for up to ten seconds at `/dev/mapper/ventoy` (the ISO file on a Ventoy stick), then at
every optical, SCSI, virtio, NVMe and MMC device. The medium is the first one that holds `system.sfs`
and whose `kdos-medium.id` equals the `kdos.medium=` of the command line. An entry written by hand
without that word takes the first `system.sfs` found.

Two rules matter if you change the scan:

- Never mount a device before reading its ISO 9660 signature. A mount claims the disk, and stops Ventoy
  from setting up its own device.
- Never take a medium with another id. That would run this kernel with another release's modules, and
  the installer would protect the wrong disk.

When nothing is found, the rescue shell lists each device and what it was. Those answers are in
[Finding the root](../../kdos/03-architecture/boot-and-init.md#finding-the-root).

### System image

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1519-1544 pin=951394673181 -->

`system.sfs` is attached read-only to a loop device and mounted as
[squashfs]{.idx term="SquashFS"}. Keep `threads=multi`: without it the kernel has one decompressor for
the whole medium, and programs that read at the same time wait for each other.

### Overlay root

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1546-1630 pin=c7851769605c -->

The root of a live session is an [overlay]{.idx}: `system.sfs` below, and a writable layer on top. That
layer is the persistence store when there is a usable one, and otherwise memory, which is lost at
power-off. `nopersist` on the command line skips the store.

A vfat, exfat, ntfs, iso9660 or squashfs store is refused. A store on the boot stick is mounted through
a loop device, because the kernel holds the whole stick as the medium. A store that fails in any way
costs only the persistence, never the boot. See
[The live medium and persistence](../../kdos/03-architecture/boot-and-init.md#the-live-medium-and-persistence).

### Moving the mounts

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1632-1699 pin=f42f252c86aa -->

The order is what matters:

1. Look for `/sbin/init` first, while the rescue shell can still use everything.
2. Detach the squashfs and the memory layer before `/proc` moves, because `umount` needs it. The overlay
   keeps reading both.
3. Finish with the splash and `udevd`, then move `/dev`, `/proc` and `/sys`.
4. Move `/mnt/iso`, and `/mnt/persist` when a store is in use. The running system reads both by those
   names.

### Switching root

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1702-1721 pin=dc14930c2ff2 -->

`switch_root` deletes the initramfs's files to free their memory, and starts `/sbin/init`. The last line
is a `rescue` too, so `init` never runs off its end.

## See also

- [The initramfs](090-initramfs.md): how the tree this script runs in is built
- [When a boot stops](../../kdos/03-architecture/boot-and-init.md#when-a-boot-stops): which stage failed, and where to look
- [rcS and the service scripts](../../kdos/03-architecture/boot-and-init.md#rcs-and-the-service-scripts): what `/sbin/init` runs next

<!-- book-nav -->
---

*Part XV. The image, chapter 383.* Previous: [382. The initramfs](090-initramfs.md) · [Contents](../README.md) · Next: [384. The pack store and the base pack](100-packs.md)
