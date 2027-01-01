# Boot and init

This chapter follows a KDOS machine from the moment it is switched on to the login screen, and
names the program that owns each step. It is written for two readers. One has a machine that stops
somewhere along that path and needs to know which program to look at. The other is a contributor
who wants to change the boot loader, the initramfs, the splash, the slots, `rcS` or the login.

The programs on the path are, in the order they run:

- the Limine boot loader, which shows the boot menu and loads the kernel;
- the kernel's early microcode loader, which gives the processor its vendor's updates;
- the initramfs, a small system the kernel runs from memory to find the real one, and its boot
  splash;
- the A/B root slots, two root partitions that let an update be tried and undone;
- `rcS` and the service scripts, which start the system's services;
- the display manager, which draws the login screen.

Read two other pages first. [The architecture overview](overview.md) shows where boot sits in the
running system. [Getting started](../02-user-guide/getting-started.md) describes the same path from
the user's side: what appears on screen and which menu entry to pick.

If you are here because a boot failed, read [The sequence](#the-sequence) and
[When a boot stops](#when-a-boot-stops), then go to the section for the step that failed.

Several sections are reference for contributors. They change nothing about how a running machine
behaves, so you can skip them when you are diagnosing a boot:

- [Why the plate is opaque](#why-the-plate-is-opaque)
- [The margin ceiling](#the-margin-ceiling)
- [The artwork](#the-artwork)
- the build checks listed in [The initramfs](#the-initramfs)
- [Tools that must be util-linux's](#tools-that-must-be-util-linuxs)

After this chapter you can say:

- which stage a boot reached, and where that stage writes its log;
- what each kernel command-line word does;
- how the A/B root slots decide which root to boot, when a boot counts as good, and when to roll
  back.

What happens after the login screen is [The session](session.md).

A few general words come up on every page about booting:

- **Firmware** is the software built into the machine that runs when it is switched on. A PC has
  one of two kinds, BIOS or UEFI, and KDOS boots from both.
- A **boot loader** is the program the firmware starts. Its job is to load the kernel.
- The **kernel** is Linux itself: the program that drives the hardware and runs every other
  program.
- The **kernel command line** is a line of words the boot loader passes to the kernel. The kernel
  reads some of them, and the programs that run after it read others.
- A **virtual terminal** (`tty1`, `tty2` and so on) is one of the text screens the kernel provides
  on the display and keyboard.
- A **serial line** is a simple text connection to the machine through its serial port. A virtual
  machine can offer one as well.

These terms are specific to KDOS, or are used in a specific way throughout the chapter:

| Term | Meaning |
|---|---|
| ESP | The EFI system partition: a small FAT partition the firmware reads. On an installed KDOS machine it holds the boot loader, the kernels, the boot menu and the A/B boot state, and the running system mounts it at `/boot/efi`. |
| initramfs | The small archive the kernel unpacks into memory and runs first. Its `init` script finds, unlocks and mounts the real root, then hands over to it. |
| Root slot | One of two root partitions, `a` and `b`, on a machine set up for A/B updates. One is the *active* slot, known to work; the other can hold an update on *trial*. Not the same thing as a colour [slot](../06-reference/glossary.md#slot). |
| Live medium | The KDOS ISO, booted from a USB stick or optical disc, running from a compressed image with an in-memory (or persistent) overlay on top. |
| Splash | `kdos-splash`, the program that draws the boot animation and the stage list on the framebuffer from the initramfs until the display manager takes the screen. |
| Display manager | SDDM, the daemon that owns the login screen on tty1. It runs its greeter on a copy of KWin as the `sddm` account and starts each user's Plasma session. |
| elogind | The login and seat manager (`org.freedesktop.login1`): it tracks every login as a session, hands the active session's compositor the display and input devices, and carries out suspend, power-off and reboot. It is not an init system; init is sysvinit's. |
| Runlevel | The state sysvinit's `init` keeps the machine in, named in `/etc/inittab`: `3` is the running system, `S` single-user, `0` power-off and `6` reboot. Each `inittab` entry lists the runlevels it runs in, and `telinit` moves between them. |

## The sequence

This table lists every step of a boot in order, with the program that runs it. Use it to place a
failure: once you know the last step that completed, you know which program to look at next.

| # | Stage | Run by |
|---|---|---|
| 1 | Firmware, BIOS or UEFI | The machine |
| 2 | Limine, from the ESP on UEFI or from the MBR on BIOS | The firmware |
| 3 | The kernel, with its command line | Limine |
| 4 | Early microcode load | The kernel, before any filesystem exists |
| 5 | The initramfs `init`: mounts `/proc`, `/sys`, `/dev`, `/dev/pts` and `/dev/shm`, starts the splash | The kernel |
| 6 | Device manager: `udevd`, trigger, settle | The initramfs `init` |
| 7 | Software RAID assembly (`mdadm --assemble --scan`), when `mdadm` is carried | The initramfs `init` |
| 8 | Filesystem modules: `loop`, `isofs`, `squashfs`, `overlay` | The initramfs `init` |
| 9 | A/B slot selection, when the command line names `bootstate=` | `kdos-bootctl select` |
| 10 | Volume-group activation, then the encrypted-root unlock, then activation again | `lvm`, `cryptsetup` |
| 11 | Wake a hibernated session when there is one, which ends this boot; else find, check and mount the root and settle its `/etc` (installed), or find the medium and build the overlay (live) | The initramfs `init`; `kdos-bootctl settle` |
| 12 | `switch_root` | util-linux's `switch_root` |
| 13 | `/etc/init.d/rcS` | init (sysvinit), as its `sysinit` entry |
| 14 | The numbered service scripts ([boot order](../02-user-guide/administration.md#services)) | `rcS` |
| 15 | The first boot mark, `/run/kdos/bless/userspace` | `rcS`, last |
| 16 | The splash hands the screen over (`kdos-splash handoff`) | `rcS` |
| 17 | `kdos-dm` on tty1; `kdos-getty` on tty2; `serial-getty` (`agetty`) on `ttyS0` | init, as `respawn` entries of runlevels 2 to 5 |
| 18 | SDDM, and its login screen on a copy of KWin | `kdos-dm` |
| 19 | The Plasma session, after a password or an automatic login | SDDM |
| 20 | The second boot mark, then `kdos-bootctl mark-good` | `kdos-notice --bless` in the session, then `kdos-sysupdated` |

A few of the steps need a word of explanation:

- **Step 2.** The MBR, the master boot record, is the first sector of a disk, where BIOS firmware
  looks for boot code.
- **Step 7.** Software RAID is the kernel joining several disks into one array.
- **Step 10.** A volume group is a pool of disk space that LVM, the Linux volume manager, divides
  into volumes.
- **Step 11.** Settling puts each default an update kept from an earlier release where the new
  release's copy belongs; it changes nothing on a root it has settled. See
  [Settling a slot's `/etc`](#settling-a-slots-etc).
- **Step 12.** `switch_root` is the command that makes the mounted root the root of the running
  system and starts its init in place of the initramfs.
- **Step 17.** A getty is a program that puts a text login prompt on a terminal. A `respawn` entry
  is one that init starts again whenever its program exits.
- **Step 19** is [the session](session.md). A machine set to log in by itself reaches the desktop
  without anyone typing anything. Otherwise the login screen asks for a password.
- **Step 20** is what confirms an update on trial; see
  [Counting and confirming](#counting-and-confirming).

`tty2` is the recovery console. It is a plain `agetty`, so a machine whose GPU driver fails to come
up, or whose login screen keeps failing, still has a login prompt there. Press `Ctrl+Alt+F2` to
reach it from the desktop or the login screen, and `Alt+F2` at a text console. Which terminal leads
back is in [The console](#the-console).

## When a boot stops

The splash names each stage as it runs, so the last line it shows is the stage that stopped. A
stage appears only on a boot that runs it.

The initramfs stages come first, in this order:

1. `DEVICE MANAGER`
2. `RAID`
3. `FILESYSTEM MODULES`
4. `BOOT SLOT`
5. `VOLUME GROUPS`
6. `UNLOCKING`
7. `HIBERNATED SESSION`

The stages after those depend on what is booting:

- On an installed machine: `ROOT DEVICE`, `MOUNTING ROOT` and `SWITCHING ROOT`.
- On the live medium: `BOOT MEDIA`, `SYSTEM IMAGE`, `OVERLAY ROOT` and `SWITCHING ROOT`.

After `switch_root`, `rcS` adds `MOUNTING FILESYSTEMS`, then one stage per enabled service script,
named after the script in capitals, and last `STARTING SESSION`.

Find where your boot stopped in this table:

| Where it stopped | What happened | Where to look |
|---|---|---|
| Before the menu | The firmware found no boot loader | [Limine and the kernel command line](#limine-and-the-kernel-command-line) |
| An initramfs stage, then a shell | The root, the medium or the container could not be found or opened | The reason on the splash and on `tty1`, which then holds a rescue shell; the full log on the serial line when it is the console (every live entry). See [The rescue shell](#the-rescue-shell), then [Finding the root](#finding-the-root), [Unlocking an encrypted root](#unlocking-an-encrypted-root), [`blkid`](#blkid) |
| `ROOT FILESYSTEM HAS ERRORS - RUN e2fsck` | `e2fsck -p` left errors on an ext root | [Checking the root](#checking-the-root) |
| `fsck: errors left uncorrected` | A non-root filesystem has errors | `/run/kdos-fsck.log` |
| A service stage marked failed | That service script exited non-zero; the failed stage and up to six lines of its output stay on the splash for the rest of the boot | `/run/kdos-init.<name>.log`, and `/run/kdos-svc.<name>.log` for a supervised daemon |
| A text login prompt on tty1 instead of the login screen | SDDM is missing, has no `sddm` account, or exited three times within a minute, and `kdos-dm` put a password prompt there instead | syslog under `kdos-dm`, `/var/log/sddm.log` and `sddm.log.old`; see [The display manager](#the-display-manager) |
| A black screen after the splash | SDDM is running but its greeter does not draw | Press `Ctrl+Alt+F2` and log in on tty2; `/var/log/sddm.log` |
| The login screen comes back after a password | The session did not start | syslog under `kdos-session`, whose lines for that login name the last stage it reached, and `~/.local/share/sddm/wayland-session.log`; see [A login that comes straight back](#a-login-that-comes-straight-back) |
| A text login prompt with the wrong font or colours | The console setup did not complete | `/run/kdos-getty.<tty>.log` |

Everything the initramfs prints goes to `/dev/console`, the device the kernel sends its own
messages to. Where that is depends on the boot (see
[the `console=` row](#command-line-parameters-kdos-reads)):

- On the live medium it is the serial port. A machine that dies behind the splash can still be
  read from a serial line or from a virtual machine's serial output.
- On an installed machine it is the first virtual terminal, the same screen the splash draws on.
  A failure quits the splash before the rescue shell opens there, so the reason and the prompt
  are on the text console; see [The rescue shell](#the-rescue-shell).

## Limine and the kernel command line

This section covers the first thing you see after power-on: the boot loader, its menu, and the
words it passes to the kernel. Read it when a machine shows no menu, when you want to know what a
menu entry does, or when you are changing how the menu looks.

The boot loader is [Limine](https://limine-bootloader.org/) (the `limine` port, 12.11.3), and KDOS
uses no other. The same binary, the same configuration file and the same menu serve BIOS and UEFI,
so what a machine shows at power-on does not depend on how it started.

The firmware finds Limine in one of two ways:

- **On UEFI** the firmware loads `EFI/BOOT/BOOTX64.EFI`.
- **On BIOS** the firmware runs the boot code in the first sector of the disk. `limine
  bios-install` writes that code, and the code finds `limine-bios.sys` by name in the root, `/boot`,
  `/limine` or `/boot/limine` of a volume it can read.

The live medium carries both paths, and so does an installed disk: the installer writes that boot
code whatever the installing machine booted as.

A disk partitioned as GPT (the GUID partition table, the layout the erase plan uses) needs one more
piece for a BIOS boot. On a GPT disk the gap after the first sector holds the partition table, so
Limine's BIOS stage cannot go there. It goes into a 1 MiB BIOS boot partition (type
`21686148-6449-6E6F-744E-656564454649`) instead. That is partition 2 of the erase plan's layout,
and `limine bios-install <disk> 2` fills it; see
[kinstall](../04-programs/kinstall.md#both-firmwares).

#### 32-bit UEFI firmware

`BOOTIA32.EFI` sits beside the 64-bit binary, and the two never compete. A 64-bit CPU does not
imply a 64-bit firmware: early Atom tablets and a few netbooks run this kernel and this userland
but can load only a 32-bit EFI binary. Firmware reads the one `EFI/BOOT/BOOT<arch>.EFI` it can
execute and ignores the other.

- The `limine` port builds both from one source (`--enable-uefi-x86-64 --enable-uefi-ia32`).
- The ISO carries both under `EFI/BOOT/`. Its UEFI El Torito image, `limine-uefi-cd.bin`, gathers
  whichever EFI binaries the build produced. (El Torito is the specification firmware follows to
  find a boot image on a disc.)
- The installer copies `BOOTIA32.EFI` to the ESP where it exists and warns when it does not.

The cost is about a hundred kilobytes and one more freestanding build. A freestanding build is one
with no C library, as code that runs under the firmware needs.

#### The firmware's boot entry

UEFI firmware keeps a list of boot entries in NVRAM, its own settings memory. Each entry names one
loader file on one partition. When no entry applies, the firmware uses the removable-media
fallback: it looks for `EFI/BOOT/BOOT<arch>.EFI` itself.

An NVRAM boot entry names exactly one path, so the installer has to choose between the two
binaries. The removable-media fallback picks between them by itself. `efibootmgr --create`, the
command that writes an entry, cannot, and an entry pointing at a binary the firmware cannot load
fails rather than falling through to the next option. `kinstall` therefore reads
`/sys/firmware/efi/fw_platform_size` and writes an entry labelled `KDOS` for the matching path.

A kernel that does not publish that file leaves the installer assuming 64, which covers nearly
every machine. Where the assumption is wrong, a 32-bit firmware still boots the disk through the
removable-media fallback.

The entry also names a partition number. The installer reads it from the kernel's
`/sys/class/block/<node>/partition` for the ESP it actually wrote to. It never works the number out
from the device name, because only a wiped disk has its ESP at index 1, and an install that reuses
existing partitions uses whichever one was chosen. Where the number cannot be read, the installer
writes no entry and says so. The removable-media fallback still starts the disk, while an entry
naming the wrong partition would be a boot option the firmware cannot load.

### Where the kernel is kept

The kernel and initramfs are placed where the loader is certain to read them:

- on the ISO9660 filesystem (the filesystem of an optical disc image) for the live medium;
- on the **ESP** for an installed system.

Limine reads FAT and ISO9660. It does not read most of the root filesystems the installer offers,
which include xfs, f2fs and anything under LUKS (the Linux disk-encryption format). A kernel on the
root filesystem would therefore make booting depend on a driver the boot loader does not have.

On the medium, keeping them on ISO9660 has a second benefit. The El Torito ESP stays down to
Limine's own two-megabyte image, rather than carrying the kernel and initramfs twice.

Three programs write the loader configuration, and nothing else does:

| Writer | File | When |
|---|---|---|
| `script/phases/70_image/110_iso.sh` | `boot/limine/limine.conf` on the live medium | At build time |
| `kinstall` | `limine.conf` at the root of the installed machine's ESP | At install time |
| `kdos-bootctl` | The `/KDOS` entries of that same file, and its theme keys; plus `EFI/kdos/trial/limine.conf` during a UEFI update trial; and, through `loaders`, the entries of other systems' loaders | Whenever the boot state or the accent changes; see [One kernel per slot](#one-kernel-per-slot), [One boot through BootNext](#one-boot-through-bootnext) and [Restamping an installed machine](#restamping-an-installed-machine). `loaders` runs at install time, by hand, and once at each root's first confirmed boot, from `mark-good`; see [Other systems' loaders](#other-systems-loaders) |

The installed machine's file is at the root of the ESP for a reason. Limine looks beside its own
EFI binary first and then at `/boot/limine/`, `/boot/`, `/limine/` and `/` on each volume, and only
that last set is searched on BIOS. The root of the ESP is therefore the one path both firmwares
find. A second copy beside `BOOTX64.EFI` would be the copy that goes stale.

There is a single exception: `EFI/kdos/trial/limine.conf`, which sits beside a copy of the loader.
`kdos-bootctl` writes it from the root's file for the length of a UEFI update trial and deletes it
afterwards.

`fwupd`, the service that updates device firmware, never touches the loader configuration. It
writes to the ESP only while a firmware update is staged, and what it writes is one of:

- a capsule (the update file) under `EFI/kdos/fw/` with `EFI/kdos/fwupdx64.efi` and a one-shot
  `BootNext` entry naming it;
- a capsule under `EFI/UpdateCapsule/`, for firmware that reads one from disk.

The boot order is not changed, and the boot after the update is Limine's again.

An updated kernel reaches the ESP through `kdos-bootctl deploy`, which copies it into its root
slot's directory there; see [A new kernel](#a-new-kernel), after the slots are introduced.

### The menu

The menu is where you choose what to start. It counts down for ten seconds (`timeout: 10`), on the
live medium and on an installed system alike, and then boots the default entry. The keys work like
this:

- Up or Down stops the countdown and leaves the menu up.
- Enter, Space and Right boot the highlighted entry at once, because Limine reads them as "boot
  this entry" even while it counts down.
- Any other key also stops the countdown.

The countdown is time spent before the kernel exists, but it is what makes the recovery entries
reachable. A countdown short enough to miss makes them unreachable on exactly the machine that
needs them. Setting `timeout: 0` does not boot at once with a menu: it boots the default entry
without drawing a menu at all, and those entries go with it.

The entries are:

| Live medium | Installed machine |
|---|---|
| `KDOS Live`: start from the medium | `KDOS <version>`: start this machine |
| `KDOS Live (screen reader)`: adds `kdos.screenreader`, which turns Orca on for the live session (`64_live-screenreader`); second, so Down and Enter reach it unseen | `KDOS <version> (verbose)`: `loglevel=7` and no `quiet`: every kernel and boot message on the screen, no splash |
| `KDOS Live (clean session)`: adds `nopersist`, ignoring the persistence store | `KDOS <version> (single user)`: `loglevel=7 single`, a verbose boot (see below) |
| `KDOS Live (verbose)`: `loglevel=7` and no `quiet`, with the screen last of the `console=` words: every kernel and boot message on the screen, no splash | `KDOS <version> (slot <X>)`: the other root slot, when it has a root and a kernel |
| | One entry for each other system's EFI loader found: UEFI only (see [Other systems' loaders](#other-systems-loaders)) |
| `Memory Test (memtest86+)`: UEFI only | `Memory Test (memtest86+)`: UEFI only |

The `KDOS <version> (single user)` entry boots to runlevel `S`. `rcS` runs as on every boot, so
every enabled service starts. Then `sulogin`, the program that asks for root's password and opens a
root shell, runs on the console, with no gettys and no desktop. Leaving that shell continues to
runlevel 3, the running system. See
[Single-user and emergency mode](#single-user-and-emergency-mode).

The memory test, memtest86+, is an EFI binary. Its entry therefore carries `if_fw_type: UEFI` and
is hidden on a BIOS boot, where it could not start. The entry is left out when the payload
(`/usr/share/kdos/memtest86plus/memtest.efi`) is not installed.

#### Other systems' loaders

If the computer holds another operating system, the KDOS menu can start it on a UEFI boot.
`kdos-bootctl loaders [<limine.conf>]` (`src/system/kdos-tools/loaders.c`) gives each other
system's EFI loader an entry of the installed menu. `kinstall` runs it on the new ESP's file. Run
it by hand, as root, after installing or removing another system.

Each root also searches once by itself, at the first boot of it that `mark-good` confirms (see
[Counting and confirming](#counting-and-confirming)). The update client runs no search, so this is
how a root that an update wrote gets the other systems into its menu.

Where it looks:

- The search reads the ESP that holds the file, then every other GPT partition typed as an ESP.
  Each is mounted read-only at a directory of its own under `/run` and unmounted before the next.
- `EFI/BOOT`, the firmware's fallback, and `EFI/kdos` are never searched, nor a name holding
  anything but letters, digits and `. _ + -`.

What counts as a loader:

- `EFI/Microsoft/Boot/bootmgfw.efi`, titled `Windows Boot Manager`.
- In any other directory under `EFI/`, the first of `shimx64.efi`, `grubx64.efi`,
  `systemd-bootx64.efi` and `refind_x64.efi`, titled after the directory (`EFI/ubuntu` is
  `Ubuntu`).

The menu's own ESP comes first, its directories in name order, then the other ESPs in the order of
their GUIDs. The entries look like this:

```
/Windows Boot Manager
    comment: Another system on this computer
    protocol: efi
    path: boot():/EFI/Microsoft/Boot/bootmgfw.efi

/Ubuntu
    comment: Another system on this computer
    protocol: efi
    path: boot():/EFI/ubuntu/shimx64.efi
```

How an entry names its loader depends on which ESP the loader is on:

- A loader on the menu's own ESP is reached through `boot()`.
- A loader on another ESP is reached through `guid()` with that partition's GPT unique GUID.
  Limine matches that GUID for a FAT volume, since FAT has no filesystem GUID. The entry's title
  names the GUID's first eight digits. Fedora's shim on a second disk's ESP is the entry
  `/Fedora (partition 3b1e6c0a)`, with the same comment and protocol and the path
  `guid(3b1e6c0a-5d4f-4e2b-9a7c-1f2e3d4c5b6a):/EFI/fedora/shimx64.efi`.
- An ESP on a dos disk (one with the older MBR partition table) has no such GUID and is not
  searched.

The entries are Limine 12.9.0's syntax and nothing newer, because a machine installed from v0.2
keeps that Limine on its ESP and this menu is rewritten there. Both forms have been booted under
12.9.0 in a virtual machine, chainloading an EFI program from the menu's ESP and from a second
disk's. (Chainloading is one boot loader starting another.) Limine hides an `efi` entry on a BIOS
boot by itself.

The comment `Another system on this computer` is what marks the entries as belonging to this
command. Each run drops every entry carrying it and writes the new set after the last `/KDOS`
entry. Because the new set goes after the KDOS entries, `default_entry`, which counts from the top,
still lands on KDOS. Nothing is written when nothing changed. The A/B rewrite keeps every entry it
does not own, so a deploy or a trial carries them as they are. `--print` writes the entries to
standard output and the file not at all.

#### How the menu is drawn

The menu is drawn as a character grid in the [accent](../06-reference/glossary.md#accent) in force
(the colour scheme the machine is set to), over a dimmed full-screen backdrop. Its font is Terminus
`ter-i16n`, an 8x16 face in the CP437 encoding Limine indexes by. The console's own face,
`ter-kdos32n`, is not usable here: Limine reads only 8-dot-wide fonts, and only Terminus's `-i`
faces are CP437. `script/phases/70_image/psf2limine.py` refuses both mistakes rather than
converting them. See
[Theming the boot menu](../02-user-guide/theming.md#the-boot-menu-the-splash-and-the-text-consoles)
for what you can change and [the design language](design-language.md) for where the colours come
from.

`kcol_limine_conf()` in libkcolor emits the whole look, and both writers call it: the ISO step
through `kdos-bootctl theme --print`, and `kinstall` directly. One function means a USB stick and
the machine installed from it cannot show different colours.

The only lines the writers own themselves are the ones that name files rather than colours
(`wallpaper`, `term_font` and `term_font_size`), because those files are in different places for
each:

| File | On the live medium | On an installed machine |
|---|---|---|
| Font | `psf2limine.py` converts `ter-i16n` in the image phase and writes `boot/limine/font.bin` straight into the ISO tree. It is not in the root filesystem. | `kinstall` copies `/mnt/iso/boot/limine/font.bin` (where the initramfs mounts the medium; the target is mounted beside it at `/mnt/kinstall`), else the running system's own `/boot/efi/EFI/kdos/font.bin`, to `EFI/kdos/font.bin` |
| Backdrop | `/usr/share/kdos/boot/kdos-backdrop.png`, falling back to `kdos-banner.png`, copied to `boot/limine/wallpaper.png` | The same two files, which the `fs/` overlay ships in the root, copied to `EFI/kdos/wallpaper.png`, so an install run with no medium mounted still gets its artwork |

A machine still boots when either file is missing: Limine draws its own face on a plain backdrop,
and the entries are unchanged.

### Command-line parameters KDOS reads

Each menu entry passes a line of words to the kernel. This table lists the words KDOS acts on, the
program that reads each, and what it means. You can add a word to an entry in Limine's entry
editor (`E` on an entry).

| Parameter | Read by | Meaning |
|---|---|---|
| `root=UUID=<fs-uuid>` | The initramfs | The filesystem to mount as root. The live medium passes `root=/dev/ram0`, which the initramfs ignores; with no `root=UUID=` it searches for the medium instead. |
| `cryptdevice=UUID=<luks-uuid>:<name>` | The initramfs | A LUKS container to open before looking for the root. `/dev/<node>:<name>` is also accepted, and an empty name becomes `kdosroot`. |
| `bootstate=UUID=<esp-uuid>` | The initramfs, for `kdos-bootctl` | Which ESP holds the A/B state file. Without it no slot selection runs. |
| `kdos_slot=a` or `b` | `kdos-bootctl select` and `mark-good` | The slot whose ESP directory this kernel came from. Every installed-machine entry carries one. |
| `kdos_menu=trial` | `kdos-bootctl select` | The entry is one of the confirmed slot's in a `BootNext` trial's menu, so picking it sets the candidate aside (`abandoned`) rather than recording it as `failed`. Only `EFI/kdos/trial/limine.conf` writes it. |
| `kdos.splash=phosphor`, `kdos.splash=snow` | `kdos-splash` | The splash's CRT motion, or Modern with snow for the holiday look; absent, or any other value, is the flat Modern one. `kdos-bootctl splash` writes it on every KDOS entry (see [The splash](#the-splash)). |
| `noresume` | `kdos-bootctl hibernate` | Drop a hibernated session instead of waking it, and offer no hibernation in this boot. `single` and `emergency` drop one too. |
| `nopersist` | The initramfs, live medium only | Ignore the persistence store; this session is not saved. |
| `kdos.medium=<id>` | The initramfs, live medium only | Carried by every live entry of the medium's `limine.conf`: the medium scan takes only a medium whose `kdos-medium.id` holds this id, the first 16 hexadecimal digits of its `system.sfs`'s sha256. Absent, the first medium found is taken. |
| `panic=10` | The kernel | Added to the candidate's entry during a UEFI update trial, unless the command line already sets `panic=`. The kernel is built with `CONFIG_PANIC_TIMEOUT=0`, so without it a panicking kernel waits for the reset button. |
| `single` | The initramfs, handed on to init | Carried by the installed menu's `(single user)` entry. Init runs `rcS` and then `sulogin`, with no consoles and no desktop. |
| `emergency` | The initramfs, handed on to init | `sulogin` before `rcS`: only the initramfs's mounts exist. No menu entry carries it; add it in Limine's entry editor (`E` on an entry). |
| `quiet loglevel=3`, `loglevel=7` | The kernel; `quiet` also by `kdos-splash`, `20_dmesg.sh` and `22_syslog.sh` | Normal and verbose entries. Without `quiet` the splash draws nothing, and the console log level stays the one `loglevel=` set for the whole boot: `20_dmesg.sh` does not lower it and `syslogd` runs with `-l`, which keeps the kernel's console logging on. With `quiet`, `20_dmesg.sh` sets level 3 and `syslogd` turns console logging off. |
| `vt.global_cursor_default=0` | The kernel | No text cursor on any virtual terminal. Carried, with `quiet loglevel=3`, by every installed entry that boots to the desktop, so nothing is drawn between the splash and the login screen. |
| `console=` | The kernel | Where kernel messages and `/dev/console` go. The last one named wins. |

#### Where the console is

The `console=` words decide which screen shows the boot's text, and they differ between the menu
entries:

- **The live medium's quiet entries** carry `console=tty0 console=ttyS0,115200n8`, so there the
  last `console=` is the serial port. Kernel and initramfs messages go to the serial line and the
  display shows nothing. That is what leaves the framebuffer (the kernel's plain pixel display)
  free for the graphical splash.
- **`KDOS Live (verbose)`** carries `console=ttyS0,115200n8 console=tty0`. The screen is
  `/dev/console`, so the initramfs's and `rcS`'s lines are drawn there with the kernel's, and the
  serial line still gets every kernel message.
- **An installed machine's entries** carry `console=tty0` alone, so there `/dev/console` is the
  first virtual terminal.

Every live entry names the serial speed, 115200 baud 8N1. A bare `console=ttyS0` runs the port at
9600 baud, and the kernel writes each message to the UART (the serial port's chip) at that rate,
which holds the verbose boot's screen black for about half a minute.

Whichever entry is booted, two things reach `tty1` directly. The encrypted-root prompt is drawn
through the splash and read from `/dev/tty1` explicitly, rather than through `/dev/console`. A boot
the initramfs cannot finish puts its reason and a rescue shell on `tty1` as well as on
`/dev/console` ([The rescue shell](#the-rescue-shell)).

### Restamping an installed machine

Changing the accent changes the colours of the boot menu and the text consoles too. The command
behind that is `kdos-bootctl theme <accent>`, which rewrites the look of both in place. It makes
two writes.

**The boot menu.** In `limine.conf` it touches only the keys the theme owns:

- `interface_branding`, `interface_branding_colour`
- `interface_help_hidden`, `interface_help_colour`, `interface_help_colour_bright`
- `backdrop`
- `term_background`, `term_foreground`, `term_background_bright`, `term_foreground_bright`
- `term_palette`, `term_palette_bright`
- `term_margin`, `term_margin_gradient`
- `wallpaper_style` and `term_font_scale`

A `_color` spelling of any `_colour` key counts as the same key.

It leaves every entry, `cmdline`, `timeout`, `default_entry`, `wallpaper`, `term_font` and the A/B
state alone. A restamp that rewrote the file from a template would discard a slot somebody is in
the middle of rolling back. Because `wallpaper_style` and `term_font_scale` are among the keys it
owns, a restamp also sets the menu's layout.

The new block lands where the first owned line was. In a file with none, it lands immediately
before the first entry, which is the only position both firmwares' parsers accept a global in.
A menu that already carries the accent is not written at all, so re-applying the same accent
leaves the FAT ESP untouched.

**The text consoles.** It writes the accent's sixteen console colours to `/etc/vtrgb`, which
`kdos-getty` loads onto each virtual terminal before the login prompt. The change shows at the next
login prompt.

Both writes are made safely: the new content goes to a temporary file, then `fsync` puts it on the
disk, then a rename moves it over the old file. The `limine.conf` rewrite then `fsync`s the renamed
file and `syncfs`es the ESP, as the [boot state](#counting-and-confirming) does. The care is needed
because the ESP is FAT with no journal, and a zero-length `limine.conf` is a machine that shows no
menu.

An accent name that is not one of the compiled-in schemes is refused with exit status 2.

[`kdos theme`](../04-programs/kdos-command.md#kdos-theme) reaches this through
`kdos-powerd accent`, which also writes `/etc/kdos/accent` for the splash. A machine with no
`limine.conf` at the default path (the live medium, for instance) retints its consoles, says on
standard error that the boot menu is unchanged and exits 1, as `kdos-bootctl splash` does there.
`kdos-powerd` turns that exit into `ok <accent> (boot menu unchanged)`, so `kdos theme` succeeds
and the desktop still retints.

### Why the plate is opaque

This section and the two after it are reference for anyone changing the menu's look. They explain
why the theme's values are what they are.

The menu's plate (the rectangle the entries are drawn on) is opaque, and its backdrop is
stretched. Both choices are about legibility.

**The plate is opaque so that Limine's loading text stays inside it.** `term_background` carries a
leading transparency byte, emitted as `00`. With a transparent plate the artwork could be any size.
But Limine prints `linux: Loading kernel …` at the terminal's own origin the moment an entry is
picked, and with no plate those lines land across the artwork. With an opaque plate the loading
text can only appear inside it. Limine's own default over a wallpaper is `80`, half transparent,
which makes the menu unreadable.

No placement avoids the loading text at every resolution, which is why the plate is opaque rather
than the artwork being moved. The text's position is in pixels from the margin. The artwork's is a
fraction of a stretched wallpaper. A banner that clears the text at 1080 lines runs underneath it
at 720.

**The plate's colour is the same under every accent.** It is the artwork's floor:
`kcol_limine_conf()` writes Bone's `deep` as `term_background` and Bone's `backdrop` as `backdrop`,
whichever accent it is given. The one backdrop image sits under all eight accents and Limine cannot
retint it, so a plate in the accent's own ground would show as a coloured box from one margin to
the other. The accent sets the text, the palettes and the help colours. Paper, the light accent,
has dark text that cannot be read on the dark floor, so it writes Bone's whole menu.

**The wallpaper is stretched and the font is doubled in height only.** A `centered` wallpaper is
drawn at its own size in the middle of the screen, which is exactly where the menu is, so the style
is `stretched`. `term_font_scale` is `1x2`: doubling both axes of an 8x16 face would fill a
1080-row screen with four entries.

### The margin ceiling

The artwork lives in the margin above the plate, and the margin cannot grow freely. A margin that
leaves the terminal under sixteen rows makes Limine abandon the graphical terminal altogether.

At 1280x800 with these keys, a `term_margin` of 144 leaves sixteen rows and the theme applies. A
value of 152 leaves fifteen, and Limine comes up in its own font, palette and branding with no
wallpaper. The result is the absence of the whole theme rather than a degraded one, so the value
has to be safe on the smallest screen anyone boots.

A row is `term_font_size` times `term_font_scale`, 16 by 2, so the ceiling is
`(height − 512) / 2`: 144 at 800 lines, 104 at 720, 44 at 600. The shipped value is 100, which
clears 720 lines and everything above. `term_margin_gradient` is 8, a short fade at the plate's
edge that does not reach up into the artwork.

Two more keys are set for reasons that are not obvious from their names:

- `interface_branding` is emitted **empty**, and empty is not the same as absent. The artwork is
  the branding, so a value would print "KDOS" in a font directly under a picture of it. If the key
  is left out, though, Limine falls back to its own default and prints
  `Limine <version> (x86-64, UEFI)` in its own cyan.
- `interface_help_hidden: yes` removes the key-help block. The countdown line still draws in the
  help colour, so `interface_help_colour` is set anyway, or the countdown would be Limine's default
  green under every accent.

### The artwork

The backdrop is the penguin and the wordmark, sized to fit the margin.
`src/art/kdos-splash/genbackdrop.py` draws them in greyscale on a 1920x1080 canvas, over a fixed
near-black floor, `(10,10,9)`. That floor is Bone's `deep` in `libkcolor` and the menu plate's
colour, and the two must stay equal.

The artwork has no colour because Limine cannot retint a wallpaper, and `kdos-bootctl theme`
rewrites text keys only. This one file sits under all eight accents, and a green penguin would stay
green under amber.

Four of the generator's constants are fixed by the constraints below, and each prevents something
that would look like a rendering defect:

- **The artwork ends 6.3% of the way down the screen, because the margin is 100 pixels.** It
  starts at 0.4% and is 5.9% tall. The wallpaper is stretched, so the artwork scales with the
  screen while the margin does not. It has to clear 100 pixels on the tallest screen it will be
  seen on. 6.3% is 68 pixels at 1080 lines and 90 at 1440, the largest resolution the tree
  references, and the plate starts covering it above about 1580.
- **The captions are dropped, the penguin's feet are not.** At this height the two lines of small
  print would be three pixels tall. They sit under the wordmark and beside the penguin's legs. The
  generator therefore blacks out their area and then crops the whole penguin and the wordmark. A
  crop that stopped above the captions would cut the penguin off at the waist.
- **The ink is the maximum channel, not the luminance.** The wordmark is phosphor green,
  `(57,255,20)`. Rec.601 luminance, a standard formula for turning colour into grey, puts that at
  169, while the penguin's white lands at 249. A plain greyscale conversion would leave the
  letters visibly duller than the mascot beside them.
- **The black point is 64, and that is what stops the rectangle.** The source banner carries an
  ambient green glow over its whole area: its corner pixel is `(18,64,31)`, not black. Composited
  onto the floor, it would lift its own area and draw a box around itself. 64 is the 95th
  percentile of the border ring. Subtracting it takes the border to exactly zero at a cost of 2%
  of the strong ink.

Two more choices in the generator:

- The downscale is `BOX` (area averaging) because the wordmark is pixel art. A photographic filter
  on hard edges gives blocks of different widths with soft, jagged edges.
- There is no vignette and no texture. A wordmark folded onto itself reads as grain at full size
  and as smudges at a sixth of it, and a flat floor cannot band.

The generator is a script run on the [host](../06-reference/glossary.md#host), the machine you
build on, and its output, `fs/usr/share/kdos/boot/kdos-backdrop.png`, is committed. `genbanner.py`
and `genlogo.py` use the same arrangement. Run it with `--check` to report the current file without
rewriting it. `genbackdrop.py` and `genbanner.py` write only when run with no argument: `--help`
prints the usage, and any other argument is refused with status 2 and writes nothing.

## Microcode

Microcode is the processor vendor's update for the processor's own internal code. The processor
does not keep it across a power cycle, so something has to load it on every boot. This section
explains how KDOS does that, and what a contributor must keep true so that it goes on working.

The kernel is built with `CONFIG_MICROCODE=y` and late loading off, so its early loader is the
only way microcode reaches the processor. That loader runs before any filesystem exists, and scans
the raw initrd (the image the boot loader hands over with the kernel) for two literal paths:

```
kernel/x86/microcode/GenuineIntel.bin
kernel/x86/microcode/AuthenticAMD.bin
```

The image the boot loader hands over is therefore two archives joined end to end: a plain,
uncompressed cpio containing those two files, followed by the gzipped initramfs. (cpio is a simple
archive format, and the one the kernel unpacks.) Three properties must hold, and breaking any of
them means microcode is silently never applied.

**Nothing in the microcode archive may be compressed.** That covers the archive and the files
inside it, whatever form the firmware package ships them in, because the early loader cannot
decompress. The build takes every `microcode_amd*.bin` under `/usr/lib/firmware/amd-ucode/` as it
is and expands every `microcode_amd*.bin.zst`, concatenating one container per family into
`AuthenticAMD.bin`.

**The Intel bundle is not curated.** The `intel-ucode` port builds
`/usr/lib/firmware/intel-ucode.bin` from upstream's whole set, minus the images upstream ships
separately under `intel-ucode-with-caveats/` because they need coordinated firmware support. A
bundle pruned to a few processor families would boot on the machines it covers and leave every
other one silently unpatched.

**The Intel bundle must be consumed to exactly its last byte.** The kernel's scanner returns
nothing at all if any trailing data remains. One stray file in the bundle therefore means *no*
microcode is loaded, not "everything before the bad record". The port walks the records the same
way when it builds, and fails rather than shipping such a bundle.

An initramfs without microcode has no symptom, because the processor keeps whatever the firmware
loaded. The build therefore checks for you:

- It stops when a vendor's microcode is installed and yields nothing: an empty `intel-ucode.bin`,
  the `intel-ucode` package without its bundle, or an `amd-ucode/` directory with no container in
  it.
- When a vendor's source is absent altogether, it says so (for example
  `Microcode: no amd-ucode/ — AMD CPUs will run BIOS microcode`) and carries on.

On a running machine, `kdos doctor` (the
[health check](../04-programs/kdos-command.md#kdos-doctor)) runs the kernel's own search against
`/boot/initramfs.cpio.gz` and reports the running revision.

## The initramfs

The initramfs is the small system the kernel unpacks into memory and runs first. Its job is to
find, unlock and mount the real root, so it has to carry every driver and program that job needs.
This section says what is in it and what the build checks before it ships.
[The rescue shell](#the-rescue-shell), at the end, is what you meet when the initramfs cannot
finish a boot.

`script/phases/70_image/090_initramfs.sh` generates the initramfs in the image phase as
`build/initramfs.cpio.gz`. `110_iso.sh` then copies that file to two places: the ISO's
`boot/initrd.img`, and `/boot/initramfs.cpio.gz` in the image, so an installed system carries it.

The medium's name, `boot/initrd.img`, is one Ventoy knows. Ventoy is a tool that boots ISO files
copied onto a USB stick. It boots an ISO without reading `limine.conf` and adds its hook only to
an initrd at a path it recognises, so under another name a Ventoy stick starts a kernel with no
device holding the medium.

The initramfs carries bash, GNU coreutils, grep and sed, a module set (kernel modules are drivers
the kernel loads on demand), and the programs early boot needs. The `init` it generates is a bash
script. The sections that follow this one describe what it does, in the order it does it.

### The kernel modules it carries

The module list decides which machines can boot at all, because a root filesystem whose driver is
missing installs perfectly and never boots again:

```
storage and buses  overlay squashfs isofs cdrom sr_mod loop sd_mod
                   ata_piix ahci libahci
                   virtio virtio_blk virtio_pci virtio_scsi
                   xhci-pci xhci-hcd ehci-pci ehci-hcd ohci-pci ohci-hcd
                   usb-storage uas
disk transports    vmd mmc_block sdhci-pci sdhci-acpi cqhci
                   rtsx_pci_sdmmc hv_storvsc xen-blkfront vmw_pvscsi
                   megaraid_sas mpt3sas
                   mptbase mptspi mptsas BusLogic sym53c8xx
other local disks  ufshcd-pci mtip32xx via-sdmmc toshsd
                   acard-ahci pdc_adma sata_* (12 drivers)
                   pata_* (39 drivers)
                   3w-9xxx 3w-sas 3w-xxxx aacraid arcmsr esas2r
                   hpsa hptiop ipr ips isci megaraid megaraid_mbox
                   mpi3mr mvsas mvumi myrb myrs pm80xx pmcraid
                   smartpqi stex
                   a100u2w atp870u dc395x dmx3191d
                   fdomain_pci initio aic7xxx aic79xx
keyboards          hyperv-keyboard i2c-hid-acpi intel-lpss-pci
                   intel-lpss-acpi pinctrl-* (18 Intel drivers)
the ESP            vfat nls_cp437 nls_iso8859-1
root filesystems   xfs f2fs
LUKS               dm-crypt dm-mod aesni-intel xts crypto_null
                   algif_skcipher
software RAID      md_mod raid0 raid1 raid10 raid456 dm-raid
LVM targets        dm-snapshot dm-thin-pool dm-cache dm-cache-smq
                   dm-writecache
```

Each module's dependencies are copied with it, a compressed module is decompressed on the way in,
and a module built into the kernel is skipped.

Two rules keep the list in step with the installer:

- **Every filesystem the installer offers has to be in this list.** `ki_filesystems[]` in the
  installer is what offers the choice, and this list is what makes the choice bootable.
- **Every disk transport the installer installs to has to be reachable here too**, for the same
  reason. A disk the installer can see but this initramfs has no driver for takes an install and
  then never finds its root.

Notes on the groups in the list:

- **Root filesystems.** ext4, btrfs and xfs are built into the kernel the `linux` port produces
  (`kdos.config` sets `CONFIG_EXT4_FS`, `CONFIG_BTRFS_FS` and `CONFIG_XFS_FS` to `=y`). f2fs is a
  module, and is the entry here that an f2fs root depends on. xfs stays in the list, where its copy
  is a no-op on this kernel, so that a kernel with xfs as a module still boots an xfs root.
- **Disk transports.** NVMe behind Intel VMD (RST), eMMC and SD cards (which the installer
  classifies as `mmc`), Hyper-V, Xen and VMware guests' disks, and MegaRAID and mpt3sas controllers
  are modules on this kernel, and each brings its dependencies (`mmc_core`, `hv_vmbus` and the
  rest). So are the SCSI controllers a hypervisor offers in place of AHCI or virtio: VMware's LSI
  Logic parallel (`mptspi`) and SAS (`mptsas`), both over `mptbase`, VMware's BusLogic, and the
  LSI 53C895A that QEMU and Proxmox offer (`sym53c8xx`). VMware's new-machine wizard picks LSI
  Logic for many guest types, and the installer writes to such a disk like any other.
  `testing/preflight.sh` holds the list of default controllers, and fails while a driver on it is
  missing here or unbuilt in `kdos.config`.
- **Other local disks.** Every other driver this kernel builds for a disk inside the machine is
  carried too: Intel UFS storage on laptops (`ufshcd-pci`), the SATA and PATA chipsets that AHCI
  and PIIX do not drive, and the RAID, SAS and parallel SCSI host adapters. They add about 2.7 MB
  to the compressed initramfs, and each loads only where udev finds its device. Three kinds are
  left out: the Fibre Channel, FCoE and iSCSI adapters, whose disks are on a storage network; four
  old SCSI cards whose drivers load firmware the initramfs does not hold (`advansys`, `aic94xx`,
  `qla1280`, `wd719x`); and the AMD Am53C974 (`am53c974`, QEMU's `-device am53c974`), whose driver
  panics this kernel as it probes QEMU's controller. `/etc/modprobe.d/kdos-am53c974.conf`
  blacklists it on the image too, so udev never loads it, and `testing/preflight.sh` fails while
  it is carried or not blacklisted. The installer does not check a disk's controller, so it
  installs to a disk behind one of them and that root is not found; see
  [Known gaps](../06-reference/known-gaps.md#a-disk-behind-a-network-storage-adapter-or-a-firmware-loading-scsi-card-installs-and-never-boots).
- **Keyboards.** USB and PS/2 keyboards are built into the kernel. The others a disk passphrase
  can be typed on are modules carried here: Hyper-V's synthetic keyboard (`hyperv-keyboard`), and
  a laptop's internal I2C-HID keyboard (`i2c-hid-acpi`) with the Intel LPSS I2C controller it
  sits behind and the Intel pinctrl driver its interrupt is routed through, one per chipset
  generation. Without them the passphrase prompt is drawn and no key reaches it.
- **AHCI.** The SATA driver (`CONFIG_SATA_AHCI=m`) is a module too, so that its probe runs under
  the splash's `DEVICE MANAGER` stage and not before `/init`. A controller that advertises
  staggered spin-up probes its ports one at a time, and VirtualBox's answers each empty port's
  link-down after most of a second. A built-in driver holds `/init`, and with it any splash, for
  about 25 seconds on the 30-port controller `VBoxManage storagectl --add sata` makes. As a module,
  the same probe is waited out by `udevadm settle` with the splash drawing.
- **LUKS ciphers.** These are the ones a LUKS2 default header uses. They are carried
  unconditionally because they are small, and on a kernel that has them built in the copy is a
  no-op. The generic AES, SHA-256 and SHA-512 code is built into this kernel and has no module
  to name.
- **RAID personalities.** A personality is the driver for one RAID level. They are listed
  individually because `md_mod` loads none of them. A machine whose data disks are an array needs
  them before udev settles. Without `md_mod` the members are bare disks with a superblock nobody
  reads, which looks like an empty drive rather than a missing module.
- **LVM targets.** LVM is the Linux volume manager, which divides disks into volumes grouped in
  volume groups. These targets are the ones a volume group can hold beyond the linear target built
  into `dm-mod`: a thin volume, a cached or write-cached one, a snapshot. A group holding one
  activates only with its target loaded.

The list is also written to the image as `/boot/initramfs.modules`, which is what a later kernel's
initramfs is built from; see [A new kernel](#a-new-kernel).

### The programs it carries

The programs carried, and the rule each follows:

| Program | Rule |
|---|---|
| `cat`, `chmod`, `cut`, `ls`, `mkdir`, `mknod`, `seq`, `sleep` | GNU coreutils: what `init` runs. The build stops if one is missing or its `--version` names no GNU package. |
| `cp`, `mv`, `rm`, `ln`, `rmdir`, `head`, `tail`, `wc`, `stat`, `df`, `dd`, `sync`, `uname`, `readlink`, `touch`, `basename`, `sort`, `tr`, `grep`, `sed` | GNU coreutils, grep and sed, for the [rescue shell](#the-rescue-shell) and the udev rules (`63-md-raid-arrays.rules` runs `readlink` and `basename`), under the same check. |
| `switch_root`, `mount`, `umount`, `losetup`, `dmesg`, `setsid` | Always util-linux's: the build stops unless each one's `--version` names util-linux. See [`switch_root`](#switch_root). |
| `blkid` | Always util-linux's, under the same check; see [`blkid`](#blkid). |
| `loadkeys` | Always kbd's, with `libxkbcommon` and the whole of `/usr/share/keymaps` (about 1.4 MB), every map the installer offers, for the [passphrase prompt](#unlocking-an-encrypted-root). |
| `kdos-splash` | Carried with `/usr/share/kdos/splash.psf`, and the image's `/etc/os-release` and `/etc/kdos-release` it names the release from until the booted root sends its own, when installed; otherwise the build warns and the machine boots without a splash. |
| `udevd`, `udevadm`, `kmod` (as `modprobe`, `insmod`, `depmod`) | Always, with the udev rules from `/usr/lib/udev` and `/etc/udev` whose programs the initramfs carries (below). |
| `mdadm` | When installed, at `/usr/sbin/mdadm`, the path its udev rules run, with `bin/mdadm` a link to it. |
| `e2fsck` | With `libext2fs`, `libcom_err` and `libe2p`, or not at all. |
| `kdos-bootctl` | With `libpng16`, or not at all (below). |
| `cryptsetup` | With its libraries, only when installed. |
| `lvm`, `dmsetup`, `thin_check`, `cache_check` | Whenever lvm2 is installed (below). |

Some rows of the table need more explanation.

**`cryptsetup`** is the program that opens an encrypted (LUKS) container. It and its libraries are
carried only when they are installed, and the build says so when they are not. A half-carried
`cryptsetup` would fail at the passphrase prompt rather than at build time, which is the wrong
place to find out.

**`lvm` and `dmsetup`** are carried whenever lvm2 is installed. `cryptsetup` and `parted` both
depend on lvm2, so every image with either of them has it. The two programs are copied to
`/usr/sbin`, the paths lvm2's udev rules name, rather than to `bin/`. The reason is a hang that
shows nothing:

- The rules travel with the rest of `/usr/lib/udev`, and `95-dm-notify.rules` runs
  `/usr/sbin/dmsetup udevcomplete` for every device-mapper change. (Device-mapper is the kernel
  layer that LVM volumes and LUKS containers are built on.)
- `lvm`, and `cryptsetup` opening a container, wait for that call with no timeout.
- A `dmsetup` the rule cannot find would therefore hang the boot at the unlock or the activation
  with nothing on screen.

**The libraries of `lvm` and `dmsetup`** are not listed by hand. `copy_closure` reads each
program's `NEEDED` entries (the list of shared libraries a program asks for) with `readelf` and
copies the libraries they name, and theirs, from `/usr/lib` or `/lib`. That whole set is the
program's closure. For `lvm` it is libdevmapper, libdevmapper-event, libaio, libblkid, libudev,
readline and libnvme with what libnvme links.

**`thin_check` and `cache_check`** come with `lvm` and `dmsetup`. They are argv[0] links (names
that select what one shared program does) to thin-provisioning-tools' single binary, `pdata_tools`,
which is copied with its closure. `lvm` runs the matching one before it activates a thin pool or a
cache, and refuses the volume without it. A generated `etc/lvm/lvm.conf` names those two paths and
nothing else.

### The udev rules it keeps

udev is the device manager: `udevd` reacts to each device the kernel finds and runs the rules that
match it. The udev rules name the real root's paths, and the initramfs answers at them:

- `/usr/bin` is a link to `bin/`;
- `/sbin` is a link to `bin/`;
- `/usr/lib/udev` is a link to `lib/udev` (udevd runs a bare helper name from there);
- `/usr/sbin/blkid` is a link to `bin/blkid`.

Once every program and library is in the tree, two passes decide what udev keeps:

1. A helper in `lib/udev` that links a library the initramfs does not carry (`mtp-probe`,
   libinput's and libgpod's) is removed.
2. Every rules file any of whose `RUN`, `PROGRAM` or `IMPORT{program}` keys names a program the
   tree lacks is removed whole, and the build prints a `Note:` line naming the file and the
   program. The whole file goes because removing single lines would leave a file's `GOTO`s and
   `LABEL`s unbalanced.

Nothing is lost by the removal, because the root's `01_udev` replays every rule. A rule left in,
on the other hand, would make udevd log `failed to execute` for each device it matched.

The rules that assemble a root are never removed: `10-dm`, `11-dm-lvm`, `13-dm-disk`,
`95-dm-notify`, `63-md-raid-arrays`, `64-md-raid-assembly`, `64-btrfs` and `60-persistent-storage`,
each when the root has it.

### What the build checks

The build stops, naming the problem, when:

- lvm2 is installed and `lvm`, `dmsetup`, `thin_check` or `cache_check` is missing;
- a udev rule names `dmsetup` or `lvm` anywhere but `/usr/sbin`;
- one of the rules that assemble a root names a program the initramfs does not carry, or is on the
  root and not in the initramfs;
- a library in a program's closure is installed nowhere;
- a GNU or util-linux program above is missing, or its `--version` does not name its package;
- no working `readelf` is found. `readelf`, or `llvm-readelf` in its place, must find libblkid
  among `blkid`'s `NEEDED` entries. A missing reader would fail inside a command substitution,
  which `set -e` does not catch, and every program would be copied without its libraries;
- any program in `bin/` or `usr/sbin/`, or any library in `lib/`, names a library the initramfs
  does not carry. Without this check the failure is a kernel panic (`Attempted to kill init`) or a
  tool that says "not found" at the one moment it is needed.

### kdos-bootctl and libpng

`kdos-bootctl` is carried with its libraries or not at all, and it needs `libpng16`. The reason is
how the program is built. `/usr/bin/kdos-bootctl` is a symlink to `/usr/sbin/ksvc` (the multi-call
binary that also supervises the [daemons](../04-programs/daemons.md)), which links libpng for
`kdos theme`'s wallpaper retint.

libpng16 is carried beside it. libz is already there and the libm of
[musl](../06-reference/glossary.md#musl), the C library KDOS uses, is inside libc, so the set is
closed. The copy is skipped entirely when libpng is absent. A `kdos-bootctl` that cannot run would
mean A/B slot selection never happens, and the machine would look like one whose slot was never
marked good rather than one missing a library. Without it the initramfs also does not
[settle a slot's `/etc`](#settling-a-slots-etc).

### How it is packed

The packed file is the microcode cpio, when there is any microcode, followed by the whole tree as a
`gzip -9` archive in newc, the portable cpio format the kernel unpacks; see [Microcode](#microcode).

Both archives are written by GNU cpio from a byte-sorted file list with `--reproducible`. That
option makes the archive independent of the filesystem the tree is staged on. It:

- records no number for the device a file is stored on;
- numbers the inodes (a filesystem's numbered file records) in archive order from 0;
- gives every directory a link count of 2.

The archive still records each file's modification time, owner and mode, and the step resets none
of them. Two builds of the same tree therefore pack to the same bytes only when every staged file
carries the same times. The gzip header holds no time, because gzip reads the archive from a pipe.

The tree leaves two things out. It carries no `System.map` (`depmod` reads the build's copy in
`/boot`). It carries no `hwdb.d` sources: udev reads only a compiled `hwdb.bin`, and the tree
carries none.

### The rescue shell

The rescue shell is what you get when the initramfs cannot finish a boot: a message saying why,
and a root shell to repair the machine from. Every way the initramfs can fail to finish (no medium,
no root, no `/sbin/init` on it, a container that will not unlock, a `system.sfs` that will not
mount) ends in one helper, `rescue`.

#### What rescue does

`rescue` takes four steps. The first two are the same on every boot. Steps 3 and 4 are written here
as they run when `/dev/console` is the serial line; the next heading covers the other case.

1. It sends the reason to the splash as a detail line and holds it there for four seconds on a
   quiet boot (`RESCUE_HOLD`), so the reason is read on the settled picture rather than during the
   fade. Then it quits the splash, which hands the framebuffer back in text mode.
2. It runs `sync`, so whatever the boot itself wrote to a disk already mounted read-write is on
   disk before anybody can restart.
3. It prints the reason, and the hint a caller passes as a second line, on `/dev/console`. It
   writes both to `tty1` as well, where fbcon (the kernel's text console on the framebuffer) takes
   the screen over at the first write and the keyboard is. On `tty1` they come with:
   - `Devices tried:` and one line per device when the medium scan failed
     (`  /dev/sr0: no medium`, at most eight, then
     `...and N more; the serial line lists every one.`);
   - `KDOS cannot boot. This is a rescue shell.`;
   - `The boot menu's '(verbose)' entry shows the boot log on this screen.`;
   - `Ctrl+Alt+Del restarts at once; run sync first if you changed a disk.`

   It then runs a shell there in a loop of its own, a process `setsid -f` detaches. Each shell is
   a `setsid -c -w` session with `tty1` as its controlling terminal, so job control works, Ctrl+C
   stops the program it runs, and an `exit` opens a fresh one.
4. It runs a shell on `/dev/console` in a loop, so the serial line keeps a shell beside the log it
   has been reading, and an `exit` there opens a fresh one.

#### When the console is the screen

When `/dev/console` is itself a virtual terminal, there is one screen and one shell. That is the
case on an installed machine, whose entries carry `console=tty0` alone, and under
`KDOS Live (verbose)`, which names it last. `rescue` prints the reason and its hint once, then
`KDOS cannot boot. This is a rescue shell.` and the same Ctrl+Alt+Del line.

Its shell is opened on that terminal itself (`/dev/tty1`, say) rather than on `/dev/console`, which
can never be a controlling terminal. `setsid -c -w` gives it the terminal as its controlling
terminal, so job control works and Ctrl+C stops the program it runs. Process 1, which is the
initramfs `init` itself, waits for it in a loop, so `exit` opens a fresh shell.

#### Details of the serial case

- On a serial console process 1 runs the shell on `/dev/console` in the same kind of loop, so an
  `exit` there, or input that ends that shell, opens a fresh one too.
- The `tty1` loop beside it is never a background job of process 1's shell. That shell has no job
  control, so bash would start the job with SIGINT ignored and every shell on `tty1` would inherit
  it, leaving Ctrl+C there with nothing to stop.
- The device list goes to `tty1` on this branch alone, because the scan's own
  `No KDOS media; tried:` line went to the serial console. On a virtual-terminal console that line
  is already on the one screen.

#### Rules that hold in both cases

- Process 1 never returns from the rescue shell, since its exit panics the kernel with
  `Attempted to kill init`.
- Every fixed line, and every hint, is 80 columns or fewer. They are printed before fbcon's
  deferred takeover has widened the console, and a longer line would wrap a lone word onto a line
  of its own. A device line is cut to 80 columns.
- The medium scan's failure, `Failed to find the KDOS live medium.`, passes the hint
  `Write the whole ISO with dd, Rufus DD mode or Ventoy; copied files cannot boot.` A stick holding
  copies of the ISO's files has no ISO 9660 filesystem for the scan to find.
- Three wrong passphrases for an encrypted root end here with the reason
  `Wrong passphrase three times. Ctrl+Alt+Del restarts and asks again.`, which fits the splash's
  detail line whole on a screen 1,280 pixels wide or wider. A restart gives three more tries
  ([Unlocking an encrypted root](#unlocking-an-encrypted-root)).

#### Restarting from the shell

Ctrl+Alt+Del is the kernel's own restart (`C_A_D=1`), which holds until init takes the key over,
and nothing in the initramfs does. It reboots at once and syncs nothing, which is why the screen
asks for `sync` after a change to a disk. (`sync` writes everything still held in memory out to
the disks.)

The root is not remounted read-only for the shell, because the shell is where a broken root (a
missing `/sbin/init`, say) is repaired.

## The splash

`kdos-splash` is the program that draws the picture on screen while KDOS boots. It plays a
power-on animation, then lists the boot stages under a progress bar, so a boot that stops shows
the stage it stopped at. Read this section if you want to change how the boot looks, or if you
need to know why the boot's text does or does not appear on the screen.

The splash draws directly to `/dev/fb0`. That device is the framebuffer: the kernel's view of the
screen as a block of pixels a program can write to. The letters are glyphs scaled up from the
splash's own font (`/usr/share/kdos/splash.psf`). The program is about 2,300 lines of C, built as
a static binary: one with its libraries built into it. Every failure path exits without drawing,
because a boot animation must never be able to stop a boot.

The initramfs starts the splash before the device manager, and it runs until `rcS` hands the
screen to the display manager.

The splash runs only on a quiet boot. On a command line without `quiet` (the verbose and
single-user entries):

- `kdos-splash run` draws nothing and exits;
- every later command finds no splash and does nothing;
- the boot's text is what the screen shows.

#### The release under the mark

The mark is the mascot together with the wordmark, which is drawn in block characters. Under the
mark the splash names the release: `Kool Desktop Operating System 0.3`, or
`0.3+<BUILD_ID>` on any build but a release one. The boot menu, the installer, the greeter,
`kdos version` and What's New all give the release in this one form. It is a root's
`/etc/kdos-release` `VERSION`, or `VERSION_ID` and `BUILD_ID` from its `/etc/os-release` when
there is no record.

Which release the splash shows depends on how far the boot has gone:

- Until a root is mounted, it shows the initramfs's copy. The initramfs build takes that copy from
  the image, where [`045_identity.sh`](../../kfs/15-image/045-identity.md) stamped it, so it is
  the release of the image that built the initramfs.
- An installed machine keeps one initramfs across every update that is not a
  [slot image](../06-reference/glossary.md#slot-image), so that copy can differ from the root
  being booted. Before `switch_root` the initramfs therefore runs
  `KDOS_SPLASH_ROOT=/newroot kdos-splash release`, and the splash draws the release of the root
  it boots from then on.
- A root with neither file gives the name alone.

A release too wide to share the name's line within nine tenths of the screen takes a line of its
own under the tagline.

KSplash is the splash of the Plasma session, which follows the login. Its copy of the picture
draws the name without the release, so at the login the release leaves the line, and a rule under
a release line of its own moves up by two lines.

#### The three motions

The splash has three motions of one picture. The kernel command line chooses between them, because
the splash runs before any root filesystem with a setting in it is mounted.

- `kdos.splash=phosphor` is [Phosphor mode](../06-reference/glossary.md#phosphor-mode)'s CRT: a
  flash, then the picture unfolding vertically from a hairline, with scanline banding and a hum
  bar drifting down. When it ends it plays the reverse (collapse to a line, pinch to a dot,
  decay).
- `kdos.splash=snow` is the holiday look's motion (`kdos season on --splash`). It is Modern with
  square flakes falling behind the mark and the identity (the lines of text under the mark), never
  over the stage list. Flakes start for the first six seconds after power-on, and each falls once
  more. From then on, and in every frame of a `quit` or a `handoff`, the picture is Modern's pixel
  for pixel.
- Anything else, or nothing, is Modern: the same picture fading in from black and back out, flat.
  A splash of an earlier release therefore draws Modern for `snow`, so a rollback to it is safe.

The last `kdos.splash=` on the line wins, and a line that cannot be read is Modern.

`kdos-bootctl splash phosphor|snow|modern` writes the word on every KDOS entry of the boot menu,
and of a pending trial's menu. The choice therefore belongs to the machine and not to one user.

Every motion's `quit` ends on a black frame, so the text console that takes the screen next
starts from black. A `handoff` ends on the settled picture, held for the login screen (below).

#### The splash commands

`kdos-splash run` is the splash itself, and `kdos-splash preview` renders one frame to a file.
Each other command in this table is a client: it sends one request to the running splash.

| Command | Effect |
|---|---|
| `kdos-splash run` | Draw, and read commands until told to quit; without `quiet` on the command line, exit at once and draw nothing |
| `kdos-splash step "NAME"` | Begin a stage |
| `kdos-splash ok`, `kdos-splash fail`, `kdos-splash skip` | Close the current stage as `OK`, as `FAIL` in the alarm colour, or as `SKIP` in the tagline's dim tone for a stage that chose not to run |
| `kdos-splash msg "text"` | Show a plain line |
| `kdos-splash detail "text"` | Show a line of failure detail |
| `kdos-splash total N` | Add N to the expected number of stages; the bar never moves back |
| `kdos-splash accent NAME` | Repaint in that accent; an unknown name changes nothing |
| `kdos-splash release` | Name the release this client's root gives (`KDOS_SPLASH_ROOT` stands in for `/`) in place of the one on screen; a root with none leaves the name alone |
| `kdos-splash quit` | Run the power-off animation, then exit, leaving the console in text mode with its cursor shown. The client then puts the foreground virtual terminal back in text mode itself (below), whether or not a splash answered |
| `kdos-splash handoff` | Draw the settled frame once more and stop reading commands, leaving that frame on the framebuffer and tty1 in graphics mode for the display manager; the splash blanks the framebuffer and exits 5 seconds after the compositor became DRM master, at once when a login sends tty1 back to text mode before then, or after a minute, and names in the kernel log what ended the hold (see [rcS and the service scripts](#rcs-and-the-service-scripts)) |
| `kdos-splash preview WxH T out.ppm [modern\|phosphor\|snow] [ACCENT]` | Render the frame T seconds into the power-on animation (and, in the snow motion, with the flakes falling at T), with a fixed sample boot (both halves' stages, a failed stage with six lines of reason, more stages after it than a screen holds, and one stage that skipped itself), to a PPM file without a framebuffer, in the motion named or the command line's and in the accent named or the default; a T past the animation gives the settled picture, and an accent that does not exist is a usage error |

#### Sharing the screen with the text console

The splash and the kernel's text console (fbcon) both want the framebuffer. The kernel is built
with deferred framebuffer-console takeover (`CONFIG_FRAMEBUFFER_CONSOLE_DEFERRED_TAKEOVER`), so
the text console does not claim the framebuffer until a glyph is printed on a virtual terminal,
and a process is free to draw on it. Three facts constrain the splash.

**Only a printed glyph ends the deferral.** Escape sequences and spaces do not. The splash writes
a clear-and-hide-cursor sequence to `/dev/tty0`, which is escape sequences alone, so the splash
itself never ends it.

The splash then puts the foreground virtual terminal in graphics mode (`KD_GRAPHICS`) for as long
as it draws. fbcon draws nothing on a terminal in graphics mode, so no line from the initramfs,
`rcS` or the kernel lands on the picture, wherever `/dev/console` is. The lines still go to the
terminal's buffer, and show once it is back in text mode.

Which glyph ends the deferral depends on where `/dev/console` is:

- **On the live medium** (`console=tty0 console=ttyS0,115200n8`), the initramfs and `rcS` print
  on the serial line, and the deferral lasts until a text console is first shown. `kdos-getty`
  waits until its terminal is the one on screen before it prints its glyph, because a glyph
  written to a terminal in the background is never drawn and so ends nothing. On a normal boot
  that is the first `Ctrl+Alt+F2`, or `tty1` when `kdos-dm` falls back to a prompt there. The
  splash has handed `tty1` over in graphics mode, so the console draws nothing there, and the
  login screen's compositor takes the display from the splash's held last frame. On a virtual
  machine's virtio-gpu, whose framebuffer is shown directly, the splash's frames reach the screen
  without the takeover.
- **On an installed machine** (`console=tty0` alone), the initramfs's first line,
  `KDOS Init Starting...`, is printed on the screen, and the console takes the framebuffer over
  about a millisecond after `/init` starts, before the splash has started. Once the splash runs,
  the terminal is in graphics mode, so the lines the initramfs and `rcS` print after that are kept
  in its buffer and are not drawn over the picture.

**Graphics mode belongs to the terminal, not the process, and outlives it.** A splash that died
with the terminal still in graphics mode would leave the rescue shell, `sulogin` or a getty
drawing nothing. Two things prevent that:

- The splash sets graphics mode only after every early exit has passed, and puts text mode back
  with the cursor shown on its way out of a `quit`.
- The `quit` client does the same once the splash is gone, or after its two-second wait, so a
  splash killed without its outro is covered too.

The client touches only a terminal that is in graphics mode and in `VT_AUTO` mode. A terminal
elogind has handed to a compositor is in `VT_PROCESS` mode, and putting that one back into text
would draw the console over the desktop.

`handoff` leaves `tty1` in graphics mode for the display manager.

**Memory-mapped writes need an explicit flush.** They reach the display only when the deferred
I/O worker gets round to it, so each frame ends with a pan-display call to the offset it is
already at.

#### When a GPU driver replaces the framebuffer

The framebuffer can be replaced while the splash draws. This happens when a GPU driver is built as
a module and not carried in the initramfs (`vmwgfx` on VirtualBox's VMSVGA and VMware, `i915`,
`amdgpu`, `nouveau`). `rcS`'s device manager loads the driver, and the driver takes the display
from the firmware framebuffer the splash opened. That `fb0` is unregistered, every call on the
descriptor the splash holds fails, and its mapping is memory nothing scans out.

The splash handles this in three steps:

1. It asks the descriptor once a frame whether the framebuffer is still there.
2. When it has gone, the splash lets it go and opens `fb0` again on every frame, through its
   descriptor on `/dev`, until the driver's own framebuffer registers.
3. It then lays the picture out for that framebuffer's size (VirtualBox moves from 1024x768 to
   1280x800) and draws it in its current state. That first pan sets the new framebuffer's mode.

The screen is black between the driver's take-over and its framebuffer's registration.

The reopen is exercised by a `testing/selftest.sh` fixture that replaces `fb0` under a running
splash. It has not been checked on screen on VMSVGA or on a native GPU driver.

#### One process across switch_root

The splash process survives `switch_root` with a ghost root. It is never `chroot`ed (moved to a
new root directory), so afterwards its `/` is the deleted initramfs root. Open file descriptors
keep working, which is how one process spans both halves of boot. Every path it resolves *by
name* afterwards points into the ghost.

Commands reach the splash through a FIFO, `/dev/.kdos-splash`. A FIFO is a file that one program
writes to and another reads from. This one survives because `/dev` is moved into the new root
rather than remounted. For the same reason a descriptor on `/dev` itself, opened in the
initramfs, still opens nodes by name, which is how the hand-off's hold reopens `tty1`.

The `quit` client therefore detects the running splash by opening the FIFO for writing, which
fails with `ENXIO` once no reader is left, and does the cleanup itself from the real root.

The quit is synchronous: `kdos-splash quit` and `kdos-splash handoff` return only once the splash
has drawn its last frame, or after two seconds. A client command sent when no splash is running
succeeds and does nothing, so `rcS` and the initramfs call it unconditionally.

#### The accent and the stages

The splash starts in the default [accent](../06-reference/glossary.md#accent), because no root
filesystem exists when the initramfs starts it. As soon as `/etc` is readable, `rcS` reads
`/etc/kdos/accent` and sends `accent`, so the splash repaints into the machine's own scheme
before the first service runs.

Adding a stage is one line on either side: a step-and-ok pair in the generated init, or in `rcS`,
which already wraps every service script in one.

#### The progress bar

The progress total is additive: each part of boot adds its own stage count as soon as it knows
it. Until the first total arrives the bar sweeps back and forth. The bar never moves back: each
new total keeps the fill on screen as its floor, and the stages still to come fill what is left.

The two halves of boot have fixed shares, because their stage counts are nothing like their
durations:

- The initramfs fills the first 15%. Each batch it adds takes half of what is left of that share,
  because it never knows which batch is its last.
- The first total sent after `switch_root` (`rcS`'s, one per enabled service script) moves the
  floor to 15% and fills the rest.

The splash tells the halves apart by its own root. `switch_root` deletes the initramfs's files, so
once `/init` is gone from the splash's view the boot is in the real root.

The bar stops one segment short of full until `quit` arrives, so it never shows 100% before the
boot has finished. `handoff` leaves it at that hold for KSplash.

The session's splash, KSplash, carries the bar and the type on across the login:

- It starts its bar at that hold, which `kdos-plasma-look` reads out of `kdos-splash.c` at build
  time.
- It sets its two lines in Terminus's scalable face, the face of the splash's bitmap font.
- It draws that held frame at once, at full opacity and with no fade.

KSplash's first frame is the boot splash's settled frame with these differences: the release is
gone from the name line, KDE's credit is added, the stage rows are gone, and the wordmark's lower
half is drawn from the colour scheme's roles rather than from `libkcolor`'s dim slot, so on some
accents its shade changes.

#### A failure stays on screen

A failure is kept on screen. When a stage fails, `rcS` sends the last six lines of the script's
output as `detail` lines. The splash draws them under the stage list: `WHY:` in the alarm colour
and the lines in the text colour, at a smaller scale, indented under `WHY:` and no wider than the
rule above the bar. That width is 67 characters on a screen 1,920 pixels wide or wider, 90 from
1,280, 44 below.

A longer line is cut at the last space that leaves room for an ellipsis, and the ellipsis is
drawn after it: the font's `…` (Terminus has it), or `...` in a font without one. A line with no
space early enough is cut at the room itself.

The panel's height is taken out of the list's rows before the list is laid out. When the screen
cannot hold two stage rows and the whole panel under the picture, the two text lines under the
wordmark are left out and then the wordmark narrows until it can, so every line of the reason is
above the bottom edge.

The list keeps scrolling to show the newest stage, but the newest failed stage is pinned. Once it
would scroll away it takes the first row, so the stage and its reason stay up together for the
rest of the boot.

#### The tagline's contrast

The tagline under the wordmark is text and holds 4.5:1 on the ground in every accent. That figure
is a contrast ratio between the text and the background behind it.

- The tagline is drawn in the accent's dark tone (`pdark`) where that reaches the floor.
- Where it does not (Amber's `pdark` is 3.56:1 on its ground, Ice's 4.42:1), the tone is moved
  toward the accent's `primary` one percent at a time until it does. It therefore keeps the
  accent's hue and is no brighter than legibility needs.

libkcolor's palette is unchanged; the lift is the splash's. The self-test measures every scheme's
tagline with `kcol_contrast` on a rendered frame.

#### Previewing a frame

To work on the artwork without booting, render a frame to a PPM file, a plain uncompressed image
format. The first command below renders the frame 0.35 seconds into the Phosphor power-on
animation at 1280x800. The second renders the frame 9 seconds in, in the Modern motion and the
Amber accent, at 2560x1600.

```sh
kdos-splash preview 1280x800 0.35 out.ppm phosphor
kdos-splash preview 2560x1600 9 amber.ppm modern amber
```

A screen too short for the sample boot's failure panel and the two lines under the wordmark drops
those two lines, as a real boot does. 1920x1080 is one such size, so to look at the tagline, ask
for a taller frame.

## A/B slot selection

A/B updates let a machine try a new release and go back to the old one if the new one does not
work. A machine set up for them has two root partitions, a state file on the ESP, and a boot that
can change its mind. This section explains how the boot picks a root, what counts as a boot that
worked, and what happens when one does not.

The state file is `EFI/kdos/bootstate` on the ESP (`/boot/efi/EFI/kdos/bootstate` on the running
system):

```
slot_a    = <filesystem uuid>
slot_b    = <filesystem uuid>
crypt_a   = <luks uuid>      slot A's LUKS container, or empty
crypt_b   = <luks uuid>
active    = a                the slot known to work
try       = b                a candidate, or empty
attempts  = 1                how many boots it has left
bootnext  = yes              tried through UEFI BootNext, or empty
armed     = <boot id>        the boot that put the candidate on trial
failed    = b                last trial ended unconfirmed, or empty
abandoned = b                trial set aside at the boot menu, or empty
unfilled  = b                the slot an update is writing, or empty
```

Every key is written every time, and `unfilled =` is written even when no slot is marked.

Two of the keys record a trial that ended without being confirmed, and they mean different things:

- `failed` is what the rollback notice and the System Versions banner report.
- `abandoned` records a trial that was set aside by picking the confirmed slot at the boot menu.
  It is kept apart from `failed` because nothing failed to start.

A new `try` and a confirmation clear both. `unfill` clears either one that names the slot it
marks: the slot is being rewritten, so neither word describes what it will hold.

#### The first state file

`kinstall`, the installer, writes the first version whenever the install has an ESP: `active = a`
and no candidate. What else it does depends on the disk layout you chose:

- On its A/B layout it also creates slot B as a second logical volume beside slot A. (A logical
  volume is LVM's equivalent of a partition.) It fills slot B with a copy of slot A as installed
  (with its own root UUID in its `fstab`), records it as `slot_b`, and writes its menu entry. Both
  slots therefore boot the same system from the first boot. A UUID is the unique identifier a
  filesystem carries, and `fstab` is the file that lists what a system mounts.
- Any other layout records slot A alone. A second root made by hand is described with
  `kdos-bootctl set-slot b <uuid> [<luks-uuid>]` (see
  [Installation](../02-user-guide/installation.md#ab-root-slots)).

`/home` is a third volume that both slots mount. The
[pack store](../06-reference/glossary.md#pack-store) is bound from it at `/var/lib/kdos/packs`, so
applications and their boxes are shared. Everything else, `/etc` and `/var` included, belongs to
one slot.

#### How an update fills the inactive slot

[`kdos update apply`](../04-programs/kdos-command.md#kdos-update) writes a newer release into the
inactive slot. It can get that release in three ways, which this page calls lanes (see
[Packaging](packaging.md#updating-a-machine)):

- as a signed [slot image](../06-reference/glossary.md#slot-image), when one is published;
- from the signed [binary host](../06-reference/glossary.md#binhost), a directory of prebuilt
  packages with a signed index;
- built from source, with `--source`.

Before the first byte of the slot changes, every one of those lanes cancels any trial of that slot
and runs `kdos-bootctl unfill <slot>`, which records the slot as `unfilled`. A slot so marked is
`incomplete`: `try` refuses it, and the boot menu has no entry for it. A slot that an update
stopped writing (a cancel, a power cut, a failed download) is therefore never booted under the
version its old ESP record names.

Before it calls `try`, the update *arms* the slot. Arming does two things. It deploys the slot's
kernel, which clears the mark and brings the slot's menu entry back. It also carries this
machine's own state into the slot, because the slot holds the release and not the machine's
configuration:

- **A file under `/etc` that nobody edited** takes the slot's newer copy. A file is unedited when
  its bytes are the ones its package installed, as the running root's package database records
  them, or the ones a KDOS release shipped for that path, as a release list records them. The
  release lists cover the files of a release's image that no package installed as they are: the
  ones KDOS ships from its own `fs/` tree (`os-release`, `inittab`, `rcS` and the service scripts,
  the polkit and SDDM configuration) and the ones the image build writes (the CA bundle
  `/etc/ssl/cert.pem`, the signing keys, the theme files of `/etc/skel`). Each list is
  `/usr/share/kdos/etc-pristine/<release>`, and the carry reads those of the running root and of
  the slot.
- **An edited file, or one neither source names** (the host name as the installer wrote it, the
  host keys, the network profiles), keeps the running machine's copy. A different copy the slot
  held is kept beside it as `<file>.kdos-new`. Inside a directory whose name ends in `.d` it is
  kept as the dotfile `.<file>.kdos-new`, because a program that reads such a directory whole
  (SDDM's `sddm.conf.d`, cron's `cron.d`) would otherwise read the slot's copy too, after the
  machine's.
- **The account files** are merged by name, less every account the machine removed (see
  [Account lists](packaging.md#account-lists)).
- **`fstab`** is the running machine's with the slot's own root line. Every absolute mount point
  it names (`/boot/efi` among them) is created in the slot where missing, at every arm, because a
  slot written from an image holds only what the image names.
- **Machine state under `/var`** (the network's, Bluetooth's, the accounts service's, SDDM's and
  the rest) is copied whole.

#### Settling a slot's `/etc`

The carry that arms a slot is the code of the release that is running, not of the release going
into the slot. KDOS 0.2's carry reads only the package database, so it keeps every `/etc` file
no package installed as one nobody owns: the files KDOS ships from `fs/` and the ones its image
build wrote. A slot it arms boots with 0.2's `os-release`, `rcS`, `inittab`, service scripts,
polkit rules, SDDM configuration and CA bundle, each with the new release's copy beside it as
`.kdos-new`. Nothing the new release ships can change the client that armed it, so
the new root corrects itself on its first boot.

After the initramfs mounts an installed root, and before `switch_root` hands it to init, it runs
`kdos-bootctl settle /newroot`. For each `<file>.kdos-new` under `/etc` (`.<file>.kdos-new` in a
`.d` directory):

- **The kept file holds a release's default.** If its bytes are the ones one of the root's
  release lists names for that path, the `.kdos-new` replaces it, with its own mode and owner.
- **Anything else** stays as it is: a file someone edited, one no list names, a link, a pair whose
  kept file is gone. The path of each such kept file is a line of `/var/lib/kdos/etc-kept`, which
  [`kdos update notes`](../04-programs/kdos-command.md#kdos-update) prints after the release
  notes.

The same step gives the owner the groups a release gave the live account. On a root whose
`/etc/passwd` has no account `kdos`, each member list of `/etc/group`, and each admin and member
list of `/etc/gshadow`, that names `kdos` names the account numbered 1000 in its place, or nobody
when there is none; `wheel` only loses the name. Such a list arrives with a group the machine did
not have, which both clients' arm adds as the image wrote it (see
[Account lists](packaging.md#account-lists)). Once no list names `kdos` nothing changes, so an
owner who leaves such a group stays out.

A directory is entered, and a file hashed or replaced, only when it is one, so no link is followed
out of the root. The step changes nothing on a root it has already settled. It writes the list
only when the list changes and removes the list when no pair is left, so a pair you resolve by
hand drops out of it on the next boot. The initramfs mounts the root read-write, and a root it
cannot write keeps every pair and boots as it is; the next boot settles it. Without `kdos-bootctl`
in the initramfs (see [kdos-bootctl and libpng](#kdos-bootctl-and-libpng)) the step does not run.

#### Services switched on

A service you switch on is a deleted marker under `/etc/service.disabled/`, and the update that
arms a slot deletes the marker there too (see
[What the arm carries into the slot](packaging.md#what-the-arm-carries-into-the-slot)). KDOS 0.3's
client copies files only, so a slot it arms holds the image's `sshd` marker again.

`rcS` therefore runs `kdos-bootctl carry-services` after the filesystems are mounted and before it
starts any service. The command acts only on a slot's trial boot, and only when the slot has no
`/var/lib/kdos/services-carried`. It mounts the other slot read-only at `/run/kdos/other-slot`,
deletes the markers by the rule the arm follows, writes `services-carried` and unmounts the slot.
A slot in a LUKS container of its own is not open at that point. The command then says that the
other slot cannot be read, and the services stay as the image ships them.

#### How the initramfs reads the state file

When the command line names `bootstate=UUID=`, the init in the initramfs takes these steps:

1. It loads `vfat`, the kernel module that reads the ESP's FAT filesystem.
2. It waits up to ten seconds for that ESP to appear, and mounts it at `/esp`.
3. It asks `kdos-bootctl select` which root to boot. The answer replaces the command line's
   `root=`.

While the ESP is mounted the init also reads `EFI/kdos/keymap`, the console map the
[passphrase prompt](#unlocking-an-encrypted-root) loads.

A state file that cannot be read, or an ESP that cannot be found, leaves the command line's
`root=` in force, and the `BOOT SLOT` stage still closes as passed.

### `kdos-bootctl`

`kdos-bootctl` is the command that reads and changes the boot state. An update, the initramfs and
`kdos-sysupdated` all work through it, and you can run it yourself. It is one of
the names of the [`ksvc`](../06-reference/glossary.md#ksvc) multi-call binary from
`kdos-tools`. A multi-call binary is one program file that acts as a different command under each
of its names. Its verbs:

| Command | What it does |
|---|---|
| `kdos-bootctl status [--json]` | Print what the state file says, with each slot's version and state: `empty`, `armed`, `trial`, `running`, `confirmed`, `visiting` (running, neither confirmed nor on trial: picked at the boot menu for this boot only, reported ahead of the next three), `incomplete` (marked by `unfill`, reported ahead of `failed`), `failed`, `abandoned` or `inactive`. With no state file where the directory that holds it is no mount point, the text says `the ESP is not mounted at /boot/efi, so the boot state cannot be read; mount /boot/efi`. The JSON carries `"failed"`, `"abandoned"` and `"unfilled"`, each `"<x>"` or `null`; the text adds ``unfilled <x>: an update stopped while writing this slot. The next update writes it again; to write it at once, run kdos update apply --mount as root`` and `abandoned <x>: set aside at the boot menu`, and on a one-root layout its `other` line reads `other    none: this machine has one root and no rollback` |
| `kdos-bootctl list [--json[=short\|pretty\|off]]` | The boot entries, one per slot, in the shape systemd's `bootctl list --json` prints (`--json` alone is `short`; `off` is the text listing); the logout screen reads it to say which version a restart starts |
| `kdos-bootctl set-slot <a\|b> <uuid> [<luks-uuid>]` | Record where a slot's filesystem is, and which container it is inside |
| `kdos-bootctl crypt <fs-uuid>` | Print the container UUID that filesystem is inside, for the initramfs |
| `kdos-bootctl try <a\|b> [n]` | Put that slot on trial: one boot through UEFI `BootNext`, or `n` boots led by the menu where there is no `BootNext` (default 3, minimum 1). An `unfilled` slot is refused with ``bootctl: slot <x> is incomplete — an update stopped while writing it; `kdos update apply` writes it again`` |
| `kdos-bootctl unfill <a\|b>` | Record that an update is about to write that slot, clear an `abandoned` or `failed` that names it, and rewrite the boot menu without its entry. The active slot (`bootctl: slot <x> is active; it is not written`) and an armed one (`... is armed — cancel the trial first; it is not written`) are refused with exit 1 |
| `kdos-bootctl cancel` | Forget a trial that has not had its boot yet; the next boot starts the confirmed slot. A trial the running boot is already in is refused: it ends by being confirmed or rolled back |
| `kdos-bootctl deploy <root> [<a\|b>]` | Put that root's kernel and initramfs in its slot's directory on the ESP, with the root's version as its `release` record; a deploy into the `unfilled` slot clears the mark and rewrites the menu, which brings the slot's entry back |
| `kdos-bootctl select [<a\|b>]` | Decide which root to boot and spend an attempt (run by the initramfs); the argument is the entry's `kdos_slot=` |
| `kdos-bootctl settle <root>` | Put the new default in place of every `/etc` file of that root that holds a release's default with the new one beside it as `.kdos-new`, and list the other pairs in its `/var/lib/kdos/etc-kept`; on a root with no account `kdos`, give each group membership of `kdos` to the account numbered 1000 (run by the initramfs on every boot from a disk; see [Settling a slot's `/etc`](#settling-a-slots-etc)). It reads and writes no boot state, and exits 1 when a file could not be replaced, the list not written or an account file not written |
| `kdos-bootctl carry-services` | On a slot's trial boot, switch on the services that are switched on in the other slot, once per slot (run by `rcS`; see [Services switched on](#services-switched-on)). It does nothing on any other boot, and exits 1 when the other slot cannot be read or a marker cannot be deleted |
| `kdos-bootctl mark-good` | Confirm that this boot worked (run by `kdos-sysupdated` once both boot marks exist; see [Counting and confirming](#counting-and-confirming)), and at a root's first confirmed boot search for the other systems' loaders, printing `<n> other systems in the boot menu` when the menu changed. It exits 1 when the command line names `bootstate=` and the state file cannot be read |
| `kdos-bootctl hibernate [status]` | Say whether this machine offers hibernation and, when it does not, the first reason why; exit status 1 then. Root only. The verb's other words (`refresh`, `pre`, `post`, `claim`, `forget`, `resume`, `drop`) are run by `40_elogind.sh`, elogind's sleep hook and the initramfs; see [Hibernation](#hibernation) |
| `kdos-bootctl theme <accent>` | Repaint the boot menu and the text consoles in that scheme |
| `kdos-bootctl theme --print [<accent>]` | Print the menu's theme block to standard output |
| `kdos-bootctl palette [<accent>]` | Print that scheme's `setvtrgb` table to standard output |
| `kdos-bootctl splash phosphor\|snow\|modern` | Set the splash's motion on every KDOS entry, and on a pending trial's menu |
| `kdos-bootctl loaders [--print] [<limine.conf>]` | Rewrite the entries for other systems' EFI loaders on every ESP, after the `/KDOS` entries, and print `<n> other systems in the boot menu`. See [Other systems' loaders](#other-systems-loaders) |

#### Copies a user can read

The ESP is mounted `umask=0077`, a mount option that hides its files from everyone but root, so
nothing that runs as a user can read the state file. Every run as root against the machine's own
state therefore publishes four world-readable copies:

- `status --json` as `/run/kdos/bootstate.json`;
- `status`'s text as `/run/kdos/bootstate.txt`;
- `list --json=short` as `/run/kdos/boot-entries.json`;
- a flat `/run/kdos/slot.json` (this boot's slot, its version and state, and the other slot's).

The logout screen, the welcome tour, the update notices, System Settings and a user's `status`
read these copies. A `status` or `--json` read that cannot open the state file prints those copies
instead. `kdos-sysupdated` runs `status --json` at start and every half minute, so a copy trails
the state by half a minute at most.

`try` also writes `/run/systemd/reboot-to-boot-loader-entry`. elogind reports that file as
login1's `RebootToBootLoaderEntry` (its init script exports
`SYSTEMD_REBOOT_TO_BOOT_LOADER_ENTRY=1` for this), so the logout screen can name the version a
restart will start. `cancel` removes the file.

#### Running it against other files

Environment variables point `kdos-bootctl` at files other than the real ones. The selftest uses
them to exercise it against [fixtures](../06-reference/glossary.md#fixture), prepared test files,
without touching the machine running it:

| Variable | Default | Stands in for |
|---|---|---|
| `KDOS_BOOTSTATE` | `/boot/efi/EFI/kdos/bootstate` | The state file |
| `KDOS_LIMINE_CONF` | `/boot/efi/limine.conf` | The boot menu |
| `KDOS_VTRGB` | `/etc/vtrgb` | The console palette |
| `KDOS_EFIVARS` | `/sys/firmware/efi/efivars` | The firmware variables. With `KDOS_BOOTSTATE` set to anything else and this unset, no firmware variable is written. |
| `KDOS_CMDLINE` | `/proc/cmdline` | The kernel command line. With `KDOS_BOOTSTATE` redirected and this unset, no `kdos_slot=` is read. |
| `KDOS_ESP_DISK` | Read from the mount table and `/sys/class/block` | `<image>:<partition>`, the disk and partition number of the ESP |
| `KDOS_BOOTCTL_ESPS` | Every GPT ESP in `/sys/class/block`, mounted read-only in turn | `<guid>=<dir>[,<guid>=<dir>...]`: the other ESPs `loaders` searches, each a directory, with nothing mounted; empty, none. With `KDOS_BOOTSTATE` redirected and this unset, `mark-good` searches for no loader at all |
| `KDOS_BOOT_ID` | `/proc/sys/kernel/random/boot_id` | This boot's id, which `try` records as `armed` |
| `KDOS_SYSROOT` | `/` | The running root, read for its own version and holding `var/lib/kdos/loaders-searched`. With `KDOS_BOOTSTATE` redirected and this unset, there is no root: no version is read from one and `mark-good` searches for no loader |
| `KDOS_BOOTSTATE_PUB`, `KDOS_BOOTSTATE_TXT`, `KDOS_BOOT_ENTRIES`, `KDOS_SLOT_PUB` | `/run/kdos/bootstate.json`, `bootstate.txt`, `boot-entries.json`, `slot.json` | The published copies. With `KDOS_BOOTSTATE` redirected and these unset, nothing is published |
| `KDOS_REBOOT_ENTRY` | `/run/systemd/reboot-to-boot-loader-entry` | The one-shot entry elogind reports |

### Counting and confirming

A slot on trial gets a limited number of boots, called attempts, to prove itself. This section
covers the two halves of that: how an attempt is spent, and what confirms a boot as good.

The counting lives in the initramfs, and that placement is the design. `rcS` would be the wrong
place. A kernel that boots into a wedged userland (userland is every program outside the kernel)
must still spend an attempt, and the `rcS` in that userland never runs to say so. Limine has no
boot counting of its own, so the count is kept in the state file. `kdos-bootctl select` decides
and decrements in one step, before anything is mounted, and prints the UUID to boot:

| State | `select` does |
|---|---|
| No candidate | Boots the active slot |
| A candidate with attempts left | Spends one and boots the candidate |
| A candidate with no attempts left | Rolls back: forgets the candidate and boots the active slot |

`kdos-bootctl mark-good` is the other half: it confirms the boot. It runs only when the boot has
shown two things. Each is a mark, an empty file that root owns under `/run/kdos/bless/`. That
directory is on a tmpfs, a filesystem held in memory, so every boot starts with neither:

| Mark | Written by | Means |
|---|---|---|
| `userspace` | `rcS`, as its last step | Every service that was going to fail has had its chance |
| `graphical` | `kdos-sysupdated`, when a Plasma session calls `io.kdos.Slots1.Bless` | The desktop came up and stayed up |

#### The graphical mark

The session's call comes from `kdos-notice --bless`, an autostart entry. It makes the call once
`org.kde.plasmashell` has answered on the session bus for a minute without a gap or a restart.
The session bus is the D-Bus message bus of one login session, over which that session's programs
call each other.

polkit is the service that decides whether a program may carry out a privileged action. It grants
`io.kdos.slots.bless` to the active local session alone, never with a prompt, and nothing under a
user's runtime directory is read. A mark therefore cannot be forged from a session that is not
the one at the machine.

A machine SDDM does not log in automatically is handled differently:

- While SDDM is not set to log anyone in, and no graphical user session has existed this boot,
  the login screen staying up for a minute writes the `graphical` mark instead.
- Once a graphical user session has existed, only a session's call counts. A login screen that
  came back after a crashed session must not confirm the slot that crashed it.
- A console login, on a text or serial terminal (an elogind session of type `tty`), is not a
  graphical session. The login screen still confirms the boot after one, so a trial that an
  administrator checked from the console is not rolled back for it.

The login screen's minute is timed on the boot clock (`CLOCK_BOOTTIME`), never on the wall clock.
chrony steps the wall clock back by hours on a machine whose hardware clock keeps local time east
of UTC, as Windows keeps it, and a minute measured across that step would not end until the clock
caught up.

On such a machine the login screen is the graphical check, so a desktop that breaks only after a
login is kept. System Versions > Start This Version Next Time on the other slot is the way back.

A machine whose `/etc/inittab` starts no display manager, or that has no executable
`/usr/bin/sddm`, has no graphical half, and the first mark is enough.

#### When both marks exist

`kdos-sysupdated` watches the directory and runs `mark-good` once per boot when both marks exist,
then writes `/run/kdos/bless/confirmed`.

- A `mark-good` that fails is tried again half a minute later. Until it succeeds the boot is
  unconfirmed, which is the safe way to fail, since the attempt counter then rolls back.
- A session that does not manage its minute within fifteen minutes is given up on.
- An image without `kdos-sysupdated`, or one where it is disabled, has `rcS` run `mark-good`
  itself as its last step. The marks would otherwise wait for a reader that is not there, and
  every trial would roll back however well it booted.

A bad update therefore rolls itself back with no help, whether its userland wedges or its desktop
crashes: on UEFI after its one boot, on BIOS after its allotted number.

`mark-good` treats these cases specially:

- **A trial armed during the boot that is about to be confirmed** (an update applied in the first
  minute after login) is left exactly as it is. `try` records the boot that armed it as `armed`,
  and `mark-good` in that same boot neither promotes nor rolls back the candidate.
- **A candidate is confirmed only on the candidate's own kernel.** When the command line's
  `kdos_slot=` names another slot, the candidate's kernel never ran, and `mark-good` rolls it back
  instead. A command line with no `kdos_slot=` is taken as the candidate's.
- **On a machine with no boot state** `mark-good` confirms nothing, silently, unless the kernel
  command line names `bootstate=`. In that case the state was there for the initramfs, and a state
  file that cannot be read now means the ESP is not mounted. `mark-good` then prints
  `bootctl: the command line names a boot state and <path> cannot be read — is the ESP mounted?`
  and exits 1. The boot is not called confirmed while the ESP still holds the trial, and the
  attempt counter rolls it back.

#### The first confirmed boot searches for other systems

A boot `mark-good` confirms, with a boot state or with none, also searches for the
[other systems' loaders](#other-systems-loaders) when its root never has. It runs the search
`kdos-bootctl loaders` runs, into the `limine.conf` beside the boot state's ESP, and writes that
file only when the entries changed.

- **The record.** `/var/lib/kdos/loaders-searched` records the search, holding its
  `<n> other systems in the boot menu` line. That file is the root's own, and no update carries it
  into the slot it writes. Each newly applied slot therefore searches once, at its first confirmed
  boot. A system installed or removed after that gets or loses its entry only when
  `kdos-bootctl loaders` runs by hand.
- **A search that could not read the menu.** The record is written only after a search that read
  the menu, so a boot whose ESP was not mounted searches at the next.
- **Where it never runs.** The live medium, whose menu is the ISO's own, and a machine with no
  `limine.conf` there never search, since the search mounts the other ESPs read-only.
- **A boot that only armed a trial** confirms nothing and searches nothing.

The search finds the other ESPs in `/sys/class/block` and mounts each, so the first confirmed
boot of a root is the one `mark-good` that takes more than a file's write.

#### The two kinds of trial

`try` picks between the two kinds of trial:

- Where the firmware has variables (settings that UEFI firmware stores and the running system can
  read and write), it writes a UEFI `BootNext` request and the candidate gets one boot; see
  [One boot through BootNext](#one-boot-through-bootnext).
- A BIOS boot has no such request, and neither does a UEFI machine where the request cannot be
  written. There the menu leads with the candidate for `try`'s count of boots.

#### Writing to the ESP safely

The state file lives on the ESP, which is FAT and has no journal. A journal is a filesystem's
record of changes in progress, which lets it recover after a power cut. A torn write on the ESP,
one cut off partway, does more than fail an update: it leaves the machine unbootable, because the
initramfs cannot tell which slot to boot. So every write takes these steps:

1. Write a temporary file.
2. `fsync` the file. (`fsync` asks the kernel to put one file on the disk before it returns.)
3. Rename it into place.
4. `fsync` the **renamed file** and `syncfs` the ESP. (`syncfs` does the same for a whole
   filesystem.)

Step 4 is the settle. The same settle follows every other change `kdos-bootctl`
makes on the ESP:

- `limine.conf` and the trial copy beside its own Limine binary;
- a kernel or initramfs copied into a slot's directory;
- the record of what a slot holds;
- the unlinks and `rmdir` that clear the trial directory.

A directory `fsync` alone is not enough on Linux's vfat. The reason is in how vfat records a
rename:

- A rename over an existing file reuses the target's directory slot and records the moved file
  there through the moved file's inode, the kernel's record of a file. Only that inode's
  writeback, the kernel writing it out to the disk, writes the entry. A directory `fsync` writes
  neither the entry nor the inode.
- A directory `fsync` does flush the FAT, the table that records which clusters of the disk each
  file occupies. There the replaced file's clusters are already free while the entry still names
  them, and `fsck.fat` then makes the file zero bytes at cluster 0.

The renamed file's own `fsync` writes its inode, and with it the entry. The `syncfs` writes every
other dirty inode (one changed in memory and not yet written), the FAT and the device cache,
which is what carries an unlink, `rmdir` or `mkdir`. An interruption before the settle leaves the
old file, which is the good failure.

#### What the state file tolerates

- A state file that does not parse is treated as absent, never as partial. Absent means "use the
  `root=` the command line already carries", which is what a single-root machine does anyway.
- A `try` pointing at a slot with no root, at the active slot or at the `unfilled` slot is refused
  rather than recorded.
- An unknown key is skipped, and a missing `crypt_a` or `crypt_b` reads as a slot with no
  container.

### A slot knows its own container

This section matters on a machine whose root is encrypted. KDOS encrypts a root with LUKS, the
Linux disk-encryption format. A LUKS container is an encrypted partition or volume that has to be
unlocked before the filesystem inside it can be read.

`slot_a` names a **filesystem** and `crypt_a` names what that filesystem is inside. Keeping the
two apart is what lets A/B work with encryption. On an encrypted machine the root filesystem lives
in a LUKS container, and the kernel command line can name exactly one `cryptdevice=`. Two slots
inside two containers cannot both be named there. Each slot's container is therefore recorded in
the state file, and the initramfs asks for it *after* `select` has chosen:

```sh
SEL=$(kdos-bootctl select "$BOOT_SLOT")  # the filesystem, one try spent
SLOT_CRYPT=$(kdos-bootctl crypt "$SEL")  # its container, if it has one
```

`crypt` is keyed by the filesystem UUID rather than by a slot name, so nothing has to be carried
between the two calls. `select` may have rolled back, and asking "which slot did that turn out to
be" would be a second decision that could disagree with the first. `crypt` spends no attempt.

Both reads happen while the ESP is still mounted at `/esp` in the initramfs, and the second reads
the file the first just wrote. The ESP is then unmounted at once, because the real root mounts it
again at `/boot/efi`.

A slot that names no container leaves `cryptdevice=` exactly as the command line set it. That
covers every unencrypted machine and every machine whose two slots share one container.

When a slot does name one, the initramfs opens it under its own mapper name, `kdosroot`, never a
name from the state file. The mapper name is the name an unlocked container appears under in
`/dev/mapper`. There are two reasons for the fixed name:

- Only one container is open at a time there, so a per-slot name would disambiguate nothing.
- A name read out of a file on the ESP is a name somebody can edit into a path.

Without this split, selecting slot B would unlock slot A's container and then look for B's
filesystem inside it. There is nothing there, and the failure would read as a corrupt filesystem
rather than as a lookup that was never made. For the same reason slot selection runs before the
unlock in the init, never after it.

### One kernel per slot

A kernel loads its modules, the drivers and other parts kept as separate files, from the root it
boots, and they must be the ones built for it. Each slot boots the kernel in its own ESP
directory, and the modules for that kernel exist only in that slot's root:

```
EFI/kdos/a/vmlinuz              slot A's kernel
EFI/kdos/a/initramfs.cpio.gz    and the initramfs built with it
EFI/kdos/a/release              the version slot A holds
EFI/kdos/b/...                  slot B's, on an A/B install
EFI/kdos/bootstate              the state file above
```

#### The release record

Each slot's `release` record names the version, build and tree that slot holds. It exists because
the other slot is not mounted when a session asks. `kdos-bootctl status`, System Versions, the
logout screen and the rollback notice read it.

- The installer writes the first record of each slot it fills (`a`, and `b` on the A/B layout)
  from that root's `/etc/kdos-release`.
- `kdos-bootctl deploy` writes every later one.
- A slot marked `unfilled` keeps its old record, which names what the slot held before the update
  began writing it, and is reported `incomplete` for that reason.

#### The menu entries

Limine chooses the kernel before anything of KDOS's runs, and has no boot counting, so the menu is
part of the state. `kdos-bootctl` regenerates the `/KDOS` entries of `limine.conf`, Limine's menu
file, on every change (`set-slot`, `try`, `deploy`, `unfill`, `select`, `mark-good`) and writes
the file only when the text differs:

| Entry | Boots |
|---|---|
| `/KDOS <version>`, `/KDOS <version> (verbose)`, `/KDOS <version> (single user)` | The slot an unattended boot must reach: the active slot, except during a menu-led trial, where it is the candidate while it has attempts left |
| `/KDOS <version> (slot <X>)` | The other slot, when it has a root and a kernel and is not marked `unfilled` |

The three are titled with the release that slot holds (`KDOS 0.3`, `KDOS 0.3 (verbose)`,
`KDOS 0.3 (single user)`). The first entry's comment says which slot and names the release:
`Start this computer (slot A, KDOS 0.3)`, or `Try the update (slot B, KDOS 0.3)` during a
menu-led trial.

The other slot's entry is titled with its release, `KDOS 0.3 (slot A)`, the name System Versions
gives it. Its comment depends on the trial:

- `The confirmed version: picking it sets the update aside` during a menu-led trial;
- `The update, for one boot; then the confirmed version again` during a `BootNext` trial;
- `The other version, for one boot; nothing changes` otherwise.

A trial is called the update only when the candidate is newer than the confirmed slot: its
`TREE_TIME` is later, or, where either slot's record has no tree time, its version sorts above. A
trial of an older or equal slot, which System Versions arms to go back, reads
`Try this version (slot A, KDOS 0.3)`,
`This version, for one boot; then the confirmed version again` and
`The confirmed version: picking it sets the trial aside`.

The release is the `VERSION` of the slot's `EFI/kdos/<x>/release` without its `+<build>`. A slot
with no release file is named without it (`KDOS`, `Start this computer (slot A)`,
`KDOS (slot B)`), and a candidate with none is called the update. The installer writes the first
menu in the same shape, from the target's `/etc/kdos-release`.

The rest of the file is handled like this:

- `default_entry` points at the first `/KDOS` entry.
- Every other line of the file (the theme, the timeout, memtest86+) stays where it is.
- The command line comes from the first `/KDOS` entry: `root=` and `kdos_slot=` are set per slot,
  `kdos_menu=` by the trial menu alone, the verbosity per entry, and every other word carries
  over, including anything you added by hand.
- Nothing is written when the file has no `/KDOS` entry to learn a command line from, when no
  slot has a directory of its own, or when the slot to lead with has no kernel.

#### An entry picked by hand

Every entry carries `kdos_slot=<x>`, and the initramfs hands it to `select`. That is how a
hand-picked entry is recognised: its slot is not the one the menu leads with. It boots its own
slot and no other, because the running kernel is that slot's.

- **Picking the confirmed slot while a candidate is on trial** (during a `BootNext` trial, from
  the trial menu; see [One boot through BootNext](#one-boot-through-bootnext)) sets the candidate
  aside and records it in `abandoned`, not `failed`. No notice says the update did not start, and
  System Versions shows the slot as set aside, with no banner. On BIOS that entry is the way back
  from a candidate kernel that dies before the initramfs can count anything.
- **Any other hand-picked entry** is one boot of that root. No attempt is spent and nothing is
  confirmed, except a candidate picked after its last attempt, which is still the candidate and is
  confirmed as usual.

In a menu-led trial, spending the last attempt moves the menu's lead back to the active slot. A
candidate that fails that boot is therefore rolled back by the next boot of the confirmed slot's
own kernel, with no reboot in between.

`try` refuses a slot that has no kernel on the ESP once any slot has a directory of its own. The
menu could not lead with it, so the confirmed slot's entry would boot, and `select` would read that
as a hand pick and set the candidate aside.

#### A menu with a flat pair

A menu whose entries boot a flat pair, `EFI/kdos/vmlinuz` and `EFI/kdos/initramfs.cpio.gz`, has no
per-slot directory, and either slot boots that pair. `kinstall` writes slot A's pair into
`EFI/kdos/a/`, so only an ESP set up some other way has a flat one.

`kdos-bootctl` leaves a menu with no per-slot directory exactly as it is. A slot without a
directory of its own boots the flat pair, and the pair is deleted once no entry names it. The next
`kdos update` of each slot therefore gives that slot its own directory.

#### Which init a slot runs

The init inside an initramfs is the image's, and a `linux` update only appends modules to it. A
slot's init, and the `kdos-bootctl` copied beside it, are replaced only when that slot itself is
updated. No update rewrites the init of a slot it is not installing into. A confirmed slot
therefore runs the pair it was installed with until its own next update, and that pair is the one
that carries out a rollback. Two consequences follow:

- `mark-good` regenerates the menu whenever it runs, whether or not a trial was pending, so a menu
  left leading with the wrong kernel is corrected on the first boot that is confirmed.
- If the menu still leads with a candidate kernel that dies, pick the confirmed slot's
  `KDOS <version> (slot <X>)` entry by hand. That entry boots the slot's own kernel and root.

Two kernels and two initramfs images fit many times over in the 512 MiB ESP `kinstall` creates.
An install that reuses a smaller ESP gets a warning when there is no room left for a second
kernel.

### A new kernel

This section follows a kernel update from the package to the ESP: what the package installs, who
copies it to where the boot loader reads it, and when that copy is refused.

The `linux` package (kernel 7.3.9) installs its kernel as `/boot/vmlinuz-kdos`. Nothing boots
that file until `kdos-bootctl deploy` copies it into its slot's directory on the ESP. Each root
slot boots its own kernel from `EFI/kdos/<slot>/`, because a kernel's modules exist only in the
root it was installed into.

#### The initramfs for the new kernel

The package's postinstall, the script a package runs after its files are installed, builds the new
kernel's initramfs into the same root, as `/boot/initramfs-kdos.cpio.gz`. It is the image's own
`/boot/initramfs.cpio.gz` with one more archive appended:

- The base carries the microcode, which the early loader finds only at the very start of the file,
  and the `init` script.
- The appended archive carries the new kernel's copies of the modules listed in
  `/boot/initramfs.modules` (the list `090_initramfs.sh` used, written beside the image's
  initramfs) and their dependencies. A root with no such list gets the set the base archive itself
  carries: every module under its `lib/modules/`, found by walking past the uncompressed microcode
  archive to the compressed part.

The kernel unpacks concatenated archives into one tree. The init's `modprobe`, the command that
loads a module, looks under `uname -r`, the running kernel's version, so it finds the new set. The
init itself is therefore always the one the image shipped.

If the build fails, the postinstall removes the previous `/boot/initramfs-kdos.cpio.gz` too, since
it belongs to the kernel just replaced. A `deploy` of that root is then refused (see below) until
one is built.

`110_iso.sh` deletes `/boot/initramfs-kdos.cpio.gz` from the image, so an ISO carries only the
kernel and initramfs built together.

#### Who deploys it

Who deploys depends on the root the package went into:

| Installed into | Deployed by | When |
|---|---|---|
| The running system | The postinstall, with `kdos-bootctl deploy /`, when `/boot/efi` is mounted | At once; the next boot runs the new kernel. A reinstall of the installed version whose kernel and initramfs (`initramfs-kdos` where the root has one, else the image's) are already, byte for byte, in this boot's ESP directory builds and deploys nothing and prints `linux <version> is already on the ESP` |
| The inactive slot | `kdos update apply`, with `kdos-bootctl deploy <mount> <slot>` | After every package of the run is in, before `try` |

`deploy` behaves as follows:

- It writes the initramfs and then the kernel, each beside the old file, flushed and renamed over
  it, so the directory never holds a new kernel beside an initramfs without its modules.
- It leaves a file the directory already holds byte for byte as it is, and counts only the files it
  writes against the ESP's free space. When it writes neither, its line says the slot `already
  boots` that kernel.
- It refuses before writing anything when the ESP cannot hold the files it writes.
- It takes `/boot/initramfs-kdos.cpio.gz` where the postinstall wrote one, and the image's
  `/boot/initramfs.cpio.gz` otherwise. `kinstall` makes the same choice for slot A.
- It refuses an initramfs that holds module trees for other kernels and none for this kernel's
  version, and writes nothing. That init could not load `vfat` to read the boot state, so it would
  count no attempt and never roll back, and it could not mount a root on xfs, f2fs, LUKS or md.
  The slot keeps the kernel it had, and `kdos update apply` does not try it. An initramfs with no
  module tree at all passes, as does one that cannot be read.
- On a machine with no boot state it writes into the directory that the first `/KDOS` entry's
  `path:` names: `EFI/kdos/a/` on anything `kinstall` wrote, or the flat `EFI/kdos/` on a menu
  whose entries boot the flat pair.

#### Which module trees are kept

In every root, the postinstall decides which kernels' module trees stay:

- It keeps the module tree of every kernel on the ESP. It reads each version out of the header of
  the kernel image file, the bzImage.
- It keeps the running kernel's when the root is the running system.
- It removes the rest.

Until a root's own kernel is deployed, the next boot of that root runs one of those kernels, and a
root stripped of their modules would boot with no GPU, network or sound driver.

### One boot through BootNext

`BootNext` is a UEFI firmware variable that names what to start on the next boot, and on that
boot alone. KDOS uses it to give a candidate exactly one boot, whatever goes wrong during it.

A candidate kernel that panics or hangs before its initramfs runs cannot spend an attempt, so a
menu that leads with it would boot it again after every reset. On UEFI the menu therefore never
leads with a candidate. `try` leaves `default_entry` on the confirmed slot and asks the
**firmware** for one boot of the candidate instead:

```
EFI/kdos/trial/BOOTX64.EFI   a copy of EFI/BOOT/'s loader
                             (BOOTIA32.EFI on 32-bit firmware)
EFI/kdos/trial/limine.conf   limine.conf with a /KDOS block of its own:
                             default_entry on the candidate's
                             /KDOS … (slot <X>), kdos_menu=trial on
                             the three confirmed-slot entries before it
Boot####  "KDOS update trial"
                             a load option starting that loader,
                             not in BootOrder
BootNext  = ####             one boot of it
```

#### Why the trial lasts one boot

`try` writes the state and the trial menu before `BootNext`, so the firmware is never asked for a
boot whose menu does not exist yet. Limine reads the `limine.conf` beside its own EFI binary before
any other, so the trial copy sees the trial menu and every other boot sees the root's.

The firmware deletes `BootNext` before it starts the loader. Whatever happens to that boot (a
panic, a hang and the reset button, a userland that never reaches `mark-good`), the next boot
therefore starts `EFI/BOOT/` and the confirmed slot.

While the candidate is on trial, its entry in both menus carries `panic=10`, unless the command
line already sets `panic=`. The kernel is built with no panic timeout, and without the word a
panicking candidate waits for the reset button.

#### What the trial menu records

The trial menu's first entry reads `The confirmed version: picking it sets the update aside`
(`… sets the trial aside` for a trial of an older or equal slot). It and the two below it, the
confirmed slot's, carry `kdos_menu=trial` on their command line. The root's menu carries no such
word. `select` sees the rest:

- The candidate's own entry spends its one boot.
- Any other entry while a candidate is on trial rolls it back, in one of two ways:
  - With `kdos_menu=trial`, the person picked the confirmed slot from the trial menu. The
    candidate is recorded in `abandoned`, so no notice says it did not start.
  - Without it, the firmware fell back to the root's loader. The candidate is recorded in
    `failed`, which the rollback notice and the System Versions banner report.

`mark-good` on the candidate's boot makes it the active slot, and only then does it lead the menu.
Every `mark-good` also deletes the `Boot####` option and any `BootNext` still naming it, and every
state that is not a pending trial deletes `EFI/kdos/trial/`.

#### How the load option is written

The option is written through `efivarfs`, which `rcS` mounts, rather than by `efibootmgr`.
`efivarfs` is the filesystem through which the kernel shows the firmware's variables as files, and
`efibootmgr` is a command-line tool that edits the firmware's boot entries.

The option has a fixed shape: the ESP's partition entry, read from the GPT itself (or from a
primary MBR entry), and a path `kdos-bootctl` chose. GPT and MBR are two formats of partition
table, the list at the start of a disk that says where each partition is. The option's number is
the lowest one no `Boot####` uses, or the one already carrying the description.

#### When BootNext cannot be used

- Where there are no firmware variables, which is every BIOS boot, or no ESP is found, `try` never
  asks for `BootNext` and goes straight to the menu-led trial. Its one line of output says
  `will boot slot <x> up to <n> time(s)`.
- Where the variables exist but the request still cannot be made (no per-slot directory to build a
  trial menu from, or a firmware that refuses the write), `try` prints
  `no UEFI BootNext — slot <x> is led by the menu instead` and falls back the same way.

In the menu-led trial, a kernel that dies before its initramfs is recovered by hand, by picking
the confirmed slot's `/KDOS <version> (slot <X>)` entry.

## Activating volume groups

This section matters when the root filesystem is on LVM, the Linux volume manager. LVM takes disks
or partitions, which it calls *physical volumes*, and collects them into a *volume group*. It then
divides the group into *logical volumes*, which are LVM's equivalent of partitions. A group has to
be *activated* before its logical volumes can be used.

A root on an LVM logical volume boots with the ordinary command line. `root=` names the UUID (the
unique identifier) of the filesystem on the volume, as it would for a partition. The generated
init activates volume groups before it looks for that UUID. It has to, because a filesystem on a
logical volume has no device node (the file under `/dev` that stands for a device) until its group
is active.

### When the init activates

The init activates more than once:

- **On each side of the unlock.** LVM and LUKS, the disk-encryption format, stack both ways. A
  volume group inside an encrypted container exists only after the unlock. A container on a
  logical volume needs its group active before the unlock.
- **On each pass of the ten-second wait for the root.** A physical volume on a disk that
  enumerates late still brings up its group before the wait gives up.

Each activation first asks `blkid -t TYPE=LVM2_member` for the physical volumes. It runs
`lvm vgchange -aay --sysinit` only when that set is not empty and differs from the set it last
activated. So:

- A disk boot without LVM costs one `blkid` per call and never starts `lvm`.
- A live boot, which has neither `root=UUID=` nor `cryptdevice=`, makes no call at all. Its groups
  are activated by `03_lvm` after `rcS` starts.
- A failed activation marks the `VOLUME GROUPS` stage failed on the splash and the boot goes on. If
  the root was in that group, the root lookup reports it missing.

### How the groups are activated

`--sysinit` turns off dmeventd monitoring, background polling and locking failures, none of which
an initramfs can provide. The `lvm.conf` the initramfs carries names `thin_check` and `cache_check`
and nothing else, so every other setting is the compiled default and every group found is
activated. The groups stay active across `switch_root`, and `03_lvm`'s own `vgchange` leaves them
as they are.

A root on a thin or a cached volume boots like any other. The first call that finds a physical
volume loads the thin, cache, write-cache and snapshot targets before it runs `lvm`. There are two
reasons:

- A group holding such a volume activates only with its target present.
- `lvm`'s own module loading uses whatever `modprobe` path its configure step found at build time.

`lvm` then runs `thin_check` or `cache_check` on the pool's or the cache's metadata before
activating it.

### Where the layout comes from

The installer creates this layout on its erase plan, and offers an existing logical volume as the
root on its reuse plan; see [kinstall](../04-programs/kinstall.md#a-root-on-lvm). Either way
`root=` is the filesystem's UUID and nothing on the command line names LVM. Under encryption the
installer puts the group inside the container, so the activation after the unlock is the one that
finds it.

## Unlocking an encrypted root

This section matters when the root is encrypted. KDOS encrypts a root with LUKS, the Linux
disk-encryption format. A LUKS container is an encrypted partition or volume, and `cryptsetup` is
the program that opens it with a passphrase. Until the container is open, nothing inside it can be
read, so the boot has to ask for the passphrase before it can find the root.

The kernel command line carries `cryptdevice=UUID=<container>:<name>`, using Arch Linux's syntax
because it is the one people already know. Two different UUIDs are involved:

- `cryptdevice=` names the LUKS container.
- `root=` names the filesystem inside it, which does not exist until the container is open.

`kinstall` writes both, with the name `kdosroot`. The generated init unlocks before it looks for a
filesystem for that reason. It waits up to ten seconds for the container's device to appear, and
fails the stage when the initramfs carries no `cryptsetup`.

### What you see at the prompt

The splash shows `DISK PASSPHRASE (attempt N of 3)`, then `UNLOCKED` or `WRONG PASSPHRASE`.
Without `quiet`, tty1 shows `Disk passphrase (attempt N of 3): `, then `Unlocked.` or
`Wrong passphrase.` Neither names the mapper (the name the opened container gets), which is an
internal name and not one the person at the keyboard chose.

Nothing appears as you type. There is no per-keystroke feedback, because the splash owns the
framebuffer and the shell owns the terminal.

After three wrong attempts the boot drops to the [rescue shell](#the-rescue-shell) rather than into
a reboot loop, with the reason `Wrong passphrase three times. Ctrl+Alt+Del restarts and asks
again.` Ctrl+Alt+Del restarts at once and the next boot gives three more tries.

Once the container is open, the init waits for udev to settle and runs a second volume-group
activation, so a group inside the container is found.

### How the prompt is built

The prompt is designed around three facts.

**Where it draws.** On a boot with `quiet` the prompt draws through the splash, not on
`/dev/console`. An installed machine is the only place the unlock runs, and there `/dev/console`
is the first virtual terminal. The splash owns that screen's framebuffer (the memory that holds
the picture on the display), so a prompt printed there would be hidden under the splash or fight
it for the screen.

On a boot without `quiet` (the verbose and single-user entries) no splash draws, and the prompt
and its outcome are printed on `/dev/tty1` instead. The init never does both. While the splash
draws, tty1 is in graphics mode, so a prompt written there would only go to the terminal's buffer,
where nobody can see it.

**Where the keys come from.** The prompt reads keystrokes from `/dev/tty1`, which is where the
keyboard is, and types them with the machine's console keymap. The initramfs is one image for
every machine, and it runs before the root that holds `/etc/keymap` is open. The map's name is
therefore kept on the ESP as `EFI/kdos/keymap`. That file is one line, written by the installer
and kept equal to `/etc/keymap` by [kdos-settingsd](../04-programs/daemons.md#kdos-settingsd).

The init reads the file while the ESP is mounted for the [boot slot](#ab-slot-selection) and runs
`loadkeys -q -u -C /dev/tty1 <map>` once, before the first prompt. Three limits follow:

- A file that is absent, or holds anything but a map name (letters, digits and `_ . + -`, not
  starting with `.` or `-`), leaves the kernel's US map.
- A character the console map has no key for cannot be typed at the prompt.
- A layout kbd has no console map for (Arabic, the Asian scripts) gets the US map there.

**How the passphrase reaches `cryptsetup`.** The prompt feeds the passphrase to `cryptsetup` on
standard input, never as an argument. `/proc/<pid>/cmdline`, which holds a process's arguments, is
readable by every process for the life of the process.

## Hibernation

Hibernation writes the contents of memory to a swap area on the disk and powers the machine off.
The next start puts them back, and the session goes on where it was. Two programs make it safe:
`kdos-bootctl hibernate` decides whether the machine may do it, and the initramfs decides whether a
saved session may be woken.

### When it is offered

`/etc/elogind/sleep.conf.d/50-kdos.conf` turns hibernation off. `kdos-bootctl hibernate refresh`
turns it on by writing `/run/elogind/sleep.conf.d/55-kdos-hibernate.conf`, only when all of this
holds:

- The largest swap area that is not zram holds at least as much as `MemTotal` in `/proc/meminfo`.
  zram is memory and is empty after a power-off, so it is never counted and never chosen.
- That area is inside encryption when the root is. Otherwise the disk key, which is in memory, would
  be written to the disk in the clear.
- The next start, left alone, boots the slot that is running, on the kernel version that is
  running. An update that is armed, or not yet confirmed, turns hibernation off.
- The initramfs that started this machine knows how to wake a session. It says so by making
  `/dev/.kdos-hibernate`. An update installed in place renews `kdos-bootctl` and keeps the
  initramfs, so the two are not assumed to match.
- There is no software RAID array, and no LVM volume that is more than plain or striped extents: no
  RAID or mirror volume, thin pool, cache or snapshot. The initramfs starts every one it finds, and
  starting one writes to it.
- The display is not virtio-gpu, and the command line has no `noresume`.

`40_elogind.sh` runs `refresh` at boot, and every `kdos-bootctl` verb that changes the boot state
runs it again. In every other case elogind answers `CanHibernate` with `no`, and no Hibernate
button is drawn. `sudo kdos-bootctl hibernate` prints the answer and the reason,
such as "hibernation is not offered: /dev/dm-2 holds 4095 MiB and memory is 7920 MiB".

A desktop reads the answer when the session starts, so a button appears or goes at the next login.
`refresh` also writes the area to `/sys/power/resume` and `/sys/power/resume_offset`. With those
unset the kernel saves into the first swap area it has, which is zram.

### Going down

elogind runs `/usr/lib/elogind/system-sleep/90-kdos-hibernate`, which runs
`kdos-bootctl hibernate pre`:

1. It asks every question above again.
2. It writes a note to the ESP, `EFI/kdos/hibernate`: the slot and its root's UUID, the swap area's
   UUID and offset, and the kernel's version and build id.
3. It remounts the ESP read-only, so the saved memory holds no unfinished write to a filesystem that
   the next start writes to.

When a step fails, `pre` deletes the note and writes a `resume_offset` that no swap area has. The
kernel then finds nowhere to save to, and the session comes back at once. The reason is in the
system log, on a line that starts `hibernate:`.

### Coming back

The initramfs wakes a session after the container is open and the volume groups are active, because
the swap may be inside both, and before `e2fsck` or any mount:

1. While the ESP is mounted for the slot selection, `kdos-bootctl hibernate claim` compares the note
   with the root that `select` chose and with the kernel that is running, by its version and its
   build id. Another slot, another kernel, `noresume`, `single` or `emergency` refuses the session.
2. A refused session loses its note at once. The note is the only way to a saved session, so
   nothing can wake it later over filesystems that this boot has changed.
3. An accepted session waits up to 10 seconds for its swap area. Its note is then deleted, before
   the one attempt it allows, so a session that hangs the machine is tried once. Three wrong
   passphrases and a restart leave the note where it was.
4. When the initramfs opened a container, the swap area must be inside one, whatever the note says:
   the ESP is not encrypted and anyone with the disk can edit the note. The device is then written
   to `/sys/power/resume`. The kernel reads the image and the saved session
   replaces the initramfs.
5. When that did not happen, the image is dropped: its swap area gets its own signature back, and
   the boot goes on as an ordinary one.

A start that finds no boot state (an ESP that did not appear, or an entry without `bootstate=`)
reads no note. `40_elogind.sh`'s `refresh` finds it later in that boot, deletes it and drops the
image.

There is no `resume=` on the kernel command line. The kernel would act on it by itself, before the
container is open, and x86 kernels accept an image that another kernel wrote.

The woken session runs `kdos-bootctl hibernate post`. It unmounts the ESP and mounts it again,
since the copy in memory is older than the disk's, and runs `refresh`. If a program holds the ESP
open for five seconds, the ESP stays read-only until the next restart, and the log says so.

**Do not start another system in between.** A live medium or another system on the same disk that
writes to KDOS's filesystems while a session is saved is not noticed, and waking the session then
damages them. To drop the session first, start KDOS with `noresume` or from its `(single user)`
entry. The installer's [Repair](../04-programs/kinstall.md#repairing-an-installed-system) is the
exception: it deletes the note before it checks or mounts anything, so the repaired system starts
afresh.

## Finding the root

Before the initramfs can hand over, it has to find the device that holds the real system. On an
installed machine that is the root filesystem. On the live medium it is the USB stick or disc
KDOS was started from. Read this section when a boot ends with a root or a medium that was not
found.

The two cases search differently:

- **On an installed machine** (the command line names `root=UUID=`), the init asks `blkid` for the
  root UUID once a second for up to ten seconds, activating any volume group that has appeared in
  between. `blkid` is the tool that reads the label, UUID and type of what a block device holds.
- **On the live medium** it rescans `/dev/mapper/ventoy /dev/sr* /dev/sd* /dev/vd* /dev/nvme*
  /dev/mmcblk*` every 100 ms, for up to ten seconds from the start of the scan (counted on the
  uptime clock).

Neither waits before its first attempt. udev has already settled by then, so on a machine whose
medium is already enumerated the first pass succeeds and costs nothing. The ten-second bound
covers the slow cases, such as a USB stick or a device behind a bridge.

### How the live scan tests a device

The scan reads each node's primary volume descriptor, `CD001` at 32 KiB. That descriptor is the
mark every ISO 9660 filesystem (the filesystem of optical discs and ISO images) carries. The scan
mounts only a node that carries one, and uses the first that mounts as ISO9660, holds `system.sfs`
and carries the medium id the entry names.

The medium is found on the whole-disk node, which is why the ISO keeps its ISO9660 filesystem at
sector 0.

Every pass of the live scan walks every device class again. The first node to answer is not always
the one holding the medium, and a class that has not appeared yet must still get its chance. What
the scan remembers keeps the repeated passes cheap:

- **A device that mounts is inspected only once.** A filesystem without `system.sfs` on it will
  not grow one, so it is remembered and skipped, and only nodes that have not mounted yet are
  retried.
- **A disk without the descriptor is remembered too**, since it will not become ISO 9660. It is
  never mounted, so a wrong disk puts no `ISOFS:` line in the kernel log. Only an optical drive
  (`/dev/sr*`) is read again, for a disc still spinning up. That is one read for a wrong disk
  across the whole scan, rather than one per pass.
- **A node that carries the descriptor and still fails to mount** is recorded as
  `ISO 9660 that does not mount`.
- **A node that cannot be opened** is passed over without a read and looked at again on the next
  pass. Examples are an optical drive with no disc in it and a card reader with no card (the open
  fails with `ENOMEDIUM`). Its size in `/sys/class/block` is no test, because an empty optical
  drive reports a guessed size rather than 0.

### A Ventoy stick

Ventoy is a tool that makes a USB stick boot ISO files copied onto it. `/dev/mapper/ventoy` comes
first in the scan for it: a Ventoy stick holds the ISO as a file on its exFAT partition, and
Ventoy's hook maps that file to the device-mapper device `ventoy`. Ventoy also swaps the stick's
second partition node for the same device (253:0), but the scan does not rely on that. Under
either firmware the medium is `/dev/mapper/ventoy` or the swapped partition node, whichever the
scan reaches first.

The hook builds that mapping over the stick while the scan runs, and a mount opens its device
exclusively. A mount of the stick or of its exFAT partition at that moment therefore makes the
mapping fail with `Device lookup failed (-EBUSY)` and leaves the boot without a medium. That is
why the descriptor is read first, through a plain read that claims nothing, and why nothing that
is not ISO 9660 is ever mounted.

On the live system, `70-kdos-live-medium.rules` keeps that mapping, and the swapped node, out of
udisks as it does a written stick. It leaves Ventoy's own data partition listed, since it holds
the user's files. `kinstall` traces the mapping down its `slaves` to the stick's disk and refuses
it as the boot medium.

### What the scan reports

`/mnt/iso` is the only mount point the scan has, so the unmount is checked. A mount point left
busy would take a second filesystem stacked on top of it, and every later test would read the
wrong one. A failed unmount therefore stops the scan with `Cannot release /mnt/iso after <dev>`.

Each device is reported once, with `Checking <dev>...`, on whichever pass it first appears, so a
stick that enumerates late is named like one that was there at once. Only that first mount prints
its error, since a hundred repetitions would bury the message that explains a failed boot.

When the bound passes with no medium, one line lists every device tried and what it was:
`No KDOS media; tried: /dev/sr0 (no medium), /dev/sda (not ISO 9660), …`, where the third answer
is `ISO 9660 without system.sfs`, the fourth `another KDOS medium (<id>)` and the fifth
`ISO 9660 that does not mount`.

### The medium id

The medium id ties the booted kernel to its own medium. It is kept in two places:

- Every live entry of the medium's `limine.conf` passes `kdos.medium=<id>`.
- The medium carries the same id in `kdos-medium.id` beside `system.sfs`: the first 16 hexadecimal
  digits of that file's sha256, written by the ISO step.

The scan takes only the medium whose `kdos-medium.id` matches `kdos.medium=`. One with another id,
or none, is a second KDOS medium attached to the machine and is released and passed over. Without
that, a second KDOS medium that answers first would pair the booted kernel's modules with another
release's `system.sfs`, and `kinstall` would mark it as the boot medium and offer the stick
actually running as a disk to erase.

Some cases follow from the rule:

- A `dd` stick, a Ventoy stick in normal mode and a `kdos clone` copy carry the same `limine.conf`
  and id file and so match themselves.
- A command line without `kdos.medium=`, from an entry written by hand, takes the first medium
  found.
- Two copies of one build carry the same id, so the scan takes whichever answers first, which need
  not be the one the firmware started.

The ISO step also writes the id as the image's Volume Set Identifier (`-volset`, 32 KiB + 190 into
the image) and, upper-cased, as its Publisher Identifier (`-publisher`, 32 KiB + 318). udev's
blkid exports the second as `ID_FS_PUBLISHER_ID` for a probe that cannot open the disk. The step
checks both after writing the image.

`kinstall` refuses every whole disk whose image carries the id: the mounted one as the boot
medium, and every other as a copy of it, since nothing tells which one the firmware started.

### When nothing is found, and the hand-over

When the root, the medium or `/sbin/init` on it cannot be found, the init marks the stage failed on
the splash and opens [the rescue shell](#the-rescue-shell).

Before `switch_root` it moves `/dev`, `/proc` and `/sys` into the new root. On every path it first
stops its own `udevd` (`udevadm settle`, then `udevadm control --exit`), so `01_udev` starts the
one `udevd` the booted system runs, from the real root. A `udevd` carried across the switch would
run on with its program and libraries deleted under it, and `kdos restarts` would name it on every
boot.

## The live medium and persistence

The live medium runs the whole system from a read-only image, and still lets you change files
while it runs. This section explains how, and how a *persistence store* keeps those changes across
a power-off. Read it when a live session does not keep its changes, or when a store is not picked
up.

On the live medium the init mounts `system.sfs` read-only through a loop device and puts an
overlay on top of it as the new root. Two terms:

- A **loop device** lets a file, or a region of a disk, be mounted as if it were a disk.
- An **[overlay](../06-reference/glossary.md#overlay)** stacks a writable *upper layer* over a
  read-only lower one. Reads come from whichever layer has the file, and every change is written
  to the upper layer.

The overlay's writable upper layer decides whether the session survives a power-off:

- **With a store.** A filesystem labelled `KDOS_PERSIST` is used as the upper layer when one is
  present, in `upper/` and `work/` directories on it.
  [`kdos persist`](../04-programs/kdos-command.md#kdos-persist) creates such a store, as an ext4
  partition in the free space after the image or on another disk.
- **With no store**, the upper layer is a tmpfs (a filesystem held in memory) and the session is
  gone at reboot.
- **With `nopersist`** on the command line (the menu's `KDOS Live (clean session)` entry), the
  store is ignored. That entry exists so a store holding a change that stops the desktop coming up
  can be bypassed without taking the stick to another machine. From that session,
  [`kdos persist reset`](../04-programs/kdos-command.md#kdos-persist) deletes what the store holds.

### What system.sfs holds

`system.sfs` is the whole root filesystem, compressed by `mksquashfs` in the image phase
(`110_iso.sh`) with zstd at level 19 unless `KDOS_ISO_COMP` names another codec. The
pseudo-filesystem mount points are recreated empty.

The contents of `/var/cache` and `/var/log` are left out. Both are recreated holding only the
directories installed packages claim under them, empty and with the build tree's mode and owner.
Those directories are kept for three reasons:

- A daemon makes its own directory there with a single `mkdir` that needs the parent.
- Some (Samba's, libvirt's) never make theirs at all.
- A claimed directory that is absent fails
  [`kpkg check --all`](packaging.md#checking-an-installed-root).

### How the store is looked up

The label is looked up right after the medium is found, and again every tenth of a second while
USB storage is still arriving. "Still arriving" means one of two things: a hub port holds a device
that is not yet configured, or a mass-storage interface has no disk beneath it yet (usb-storage
waits a second before it scans a new stick).

The rest of the wait works like this:

- While a hub other than a root hub is present, the lookup also waits until the set of USB devices
  has not changed for one second, because a hub's empty ports show nothing during the moment
  before a connection is reported.
- The wait ends at the first answer and is bounded at 10 seconds, the bound the medium and the
  root get, so a store on a second USB stick is used.
- A boot with nothing pending and no such hub does not wait. Behind an idle hub, a boot with no
  store waits that one second.
- A USB disk that has appeared since the previous lookup gets one more lookup at once. The kernel
  creates the disk before it has read its partition table, and the first lookup can miss the
  partition that holds the store.

### How the store is mounted

A store on the boot disk is mounted through a loop device. The reason is how the medium is
mounted. It is mounted as the whole disk, because ISO 9660 starts at its first sector and no
partition carries it. A mounted disk is held exclusively: the kernel refuses to open any partition
on it for a mount, which reports `Can't open blockdev`.

When the store's partition is on the disk the medium was found on, the init sets up a loop over
that disk at the partition's offset and length (`losetup -o … --sizelimit …`) and mounts the loop
at `/mnt/persist`. The loop uses direct I/O, so the store's writes are not cached twice and the
shutdown's sync reaches the stick. A store on any other disk is mounted directly. The loop is
detached again if the mount or the overlay fails.

The store must support extended attributes, hard links and file types in directory entries, so a
store on ntfs, iso9660 or squashfs is refused by name. The same list names vfat and exfat, though
their labels hold at most 11 characters and neither can carry the 12-character `KDOS_PERSIST`, so
the lookup never finds one.

Any failure with the store (wrong type, will not mount, overlay refused) falls back to the tmpfs
upper layer, and the session comes up as it would with no store at all.

### What crosses into the new root

Before `switch_root`, `/mnt/iso` and `/mnt/persist` are moved into the new root. Left behind, they
would be unreachable by name, and three things need them:

- `kdos rebuild` looks in `/mnt/iso/sources`.
- `kdos persist` reports how full the store is.
- The shutdown makes the store read-only through its mount point (see [Shutdown](#shutdown)),
  which it could not reach in the initramfs's namespace.

The squashfs at `/mnt/system` and the tmpfs at `/mnt/overlay` are detached instead, and their
mount points removed. The overlay holds its own private copies of its layers. `switch_root`, which
never crosses into another filesystem, can then delete the whole of the initramfs, `/mnt`
included.

### Hiding the medium from the desktop

Neither the medium nor the overlay root is shown to the desktop as a device.

**The medium.** It is in use for the whole session, so an Eject could only fail.
`/etc/udev/rules.d/70-kdos-live-medium.rules` sets `UDISKS_IGNORE` on:

- every block device whose node has the device number of the mount at `/mnt/iso` (`mountpoint -x`
  against `findmnt -S MAJ:MIN`);
- every partition of the disk mounted there (the EFI partition, a store on the stick).

That takes them out of Dolphin's Places, the file dialogs and the Device Notifier.

The number, not the path, is what names a Ventoy medium. It is mounted as `/dev/mapper/ventoy`,
and the stick partition whose node Ventoy points at the same mapping would otherwise be listed as
a second `KDOS_0_3` volume. The rule matches the mount, not the medium's label, so a KDOS stick
plugged into an installed machine is listed like any other.

**The overlay root.** Solid, the KDE library that lists devices for the desktop, lists an overlay
mounted on `/` as a nameless device unless the mount carries `x-gvfs-hide`, which it reads through
libmount. `/etc/init.d/04_live-root.sh` records that option for `/` in `/run/mount/utab` when the
root is an overlay. The record is in `/run` rather than `/etc/fstab` because the installer copies
the live root and its `fstab` to the disk and leaves `/run` out.

## Checking the root

A filesystem check looks for damage in a filesystem's own bookkeeping, such as what an unclean
power-off leaves, and repairs what it can. This section says which filesystems KDOS checks during
a boot, and when. Read it when the splash shows a filesystem error.

An ext2, ext3 or ext4 root is checked with `e2fsck -p` before it is mounted, which is the only
point at which nothing is using it. The exit status of `e2fsck` decides what happens next:

- **Exit status 1 and 2** mean it repaired something. Since the root is not mounted, there is
  nothing to reboot for.
- **Exit status 4 and above** means errors were left behind. The splash shows
  `ROOT FILESYSTEM HAS ERRORS - RUN e2fsck` and the boot goes on.

The boot goes on rather than stopping in a shell. A shell at this point would open on
`/dev/console`, which the splash is still drawing over, while a machine that boots shows the
warning and leaves `e2fsck` to be run from a working system.

btrfs, xfs and f2fs are not checked here. Each checks itself at mount time, which is why the
installer gives them pass number 0 in `fstab`. (`/etc/fstab` is the table of filesystems to mount,
and the pass number in each line says whether, and in what order, the filesystem is checked at
boot.)

Every other filesystem with a pass number is checked before it is mounted:

- `rcS` runs `fsck -A -R -T -a` before `mount -a`, which checks every one whose device exists
  before udev has run in the real root. In practice that is the ESP, which is FAT with no journal,
  holds the A/B boot state, and has pass number 2 in the `fstab` the installer writes. Errors it
  could not correct are reported on the splash.
- A filesystem on a logical volume the initramfs did not activate (any volume on a live boot, or on
  a disk that appeared after the initramfs ran) has no device until `03_lvm` activates its volume
  group, so `rcS` cannot check it. `03_lvm` runs `fsck -A -R -M -T -a` once the group is active,
  which checks only what is not yet mounted, then mounts it, and reports errors left uncorrected in
  its own log.

Both passes write to `/run/kdos-fsck.log`.

## Tools that must be util-linux's

This section is reference for contributors who change what the initramfs carries. Several
projects ship a program under the same name, and the copies do not all behave alike. util-linux is
the standard collection of Linux system tools, and the initramfs depends on its versions of a few
of them.

The initramfs runs seven programs whose stand-ins from other userlands lack what its `init` relies
on: `switch_root`, `mount`, `umount`, `losetup`, `dmesg`, `setsid` and `blkid`. `090_initramfs.sh`,
the build step that assembles the initramfs, copies each only after its `--version` names
util-linux, and stops the build otherwise. The coreutils, `grep` and `sed` it carries are held to
the same kind of check: each must answer `--version` as a GNU package. A stand-in passes every
build step and fails only at boot, so the check is what makes the failure loud.

The installed root has one implementation behind each of these names. `/usr/sbin` holds
util-linux's `blkid`, `switch_root` and `losetup`. A second copy under `/usr/bin`, which a login
shell's `$PATH` searches first, would shadow it everywhere but the initramfs, which copies by full
path.

### `blkid`

`blkid` reads what a block device holds: its filesystem type, label and UUID. Every UUID lookup
the initramfs makes is `blkid -U <uuid>`:

- the root filesystem;
- the ESP that holds the A/B state;
- the LUKS container an encrypted root lives inside.

None of the three has a fallback. The init also asks `blkid` for the persistence store by label
(`-L KDOS_PERSIST`), for LVM physical volumes (`-t TYPE=LVM2_member -o device`) and for filesystem
types (`-o value -s TYPE`).

A prober that cannot resolve `-U`, or does not know `crypto_LUKS`, answers nothing to every one of
those lookups. Three things then go wrong:

- An installed machine prints *"Root device with UUID=… not found!"* and drops to a shell.
- A/B selection silently never engages.
- An encrypted root never reaches a passphrase prompt.

A live boot without a persistence store is unaffected, because it finds `system.sfs` by mounting
each device in turn, resolves no UUID and makes no LVM call.

### `switch_root`

`switch_root` is the command that makes the mounted root the root of the running system and starts
its init. The initramfs carries util-linux's `/usr/sbin/switch_root`, with its `mount`, `umount`,
`losetup`, `dmesg` and `setsid`. `090_initramfs.sh` copies each only after its `--version` names
util-linux, and refuses an initramfs whose programs name a library it does not carry.

What matters is one step that a simpler `switch_root` leaves out. util-linux's `switch_root`
moves the new root onto `/` before it calls `chroot()`, the system call that changes which
directory a process sees as `/`. A `switch_root` that only empties the initramfs and calls
`chroot()` never performs that move-mount, which is what makes the new root the *mount
namespace's* root. (A mount namespace is the set of mounted filesystems a group of processes
sees.) Without the move:

- The namespace root stays the emptied initramfs, with the real root parked at `/newroot`.
- Anything that **joins** a mount namespace (entering a container, `nsenter -m`) gets that empty
  root as `/`, so every path fails to exist.
- Every process on the machine is left chrooted. The kernel refuses to create a user namespace for
  a chrooted caller, so no [box](../06-reference/glossary.md#box) (the rootless container an
  application runs in) can start.

The machine boots perfectly either way, which is why the check exists.

The tell-tale is that `readlink /proc/<pid>/root` prints `/newroot`. `kdos doctor` checks its own
`/proc/self/root` and warns when it is anything but `/`.

## rcS and the service scripts

Once the real root is in place, something has to start the services that make it a working
system: the network, the system bus, the login screen and the rest. On KDOS that is `init` and the
script it runs first, `rcS`. Read this section to learn what starts at boot and in what order,
how to switch a service off, and what happens at shutdown.

`init` is the first program to run from the real root, and every other program descends from it.
KDOS uses sysvinit's `init`. Its configuration is one file, `/etc/inittab`, which names the
default [runlevel](../06-reference/glossary.md#runlevel), 3, and gives each entry the runlevels it
belongs to and an action:

| Action | When init runs the entry |
|---|---|
| `sysinit` | Once at boot, before anything else |
| `respawn` | Whenever its program exits, while its runlevel is in force |
| `wait` | Once, to completion, on entering its runlevel |
| `ctrlaltdel` | When the kernel reports `Ctrl+Alt+Del` |

Runlevel 3 is the running system, `S` is single-user, `0` powers off and `6` reboots. Every process
field is free of shell metacharacters, so init executes each one directly rather than through
`/bin/sh -c`.

`init` runs `/etc/init.d/rcS` as its `sysinit` entry. In order, `rcS`:

1. **Sets `PATH`** to `/sbin:/usr/sbin:/bin:/usr/bin:/usr/local/sbin:/usr/local/bin`. `PATH` is
   the list of directories searched for a command. sysvinit's `init` hands its children
   `/sbin:/usr/sbin:/bin:/usr/bin` and the kernel's `TERM=linux`, and `kdos` lives under
   `/usr/local/bin`. Without the addition, a service or system timer that runs `kdos` would be
   skipped as missing.
2. **Counts the enabled service scripts** and tells the splash its stage total: one per script,
   plus `MOUNTING FILESYSTEMS` and `STARTING SESSION`.
3. **Sets the splash's accent and checks the memory.**
   - It reads `/etc/kdos/accent`, when it exists, and tells the splash to repaint in that accent.
     The writers end the name with no newline, so the read keeps a value that reaches the end of
     the file without one.
   - Then, on a machine whose `MemTotal` is under 2.75 GiB (a 4 GB machine reports 2.9 to 3.8 GiB,
     by what its firmware and an integrated GPU keep back), it adds a stage named with the size,
     such as `MEMORY 442 MIB, NEEDS 4 GB`, and fails it. It also writes
     `442 MiB of memory: KDOS needs 4 GB, and may stall` to the console. The boot carries on.
   - The size is in the stage's name rather than a detail line, because detail lines are kept
     across stages and would head the `WHY:` panel of a service that fails later. Such a session
     may stall before its first frame, and without this stage nothing on screen would say why.
4. **Checks and mounts the filesystems.**
   - It checks every non-root `fstab` filesystem with a pass number whose device exists yet. One
     on a logical volume the initramfs did not activate is left to `03_lvm`; see [Checking the
     root](#checking-the-root).
   - It mounts everything in `fstab`.
   - It remounts `/` when `fstab` has a line for it (`mount -o remount /`). The initramfs mounts
     the root with no options and `mount -a` skips a filesystem already mounted, so the root's own
     options (`noatime`, a btrfs `compress=`) take effect only through this remount. The live
     medium's overlay, which has no line, is left alone.
   - It then mounts `efivarfs` on a UEFI boot, creates `/run/lock` with mode `1777`, brings the
     loopback interface up, runs `chmod 1777 /tmp`, creates the X11 and ICE socket directories
     (see [Mount points that must be right](#mount-points-that-must-be-right)), runs
     `swapon -a`, and links `/etc/localtime` to UTC when nothing is there. The `tzdata` package
     does not own `/etc/localtime`, so a `tzdata` upgrade leaves a chosen time zone alone, and a
     link that is already there, dangling or not, is left as it is.
5. **Makes the root mount recursively shared** (`mount --make-rshared /`), which rootless
   containers need for mount propagation.
6. **Runs the service scripts.** It runs each executable `/etc/init.d/NN_name.sh` with `start`, in
   numeric order, skipping any with a marker in `/etc/service.disabled/`.
   - Each script's output goes to `/run/kdos-init.<name>.log` and is then printed to the console.
     The splash shows one stage per script and, if one fails, up to six lines of its output.
   - A script that exits 0 after printing a line that starts `[SKIP]`, with no
     `Supervisor started` or `already supervised` line from `ksvc` in its log, started nothing,
     and its stage reads `SKIP` rather than `OK`. A stage that skipped some parts and supervised
     others, or whose service another script had already started, reads `OK`.
   - The output goes to a file rather than through a pipe. Any process a script left running with
     that output open would hold the pipe's write end, and `rcS` would never see the end of it. A
     supervised daemon is not such a process, since `ksvc` points it and its supervisor at a log
     forwarder of their own.
   - A supervised daemon's own output does not stay in that file: `ksvc` sends it to syslog and to
     `/run/kdos-svc.<name>.log`; see
     [The daemons](../04-programs/daemons.md#the-shape-they-share).
7. **Writes the first boot mark**, `/run/kdos/bless/userspace`, which is half of what confirms an
   update on trial (see [Counting and confirming](#counting-and-confirming)). It is the last step
   on purpose: a boot that wedges before it never writes it. On an image without
   `kdos-sysupdated`, or with it disabled, it runs `kdos-bootctl mark-good` here instead.
8. **Hands the screen to the display manager** with `kdos-splash handoff`. The splash draws its
   settled frame once more (`STARTING SESSION` closed, the bar at the point KSplash starts from)
   and leaves it on the framebuffer, with tty1 in graphics mode, its text cleared and its cursor
   hidden. A single-user boot (`single`, `s`, `S`, `1` or `-s` on the command line) gets
   `kdos-splash quit` instead, which leaves the console in text mode for `sulogin`. What happens
   to the held frame is described after this list.

[`ksvc`](../06-reference/glossary.md#ksvc), named in step 6, is the KDOS supervisor: the program
that starts a daemon, watches it and restarts it when it exits.

### Handing the screen to the login

The rest of this part, up to the list of service scripts, is about the moment the splash gives
the screen away. It is detail for a reader chasing a black screen or a flicker at that moment.

The hand-over is synchronous, and the login screen depends on that. Init reaches the inittab line
that starts SDDM only after `rcS` returns, and the login screen's compositor (the program that
draws the screen, here a copy of KWin) takes the display from a splash that has already drawn its
last frame. A splash that let go asynchronously would race that mode set (the step in which a
program sets the display's resolution and takes over what it shows), and losing the race gives a
black screen with a running greeter behind it.

**The held frame.** A virtual terminal in graphics mode draws nothing, so neither init's runlevel
message nor a kernel message appears over the frame the splash leaves. It stays on screen while
SDDM and its compositor start, until the compositor's first mode set replaces it.

**The black screen before KSplash.** KSplash is Plasma's own splash, shown while the desktop
loads. Between that mode set and KSplash's first frame the screen is black with the pointer.
Measured in a virtual machine with plain virtio-vga on an unloaded host, that is:

- about 1.3 to 1.5 seconds on a live boot, counted from `kwin_wayland`'s first mode set;
- 2.9 to 3.6 seconds on the first login at the greeter after a boot, and 1.6 to 2.7 seconds on a
  later one, counted from the start of the greeter's fade, so these include the fade and the
  greeter compositor's exit.

`plasma_session` waits only for the wrapper's name, `org.kde.KWinWrapper`, which takes
milliseconds, and then starts `ksplashqml` alongside KWin. The gap is therefore `ksplashqml`'s
start to its first buffer (about half a second with its files cached), less KWin's start to its
mode set. Where the time goes:

- Most of it is Qt, Qt Quick, Kirigami and Mesa read from a cold disk cache, which is why the
  first login after a boot is the longest, though cold reads explain only part of its excess.
- The splash theme, the one KDOS file involved, accounts for about 0.1 seconds.
- KWin has no setting for the rest, since its clear colour, the framebuffer it takes over and its
  pointer are fixed in its code.

See
[the known gap](../06-reference/known-gaps.md#the-screen-is-black-with-the-pointer-before-ksplash).

KSplash adds no fade. Its first frame carries the boot splash's mark at the same pixels and at
full opacity, and its rule and bar too while the release shares the name's line (a release on a
line of its own leaves with the line, and the rule and the bar move up two lines). It differs from
the boot splash's settled frame in four ways:

- the stage rows are gone;
- the release is gone from the name line;
- KDE's credit is added;
- the wordmark's lower half is drawn from the colour scheme's roles.

**How the splash lets go.** The splash has to tell when the compositor's first picture is on the
display, so that it can clear its own frame without anyone seeing. After the hand-off it draws
nothing but a pan of the framebuffer every 100 ms, and watches for the compositor:

1. A pan refused with `EBUSY` means a DRM master holds the device. (DRM is the kernel's graphics
   interface, and its master is the one program allowed to set what the display shows.) After the
   hand-off only a compositor can be one. `EBUSY` alone does not mean the compositor has drawn:
   until its first mode set the framebuffer is still what the display scans out, and a blank
   written then would show.
2. The splash then opens the DRM card and records the framebuffer each lit CRTC (display
   controller) scans out, which is still the fbdev one. The open cannot make the splash master,
   since one exists, and it drops master anyway.
3. When a CRTC scans out a different framebuffer, the compositor's first frame is on the display.
   The splash blanks the framebuffer, unseen, and exits, so a compositor that lets go later, at a
   login or a logout, uncovers black and not the boot. The blank must come now, because the kernel
   shows fbdev's buffer again the instant a compositor drops master, and a blank made after that
   would be seen for a frame. The kernel log names this end `frame`.

On virtio-gpu the greeter's KWin draws its first frame about 0.6 to 0.7 seconds after it becomes
master (a live session's about 1.0 to 1.1 seconds), and the greeter's picture appears 2.6 to 3.4
seconds after that, so the frame is blanked well before anyone can type a login.

The other ways the hold ends:

- **No card, or no lit CRTC to read** (`margin`). The blank waits 5 seconds past the first
  `EBUSY`, which ends 1.6 to 2.4 seconds after the greeter appears on virtio-gpu. A login typed
  inside that window puts tty1 back into text mode; the splash blanks on that exit (`text`), and
  the boot frame shows for one frame before black. A compositor slower than 5 seconds to its first
  frame shows black for the rest of its start instead of the held frame.
- **tty1 back in text mode** (`text`). With no `EBUSY` seen, that is `kdos-getty`'s prompt, and
  the splash exits leaving the framebuffer to the console untouched. After an `EBUSY` it is a
  compositor letting go, and the framebuffer is blanked first.
- **The framebuffer device has gone** (`fb-gone`). A native GPU driver replaced the firmware
  framebuffer the splash drew on, and that driver's own mode set has already replaced the frame.
  The splash exits at once, touching nothing.
- **A minute after the hand-off** (`timeout`), the splash blanks and exits whatever it has seen.
- **`SIGTERM` or `SIGINT`** (`signal`). The splash blanks and exits, as at the minute.

tty1's `VT_PROCESS` mode, which elogind sets when the compositor takes control, ends nothing. The
greeter's session start hangs tty1 up, so the splash reopens it through the descriptor on `/dev` it
opened in the initramfs, and records when it saw that mode.

To see which of these ended the hold on your machine, run `dmesg | grep kdos-splash`, which
searches the kernel log for the splash's line. It gives one line naming what ended the hold
(`frame`, `margin`, `timeout`, `signal`, `fb-gone` or `text`), after how long, and when
`VT_PROCESS` and the first `EBUSY` were seen, counted from the hand-off. The timings above are
measured on virtio-gpu only; which of these ends the hold on other hardware has not been measured.

### The service scripts

A service script is a shell script in `/etc/init.d/` that starts a service, or does one piece of
boot setup, when `rcS` calls it with `start`. Called with `stop`, it stops the service.
The number at the front of its name sets its place in the boot order.

The base filesystem ships these service scripts in `/etc/init.d/`:

```
01_udev  02_modules  03_lvm  04_live-root  05_hostname  06_utmps
10_sysctl  12_zram  15_cgroups  18_timers  20_dmesg  22_syslog
25_nftables  30_network  35_chrony  40_dbus  40_elogind
41_encrypted-dns  41_polkitd  42_modemmanager  42_networkmanager
43_settingsd  44_accounts  45_avahi  45_mdns  46_hostapd
46_sysupdated  47_pcscd  48_iio-sensor-proxy  50_alsa  51_mdmonitor
52_smartd  53_xfs_healer  54_thermald  55_powerd  55_tlp  56_energyd
56_tlppd  57_oomd  58_spice-vdagentd  58_vboxservice  58_vmtoolsd
59_packd  60_bluetooth  62_plasma-setup  63_live-installer
64_live-screenreader  65_turnstiled  70_sshd  80_cups  81_cups-browsed
82_ipp-usb  85_crond  86_kiwix-serve  87_kolibri  88_llama-server
```

The ones the desktop stands on, in boot order:

| Script | Starts | Why it sits there |
|---|---|---|
| `15_cgroups` | Nothing: enables the `cpu`, `memory` and `pids` controllers at the root of the cgroup2 tree | Before anything makes a cgroup. elogind gives each login's subtree exactly the controllers the root offers, and without them a box profile's `memory`, `cpus` and `pids` are accepted by podman and enforced by nothing |
| `40_elogind` | `elogind`, as `org.freedesktop.login1` | After the system bus and before polkit, NetworkManager and everything that asks about sessions; it waits until the name is owned, because the port ships no activation file |
| `41_polkitd` | `polkitd` | See [How polkit and ModemManager are started](security-model.md#how-polkit-and-modemmanager-are-started) |
| `43_settingsd` | `kdos-settingsd`: `org.freedesktop.hostname1`, `timedate1` and `locale1`, and `io.kdos.Dns1` | Read by System Settings, the first-boot wizard and the login screen's keyboard layout |
| `44_accounts` | `accounts-daemon`, as `org.freedesktop.Accounts` | After polkit, which it asks before every change, and before the login screen, which shows the accounts it keeps |
| `46_sysupdated` | `kdos-sysupdated`: `org.freedesktop.sysupdate1` and `io.kdos.Slots1` | Discover's system updates, and the [boot confirmation](#counting-and-confirming) |
| `62_plasma-setup` | Nothing, or arms the first-boot wizard | On a machine installed for somebody else (`/etc/plasma-setup-done` absent, not the live medium), makes the `plasma-setup` account and has SDDM log it in to run the wizard |
| `63_live-installer` | Nothing | On the live medium only: puts the installer's menu entry and its polkit rule in place |
| `64_live-screenreader` | Nothing | On the live medium booted from its screen-reader entry (`kdos.screenreader`) only: writes `[ScreenReader] Enabled=true` to the live account's `kaccessrc`, before SDDM logs it in, so Orca starts with the session |
| `65_turnstiled` | `turnstiled` | Every login's runtime directory and every user's services (see [The session](session.md#the-users-services)). The login screen cannot start without it. It sorts late so that a lingering user's services start after the bus, elogind, the network and the pack daemon they use, and `rcK` stops it early for the same reason |

The names such as `org.freedesktop.login1` in the table are D-Bus names. D-Bus is the message bus
programs use to call each other, the *system bus* is the one shared by the whole machine, and a
daemon is reached on it by the name it owns.

`elogind` and `accounts-daemon` are supervised `--restart-with dbus`, because a restarted system
bus leaves each holding a name on a bus that is gone. A restarted elogind reads every session back
from `/run/systemd`, but not a compositor's hold on its display and input devices, so a desktop that
ran across an elogind restart goes black: its programs keep running, but nothing reaches the
screen again, and the session has to be ended. The daemon `40_elogind` supervises is
`/usr/local/lib/kdos/elogind-run`, which execs elogind. When elogind starts under a running SDDM
and no session is open through SDDM (only the greeter's), it ends SDDM once the new elogind owns
its name, and init's respawn of `kdos-dm` brings up a greeter that can log in: the old one, on a
bus connection that is gone, takes a password and opens nothing. A session SDDM opened for a user
(PAM service `sddm` or `sddm-autologin`) keeps SDDM running, because ending SDDM would end the
session; a tty2 login does not. `40_elogind` exports
`SYSTEMD_REBOOT_TO_BOOT_LOADER_ENTRY=1` for elogind; see [`kdos-bootctl`](#kdos-bootctl).

Ports install more beside them, each from its `build.sh`. (A
[port](../06-reference/glossary.md#port) is one piece of software as this repository describes it,
and its `build.sh` is the script that builds it.)

| Script | Installed by |
|---|---|
| `16_mqueue` | `kdos-appbox`; it starts nothing and mounts the POSIX message queue filesystem at `/dev/mqueue` (see [Mount points that must be right](#mount-points-that-must-be-right)) |
| `16_run-media` | `kdos-appbox`; it starts nothing and makes `/run/media` (see [Mount points that must be right](#mount-points-that-must-be-right)) |
| `31_babeld` | `babeld` |
| `43_boltd` | `bolt` |
| `44_switcheroo-control` | `switcheroo-control` |
| `51_lsmd` | `libstoragemgmt` |
| `56_nut` | `nut` |
| `61_spacenavd` | `spacenavd` |
| `62_virtlogd` | `libvirt` |
| `63_gssd` | `nfs-utils` |
| `63_libvirtd` | `libvirt` |
| `64_lircd` | `lirc` |
| `65_brltty` | `brltty` |
| `69_tor` | `tor` |
| `71_snmpd` | `net-snmp` |
| `72_nfsd` | `nfs-utils` |
| `73_mosquitto` | `mosquitto` |
| `74_prosody` | `prosody` |
| `75_mumble-server` | `mumble` |
| `76_postgresql` | `postgresql` |
| `77_radicale` | `radicale` |
| `78_maddy` | `maddy` |
| `79_ngircd` | `ngircd` |
| `83_samba` | `samba` |
| `84_minidlna` | `minidlna` |
| `85_gnuhealth` | `gnuhealth` |
| `89_step-ca` | `step-ca` |

A package installed later can add its own, so `ls /etc/init.d` on the running machine is the
complete list.

#### Scripts that skip

A script that finds nothing to start prints a `[SKIP]` line and exits without failing. Among the
shipped scripts:

- **The program is not on the base image.** Several of the base filesystem's scripts serve a
  program the base image does not carry: `46_hostapd` (`hostapd`), `54_thermald` (`thermald`),
  `86_kiwix-serve` (`kiwix-tools`), `87_kolibri` (`kolibri`) and `88_llama-server` (`llama.cpp`).
  Each is listed as enabled and skips with `[SKIP] <name>: <program> not found` until
  `sudo kdos update install <port>` brings the program. `54_thermald` also skips on a processor
  that is not Intel's, and `46_hostapd` until its configuration exists.
- **Braille.** `65_brltty` is on the image with `brltty`, and skips with `[SKIP] brltty: no
  /etc/brltty.conf` until that file names a braille display.
- **Printing helpers.** `81_cups-browsed` and `82_ipp-usb` follow `80_cups`, which starts both
  once `cupsd` is supervised. Both only hand printers to `cupsd`, so each skips with
  `[SKIP] <name>: CUPS is off` whenever `cupsd` is not running (`ksvc
  check cupsd`). CUPS is on by default, on the live medium and on an installed machine.

#### Disabling a service

A service is disabled by a marker file named after the script without its number and extension,
rather than by editing anything. This command disables CUPS, the printing service, by creating an
empty marker file. It needs `sudo` because only root may write under `/etc`:

```sh
sudo touch /etc/service.disabled/cups
```

The conventions for the scripts themselves, and the reason `ksvc` exists rather than a shell
supervisor, are in [Administration](../02-user-guide/administration.md#services) and
[The daemons](../04-programs/daemons.md).

### The local servers

Three shipped scripts serve offline data to this machine alone. Each binds `127.0.0.1`, the
address a machine uses to talk to itself, so the firewall never sees it.

None of the three programs is on the base image. Each script is skipped with a `[SKIP]` line, not
failed, until two things are true:

1. Its port is installed (`kiwix-tools`, `kolibri`, `llama.cpp`, each with
   `sudo kdos update install <port>`).
2. There is data for it to serve. A data pack or a mounted library medium supplies it.

The next boot, or `sudo /etc/init.d/<script> start`, then starts the server.

| Script | Serves | Address | Starts when | Runs as |
|---|---|---|---|---|
| `86_kiwix-serve` | The ZIM archives listed in `/var/lib/kiwix/library.xml`, which `kiwix-manage` writes. `--monitorLibrary` picks up an archive added later | `http://127.0.0.1:8080` | The library file lists at least one archive | `nobody` |
| `87_kolibri` | Kolibri, with `KOLIBRI_HOME=/var/lib/kolibri` | `http://127.0.0.1:8081` | A channel database is in `/var/lib/kolibri/content/databases`, and the `kolibri` account exists (the `kolibri` package's `postinstall.sh` makes it) | `kolibri` |
| `88_llama-server` | Every `.gguf` model under `/usr/share/llama.cpp/models`, through llama-server's router: a model is loaded on the first request that names it, one at a time | `http://127.0.0.1:8082`, an OpenAI-compatible API | At least one `.gguf` file is there | `nobody`, in `render` so the Vulkan backend can reach a GPU |

`8080` is also the port the `kiwix` [firewall](../04-programs/daemons.md#firewall) name opens and
the port the shipped Caddyfile proxies. To serve the library to the network, use Caddy's route and
leave this script as it is.

Each is disabled like any other service, with a marker named `kiwix-serve`, `kolibri` or
`llama-server`.

### Login records

Login records are the system's notes of who is logged in, who logged in before, and when the
machine booted. Commands such as `who` and `last` read them. This section explains where KDOS
keeps them, and is mostly for a contributor porting a program that reads or writes them.

[musl](../06-reference/glossary.md#musl) is the C library KDOS is built on. Its `utmp` and `utmpx`
functions, the standard calls for these records, are stubs: they store nothing and find no one.
The login records that `who`, `w`, `uptime`, `users`, `pinky` and `last` read are kept instead by
[utmps](https://skarnet.org/software/utmps/). Every reader and writer on the image links its
library: `sysvinit`, `util-linux` (`agetty`, `last`, `utmpdump`), `util-linux-login` (`login`),
`sddm` (`sddm-helper`, which records each graphical login), `coreutils` and `procps-ng`.

The library sends each call over a socket to one of two daemons, which `06_utmps` starts and
`ksvc` supervises:

| Service | Socket | File | Records |
|---|---|---|---|
| `utmpd` | `/run/utmps/.utmpd-socket` | `/run/utmps/utmp`, on the `/run` tmpfs | Who is logged in now, the boot time and the current runlevel |
| `wtmpd` | `/run/utmps/.wtmpd-socket` | `/var/log/wtmp` | Every login, logout, boot and shutdown, appended |

#### The two daemons

Each is `utmps-utmpd` or `utmps-wtmpd` behind s6's `s6-ipcserver`, run as the `utmp` account
through `s6-setuidgid`. `utmps-utmpd` opens `utmp` in its working directory, which execline's
`cd` (`/usr/bin/cd`) sets.

Each daemon reads the client's uid and gid from the socket, and uses them to decide who may write:

- `utmpd` changes a record only for root or the `utmp` group.
- `wtmpd` appends one only for root or for the user the record names.

So only root's writers (`init`, `agetty`, `login`, `sddm-helper`) can log someone in.

`06_utmps` creates `/run/utmps`, an empty `/run/utmps/utmp` and `/var/log/wtmp` for `utmp`, and
waits up to two seconds for both sockets. The wait is needed because `init` writes its boot record
the moment `rcS` returns, and a record sent with no socket listening is lost.

The empty `utmp` is needed for a similar reason. `utmpd` creates the file only when its first
request arrives, while `init` checks that the file exists and is writable before each record and
skips the record silently when it is not. Left to `utmpd`, the file would first appear with the
first `agetty`'s login record, after the boot and runlevel records had been skipped.

With either daemon down, `who`, `users` and `pinky` print nothing and that boot's records are
gone. `runlevel` still answers, from `/run/runlevel`.

#### What init records

`init` writes four kinds of record:

- an `INIT_PROCESS` record when it starts an inittab entry, such as a console's `agetty`;
- a `DEAD_PROCESS` record when that entry exits;
- the `BOOT_TIME` record when it leaves the `sysinit` entries, which is after `rcS` has started
  both daemons;
- a `RUN_LVL` record on every runlevel change.

`who -b` reads the boot record and `who -r` the runlevel record (`run-level 3`, with the time
`init` entered it).

`utmpd` keeps one record of each of these two types, replacing it with the next. utmps matches a
record to replace by its type alone only for the time records POSIX lists, and the `utmps` port
patches the runlevel record in among them, as glibc has it. Without that patch:

- each runlevel record would be appended;
- `who -r` would print one line for every runlevel entered since boot;
- `runlevel`, which prints the first runlevel record it finds, would report the runlevel of the
  boot after any `telinit`.

`runlevel` reads the same records and, finding none, answers from `/run/runlevel`, which `init`
also writes.

`init`'s `wtmp` copies, and `halt`'s shutdown record, do not go through `wtmpd`. sysvinit appends
them to `/var/log/wtmp` itself, in utmps' record layout, because the `updwtmp` call it would
otherwise use exists only in glibc. A boot record `init` cannot write because `/var/log/wtmp` is
missing is written before its next `wtmp` record.

#### Building a program that uses login records

A program built against musl's own headers and not utmps' reads a different record layout. Its
`utmpx` structure is not utmps' size, so it misreads `/var/log/wtmp` rather than failing. Every
port that reads or writes a login record is therefore built with
`CPPFLAGS=-I/usr/include/utmps` and `-lutmps -lskarnet`
(see [The base userland](packaging.md#the-base-userland)).

Two ports need more than those flags:

- **`util-linux`: the file's path.** musl's `<paths.h>` still points `_PATH_UTMP` and `_PATH_WTMP`
  into `/dev/null`, so a reader that opens the wtmp file by that name needs utmps' path instead.
  `util-linux` carries `utmps-paths.patch`, without which `last` and `lslogins` read
  `/dev/null/wtmp` and report nothing. util-linux's configure also empties `LIBS`, so its
  `build.sh` passes `-lutmps -lskarnet` to `make`. Given to configure alone, `agetty` would link
  musl's stubs and write no record.
- **`procps-ng`: the link order.** libutmps exports the `utmpx` functions under musl's own names,
  so which one a call reaches is decided by the order libraries are searched at run time, and
  musl's C library comes before any library reached only through another one. `uptime`, `top` and
  `pgrep` call `getutxent` from `libproc2`, never themselves. With the tree's `-Wl,--as-needed`
  the linker therefore drops libutmps from each of them, the call lands in musl's stub, and
  `uptime` counts no users while `w` beside it counts them. `procps-ng` links with
  `-Wl,--no-as-needed`, which keeps libutmps a direct dependency of every program it builds.
  libtool moves any `-Wl` option ahead of the libraries, so the switch cannot be scoped to
  `-lutmps` alone.

### Single-user and emergency mode

Single-user mode is for repairing a machine: it gives you one root shell on the console and no
desktop. Runlevel `S` is single-user. In it, init runs `/sbin/sulogin` (util-linux's) on the
console, which asks for root's password and opens a root shell, and starts no gettys and no
desktop. Leaving that shell continues to runlevel 3, the running system.

There are three ways in:

- **`single` on the kernel command line**, which the installed menu's
  `KDOS <version> (single user)` entry carries. The initramfs hands it on to init. `rcS` runs as on
  every boot, so every enabled service starts, and then `sulogin` runs.
- **`emergency` on the kernel command line**, handed on the same way. `sulogin` runs before `rcS`,
  so only the initramfs's mounts (`/dev`, `/proc`, `/sys` and the root) exist.
  - `rcS` is what stops the splash on every other boot. On an `emergency` boot the initramfs
    therefore stops it itself, before it moves `/dev` (which holds the splash's command FIFO) into
    the new root, leaving the screen in text mode.
  - `sulogin` prompts on every console the kernel lists: the screen and, on the live entries, the
    serial line too.
  - Once its shell is left, `rcS` runs and the boot continues as usual.
- **`telinit S` from a running system**, which ends the consoles, SDDM and every session first.

`telinit u` is a different request. It makes init re-execute itself, which is what an upgraded
`init` binary needs.

#### Finding the KDOS commands in each shell

The two shells differ in where they look for commands:

- The single-user entry runs `sulogin -p`, so its shell is a login shell that reads `/etc/profile`,
  whose `PATH` reaches `/usr/local/bin`, where `kdos` and the other KDOS commands live.
- The `emergency` shell is the one init starts itself, which takes no options. It keeps init's own
  `PATH` (`/sbin:/usr/sbin:/bin:/usr/bin`). A KDOS command there is named in full, such as
  `/usr/local/bin/kdos`, or the shell is made a login one with `exec bash -l`.

#### When root's password is locked

`sulogin` gives no shell when root's password is locked, which is what the installer does to root
unless it was asked to set a root password. It prints *"Cannot open access to console, the root
account is locked"*, waits for Enter and exits, and init carries on to runlevel 3.

Single-user mode on such a machine needs a root password set first. `sudo passwd root` sets one;
it needs `sudo` because it changes another account's password. The `kdos` account's password does
not open single-user mode.

### Shutdown

At a shutdown the services stop, the filesystems are made safe, and the machine powers off or
restarts. This section follows that path. Read it when a shutdown hangs, or when
you add a service that has to stop cleanly.

Every way of asking ends at init:

- `poweroff`, `reboot`, `shutdown`, `telinit 0` or `telinit 6` asks init for runlevel 0 or 6.
- `Ctrl+Alt+Del` at a text console runs `shutdown -r now`.
- Plasma's Shut Down and Restart, and the login screen's, ask elogind, which runs `/sbin/poweroff`
  or `/sbin/reboot`. Outside runlevels 0 and 6 those hand the request to `shutdown`, so a shutdown
  from the desktop takes the same path. elogind's own broadcast before it does so is off:
  `40_elogind` sets login1's `EnableWallMessages` to false once elogind holds its bus name, the
  only place that setting lives.

Each of them reaches init as a request written to `/run/initctl`, the FIFO (a named pipe) init
creates itself, again on the tmpfs `rcS` mounts over `/run`.

Init then sends `TERM`, and `KILL` three seconds later, to every `/etc/inittab` entry the new
runlevel does not list. `TERM` is the signal that asks a program to exit, and `KILL` ends it
without asking. Those entries are every console and, with tty1, SDDM and every session under it.
Then init runs the runlevel's `wait` entries in file order, each to completion:

| Entry | Does |
|---|---|
| `printf … > /dev/tty0` | Clears the console on screen and hides its cursor, so the screen the desktop gives back shows no text: `shutdown` always broadcasts that the system is going down, to every terminal with a login, and has no switch to stop it |
| `/etc/init.d/rcK` | Takes the scripts `rcS` would run (executable, no marker under `/etc/service.disabled`) and runs each with `stop` in reverse order, then `sync` |
| `/etc/init.d/killprocs` | `TERM` to every process left, up to three seconds for them to exit, then `KILL` and `sync` |
| `swapoff -a` | |
| `mount -o remount,ro /mnt/persist` | Only when a persistence store is mounted there: makes the store read-only (below) |
| `umount -a -r` | Unmounts every filesystem, or remounts it read-only when it is busy |
| `/etc/init.d/killpower` | Tells a UPS to cut the power, when NUT asked for that (below) |
| `halt -d -f -p` or `reboot -d -f` | Powers off or reboots through `reboot(2)` directly, writing no `wtmp` record because `/var/log` is read-only by then |

The order of those entries is deliberate, and the paragraphs below give the reasons for it.

**Why `rcK` comes first.** Init never runs a service script's `stop` itself, and signals only its
own entries. `rcK` therefore comes first, while every filesystem is still writable: `50_alsa`
storing the mixer levels is the plainest case. A stop that fails, such as a service that was
skipped at boot answering "not running", does not end the walk.

**Why `killprocs` follows.** `killprocs` ends everything else (a daemon a script started, a
program a user left running), because a process holding a file open for writing keeps
`umount -a -r` from making its filesystem read-only. It uses `killall5`, which spares init, kernel
threads and its own session.

**Why the persistence store has its own entry.** The live medium's store is the upper layer of the
overlay that is the root, and the overlay holds the store's filesystem itself, not through its
mount point. Two things follow:

- `umount -a -r` detaches `/mnt/persist` without making that filesystem read-only.
- The overlay root refuses a read-only remount.

Left like that, the store would still be writable at `reboot(2)` and its journal would be replayed
on the next boot. The entry remounts it read-only by name while it still has one, after
`killprocs` has ended every writer. From then on writes to `/` fail, which nothing needs any more.
With no store mounted at `/mnt/persist` it does nothing.

**What `killpower` is for.** The last entry is `/etc/init.d/killpower`. It matters on a machine
with a UPS (a battery that keeps a machine running through a power cut) managed by NUT, the
Network UPS Tools.

When NUT's `upsmon` shut the machine down on a low battery it leaves its flag file,
`/etc/killpower`. `upsmon -K` reports it, and the script then runs `upsdrvctl shutdown`, which
tells the UPS to cut the power once its off-delay runs out. Without it a UPS keeps the halted
machine powered on the last of the battery, and if mains returns first the machine never sees the
power drop and stays off.

It runs after `umount -a -r` because the UPS cuts the power seconds later whatever state the disks
are in. With no NUT installed, or no flag, it does nothing. NUT's own `SHUTDOWNCMD`,
`/sbin/shutdown -h +0`, is what starts that power-off.

#### What rcK leaves out, and how long a stop takes

`25_nftables` is the one script `rcK` leaves out. Its stop deletes the firewall's `inet filter`
table, and it would run after the network scripts while the interfaces are still configured,
leaving the machine on the network with nothing filtering until power-off. The ruleset goes when
the kernel does.

Stopping a supervised service costs `ksvc` as long as its daemon takes to exit. The stop has three
parts:

1. `SIGTERM` to the process group.
2. A wait for the group to empty, polled every 50 ms.
3. `SIGKILL` to what is left when the stop grace runs out.

The grace is five seconds unless the script passed `supervise --stop-grace`. PostgreSQL's is 30
and Samba's 15, so a server writing its data out is not killed partway through. Most daemons exit
within a tick, so `rcK`'s walk costs a fraction of a second per service.

`65_turnstiled` is stopped early in the walk, with a grace of sixty seconds. turnstiled's own
`TERM` stops every user's services through the backend, boxes first, while the system bus and
elogind they talk to are still up. A lingering user's are stopped the same way, logged in or not
(`linger-stop-on-term.patch`), and turnstiled exits once the last backend `stop` returns, so the
sixty seconds is a bound that only a user service refusing to end reaches.

No signal can stand in for `telinit`. sysvinit ignores `SIGTERM`, and `SIGUSR2` closes
`/run/initctl` for the rest of the boot, after which no `telinit`, `shutdown` or `reboot` reaches
init.

#### When the system bus restarts

A restarted system bus takes every client's connection with it. `40_dbus` supervises
`dbus-daemon`, so the bus is back five seconds after it dies. Its clients come back in one of two
ways:

- polkitd, ModemManager, avahi and bluetoothd exit with their connection and are restarted onto
  the new bus by their own supervisors.
- NetworkManager, elogind and `accounts-daemon` do not exit, so each is supervised with
  `--restart-with dbus`: its supervisor restarts it once the new bus is up (see
  [ksvc and service](../04-programs/kdos-command.md#ksvc-and-service)). NetworkManager brings
  `wpa_supplicant`, which left with the old bus, back by activation.
- SDDM is not supervised by `ksvc` and does not reconnect. At the login screen, elogind's restart
  ends it through `/usr/local/lib/kdos/elogind-run` and init starts a new one, with a working
  greeter. Under a desktop session SDDM is left running so the session's programs are not killed,
but the session's screen stays black and the session has to be ended.

### One DHCP client on the link

DHCP is the protocol a machine uses to ask the network for an address, and a DHCP client is the
program that asks. This section explains which program does that on KDOS, and what happens when
you disable NetworkManager.

Two scripts can bring an interface up, and only one of them may:

- `30_network` starts `dhcpcd`.
- `42_networkmanager` starts NetworkManager, whose DHCP client is internal.

NetworkManager never defers to a running `dhcpcd`, so a machine that started both would lease
every interface twice: two default routes installed and withdrawn on each renewal, and two writers
of `/etc/resolv.conf`.

`30_network` therefore stands down
(`[SKIP] dhcpcd: NetworkManager owns the interfaces`) when `/usr/sbin/NetworkManager` is executable
and `/etc/service.disabled/networkmanager` is absent. The marker is half of the test on purpose.
Disabling the service leaves the binary on disk, and a check on the binary alone would leave such
a machine with no DHCP client at all.

Disabling NetworkManager hands DHCP back to `dhcpcd`. That makes `dhcpcd` the fallback for a
machine that runs no connection manager, such as a server install or a recovery boot.

**The loopback interface.** Neither script owns the loopback interface, `lo`, through which a
machine talks to itself. NetworkManager brings `lo` up only when it runs, and `dhcpcd` never
touches it, so `rcS` brings it up before any service starts. Otherwise a machine on the fallback
would have no `127.0.0.1` or `::1`, and CUPS, chrony's command socket and everything else that
talks to localhost would fail.

**How `dhcpcd` runs.** `dhcpcd` is supervised with `-B`, which keeps it in the foreground so `ksvc`
watches the daemon itself rather than a parent that has already exited. Its lease database is
`/var/lib/dhcpcd`, which is also the home directory of the `dhcpcd` account (uid and gid 999) that
its privilege-separated children run as. The account ships in `/etc/passwd` and its group in
`/etc/group`.

**The firewall comes first.** `25_nftables` runs before both scripts, because a firewall loaded
after an address is configured leaves a window in which the machine is on the network with no
policy.

## Mount points that must be right

A mount point is a directory where a filesystem is attached, and `/etc/fstab` is the file that
lists the filesystems to attach at boot. Several programs fail in confusing ways when one of these
mount points, or one of the few directories and links described with them, is missing or has the
wrong permissions. This section goes through them one by one and says what depends on each, so
you can recognise the failure when you see it.

`/etc/fstab` ships with these entries (the shipped file also carries comments):

```
proc      /proc          proc     defaults                  0 0
sysfs     /sys           sysfs    defaults                  0 0
devtmpfs  /dev           devtmpfs defaults                  0 0
tmpfs     /tmp           tmpfs    mode=1777,nosuid,nodev    0 0
tmpfs     /run           tmpfs    mode=0755,nosuid,nodev    0 0
cgroup2   /sys/fs/cgroup cgroup2  nsdelegate                0 0
tracefs   /sys/kernel/tracing tracefs nosuid,nodev,noexec   0 0
debugfs   /sys/kernel/debug   debugfs nosuid,nodev,noexec   0 0
securityfs /sys/kernel/security securityfs nosuid,nodev,noexec 0 0
bpf       /sys/fs/bpf    bpf      nosuid,nodev,noexec,mode=0700 0 0
```

Two words recur below. A tmpfs is a filesystem kept in memory, so it starts empty on every boot.
A mode such as `1777` or `0755` is a directory's permissions: with `1777` every user may create
files there, and with `0755` only the owner may.

**The last four entries.** The kernel mounts none of the last four. Each one has programs that
need it:

- Without tracefs, every tracepoint probe (`bpftrace`, `perf trace`, `trace-cmd`) finds an empty
  `/sys/kernel/tracing`.
- Without debugfs, the kernel's debug files (`/sys/kernel/debug/dri/`, `wakeup_sources`, what
  `powertop` reads) are absent.
- Without securityfs, the active security modules (`/sys/kernel/security/lsm`) and the lockdown
  state (`/sys/kernel/security/lockdown`) cannot be read.
- Without bpffs, no pinned BPF object outlives the process that made it.

**`efivarfs`.** This filesystem shows the firmware's UEFI variables as files. `rcS` mounts it and
`fstab` does not, because it exists only on a UEFI boot and a BIOS boot would fail the line.
Without it, `/sys/firmware/efi/efivars` is an empty directory, and then:

- `efibootmgr` reports no EFI variables;
- the installer cannot write its NVRAM boot entry or read the Secure Boot state;
- fwupd sees no UEFI devices;
- `kdos-bootctl` can neither arm a `BootNext` trial (it falls back to the menu-led one) nor clear
  one in `mark-good`.

**`/run/lock`.** `/run` is a fresh tmpfs, so `/run/lock` (and `/var/lock`, a link to it) exists
only because `rcS` creates it, with mode `1777`. minicom and picocom take their serial-port lock
files there as the user. Without the directory they lock nothing, and two programs can share one
serial port. With a `0755` directory, picocom refuses to start with "cannot lock".

**`/tmp`.** `/tmp` must carry `mode=1777`, and the `chmod` in `rcS` is not redundant. Mounting a
tmpfs with default options gives a `0755` root-owned filesystem that *hides* the `1777` `/tmp` in
the image, so no ordinary user can write to `/tmp` at all. Every graphical application depends on
it (lock files, scratch space, font caches), and the failure looks like "the application is slow
or never opens". A tmpfs that is already mounted ignores a mode change on remount, so only the
explicit `chmod` repairs one.

**`/tmp/.X11-unix` and `/tmp/.ICE-unix`.** `rcS` makes both, root-owned with mode `1777`, because
nothing else makes them on a fresh tmpfs.

- KWin puts Xwayland's sockets in the first, and refuses to start Xwayland without it. `DISPLAY`
  then stays empty and no X11 program opens, boxed ones included.
- The second holds the session manager's ICE sockets. A directory made by the first session's
  `ksmserver` belongs to that user, and libICE refuses it to every other account.

**`/dev/mqueue`.** `16_mqueue`, a service script the `kdos-appbox` package installs, mounts the
POSIX message queue filesystem there. A box with a `/dev` of its own and the host's IPC namespace
(`devices = private`, `ipc = shared`) is given the host's `/dev/mqueue` by podman, which refuses to
create the box when nothing is mounted there. Like `/run/media` below, the step is in the package
whose boxes need it, not in `rcS`.

**`/run/media`.** `16_run-media`, a service script the `kdos-appbox` package installs, makes it,
root-owned with mode `0755`. udisks mounts a removable device under `/run/media/<user>/<label>`,
and every box with a shared home binds the directory in when the box is created, so a file on a
USB stick has the same path inside a box as outside. crun checks every bind source at each start
of a box, and `/run` is a tmpfs that starts empty. Were the directory left to udisks, which makes
it at the first mount, a box created after one would not start after a reboot until a stick was
mounted again. The step is in the package that binds the directory, not in `rcS`, so it is there
on every machine with the package, even one whose owner edited `rcS` and keeps the edited copy.
Every `rcS` runs each numbered script in `/etc/init.d`.

**`/var/run` and `/var/lock`.** Both are symlinks into `/run`, created by the build's bootstrap
phase. Several libraries compile in the path `/var/run/dbus/system_bus_socket`. If `/var/run` were
a real, empty directory, every one of those clients would fail to reach the system bus. Each would
report it as the *service* being unreachable while that service is running.

**`/etc/mtab`.** This is a symlink to `../proc/self/mounts`, shipped in `fs/etc/mtab`. Two
programs need it:

- lvm2 finds whether a logical volume is mounted by reading `/etc/mtab`. Without the file,
  `lvextend -r` and `lvreduce -r` fail before resizing anything, with only
  `Command failed with status code 5`.
- `mount.nfs4` records the mounts it makes in `/etc/mtab` unless the file is a link. Without the
  file it makes the mount and then never returns.

**What the installer does with `fstab`.** The installer keeps the shipped entries, because of the
`/tmp` line. It does not replace the file: it writes the root, the ESP (`/boot/efi`, `vfat`, pass
number 2) and any swap at the top of `fstab`, and the shipped lines after them.

## The display manager

The display manager is the program that shows the login screen and starts your desktop session
once you have logged in. On KDOS it is SDDM. Read this section when the login screen does not
appear, when a login returns to the login screen, or when you want to change what the login screen
runs. Two words are used throughout: the *greeter* is the program SDDM runs to draw the login
screen, and PAM is the system library that login programs use to check a password and set a
session up.

`/etc/inittab` starts SDDM on tty1, through a short script named `kdos-dm`. An `rcS` service
script never starts it. The reason is timing: init reaches the inittab line only once `rcS` has
returned, which is after the splash has let go of the display.

```
1:2345:respawn:/usr/local/sbin/kdos-dm
```

On a start that reaches SDDM, `kdos-dm` does these things, in this order:

1. It makes the `sddm` account's home, `/var/lib/sddm`, and hands it to the account. SDDM keeps
   the last user and session there, and the greeter keeps its settings there.
2. It takes the greeter's language from `/etc/locale.conf`.
3. It clears tty1's text and hides its cursor.
4. It execs `/usr/bin/sddm`, which means SDDM takes the script's place as the running program.

SDDM writes to `/var/log/sddm.log`. The first start of each boot moves the previous boot's log to
`sddm.log.old`, so the log of a boot that failed survives the reboot that follows it.

**A missing or failing SDDM still gives a console.** SDDM stays up across every login and logout,
so every start of `kdos-dm` after the first is SDDM having exited, unless the start before it gave
the password prompt. Any of three conditions turns tty1 into a password prompt through
`kdos-getty` instead:

- `sddm` is not executable;
- there is no `sddm` account in `/etc/passwd`;
- SDDM has exited three times within a minute. The third exit brings the prompt in place of a
  fourth start, however long the SDDM before the first exit ran. The exits are recorded in
  `/run/kdos/kdos-dm.starts`, on the uptime clock so a clock step cannot hide them. The boot's
  first start is not an exit, and neither is the end of a login at the prompt.

`kdos-dm` says which one it was in syslog, the system log, under `kdos-dm`. That prompt is never
an automatic login: whatever broke the greeter must not also hand somebody a shell. When the login
there ends, init starts `kdos-dm` again, which tries SDDM at once, unless three of its exits are
still inside the minute. Then the prompt comes back until the minute has passed.

**A greeter that never draws.** `kdos-dm` cannot see an SDDM that keeps running with a greeter
that never draws, because SDDM restarts a failed greeter itself. A greeter that exits before
anyone logs in is started again once its console is in front. After three exits in a row, each
within a minute of its start, SDDM stops trying and stays up with nothing drawn. tty2 is the
console for that case. Switching to a text console and back does not end a greeter: the greeter
outlives its KWin dropping the outputs across the switch
([`sddm-restart-greeter.patch`](../../../ports/core/auth/sddm/kfs.md#patches)).

**What SDDM runs.** SDDM reads its configuration from `/usr/lib/sddm/sddm.conf.d`
(plasma-workspace's `plasma-wayland.conf`), then `/etc/sddm.conf.d/` by name, then
`/etc/sddm.conf`. When a key appears more than once, the last value read wins. These are the files
KDOS ships or writes in `/etc/sddm.conf.d/`:

| File | Holds |
|---|---|
| `/etc/sddm.conf.d/00-kdos.conf` | `DisplayServer=wayland`; the greeter's compositor, `kwin_wayland --no-global-shortcuts --no-lockscreen --inputmethod plasma-keyboard --locale1`; the session wrapper, `/usr/local/bin/kdos-session-wrapper`; no X11 session directory, so no X session can ever be offered; accounts from uid 1000 to 60000; the `kdos` theme |
| `/etc/sddm.conf.d/kde_settings.conf` | `[Autologin]` and nothing else of KDOS's. The installer and System Settings' Login Screen page both write it |
| `/etc/sddm.conf.d/99-plasma-setup.conf` | Only while the first-boot wizard is armed, from the boot that arms it until the wizard starts, which removes it: logs the `plasma-setup` account in |

**The greeter's account and session.** The greeter runs as the `sddm` account (uid and gid 64, home
`/var/lib/sddm`, shell `/sbin/nologin`) in its own PAM session, `sddm-greeter`. `pam_turnstile`
gives that session two things:

- a runtime directory, since the greeter's KWin will not start without one;
- a session bus, the one user service that account gets. The footer's on-screen keyboard and
  keyboard-layout buttons are calls to the greeter's KWin over it (see
  [Session](session.md#the-users-services)).

elogind registers the session as a greeter session on `seat0`. The greeter starts no X server:
KWin is run without `--xwayland`.

**The greeter's environment.** `GreeterEnvironment`, a key in `00-kdos.conf`, sets the environment
variables the greeter starts with:

- It puts KDOS's defaults in the greeter's `XDG_CONFIG_DIRS`, so the greeter and its KWin read the
  same look as a session.
- It sets `QT_QPA_PLATFORMTHEME=kde`, the session's platform theme.
- It sets `QSG_DISTANCEFIELD_ANTIALIASING=gray`, so the greeter's Qt Quick text is greyscale like
  the session's.
- It sets `QML_XHR_ALLOW_FILE_READ=1`, so the theme can read two local files: the release
  from `/etc/kdos-release`, for the footer's `KDOS 0.3 · Plasma by KDE`, and the `sddm`
  account's `/var/lib/sddm/.config/kaccessrc`, which says whether Orca starts as the greeter
  appears. Without it the footer names no release and the greeter stays silent on a machine
  installed with Orca on.
- It sets `KDOS_ALSA_DEFAULT=kdos_card`, so the Orca screen reader that `Meta+Alt+S` starts there,
  or that the theme starts as the greeter appears when the `sddm` account's `kaccessrc` has
  `[ScreenReader] Enabled=true` (which the installer writes on a machine installed with Orca on),
  speaks straight to the sound card. There is no PipeWire for the `sddm` account (see
  [Session](session.md#audio)).

**How the on-screen keyboard gets its colours.** SDDM puts the variables in the environment of the
helper that starts the greeter's KWin. KWin starts the on-screen keyboard, `plasma-keyboard`, with
its own start-up environment, so the keyboard inherits them. With the `kde` platform theme the
keyboard picks the `org.kde.breeze` or `org.kde.desktop` Qt Quick style, whose Kirigami plugin
reads the `sddm` account's `kdeglobals`. Its keys are therefore drawn in the greeter's dark scheme
rather than Qt's built-in light palette. Nothing at the greeter names KDE in
`XDG_CURRENT_DESKTOP`, so without the variable the keyboard would take that light palette.

**The theme.** The theme matches the splash and the lock screen. It takes its colours, Plasma
style, cursor and background from four files in the `sddm` account's home: `~/.config/kdeglobals`,
`plasmarc`, `kcminputrc` and `~/kdos-background.png`. They are copied from
`/usr/share/kdos/greeter/<accent>/`, where the background is the accent's dark picture dimmed
until the greeter's text holds 4.5:1 on its brightest pixel (see
[The design language](design-language.md#one-look-from-power-on-to-the-lock-screen)). Which
accent's set is in place depends on the machine:

- the image ships that set for the default accent;
- the installer lays down the installed accent's;
- `kdos theme` replaces it through `kdos-powerd`.

**Who is logged in automatically.** The live medium ships `[Autologin] User=kdos` with
`Relogin=true`, so it reaches the desktop as the live account and logs straight back in after a
Log Out. Switch User shows a greeter all the same, on a free VT, and the account's password there
returns to its running session. SDDM carries a patch for this. The patch keeps the display that
Switch User asks for from logging the autologin account in again, and lets a login find a session
that began as an autologin (see the sddm port's notes in *KDOS from Scratch*).

Every install replaces the `[Autologin]` group, in one of two ways:

- On a single-account machine with an encrypted root that asked for it, the group names that
  account with `Relogin=false`, so the disk passphrase is the only thing typed at power-on.
- Everywhere else the group is replaced with nothing, which shows the login screen.

An automatic login can also start behind the lock screen.
[The security model](security-model.md#the-login-stacks) says how, and describes the PAM stacks
that refuse an automatic login to any account below uid 1000.

**Which terminal a session is on.** VT is short for virtual terminal.

- The login screen, and a session started by an automatic login, are on VT 1.
- A session started from a password at the greeter gets the next free virtual terminal while the
  greeter still holds VT 1. With tty2's prompt holding VT 2, that is VT 3.
- Switch User's greeter takes the first free VT in the same way, since the running session holds
  VT 1.

KWin switches terminals through elogind, so `Ctrl+Alt+F<n>` works from the desktop and the login
screen alike. At a text console `Alt+F<n>` does the same.

**The first-boot wizard.** The wizard is for a machine that is handed over without a user account.
A machine installed for somebody else (kinstall's OEM answer) has no account and no
`/etc/plasma-setup-done`. While that file is absent, the service script `62_plasma-setup` does two
things:

- It makes the system account `plasma-setup` and its home under `/run`.
- It has plasma-setup's own boot utility write `99-plasma-setup.conf`, so SDDM logs that account
  into a Plasma session whose autostart runs the wizard.

The wizard removes `99-plasma-setup.conf` as soon as it starts, not when it finishes. A wizard
that is closed, or loses power, before the end therefore leaves no autologin behind, and the step
writes the file again at every boot until `/etc/plasma-setup-done` exists. The wizard makes the
first real account and writes `/etc/plasma-setup-done`, so the boot after it shows the login
screen, and the step does nothing. The live medium never runs it.

`service status plasma-setup` reads setup as pending while `/etc/plasma-setup-done` is absent.
It says the wizard is armed for the next login while the autologin file exists, and running while
a process of the `plasma-setup` account is alive, which is the whole time the wizard is open,
since it removed the file. With neither it reports `[DOWN]`: the login screen is shown, and the
next boot arms the wizard again.

### A login that comes straight back

This section is for the case where you type a correct password and the login screen returns with
nothing on the screen. That means the session ended as soon as it started, and the log lines
described here say how far it got.

SDDM runs `/usr/local/bin/kdos-session-wrapper` as the session. When a session ends at once, SDDM
reports it only as `sddm-helper exited with N` in `/var/log/sddm.log`. `N` is the session's own
exit status or, when a signal ended it, the signal's number. The greeter returns with nothing on
the screen.

That one line says too little, so the wrapper writes each login's stages to syslog under
`kdos-session`, and to the session log. Every line names the login's pid, the number the kernel
gives the process:

| Line | Written |
|---|---|
| `login <pid>: entered as <user> under shell '<shell>'; runtime dir '<dir>', bus socket present\|absent` | First, before the login shell is started |
| `login <pid>: profile read; …` | Once `/etc/profile` and the user's profile have been read; the wrapper reads them itself, in the login shell's own order, so a profile script that exits is logged |
| `login <pid>: the previous login's teardown (ksvc stop, pid …) is still running; waiting up to 60s` | Only when the last logout's stop is still running, then `… is over` once it ends |
| `login <pid>: starting <command>` | Last, as Plasma is started |

Every way out between the first line and the last logs at `user.err`, which is syslog's error
priority:

- A refusal says why. The wrapper refuses a session with no runtime directory of the user's, with
  no session bus, with a teardown still running after sixty seconds, or with a session command that
  names no program.
- Any other exit, a profile script's `exit` included, logs its status.
- A `SIGTERM`, `SIGHUP` or `SIGINT` logs its signal.

You can read where a login ended from which lines are there:

- A login with the first line and not the second ended inside a profile script.
- A login with no line at all never ran the wrapper's first command.
- A `SIGKILL` logs nothing at any stage, and leaves only `sddm-helper exited with 9`.

**The last logout's teardown is over before Plasma starts.** At a user's last logout, turnstile
runs its backend's `stop`. That stops the user's boxes (within twenty seconds, in `40_boxes.sh`)
and user services, and then clears `/run/user/<uid>`.

A login that arrives meanwhile is held by `pam_turnstile` until that stop is over and the next
services are ready, so the wrapper should never see one running. A stop that is still running
would clear the runtime directory and the bus from under the new session. The wrapper therefore
waits for that stop process to end, and refuses the session if it is still running after sixty
seconds.

Sixty seconds is turnstile's kill timeout, and every step of the stop is bounded so that the whole
stop fits inside it:

| Step | At most |
|---|---|
| The backend waits for its service manager to end | 5 s |
| `40_boxes.sh` lists the running containers | 5 s |
| `40_boxes.sh` stops them with `kdos-box stop` | 15 s |
| Each supervised service's stop grace: five services at 5 s, `mpd` 3 s, `ssh-agent` 1 s | 29 s |
| All of it | 54 s |

A shorter wait would refuse a login whose predecessor's stop is still inside these bounds. The
self-test adds the bounds up from the scripts and fails when the sum passes the wrapper's wait or
turnstile's timeout.

turnstiled clears the directory only once it has reaped the process (collected its exit status),
which the wrapper cannot see. So after a wait the wrapper allows the clear one more second before
it checks the runtime directory and the bus. A clear later than that is prevented only by
`pam_turnstile`'s hold.

See [The session](session.md#what-kdos-session-wrapper-does) for the rest of what the wrapper
does.

## The console

This section covers the text consoles: the login prompts on tty2 and the serial line, and the
prompt that replaces the login screen on tty1 when SDDM cannot run. Read it when a text console
has the wrong font, colours or keyboard layout, or when you need the recovery console.

The kernel's framebuffer console, which draws text on the screen, is built with deferred takeover:
it takes the screen over only when text is first drawn. That takeover resets every virtual
terminal to the kernel's built-in font. A `setfont` in `rcS` would therefore be silently undone.

`/etc/inittab` starts the text consoles through `kdos-getty`, which does the job at the right
moment. It forces the takeover, loads the font and palette, checks them, and then runs the real
getty, the program that puts the login prompt on a terminal.

| Console | `inittab` entry | What you get |
|---|---|---|
| `tty1` | `respawn`: `/usr/local/sbin/kdos-dm` | The login screen ([The display manager](#the-display-manager)); a password prompt through `kdos-getty` when SDDM cannot run |
| `tty2` | `respawn`: `kdos-getty tty2 /sbin/agetty --noclear --issue-file /etc/issue tty2 38400 linux` | A plain login prompt from util-linux's `agetty`, never with `--autologin`: the recovery console |
| `ttyS0` | `respawn`: `/etc/init.d/serial-getty --autologin root --keep-baud --noclear --issue-file /etc/issue -L ttyS0 115200,38400,9600 vt102`, which execs `/sbin/agetty` with those arguments | On the live medium, root logged in on the serial line with no password. On an installed machine, a login prompt: the installer removes `--autologin root` from that line |

The three belong to runlevels 2 to 5, so single-user mode and the power-off and reboot runlevels
have none. Two of the serial line's options need a word:

- `--keep-baud` keeps the serial line at the rate the kernel console set.
- `-L` treats it as a local line with no modem control.

A program that `respawn` restarts ten times within two minutes is disabled for five minutes, and
init logs `respawning too fast`.

**A machine with no serial port.** The kernel registers `ttyS0` whether or not a UART, the chip
behind a serial port, answers there, so the device always exists. On a machine with no serial port
`agetty` would fail at once on every respawn and hit that limit over and over.
`/etc/init.d/serial-getty` therefore reads `/sys/class/tty/ttyS0/type` first:

- `0` is the 8250 driver's unknown port. There the script runs `sleep infinity` instead, so the
  entry stays quiet until the runlevel changes.
- Any other type, or no such file, runs `agetty`.

The script's name has no `NN_` prefix, so `rcS` and `rcK` never run it.

**A console login is a full login.** `agetty` hands the name to `/bin/login`, util-linux's PAM
`login` (the `util-linux-login` port). Its PAM stack, `/etc/pam.d/login`, includes `system-login`.
A login on tty2 or the serial line is therefore a session elogind knows. It gets the same resource
limits as a desktop login, and starts the user's services through turnstile like any other (see
[The session](session.md#the-users-services)). `login` writes the `wtmp` entry and lastlog, and
`agetty` the tty's `utmp` record (see [Login records](#login-records)).

**What `kdos-getty` does.** `kdos-getty` is another name of the `ksvc` binary, installed as
`/usr/local/sbin/kdos-getty`. What it does, in order:

- It logs to `/run/kdos-getty.<tty>.log`, which is where to look when a terminal comes up with the
  wrong font. The log records the wait for the screen, whether the takeover was seen, the font it
  ended with and after how many tries, and the exit status of `setvtrgb` and `loadkeys`.
- It puts the terminal back into text mode when it is in graphics mode, and shows the cursor
  again. `kdos-splash handoff` leaves tty1 in graphics mode for the login screen, and a terminal in
  graphics mode draws no text. The password prompt `kdos-dm` falls back to would otherwise wait
  where nobody can see it.
- It waits until its terminal is the one on screen (`VT_WAITACTIVE`): at once for `tty1`, on the
  first `Ctrl+Alt+F2` for `tty2`. Only the terminal on screen is drawn, so a glyph printed to one
  in the background never reaches the framebuffer console and ends no deferral. The font load
  would then run against the dummy console and fail, and the takeover at the switch would reset
  the terminal to the built-in font. The prompt therefore follows the switch by the time the font
  takes to load.
- It ends the deferral. Only a real glyph does that: escape sequences are consumed by the
  terminal's state machine, and even spaces are skipped by the render path. So it prints one
  character and clears it.
- The takeover is scheduled work, so it waits up to five seconds for the kernel to log
  `fbcon: Taking over console`. Then it loads the font and retries, up to ten times, until
  `showconsolefont` confirms the size is 16x32.
- The font is `ter-kdos32n`, built in the `terminus-font` port. It is Terminus's 512-glyph face
  with six rarely used characters (`¤ ¦ ¨ ¸ ¯ ˝`) replaced by the six double box-drawing glyphs
  the block logo needs (`═ ║ ╔ ╗ ╚ ╝`). It keeps λ, which the shell prompt and the message of the
  day print.
- It loads the palette from `/etc/vtrgb` (the accent's sixteen console colours, written by
  `kdos-bootctl theme`) **before** the final clear, or the screen ends up half pure black and half
  the palette's black.
- It loads the keyboard layout named in `/etc/keymap` with `loadkeys`. The installer and the
  keyboard setting of System Settings write that file. The layout applies to every console at
  once. A console keyboard with the wrong layout starts with that file.
- It sets the terminal's window size from the grid the font actually produced, read from
  `/dev/vcsa<n>`. Without this, full-screen programs would come up believing the screen is 80x24
  and draw in its top-left corner.
- It runs the getty named on its command line.

Resource limits, cgroups and the session itself are not `kdos-getty`'s. Every login below it is a
PAM login, and `pam_limits`, `pam_elogind` and `pam_turnstile` do all three. Loading the font and
palette anywhere earlier, such as in `rcS`, would be undone by the takeover.

**When the getty cannot be run.** `kdos-getty` falls back to a plain `agetty`, still showing
`/etc/issue`, when the program named on its command line cannot be run. Without that fallback,
init would respawn a failing program until it disabled the entry, and there would be no way to log
in at all. The fallback never logs anybody in: a fallback that did would turn a broken login path
into an open console.

**The recovery console.** `tty2` is the recovery console and stays a plain `agetty` whatever tty1
does. Reaching it from the desktop or the login screen is KWin's job, not the kernel's. Once KWin
holds the display the kernel stops answering `Ctrl+Alt+F<n>`, so KWin asks elogind to switch
terminals. The keys are:

- `Ctrl+Alt+F2` reaches tty2.
- At tty2, `Alt+F1` returns to the login screen or an automatic login's session.
- At tty2, `Alt+F3` returns to a session started from a password.

## The login banner

The login banner is the logo and system summary you see when you open a terminal or log in at a
text console. The program that draws it is `kdos-banner`. This section says when it animates, when
it prints plainly, and how to control it.

`kdos-banner` runs from `/etc/bash.bashrc` on a top-level interactive shell (`SHLVL` 1, standard
output a terminal, `CONTAINER_ID` unset). It paints the banner one raster line at a time with a
bright beam leading the fill, then shows one frame in reverse video, imitating a CRT switching on.
Any keypress skips the rest.

| Command | Effect |
|---|---|
| `kdos-banner` | Animate, then leave the banner on screen |
| `kdos-banner --plain` | Print it with no animation, so the output is stable enough to diff |

**When it does not animate.** The banner prints plainly, without animating, in any of these
cases:

- standard output is not a terminal;
- `TERM` is unset or `dumb`;
- `KDOS_NO_ANIM` is set;
- the banner is at least as tall as the terminal.

**When the terminal is short.** The banner has two parts: the logo, and beside it the system
summary that `fastfetch` prints, called the fetch here. When the terminal's height is known
(`LINES`, or the terminal itself), the banner shrinks to fit it in two steps:

1. When the logo, the fetch and one row for the prompt do not fit, the logo is left out and the
   fetch is printed alone.
2. When the fetch and a prompt row still do not fit, whole sections of the fetch are dropped from
   its end (the tagline, then **HARDWARE**, **SOFTWARE**, **DESKTOP**). The fetch keeps its head
   up to the last blank line between sections that leaves a row for the prompt. With no such
   break, the fetch is cut one row short of the screen.

The `user@host` line, the rule, **SYSTEM** and the OS line come first, so a 25-row console keeps
them on screen. Output with no known height, such as a redirect, keeps the logo and the whole
fetch.

**Settings and the fallback.** `KDOS_BANNER_DELAY` sets the delay between frames in seconds (0.012
by default). Without `kdos-banner`, `bash.bashrc` runs `fastfetch`, or prints `/etc/motd`.

**How the banner is composed.** `kdos-banner` composes the banner itself. It puts the logo from
`/usr/share/kdos/logo.txt` (or the file named by `KDOS_BANNER_LOGO`) beside the output of
`fastfetch --logo none`. It does not ask fastfetch to draw the logo, for this reason. Asked to
draw a logo, fastfetch prints the block, moves the cursor back up over it and writes each line
with an absolute column jump. That output is not a sequence of raster lines, so replaying it a
line at a time would drift one row per line and draw the block twice.

**Where the logo comes from.** The logo is generated by `src/art/kdos-splash/genlogo.py` from
`penguin.h`, the same image the boot splash draws, so the banner, the splash and the mascot cannot
drift apart. It uses only the sixteen ANSI colours of the console palette, `/etc/vtrgb`:

- the body is bright black (colour 8, the scheme's muted text colour, a mid-tone rather than
  near-black);
- the belly and eyes are bright white (15);
- the glow and rim are the accent (2 and 10);
- the beak and feet are colour 3.

On the console it therefore looks as it does in Konsole, whose bright black is the same colour.

![The login banner at the 512-glyph VT font, at a text login on tty2](../../screenshots/tty-banner.png)

Three constraints are built into that generator:

- **The glyphs.** The VT font has the full block, the light and medium shades (`░`, `▒`) and the
  double box characters, but **no half blocks** and no dark shade. Each cell is therefore one
  glyph at one of three densities, and the colour carries the rest.
- **The cell shape.** Character cells are twice as tall as they are wide, so the sampling grid
  must be about twice as wide as it is tall or the image stretches.
- **The height.** The logo, 25 lines, must leave room on the console's 33-row screen for the
  prompt below it, or the banner prints plainly instead of animating.

## See also

- [How KDOS differs](../01-philosophy/how-kdos-differs.md#init-and-service-supervision): `rcS`
  and supervised scripts compared with the init systems of other distributions
- [Architecture overview](overview.md): where boot sits in the running system
- [Getting started](../02-user-guide/getting-started.md): the same path from the user's side
- [Installation](../02-user-guide/installation.md#the-esp-and-the-bootloader): what the installer
  writes to the ESP
- [Theming](../02-user-guide/theming.md): the boot menu, splash and console colours
- [The session](session.md): everything after the login screen
- [The daemons](../04-programs/daemons.md): the services `rcS` starts
- [kinstall](../04-programs/kinstall.md): the installer, its partition plans and LVM
- [The build system](../05-developer/build-system.md): the image phase that builds the initramfs
  and the ISO
- [How KDOS is built](../05-developer/how-kdos-is-built.md#packaging-70_image): the build
  from source to the ISO this chapter boots
- [Configuration](../06-reference/configuration.md): `fstab`, `inittab`, `/etc/sddm.conf.d` and the
  rest
- [The ports catalogue](../06-reference/ports-catalogue.md): every port by shelf, with its phase,
  including `limine`, `sysvinit` and `util-linux`
- [Known gaps](../06-reference/known-gaps.md): what the boot path does not do

<!-- book-nav -->
---

*Part III — Architecture, chapter 13.* Previous: [12. Architecture overview](overview.md) · [Contents](../README.md) · Next: [14. The session](session.md)
