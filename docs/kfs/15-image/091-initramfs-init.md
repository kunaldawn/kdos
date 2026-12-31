# The initramfs init

This chapter is for anyone who needs to know what happens between the boot menu and the login
screen. You would read it to debug a machine that drops to the rescue shell, or to change how KDOS
finds its root, the filesystem that holds the system and becomes `/`.

`init` is the first program the kernel runs, as process 1. It lives in the
[initramfs](../../kdos/06-reference/glossary.md#initramfs), the small filesystem the kernel unpacks
into memory at boot, which [the previous chapter](090-initramfs.md) builds. It is a bash script
that `090_initramfs.sh` writes from a here-document, a block of text held inside another script.
This chapter walks through it in the order it runs:

1. the early mounts and the splash;
2. the [rescue shell]{.idx} every failure ends in;
3. the device manager, [RAID]{.idx} and the filesystem modules;
4. the [kernel command line]{.idx};
5. the [A/B slot]{.idx term="A/B slots"}, LVM and the unlock;
6. one of the two ways to a root: an installed disk, or the live medium.

For each stage it says what the script does when the stage fails.

This chapter shows the code. The reasons behind it are in
[Boot and init](../../kdos/03-architecture/boot-and-init.md), which explains why the stages are in
this order and what each protects against. The sections to read there run from
[The initramfs](../../kdos/03-architecture/boot-and-init.md#the-initramfs) to
[Tools that must be util-linux's](../../kdos/03-architecture/boot-and-init.md#tools-that-must-be-util-linuxs).
This chapter does not repeat them.

## Reading the excerpts

The excerpts are quoted from the step script, not from the finished `init`. In them, every `$` that
belongs to `init` appears as `\$` and every backquote as `` \` ``.
[The init script](090-initramfs.md#the-init-script) explains why. Read `\$ROOT_UUID` as
`$ROOT_UUID`. After a build, `build/initramfs/init` holds the script as the kernel runs it.

The script is tested without booting anything. `testing/selftest.sh` extracts the here-document the
same way, undoing the escapes, and checks its syntax with `bash -n`. It then runs six of its
functions against stub programs, which are stand-ins for the real ones:

- `esp_keymap`
- `unlock_root`
- `activate_lvm`
- `find_persist` (with the `uptime_cs` and `usb_scan` it calls)
- `persist_dev`
- `rescue`

The variables `PASS_TTY`, `CRYPT_MAPPER_DIR`, `LVM_BIN` and `USB_DEVICES` that you will see below
exist so that the test can point those functions somewhere else. `persist_dev` and `rescue` have no
such variables, and the test points its copies of them at a fake `/sys` and fake terminals.

## The stages at a glance

The script works in named stages. It announces each one on the splash, the boot picture with a
progress bar, with `kdos-splash step`, and closes it with `ok` or `fail`. The progress bar counts
to a total, and the script adds that total up as it learns which stages it will run.

Each section below is named after the stage it covers, which is the label in the first column of
this table. Where the table says a program "is carried", it means the initramfs includes that
program.

| Stage | Runs when | When it fails |
|:--|:--|:--|
| `DEVICE MANAGER` | always | nothing is checked; the stage closes as passed |
| `RAID` | `/bin/mdadm` is carried | ignored: assembling nothing is the ordinary case |
| `FILESYSTEM MODULES` | always | a line per module that would not load; the boot goes on |
| `BOOT SLOT` | the command line has `bootstate=UUID=` and `/bin/kdos-bootctl` is carried | the `root=` of the command line is kept; the stage closes as passed |
| `VOLUME GROUPS` | `root=UUID=` or `cryptdevice=` is given, `lvm` is carried, and `blkid` reports physical volumes not yet activated | the stage is marked failed and the boot goes on |
| `UNLOCKING` | `cryptdevice=` is set | rescue shell: `Failed to unlock …` |
| `HIBERNATED SESSION` | a hibernated session's note was on the ESP | the session is dropped and the boot goes on |
| `ROOT DEVICE` | `root=UUID=` is set | rescue shell: `Disk boot failed: no root at UUID=… with /sbin/init on it` |
| `MOUNTING ROOT` | the root was found | the same rescue shell, when `/sbin/init` is not on what was mounted |
| `BOOT MEDIA` | there is no `root=UUID=` | rescue shell: `Failed to find the KDOS live medium.` |
| `SYSTEM IMAGE` | the medium was found | rescue shell: `Failed to set up a loop device for system.sfs` or `Failed to mount system.sfs` |
| `OVERLAY ROOT` | `system.sfs` is mounted | a broken persistence store falls back to a session in memory; rescue shell only if `/newroot` is not a directory |
| `SWITCHING ROOT` | the last stage on both paths | live medium: rescue shell, `Error: /sbin/init not found in new root!` |

## The early mounts

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=562-580 pin=142f276345e9 -->

The script starts by setting up the few things every later line depends on.

`PATH` is `/bin` alone, the directory the step filled.

Everything the script prints goes to [`/dev/console`]{.idx}. That is the last `console=` on the
kernel command line. On the live medium's quiet entries that is the serial port. On its verbose
entry and on an installed machine's entries it is the screen. See
[Command-line parameters KDOS reads](../../kdos/03-architecture/boot-and-init.md#command-line-parameters-kdos-reads).

Then the script mounts the filesystems the kernel provides: `/proc`, `/sys`, `/dev` as devtmpfs
(the kernel's own filesystem of device files), `/dev/pts` and a `/dev/shm` with `nosuid,nodev`.
None of the mounts is checked.

[devpts]{.idx}, the filesystem at `/dev/pts` that holds pseudo-terminals, the kind a terminal
window or a remote login uses, gets `gid=5,mode=620,ptmxmode=666`. With these options a new
terminal belongs to the `tty` group with mode 620, so `write` and `wall` reach it, and
`/dev/pts/ptmx` is open to every user. The mount moves into the real root with `/dev` and nothing
mounts it again, so these are the booted system's options. The kernel's own are the opener's
group, 600 and 000.

## The splash

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=582-617 pin=aca8c21c488d -->

The splash is the picture and progress bar you see while the machine boots. The script starts it
in the background, with its own input and output thrown away, and a set of small helper functions
send it commands. Each helper does nothing when the splash is not carried, and returns 0 whatever
happens, so a splash that fails can never stop the boot.

The commands travel through the FIFO `/dev/.kdos-splash`. A FIFO is a special file that one
program writes to and another reads from. Once `/dev` has moved into the new root, no helper can
reach it. For that reason two helpers are called on both paths before `/dev` moves:

- `sp_root_release` runs `KDOS_SPLASH_ROOT=/newroot kdos-splash release`. That command reads the
  mounted root's `/etc/kdos-release` (its `/etc/os-release` when it has none) and has the splash
  name that release in place of the initramfs's copy, which an installed machine keeps across every
  update that is not a slot image.
- `sp_release` acts only on an `emergency` boot, where it runs `kdos-splash quit`. On such a boot
  the real init runs `sulogin`, the program that asks for the root password, before `rcS`, the
  script it runs next to bring the system up. `rcS` is the one thing that stops the splash on a
  normal boot, so a splash still drawing would hide the prompt and keep the keyboard's console
  showing a frozen bar. On every other boot `sp_release` does nothing and the splash survives the
  switch.

The commands are listed in
[The splash](../../kdos/03-architecture/boot-and-init.md#the-splash).

What you see of the script's own messages depends on where `/dev/console` points:

- On an installed machine `/dev/console` is the screen. The kernel's text console waits to take
  over the framebuffer, the screen's pixels, until something is printed on it. The script's first
  line, `KDOS Init Starting...`, has therefore already ended the console's deferred takeover of
  the framebuffer before the splash starts. A drawing splash puts the terminal into graphics mode,
  so on a quiet boot the later lines go into the terminal's buffer rather than over the picture.
- The live medium's quiet entries print on the serial line and leave the splash alone.
- The live medium's verbose entry prints on the screen. It has no `quiet` on its command line, so
  `kdos-splash run` exits at once and the messages are all the screen shows.

## The rescue shell

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=619-704 pin=89a4a9e20983 -->

The rescue shell is where you land when the machine cannot boot: a command prompt inside the
initramfs, with a message saying what failed. `rescue MESSAGE [HINT]` is the function that opens
it, and it is the end of every path that cannot boot. It first does three things:

1. It shows the message on the splash as a detail line and, on a quiet boot, holds it there for
   `RESCUE_HOLD`, four seconds, so it can be read before the fade. Then it quits the splash, which
   hands the screen back.
2. It runs `sync`, which writes pending data to the disks. A failure after the root was mounted
   leaves a disk mounted read-write. `Ctrl+Alt+Del` syncs nothing, because the kernel answers it
   with an immediate restart until init takes it over.
3. It reads the active consoles from `/sys/class/tty/console/active`; the last name there is the
   one `/dev/console` is.

What follows depends on that console.

**When `/dev/console` is a virtual terminal** (`tty0`, `tty1` and so on), one of the kernel's text
terminals on the screen and keyboard, there is one screen, and the message is printed on it once,
followed by:

- the hint, when one is given;
- a line saying this is a rescue shell;
- `RESCUE_RESTART`: `Ctrl+Alt+Del restarts at once; run sync first if you changed a disk.`

The script then opens an interactive shell on that terminal with `setsid -c -w` and waits for it.
`setsid -c -w` makes the terminal the shell's controlling terminal, the terminal whose Ctrl+C
reaches the programs the shell runs. `/dev/console` can never be one, and a shell there has no job
control.

The shell runs in a loop, so an `exit` opens a fresh shell. Every shell, whatever its exit status,
is followed by a second's wait before the next. The wait keeps the loop from spinning when a shell
cannot start, or when one reads end-of-file at once from a hung-up line.

**When `/dev/console` is a serial line**, the message and the hint are printed there. They also go
to `tty1`, with:

- the rescue-shell line;
- `RESCUE_VERBOSE`: `The boot menu's '(verbose)' entry shows the boot log on this screen.`;
- the same restart line;
- `Devices tried:` and `RESCUE_TRIED` under the hint, when a failed medium scan set it.

In this case there are two shells, one on the screen and one on the serial line:

- On `tty1`, `setsid -f` detaches a process that runs `setsid -c -w /bin/sh -i` in a loop. Each
  shell there is a session with `tty1` as its controlling terminal, and an `exit` opens a fresh
  one. It is not a background job of the init's shell, which has no job control: bash would start
  such a job with SIGINT ignored, and Ctrl+C on `tty1` would reach nothing.
- On `/dev/console`, the script itself runs a shell in the same kind of loop. An `exit` on the
  serial line, or an input that ends the shell, opens a fresh one.

Every fixed line and every hint is 80 columns or fewer. They are printed before the deferred
takeover by fbcon, the kernel's framebuffer console, has widened the console, and a longer line
wraps.

Process 1 never returns from `rescue` on either branch, because its exit panics the kernel with
`Attempted to kill init`. There is no `reboot` program in the initramfs, so `Ctrl+Alt+Del` is the
restart. See [The rescue shell](../../kdos/03-architecture/boot-and-init.md#the-rescue-shell) for
how to restart from it, and [The initramfs](090-initramfs.md#the-gnu-programs) for the programs it
has.

## Device manager

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=706-729 pin=94024aaa294d -->

Before the script can look for a disk, the drivers for the hardware have to be loaded and every
disk needs its device file under `/dev`. This stage starts the device manager, udev, and waits for
it to finish that work.

`sp_total 2` counts this stage and `FILESYSTEM MODULES`, the two every boot runs. Then three
commands run in turn:

1. `udevd --daemon` starts the device manager.
2. The two `udevadm trigger` calls ask the kernel to replay the `add` event of every subsystem and
   then of every device present since boot. Nobody was listening for those events when they first
   happened.
3. `udevadm settle` waits until [udev]{.idx} has handled them all.

After this, `/dev` holds a node for every disk the kernel has found, and the modules udev loads for
the hardware are in.

`udev_release` is the end of this `udevd`. It is called on every path just before `/dev` moves
into the new root: `udevadm settle` drains what is still queued and `udevadm control --exit` stops
the daemon. One left running would cause three things:

- It survives `switch_root` with its program and libraries deleted under it.
- The root's `/etc/init.d/01_udev.sh` starts a second beside it.
- `kdos restarts` names it on every boot as a process running replaced code.

## RAID

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=731-753 pin=50958f709bd4 -->

A RAID array is several disks combined so that they appear as one. This stage puts any arrays
together before anything looks for a root, so a root on an array is visible to every lookup that
follows.

`mdadm --assemble --scan` reads the RAID superblock on each device and assembles every array it
finds, with no configuration file. Its exit status is thrown away, because a machine with no array
makes it fail. `udevadm settle` then waits for the arrays' own devices.

## Filesystem modules

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=755-768 pin=4afab6607b04 -->

This stage loads four kernel modules, parts of the kernel that are loaded when they are needed.
`loop`, `isofs`, `squashfs` and `overlay` are what the live path needs. A module that will not load
prints a line and the boot goes on; one that is built into the kernel loads as a no-op. When there
is no `/dev/loop0`, it is made by hand, block device major 7, minor 0.

## The kernel command line

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=770-799 pin=77729ffd3989 -->

The kernel command line is the line of settings the boot menu entry passes to the kernel. The
script reads it from `/proc/cmdline` word by word and keeps six things:

- `root=UUID=`
- `cryptdevice=`
- `bootstate=UUID=`
- `kdos_slot=`
- `single` or `emergency`, which are handed to the real init at the end;
- `quiet`, which sets `SPLASH_QUIET`. The splash draws only on a boot with `quiet`, and `rescue`
  and `unlock_root` read the variable to know whether it does.

The live medium's entries pass `root=/dev/ram0`, which matches none of the patterns, so `ROOT_UUID`
stays empty there. An empty `ROOT_UUID` is what sends the script down the live path.

`INIT_ARG` is cleared first. The kernel passes every `name=value` it does not recognise to init as
an environment variable, so a stray `INIT_ARG=` on the command line would otherwise arrive set.

## The unlock function

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=801-846 pin=ddbd2f350d11 -->

When the root is encrypted, the script has to ask for the passphrase and open the encrypted
container before it can mount anything. The container is a LUKS volume, LUKS being the Linux
format for an encrypted disk. This section defines the functions that do it.

The comment sets out the `cryptdevice=` syntax and the two different UUIDs it involves. The three
`: "${VAR:=default}"` lines give `PASS_TTY`, `CRYPT_MAPPER_DIR` and `LOADKEYS` their real values
(`/dev/tty1`, `/dev/mapper` and `/bin/loadkeys`) unless the environment already set them, which
only the self-test does. `KEYMAP` starts empty.

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=848-858 pin=d34648fbe975 -->

`esp_keymap` finds out which keyboard layout to use for the passphrase. It sets `KEYMAP` from the
first line of `EFI/kdos/keymap` under the [ESP](../../kdos/06-reference/glossary.md#esp) it is
given. It takes the line only when it is a map name: not empty, not starting with `.` or `-`, and
made only of letters, digits and `_ . + -`. Anything else, or a missing file, leaves `KEYMAP`
empty.

The check is strict because the file is on a FAT partition anybody holding the disk can edit, and
`loadkeys` would read a path or an option as readily as a name. The installer and kdos-settingsd
write the file; the [Boot slot](#boot-slot) block below calls this function.

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=860-921 pin=0440d7683092 -->

`unlock_root` opens the encrypted container. It accepts `UUID=<luks-uuid>:<name>` or
`/dev/<node>:<name>`, and anything else is an error. The name is the mapper name: the opened
container appears as `/dev/mapper/<name>`. An empty name becomes `kdosroot`. Given a UUID, it asks `blkid -U` once a second, for up to ten seconds, for the device holding that
container. It fails when no device turns up, or when the initramfs carries no `cryptsetup`.

Before the first try, when `KEYMAP` is set, it runs `$LOADKEYS -q -u -C $PASS_TTY $KEYMAP` once,
so the passphrase is typed with the machine's console map. `-u` loads the map in Unicode mode,
because the passphrase was set in a UTF-8 session. A map that fails to load leaves the kernel's US
map, and the prompt runs anyway. With no `KEYMAP` the US map is the only one.

Then it allows three tries. On each one it:

1. shows `DISK PASSPHRASE (attempt N of 3)` on the splash, or
   `Disk passphrase (attempt N of 3): ` on `PASS_TTY` when no splash draws, and never the mapper
   name;
2. reads a line from `tty1` with `read -r -s`, which does not echo;
3. feeds the passphrase to `cryptsetup open --key-file=-` on its standard input.

An attempt succeeds only when `cryptsetup` exits 0 and the mapped device exists under
`/dev/mapper`. The variable is cleared after every attempt.

The function has two failure codes. A `cryptdevice=` that cannot be used returns 1, and the third
wrong passphrase returns 2, so that its caller can tell the two apart in the rescue shell's reason.
The design of the prompt is in
[Unlocking an encrypted root](../../kdos/03-architecture/boot-and-init.md#unlocking-an-encrypted-root).

The function is only defined here. It runs in the `UNLOCKING` stage, after the slot selection below,
which may change the container it is given.

## Boot slot

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=923-1026 pin=35068706299a -->

A machine with A/B slots has two root filesystems, A and B (see
[root slot](../../kdos/06-reference/glossary.md#root-slot)). This stage decides which one this boot
uses. The state it decides from is kept in a file on the ESP, and the command line names the ESP
that holds it.

The script loads `vfat`, waits up to ten seconds for that ESP, and mounts it at `/esp`. It then
puts its questions to `kdos-bootctl`, both against `/esp/EFI/kdos/bootstate`:

1. `select`, given the entry's `kdos_slot=` when it has one, prints the filesystem UUID to boot and
   counts the attempt in the state file. When its decision moves the next boot, it also rewrites
   the boot menu on the ESP. Its messages go to the console. It is told to read `/proc/cmdline`
   (`KDOS_CMDLINE`), because a state file away from `/boot/efi` reads no command line otherwise,
   and the `kdos_menu=trial` there is how it tells a confirmed entry picked from a trial menu
   from a firmware fallback.
2. `crypt <uuid>` prints the LUKS container that filesystem is inside, if it is in one.

A third call, `hibernate claim`, asks whether a hibernated session is waiting and may be woken by
this slot on this kernel. Its status goes into `HIB_RC` (0 wake it, 1 refuse it, 2 nothing is
waiting) and the swap area it names into `HIBERNATED`. A refused session loses its note here.

While the ESP is still mounted, `esp_keymap /esp` reads `EFI/kdos/keymap` into `KEYMAP` for the
unlock: the ESP is not mounted again before the passphrase prompt. Then the ESP is unmounted.

The answers replace what the command line said. A UUID from `select` replaces `ROOT_UUID`, and a
container from `crypt` replaces `CRYPTDEV`, always under the mapper name `kdosroot`.

When there is no ESP, no state file or no answer, the script prints which, keeps the command
line's `root=` and closes the stage as passed. A machine whose slot state cannot be read still
boots the root its menu entry names.

The verbs and the state file are in
[A/B slot selection](../../kdos/03-architecture/boot-and-init.md#ab-slot-selection) and
[A slot knows its own container](../../kdos/03-architecture/boot-and-init.md#a-slot-knows-its-own-container).

## Volume groups

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1028-1074 pin=bda25eb0d9fd -->

LVM is the Linux volume manager. It gathers disks or partitions, called physical volumes, into a
volume group, and divides the group into logical volumes that hold filesystems. A root on a
logical volume cannot be found until its volume group has been activated, which is what
`activate_lvm` does.

`activate_lvm` is called from three places: here, after the unlock, and on each pass of the wait for
the root. Each call works like this:

1. It asks `blkid -t TYPE=LVM2_member -o device` for the physical volumes. It returns at once when
   there are none, or when the list is the one the last call activated.
2. The first call that finds any loads the snapshot, thin, cache and write-cache targets with
   `modprobe -q -a`.
3. Each call that goes on adds a `VOLUME GROUPS` stage and runs `lvm vgchange -aay --sysinit`,
   which activates every logical volume set to activate automatically. `--sysinit` leaves out the
   monitoring daemon and background polling, and does not fail on locking, three things an
   initramfs cannot provide.

A failure marks the stage failed and nothing more; if the root was on that group, the root lookup
reports it missing.

The line after the function makes the first call only when `root=UUID=` or `cryptdevice=` is set, so
the live medium never runs `lvm` here. See
[Activating volume groups](../../kdos/03-architecture/boot-and-init.md#activating-volume-groups).

## Unlocking

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1076-1096 pin=758c5dbefd1e -->

This is the stage where you type the disk passphrase. When `CRYPTDEV` is set, by the command line
or by the slot, `unlock_root` runs in a stage of its own.

Once it succeeds, udev is given time to settle, because the filesystem inside the container has
only just appeared. `activate_lvm` then runs again for a volume group inside the container.

A failed unlock is the first stage that opens the rescue shell. It gives one of two reasons:

- three wrong passphrases: `Wrong passphrase three times. Ctrl+Alt+Del restarts and asks again.`
- a container that cannot be opened at all: `Failed to unlock <cryptdevice>`

## Hibernated session

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1098-1151 pin=830a7018a302 -->

This stage runs only when `claim` named a swap area. For a session it accepted, `wake_session` waits
up to ten seconds for that area, mounts the ESP again to delete the note, and hands the device to
`kdos-bootctl hibernate resume`. On a machine whose container was opened it asks for an encrypted
swap area, whatever the note says. When the kernel wakes the session, the saved system replaces this
one and nothing after that line runs.

For a session that was refused, or that did not wake, `drop` gives the swap area its own signature
back, and the boot goes on to the root. See
[Hibernation](../../kdos/03-architecture/boot-and-init.md#hibernation).

## The installed root

This is the path an installed machine takes. The script finds the root filesystem on a disk, mounts
it and hands the boot over to it.

### Root device

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1153-1173 pin=93a2f192a555 -->

With `ROOT_UUID` set, this is a disk boot. The path adds its three stages and asks `blkid -U` for
the root once a second for up to ten seconds. It runs `activate_lvm` before each try, so that a
volume group on a disk that appears late is activated in time. The first try is made at once: udev
has settled already, and on most machines it succeeds.

### Mounting and switching root

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1174-1234 pin=f3e7a84ac282 -->

The script first checks the filesystem. It reads the type with `blkid -o value -s TYPE`. When the
initramfs carries `e2fsck`, an ext2, ext3 or ext4 root is checked with `e2fsck -p`, which repairs
what is safe to repair without asking. An exit status of 4 or more means errors were left; the
script prints the status, shows `ROOT FILESYSTEM HAS ERRORS - RUN e2fsck` on the splash and mounts
the root anyway. The reasons are in
[Checking the root](../../kdos/03-architecture/boot-and-init.md#checking-the-root).

The root is mounted at `/newroot` with no type and no options, so `mount` probes the type and mounts
it read-write. The mount's own status is not tested. The test that follows is whether
`/newroot/sbin/init` is executable, which also fails when nothing was mounted.

When that test passes, the script does the following in order:

1. `kdos-bootctl settle /newroot`, when `kdos-bootctl` is carried, puts this release's copy of each
   `/etc` file an update kept from an earlier release in place, before `init` reads `inittab` or
   `rcS`: each `.kdos-new` whose kept file still holds bytes a list in
   `/usr/share/kdos/etc-pristine/` names replaces it, and the other pairs are listed in
   `/var/lib/kdos/etc-kept`. On a root with no account `kdos`, each group membership of `kdos`
   goes to the account numbered 1000, the owner, so a group an update added is the owner's.
   `|| true` keeps a failure from stopping the boot; a root it could not
   write is settled at the next boot. See
   [Settling a slot's `/etc`](../../kdos/03-architecture/boot-and-init.md#settling-a-slots-etc).
2. The splash draws `SWITCHING ROOT` and marks it done while `/dev` is still the initramfs's: its
   FIFO is in `/dev`, and nothing this script sends after the move reaches it.
3. `sp_root_release` has the splash name the release of the root just mounted.
4. On an `emergency` boot, `sp_release` stops the splash and leaves the console in text mode; on
   every other boot the splash survives the switch.
5. `udev_release` stops this `udevd`, as on the live path.
6. `/dev`, `/proc` and `/sys` are moved into the new root.
7. [`switch_root`]{.idx} makes `/newroot` the root and runs `/sbin/init` there as process 1, with
   `single` or `emergency` if the command line had one. `exec` means no line of this script runs
   after it.

When the root or its `/sbin/init` is not found, the stage is marked failed and the next line opens
the rescue shell.

## The live medium

This is the path taken when you boot the ISO from a USB stick or a disc, without installing. There
is no root filesystem on a disk, so the script finds the medium, mounts the system image on it and
builds a writable root over that image.

### Waiting for USB storage

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1237-1340 pin=4d82dbf65d60 -->

A USB stick can take a moment to appear after the kernel starts. These three functions let the
script wait for USB storage before it gives up on finding a persistence store, the filesystem that
keeps a live session's changes between boots. The functions are defined before the live path and
called once, from the overlay stage, to find that store.

`uptime_cs` sets `NOW` to the uptime in hundredths of a second.

`usb_scan` reads the USB device tree under `USB_DEVICES` and sets four variables:

- `USB_BUSY` names every hub port whose `state` is not `not attached`, `configured` or
  `suspended`, which is a device still being enumerated, and every interface of class `08` (mass
  storage) with no `host*/target*/*/block/*` beneath it, which is a stick usb-storage has not
  scanned yet.
- `USB_SEEN` lists the names of the USB devices, root hubs included.
- `USB_DISKS` lists the block devices found beneath the mass-storage interfaces.
- `USB_HUB` is 1 when a device other than a root hub has device class `09`, a hub.

`find_persist` calls `usb_scan` and then `blkid -L KDOS_PERSIST`, every tenth of a second. A
lookup that answers sets `PERSIST` and returns 0. Otherwise it returns 1 in either of two cases:

- `USB_BUSY` is empty, the quiet time has passed and `USB_DISKS` is what it was at the scan
  before;
- 10 seconds have passed since the first call.

The quiet time is reset to now whenever `USB_SEEN` changes, and to one second from now when a hub
is present. The extra second is there because a hub's empty ports report nothing between the hub
being configured and its first connection being seen.

One more rule covers a disk that has only just appeared. A disk's block device appears before the
kernel has read its partition table, so a lookup started then can miss the partition that holds
the store. That lookup opens the disk, and the open waits for the read. So when `USB_DISKS` has
changed, the function makes one more lookup at once, without sleeping, before it gives up. A boot
from a USB stick therefore makes two lookups.

The function prints two messages. Before its first sleep it prints
`Waiting for USB devices to settle before looking for a persistence store...`, and when the bound
is reached `USB storage still settling after 10s; no persistence store found`.

### Boot media

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1366-1517 pin=039fd82e4d08 -->

With no `root=UUID=`, the script looks for the medium the image was booted from. It tries these
devices in turn:

- `/dev/mapper/ventoy`. Ventoy is a tool that boots ISO files copied onto a USB stick. This is
  the device Ventoy's hook maps over the ISO file on a Ventoy stick; on any other boot it does not
  exist.
- Then every block node of `/dev/sr*`, `/dev/sd*`, `/dev/vd*`, `/dev/nvme*` and `/dev/mmcblk*`.

ISO9660 is the filesystem of an optical disc and of an ISO image. The script mounts each device
that carries an ISO9660 descriptor on `/mnt/iso` and looks for `system.sfs` at its top. It stops at the first that has one and belongs to this boot, and keeps its name in
`MEDIUM` for the persistence store.

**Which medium belongs to this boot.** The script reads this from the command line before the scan
starts: `kdos.medium=<id>`, which every live entry of the medium's `limine.conf` carries, goes
into `WANT_MEDIUM`. A node holding `system.sfs` is taken only when the first line of its
`kdos-medium.id` equals that id. One with another id, or with no `kdos-medium.id`, is a second
KDOS medium attached to the machine. The scan prints `<dev> is another KDOS medium (<id>), not
<wanted>`, unmounts it and goes on. Taking it would boot this kernel with another release's
`system.sfs` and its modules, and the installer would then call the wrong device the boot medium.

A command line without `kdos.medium=`, from an entry written by hand, takes the first node that
has `system.sfs`. The `Found KDOS media on <dev> (medium <id>)` line names the id it matched.
[The ISO](110-iso.md#limineconf) shows where the id comes from.

**How the scan runs.** The scan repeats every tenth of a second until ten seconds of uptime have
passed since it started, with these rules:

- A node that cannot be opened for reading is passed over without a read, and `WHY` records
  `no medium` for it. This is an optical drive with no disc, or a card reader with no card, whose
  open fails with `ENOMEDIUM` and which mount would only answer with `Can't open blockdev`. The
  size in `/sys/class/block/<name>/size` is no test for this, because an empty optical drive
  reports a guessed size rather than 0. The node is not recorded, so a disc that is still spinning
  up is tried on a later pass.
- A node that opens is read before anything mounts it: `dd` takes the five bytes at 32769, where
  an ISO9660 primary volume descriptor carries `CD001`, through a plain read that claims nothing.
  A node without them is `not ISO 9660` and is never mounted. The read comes first because a mount
  opens its device exclusively, and Ventoy's hook builds `/dev/mapper/ventoy` over the stick while
  the scan runs: a mount of the stick or of its exFAT partition at that moment makes the mapping
  fail with `Device lookup failed (-EBUSY)`, and the boot is left without a medium. Only a node
  with the descriptor is mounted, and a mount that still fails records
  `ISO 9660 that does not mount`.
- `CHECKED` lists, space-separated, every node that has mounted, and every node other than an
  optical drive (`/dev/sr*`) without the descriptor or whose ISO9660 mount failed. A node on that
  list is skipped on later passes, because a filesystem without `system.sfs` will not grow one and
  a disk that is not ISO9660 will not become one. An optical drive is read again, for a disc still
  spinning up.
- `SEEN` lists every node the scan has come across. The first time a node is seen, on whichever
  pass, the scan prints `Checking <dev>...`, and that first mount alone prints its errors.
- `WHY`, an associative array, keeps what each node turned out to be: `no medium`,
  `not ISO 9660`, `ISO 9660 that does not mount`, `ISO 9660 without system.sfs` or
  `another KDOS medium (<id>)`, where `<id>` is `none` for a medium without `kdos-medium.id`.
- An unmount that fails sets `STUCK` and ends the scan, because a second mount on a busy `/mnt/iso`
  would stack on top of the first.

**When nothing is found.** `FOUND=0` at the end, after the time is up or after a stuck unmount,
makes the script report what it tried:

1. It prints one line, `No KDOS media; tried:` and each node of `SEEN` with its `WHY`.
2. It keeps the same list in `RESCUE_TRIED`, one node to a line (`  <dev>: <WHY>`, cut to 80
   columns), at most eight lines and then `  ...and N more; the serial line lists every one.`, or
   `  no block device appeared` when `SEEN` is empty. `rescue` shows it on `tty1` under a serial
   console.
3. It opens the rescue shell with `Failed to find the KDOS live medium.` and the hint
   `MEDIA_HINT`, `Write the whole ISO with dd, Rufus DD mode or Ventoy; copied files cannot boot.`

The scan relies on the medium's ISO9660 filesystem being at the start of the whole-disk node;
[The ISO](110-iso.md#xorriso) shows how the image keeps it there.

### System image

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1519-1540 pin=342c388bc0e9 -->

`system.sfs` is a file on the medium that holds the live system's root filesystem as SquashFS, a
compressed read-only filesystem. To mount a file as a filesystem, the script attaches it to a loop
device, a block device backed by a file.

`losetup -f` prints the first unused loop device, with `/dev/loop0` as the fallback. `losetup -r`
attaches `system.sfs` to it read-only, since it sits on a read-only filesystem, and the device is
mounted at `/mnt/system` as [squashfs]{.idx term="SquashFS"}. A failure of either opens the rescue
shell, the first with `Failed to set up a loop device for system.sfs` and the second with
`Failed to mount system.sfs`.

### Overlay root

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1542-1626 pin=c7851769605c -->

The system image is read-only, but a running system has to write files. The root of a live session
is therefore an [overlay]{.idx}: `system.sfs` as the read-only lower layer, and a writable upper
layer where every change lands. The upper layer comes from one of two places.

1. Unless the command line has `nopersist`, `find_persist` looks for a filesystem labelled
   `KDOS_PERSIST`, waiting for USB storage as
   [Waiting for USB storage](#waiting-for-usb-storage) describes. When one exists and is not of a
   type that cannot hold an upper layer (vfat, exfat, ntfs, iso9660, squashfs), it is mounted at
   `/mnt/persist`, and its `upper` and `work` directories are used.

   How it is mounted depends on where it is. A store on the disk in `MEDIUM` is mounted through a
   loop device that `persist_dev` sets up at the partition's offset and length, with direct I/O,
   because the medium's whole-disk mount makes the kernel refuse to open any partition on that
   disk. A store on another disk is mounted directly.

   If the mount or the overlay over it fails, the store is unmounted, the loop is detached, and
   the script goes on to the second choice.
2. Otherwise a tmpfs, a filesystem held in memory, is mounted at `/mnt/overlay` and its `upper`
   and `work` directories are used, and the session lasts until the machine is switched off.

Every way the store can fail ends in the second choice and never in the rescue shell. The tmpfs
overlay mount is not checked. What the store is and how `kdos persist` makes one is in
[The live medium and persistence](../../kdos/03-architecture/boot-and-init.md#the-live-medium-and-persistence).

### Moving the mounts

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1628-1695 pin=f42f252c86aa -->

The new root is ready, and this block prepares the handover to it. The steps run in this order:

1. The mount points the real init expects are made in the new root.
2. The splash draws `SWITCHING ROOT`. The stage is settled here, before `/dev` moves, since the
   FIFO that carries the splash's commands is in `/dev`.
3. The script looks for `/sbin/init`. A missing `/sbin/init` fails the stage, prints what `ls -l`
   can see of it and opens the rescue shell while `/dev`, `/proc` and both of the image's mounts
   are still where the initramfs left them.
4. Once `/sbin/init` has been found, `umount -l` detaches the squashfs at `/mnt/system` and, on a
   boot in RAM, the tmpfs at `/mnt/overlay`, and `rmdir` removes both mount points. The overlay
   took private copies of its layers when it was mounted, so the root keeps reading them. The
   detach comes before `/proc` moves, because util-linux `umount` finds its target in
   `/proc/self/mountinfo` and without it detaches nothing.
5. The stage is marked done, `sp_root_release` has the splash name the release of the overlay
   root, and `udev_release` stops this `udevd`.
6. `/dev`, `/proc` and `/sys` are moved into the new root.
7. Two more mounts are moved: `/mnt/iso`, the medium itself, guarded by a test for `system.sfs` on
   it, and `/mnt/persist` when a store is in use. Both have to be reachable by name from the
   booted system.

### Switching root

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1698-1717 pin=dc14930c2ff2 -->

`switch_root` starts the real `/sbin/init` from the overlay, as on the installed path. Before it
does, it deletes the initramfs's own files to give back their memory, and it never crosses into
another mount. One mount still under `/mnt` would keep `/mnt` from going, with
`switch_root: failed to unlink mnt: Directory not empty` on the console, which is why the squashfs
and the tmpfs were detached above.

On an `emergency` boot `sp_release` has already stopped the splash, before `/dev` moved, leaving
the console in text mode. On every other boot the splash survives it, as the comment says.

The last line of the script is a `rescue` too, so that `init` never runs off its end.

## See also

- [The initramfs](090-initramfs.md): how the tree this script runs in is built
- [The sequence](../../kdos/03-architecture/boot-and-init.md#the-sequence): every stage of a boot,
  from the firmware to the desktop
- [When a boot stops](../../kdos/03-architecture/boot-and-init.md#when-a-boot-stops): what each
  stage's failure looks like, and where to look
- [Finding the root](../../kdos/03-architecture/boot-and-init.md#finding-the-root)
- [rcS and the service scripts](../../kdos/03-architecture/boot-and-init.md#rcs-and-the-service-scripts):
  what `/sbin/init` runs next

<!-- book-nav -->
---

*Part XV. The image, chapter 381.* Previous: [380. The initramfs](090-initramfs.md) · [Contents](../README.md) · Next: [382. The pack store and the base pack](100-packs.md)
