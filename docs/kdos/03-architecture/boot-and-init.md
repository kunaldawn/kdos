# Boot and init

This chapter follows a KDOS machine from power-on to the login screen and names the program that
owns each step. [The session](session.md) continues from there.

If a boot failed, start with [When a boot stops](#when-a-boot-stops).

Three words come up throughout. The **[ESP](../06-reference/glossary.md#esp)** is the small FAT
partition the firmware reads; it holds the boot loader and the kernels, and the running system has it at
`/boot/efi`. The **[initramfs](../06-reference/glossary.md#initramfs)** is a small system that runs from
memory and finds the real root. A **[root slot](../06-reference/glossary.md#root-slot)**, `a` or `b`, is
one of two root partitions, so that an update can be tried and undone.

## The sequence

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
| 10 | Volume groups, then the encrypted root, then volume groups again | `lvm`, `cryptsetup` |
| 11 | Wake a hibernated session, which ends this boot. Otherwise find, check and mount the root and settle its `/etc` (installed), or find the medium and build the overlay (live) | The initramfs `init`; `kdos-bootctl settle` |
| 12 | `switch_root` | util-linux's `switch_root` |
| 13 | `/etc/init.d/rcS` | init (sysvinit), as its `sysinit` entry |
| 14 | The numbered service scripts | `rcS` |
| 15 | The first boot mark, `/run/kdos/bless/userspace` | `rcS` |
| 16 | The splash hands the screen over (`kdos-splash handoff`) | `rcS`, last |
| 17 | `kdos-dm` on tty1, `kdos-getty` on tty2, `serial-getty` on `ttyS0` | init, as `respawn` entries of runlevels 2 to 5 |
| 18 | SDDM, and its login screen on a copy of KWin | `kdos-dm` |
| 19 | The Plasma session, after a password or an automatic login | SDDM |
| 20 | The second boot mark, then `kdos-bootctl mark-good` | `kdos-notice --bless` in the session, then `kdos-sysupdated` |

`tty2` is the recovery console: a plain text login that works when the GPU driver or the login
screen does not. Press `Ctrl+Alt+F2` on the desktop or the login screen, or `Alt+F2` at a text
console. [The console](#the-console) says how to get back.

## When a boot stops

The splash names each stage as it runs, so the last line it shows is the stage that stopped. Only
the stages a boot needs appear:

- **The initramfs:** `DEVICE MANAGER`, `RAID`, `FILESYSTEM MODULES`, `BOOT SLOT`, `VOLUME GROUPS`,
  `UNLOCKING`, `HIBERNATED SESSION`.
- **Then, on an installed machine:** `ROOT DEVICE`, `MOUNTING ROOT`, `SWITCHING ROOT`.
- **Or on the live medium:** `BOOT MEDIA`, `SYSTEM IMAGE`, `OVERLAY ROOT`, `SWITCHING ROOT`.
- **`rcS`:** `MOUNTING FILESYSTEMS`, one stage per enabled service script, then `STARTING SESSION`.

| Where it stopped | What happened | Where to look |
|---|---|---|
| Before the menu | The firmware found no boot loader | [Limine](#limine-and-the-kernel-command-line) |
| An initramfs stage, then a shell | The root, the medium or the container could not be found or opened | The reason on the screen; see [The rescue shell](#the-rescue-shell) |
| `ROOT FILESYSTEM HAS ERRORS - RUN e2fsck` | `e2fsck -p` left errors on an ext root | [Checking the root](#checking-the-root) |
| `fsck: errors left uncorrected` | Another filesystem has errors | `/run/kdos-fsck.log` |
| A service stage marked failed | That script exited non-zero. Up to six lines of its output stay on the splash | `/run/kdos-init.<name>.log`, and `/run/kdos-svc.<name>.log` for a supervised daemon |
| A text login on tty1 instead of the login screen | SDDM is missing, has no `sddm` account, or exited three times within a minute | syslog under `kdos-dm`, `/var/log/sddm.log` and `sddm.log.old`; see [The display manager](#the-display-manager) |
| A black screen after the splash, for more than [a few seconds](../06-reference/known-gaps.md#the-screen-is-black-with-the-pointer-before-ksplash) | SDDM runs but its login screen does not draw | Log in on tty2 and read `/var/log/sddm.log` |
| The login screen comes back after a password | The session did not start | [A login that comes straight back](#a-login-that-comes-straight-back) |
| A text login with the wrong font or colours | The console setup did not complete | `/run/kdos-getty.<tty>.log` |

To see the boot's own text instead of the splash, pick the menu's `(verbose)` entry. On the live
medium's other entries the full log also goes to the serial port, where a virtual machine can show
it.

## Limine and the kernel command line

The boot loader is [Limine](https://limine-bootloader.org/), and KDOS uses no other. One binary set,
one configuration file and one menu serve BIOS and UEFI.

- **On UEFI** the firmware loads `EFI/BOOT/BOOTX64.EFI`, or `BOOTIA32.EFI` on a 32-bit firmware. Some
  64-bit machines, such as early Atom tablets, have a 32-bit one. Both files are on the medium and
  on every installed disk.
- **On BIOS** the firmware runs the boot code that `limine bios-install` writes to the first sector
  of the disk. That code looks for `limine-bios.sys` in the root, `/boot`, `/limine` or
  `/boot/limine` of a volume it can read.

The installer writes both, however the installing machine was booted. On a GPT disk the BIOS stage
needs a 1 MiB BIOS boot partition (type `21686148-6449-6E6F-744E-656564454649`). That is partition 2
of the erase plan, and `limine bios-install <disk> 2` fills it.

On UEFI the installer also writes a boot entry named `KDOS` into the firmware. It picks the loader
by `/sys/firmware/efi/fw_platform_size`, and writes no entry, and says so, when it cannot read the
ESP's partition number. The disk still boots then, because the firmware looks for `EFI/BOOT/` by
itself. See [kinstall](../04-programs/kinstall.md#the-nvram-boot-entry).

### Where the kernel is kept

The kernel and initramfs are on the ISO 9660 filesystem of the live medium, and on the **ESP** of an
installed machine. Limine reads only FAT and ISO 9660, so a kernel on an xfs, f2fs or encrypted root
could not be loaded.

Three programs write the loader configuration, and nothing else does:

| Writer | File |
|---|---|
| `script/phases/70_image/110_iso.sh` | `boot/limine/limine.conf` on the live medium |
| `kinstall` | `limine.conf` at the root of the ESP, `/boot/efi/limine.conf` on the running system |
| `kdos-bootctl` | The `/KDOS` entries, the theme keys and the entries of other systems in that same file, and `EFI/kdos/trial/limine.conf` during a UEFI update trial |

Do not put a second `limine.conf` beside `BOOTX64.EFI`. Limine reads that one first on UEFI, and
nothing updates it.

`fwupd` never touches the loader configuration. While a firmware update is staged it writes its
capsule under `EFI/kdos/fw/` or `EFI/UpdateCapsule/`, and may ask the firmware for one boot of
`EFI/kdos/fwupdx64.efi`. The boot after that is Limine's again.

A new kernel reaches the ESP through `kdos-bootctl deploy`; see [A new kernel](#a-new-kernel).

### The menu

The menu counts down ten seconds (`timeout: 10`) and boots the default entry. Up or Down stops the
countdown. Enter, Space and Right boot the highlighted entry at once. Any other key stops the
countdown too. Do not set `timeout: 0`: Limine then draws no menu at all, and the recovery entries
go with it.

| Live medium | Installed machine |
|---|---|
| `KDOS Live` | `KDOS <version>` |
| `KDOS Live (screen reader)`: adds `kdos.screenreader`, which starts Orca. It is second, so Down and Enter reach it unseen | `KDOS <version> (verbose)`: `loglevel=7` and no `quiet`, so every message is on the screen and there is no splash |
| `KDOS Live (clean session)`: adds `nopersist` | `KDOS <version> (single user)`: a root shell and no desktop; see [Single-user and emergency mode](#single-user-and-emergency-mode) |
| `KDOS Live (verbose)` | `KDOS <version> (slot <X>)`: the other root slot, when it has a root and a kernel |
| | One entry for each other system's loader, on UEFI |
| `Memory Test (memtest86+)`, on UEFI | `Memory Test (memtest86+)`, on UEFI |

#### Other systems' loaders

On UEFI the KDOS menu can start the other systems on the computer. Run this after you install or
remove one:

```sh
sudo kdos-bootctl loaders            # search, and rewrite the entries
sudo kdos-bootctl loaders --print    # print them and change nothing
```

The installer runs it, and so does the first confirmed boot of each root slot. It searches every EFI
system partition on a GPT disk, mounting each read-only. An ESP on a disk with an MBR partition
table is not searched. It finds:

- `EFI/Microsoft/Boot/bootmgfw.efi`, as `Windows Boot Manager`;
- in any other directory under `EFI/`, the first of `shimx64.efi`, `grubx64.efi`,
  `systemd-bootx64.efi` and `refind_x64.efi`, named after the directory. `EFI/ubuntu` is `Ubuntu`.
  `EFI/BOOT` and `EFI/kdos` are skipped.

A loader on another disk has the start of that partition's GUID in its name, such as
`Fedora (partition 3b1e6c0a)`.

An entry looks like this. The comment marks it as this command's, and every run replaces all the
entries that carry it, so give an entry of your own a different comment:

```
/Ubuntu
    comment: Another system on this computer
    protocol: efi
    path: boot():/EFI/ubuntu/shimx64.efi
```

### Command-line parameters KDOS reads

To add a word for one boot, press `E` on a menu entry. To add one for good, edit the first `/KDOS`
entry's `cmdline` in `/boot/efi/limine.conf`; `kdos-bootctl` carries it into every entry it writes.

| Parameter | Meaning |
|---|---|
| `root=UUID=<fs-uuid>` | The filesystem to mount as root. Without one, the initramfs searches for a live medium |
| `cryptdevice=UUID=<luks-uuid>:<name>` | A LUKS container, the Linux format for an encrypted disk, to open first. `/dev/<node>:<name>` also works, and an empty name becomes `kdosroot` |
| `bootstate=UUID=<esp-uuid>` | The ESP that holds the A/B state file. Without it no slot is selected |
| `kdos_slot=a` or `b` | The slot this kernel came from. Every installed entry carries one |
| `kdos_menu=trial` | Written only in a trial's own menu: picking this entry sets the update aside rather than recording it as failed |
| `kdos.splash=phosphor`, `snow` or `modern` | The splash's motion. Anything else is `modern` |
| `kdos.screenreader` | Live medium: start Orca |
| `nopersist` | Live medium: ignore the persistence store |
| `kdos.medium=<id>` | Live medium: accept only the medium with this [id](#the-medium-id) |
| `noresume` | Drop a hibernated session instead of waking it, and offer no hibernation in this boot |
| `single` | Run `rcS`, then a root shell |
| `emergency` | A root shell before `rcS` runs. No menu entry carries it |
| `panic=10` | The kernel restarts ten seconds after a panic. Added to an update's entry during a UEFI trial, unless you set `panic=` yourself |
| `quiet loglevel=3`, `loglevel=7` | A quiet or a verbose boot. Without `quiet` the splash draws nothing and kernel messages stay on the console |
| `vt.global_cursor_default=0` | No text cursor on any console |
| `console=` | Where kernel messages and `/dev/console` go. The last one wins |

The live medium's quiet entries name the serial port last (`console=tty0 console=ttyS0,115200n8`), so
the boot's text goes there. Installed entries carry `console=tty0` alone, and the text is on the
first virtual terminal. When you name a serial port yourself, give the speed: a bare `console=ttyS0`
runs at 9600 baud and slows a verbose boot by about half a minute.

The passphrase prompt and the rescue shell appear on the screen whatever `console=` says.

### Restamping an installed machine

`kdos-bootctl theme <accent>` changes the colours of the boot menu and the text consoles. You rarely
run it yourself: [`kdos theme`](../04-programs/kdos-command.md#kdos-theme) does it for you.

- **The boot menu.** It rewrites only the theme keys of `limine.conf`: `interface_*`, `backdrop`,
  `term_background`, `term_foreground`, their `_bright` forms, `term_palette`,
  `term_palette_bright`, `term_margin`, `term_margin_gradient`, `wallpaper_style` and
  `term_font_scale`. Your change to one of these is lost at the next accent change. It leaves the
  entries, `timeout`, `default_entry`, `wallpaper` and `term_font` alone.
- **The text consoles.** It writes the sixteen console colours to `/etc/vtrgb`, which take effect at
  the next login prompt.

An unknown accent is refused with exit status 2. On a machine with no `limine.conf`, such as the
live medium, the consoles change and the command exits 1.

### Why the plate is opaque

This section and the next are for anyone changing the menu's look. `kcol_limine_conf()` in
`libkcolor` writes all of it, for the medium and for an installed machine.

- **The plate behind the entries is opaque.** When you pick an entry, Limine prints
  `linux: Loading kernel …` at the plate's corner. Over a transparent plate that text would cross the
  artwork.
- **The plate has one colour under every accent**, the artwork's own near-black `(10,10,9)`. Limine
  cannot recolour a wallpaper, so a plate in the accent's colour would show as a box. For the same
  reason the artwork is grey. `src/art/kdos-splash/genbackdrop.py` draws it when you run it with no
  argument, and the result, `fs/usr/share/kdos/boot/kdos-backdrop.png`, is committed.
- **The font is `ter-i16n`**, 8 by 16 pixels and drawn at twice its height. Limine reads only fonts 8
  pixels wide.
- **`interface_branding` is written empty, not left out.** Without the key Limine prints its own name
  and version.

What you can change as a user is in
[Theming](../02-user-guide/theming.md#the-boot-menu-the-splash-and-the-text-consoles). The font and
the wallpaper are `EFI/kdos/font.bin` and `EFI/kdos/wallpaper.png` on the ESP. Without
them the menu works in Limine's own font on a plain ground.

### The margin ceiling

The artwork sits in the margin above the plate. The shipped `term_margin` is 100 pixels. Do not
raise it past `(height − 512) / 2` for the smallest screen you boot: 144 at 800 lines, 104 at 720.

With a larger margin fewer than sixteen rows of text fit, and Limine drops the whole theme and comes
up in its own font and colours.

## Microcode

Microcode is the processor vendor's update for the processor itself. It is lost at every power-off,
so the kernel loads it again on each boot, before any filesystem exists. `kdos doctor` checks that
the initramfs holds it and reports the running revision.

The kernel finds it only as two uncompressed files at the very start of the initramfs:

```
kernel/x86/microcode/GenuineIntel.bin
kernel/x86/microcode/AuthenticAMD.bin
```

So the initramfs file is two archives joined: an uncompressed cpio with those files, then the
gzipped tree. If you change how it is built, keep three rules. Break one and microcode is silently
never applied:

- Nothing in the first archive may be compressed, neither the archive nor the files in it.
- The Intel bundle is upstream's whole set, less the images upstream keeps apart under
  `intel-ucode-with-caveats/`. A trimmed bundle would leave some processors unpatched.
- The Intel bundle must end exactly at its last record. With any trailing byte the kernel loads none
  of it.

The build stops when a vendor's microcode is installed and yields nothing. When a vendor's package is
absent it says so and goes on.

## The initramfs

The initramfs is the small system the kernel unpacks into memory and runs first. Its `init`, a bash
script, finds, unlocks and mounts the real root.

`script/phases/70_image/090_initramfs.sh` builds it, and `110_iso.sh` copies it to `boot/initrd.img`
on the medium and to `/boot/initramfs.cpio.gz` in the image. Do not rename the medium's copy: Ventoy
adds its hook only to an initrd whose path it knows. *KDOS from Scratch* walks through
[the script](../../kfs/15-image/090-initramfs.md).

### The kernel modules it carries

A root whose driver is missing installs perfectly and never boots. So two rules bind the `MODULES`
list in `090_initramfs.sh` to the installer:

- Every filesystem the installer offers is in the list, or built into the kernel.
- Every kind of disk the installer writes to has its driver there.

| Group | What is carried |
|---|---|
| Storage and buses | `overlay`, `squashfs`, `isofs`, CD and SCSI disks, AHCI and PIIX, virtio, USB storage and `uas` |
| Disk transports | Intel VMD, eMMC and SD cards, Hyper-V, Xen and VMware disks, MegaRAID, `mpt3sas`, and the SCSI controllers hypervisors offer (`mptspi`, `mptsas`, `BusLogic`, `sym53c8xx`) |
| Other local disks | Intel UFS, the other SATA and PATA chipsets, and the RAID, SAS and parallel SCSI cards the kernel builds |
| Keyboards | Hyper-V's, and the internal I2C keyboards of laptops. USB and PS/2 are built into the kernel |
| Filesystems | `vfat` for the ESP, and `f2fs`. ext4, btrfs and xfs are built into the kernel |
| LUKS, RAID, LVM | `dm-crypt` and its ciphers, every RAID level, and the snapshot, thin, cache and write-cache targets |

Two kinds of disk are left out: those on a storage network (Fibre Channel, FCoE, iSCSI), and those
behind four old SCSI cards that load firmware (`advansys`, `aic94xx`, `qla1280`, `wd719x`). So is the
AMD Am53C974, which `/etc/modprobe.d/kdos-am53c974.conf` blocks on the installed system too. The
installer does not check for them, so an install to such a disk succeeds and never boots; see
[Known gaps](../06-reference/known-gaps.md#a-disk-behind-a-network-storage-adapter-or-a-firmware-loading-scsi-card-installs-and-never-boots).

The list is also written to `/boot/initramfs.modules`, which a later kernel's initramfs is built
from.

### The programs it carries

| Program | Rule |
|---|---|
| GNU coreutils, `grep` and `sed` | What `init`, the udev rules and the rescue shell use |
| `switch_root`, `mount`, `umount`, `losetup`, `dmesg`, `setsid`, `blkid` | Always [util-linux's](#tools-that-must-be-util-linuxs) |
| `loadkeys` | With every console keymap, for the passphrase prompt |
| `udevd`, `udevadm`, `kmod` | With each udev rules file whose programs are also carried |
| `mdadm`, `cryptsetup`, `e2fsck` | When installed, each with its libraries |
| `lvm`, `dmsetup`, `thin_check`, `cache_check` | Whenever lvm2 is installed. `lvm` and `dmsetup` stay in `/usr/sbin`, where lvm2's udev rules run them; anywhere else the unlock hangs with nothing on screen |
| `kdos-bootctl` | With `libpng16`, or not at all. Without it there is no slot selection |
| `kdos-splash` | When installed, with its font |

The build stops, and names the problem, when one of these programs is not the GNU or util-linux one,
when it needs a library that is not carried, or when a udev rule that assembles a root names a
missing program. It says so and goes on when `cryptsetup` or the splash is not installed.

### The rescue shell

When the initramfs cannot finish a boot, it prints the reason and opens a root shell on `tty1`. On a
live boot with a serial console it opens a second one there, beside the full log. `exit` opens a
fresh shell.

- The root is not made read-only for you, so a broken root can be repaired from this shell.
- After you change a disk, run `sync`. Then press Ctrl+Alt+Del, which restarts at once and writes
  nothing out.
- The menu's `(verbose)` entry shows the boot log on the screen.
- `Failed to find the KDOS live medium.` lists the devices tried. Write the whole ISO with `dd`,
  Rufus in DD mode, or Ventoy. Files copied out of the ISO cannot boot.
- After three wrong passphrases the boot ends here too. A restart gives three more tries.

## The splash

`kdos-splash` draws the boot picture, the list of stages and the progress bar on `/dev/fb0`. The
initramfs starts it, and it runs until `rcS` hands the screen to the login screen. It draws only when
the command line has `quiet`. Every error path in it exits without drawing, so that it can never
stop a boot.

Under the mark it names the release. It starts in the default accent, and `rcS` sends it the one in
`/etc/kdos/accent`.

`kdos.splash=` on the kernel command line picks the motion:

| Value | Motion |
|---|---|
| `modern`, or nothing | The picture fades in from black |
| `phosphor` | A CRT switching on, with scanlines; see [Phosphor mode](../02-user-guide/theming.md#phosphor-mode) |
| `snow` | Modern with falling snow, the holiday look |

`kdos-bootctl splash phosphor|snow|modern` writes the word on every KDOS entry of the boot menu, so
the choice is the machine's and not one person's.

| Command | Effect |
|---|---|
| `kdos-splash run` | Draw, and read commands until told to quit |
| `kdos-splash step "NAME"` | Begin a stage |
| `kdos-splash ok`, `fail`, `skip` | Close the current stage |
| `kdos-splash msg "text"` | Show a plain line |
| `kdos-splash detail "text"` | Show a line of the reason a stage failed |
| `kdos-splash total N` | Add N to the expected number of stages |
| `kdos-splash accent NAME` | Repaint in that accent |
| `kdos-splash release` | Name the release of the root it is run from; `KDOS_SPLASH_ROOT` names another root |
| `kdos-splash quit` | Fade out, exit, and leave the console in text mode |
| `kdos-splash handoff` | Draw the last frame, leave it on the screen for the login screen, and take no more commands |
| `kdos-splash preview WxH T out.ppm [modern\|phosphor\|snow] [ACCENT]` | Render the frame T seconds in to a PPM file; no framebuffer is needed |

Every command but `run` and `preview` talks to the running splash through the FIFO
`/dev/.kdos-splash`, and does nothing and succeeds when there is none. `quit` and `handoff` return
once the last frame is drawn, or after two seconds.

To look at a frame without booting:

```sh
kdos-splash preview 1280x800 0.35 out.ppm phosphor
kdos-splash preview 2560x1600 9 amber.ppm modern amber
```

When a stage fails, up to six lines of its output stay on the screen under `WHY:`, and the failed
stage stays in the list for the rest of the boot.

While it draws, the splash keeps the terminal in graphics mode, so no kernel or `rcS` line lands on
the picture. The lines are still in the terminal's buffer and the logs. After `handoff` it holds the
last frame until the login screen has drawn, for a minute at most, and then blanks it and exits. If
the screen flickers or stays black at that moment, this shows what ended the hold:

```sh
dmesg | grep kdos-splash
```

| Word | The hold ended because |
|---|---|
| `frame` | The login screen's compositor drew its first frame. This is the expected end |
| `margin` | The display could not be read; the splash waited 5 seconds after the compositor took it |
| `text` | `tty1` went back to text mode |
| `fb-gone` | A GPU driver replaced the framebuffer |
| `timeout` | A minute passed |
| `signal` | The splash was told to end |

## A/B slot selection

A machine with two root slots, `a` and `b`, can try a new release and go back to the old one by
itself. One slot is *active*, known to work. The other holds the previous version, or an update on
*trial*. `/home` and the [pack store](../06-reference/glossary.md#pack-store) belong to both;
`/etc`, `/usr` and most of `/var` belong to one slot.

What to type is in [A/B slots and rollback](../../kfs/16-wiki/ab-slots-and-rollback.md). This
section is how it works.

The state is one file on the ESP, `/boot/efi/EFI/kdos/bootstate`:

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

Change it with `kdos-bootctl`, not with an editor. A file that does not parse counts as absent, and
the boot then uses the command line's `root=`, as it does when the ESP does not appear within ten
seconds.

The installer writes the file. On its A/B layout it makes both slots, and slot B starts as a copy of
slot A. On any other layout it records slot A alone; `kdos-bootctl set-slot b <uuid>` adds a second
root you made by hand.

An update goes into the slot that is not running:

1. `kdos update apply` marks the slot `unfilled`. A slot so marked has no menu entry and cannot be
   tried, so an update that stops halfway is never booted.
2. It writes the new release by one of [three lanes](packaging.md#the-three-lanes): a signed slot
   image, the binary host, or a build from source.
3. It *arms* the slot: your machine's `/etc`, accounts and state are
   [carried into it](packaging.md#what-the-arm-carries-into-the-slot), and its kernel is copied to
   the ESP.
4. `kdos-bootctl try` puts it on trial for the next restart.

#### Settling a slot's `/etc`

The carry keeps each `/etc` file you edited, and puts the release's new copy beside it as
`<file>.kdos-new`. In a directory whose name ends in `.d` the copy is `.<file>.kdos-new`, so that no
program reads it.

On every boot from a disk the initramfs runs `kdos-bootctl settle` on the root before it starts:

- A kept file that turns out to be a release's own default, unedited, is replaced by its `.kdos-new`.
- Every other pair is left alone and listed in `/var/lib/kdos/etc-kept`, which
  [`kdos update notes`](../04-programs/kdos-command.md#kdos-update) prints. Merge a pair by hand and
  delete the `.kdos-new`, and it leaves the list at the next boot.

It also gives the group memberships the image holds for its own `kdos` account to account number
1000, except `wheel`. A root that cannot be written keeps its pairs and boots as it is.

#### Services switched on

A service you switched on stays on after an update. The arm carries that choice. If the program that
armed the slot did not, `rcS` runs `kdos-bootctl carry-services` on the slot's first trial boot,
before it starts any service. It reads the other slot for this; when that slot is in a closed LUKS
container it says so, and the services stay as the image ships them.

#### Data both slots share

On a machine with two slots, `/opt`, `/srv` and the data of the servers and virtual machines, such
as `/var/lib/postgres`, `/var/lib/samba`, `/var/lib/libvirt` and `/var/lib/containers`, are one copy
for both. The list is `/usr/share/kdos/shared-data`, and the copy is in `/home/.kdos/data`. `rcS`
runs `kdos-bootctl carry-data`, which binds each directory into place before any service starts.

On the first trial boot it copies what only the other slot holds. The start waits up to 90 seconds
for the copy, and the rest goes on in the background. A directory finished that way is used from the
next start. Nothing in the store is overwritten: what is in the way goes to
`/home/.kdos/data/.kept`, which nothing empties.

- Shared data does not go back with a rollback. What the new version changed stays changed.
- A path that is a link, or has a mount or an `fstab` line of its own, is left alone.
- What could not be copied or put in place is said in `kdos update notes`; there is no notice on the
  desktop.
- `sudo kdos-bootctl carry-data --rescue` copies what is still only in the other slot, however long
  that takes.

### `kdos-bootctl`

`kdos-bootctl` reads and changes the boot state. Updates, the initramfs and `kdos-sysupdated` all
work through it. The commands that change something need root.

| Command | What it does |
|---|---|
| `kdos-bootctl status [--json]` | Show each slot's version and state |
| `kdos-bootctl list [--json[=short\|pretty\|off]]` | The boot entries, one per slot, in the shape of systemd's `bootctl list` |
| `kdos-bootctl try <a\|b> [n]` | Put a slot on trial: one boot through UEFI `BootNext`, or `n` boots (3 by default) where there is no `BootNext`. The active slot, an `unfilled` one, and one with no root or no kernel on the ESP are refused |
| `kdos-bootctl cancel` | Forget a trial that has not booted yet. It is refused when the running boot is that trial |
| `kdos-bootctl deploy <root> [<a\|b>]` | Copy that root's kernel and initramfs to its slot's directory on the ESP |
| `kdos-bootctl set-slot <a\|b> <uuid> [<luks-uuid>]` | Record where a slot's filesystem is, and the container it is in |
| `kdos-bootctl unfill <a\|b>` | Record that an update is about to write that slot, and take its menu entry away. The active slot and one on trial are refused |
| `kdos-bootctl loaders [--print] [<limine.conf>]` | Search for [other systems' loaders](#other-systems-loaders) |
| `kdos-bootctl theme <accent>` | [Repaint](#restamping-an-installed-machine) the boot menu and the text consoles |
| `kdos-bootctl theme --print [<accent>]`, `palette [<accent>]` | Print the menu's theme keys, or the console colours |
| `kdos-bootctl splash phosphor\|snow\|modern` | Set the splash's motion |
| `kdos-bootctl hibernate [status]` | Say whether this machine offers [hibernation](#hibernation), and why not. Exit 1 when it does not |
| `kdos-bootctl carry-data [--rescue]` | Bind the [shared data](#data-both-slots-share); `--rescue` copies all of it now |

These are run for you, by the program named:

| Command | Run by | What it does |
|---|---|---|
| `select [<a\|b>]` | The initramfs | Choose the root to boot, and spend an attempt |
| `crypt <fs-uuid>` | The initramfs | Print the container that filesystem is in |
| `settle <root>` | The initramfs | [Settle](#settling-a-slots-etc) the root's `/etc` |
| `carry-services` | `rcS` | Switch on the [services](#services-switched-on) the other slot has on |
| `mark-good` | `kdos-sysupdated` | [Confirm](#counting-and-confirming) this boot |

`status` names a slot `empty`, `armed`, `trial`, `running`, `confirmed`, `visiting` (picked at the
menu for this boot only), `incomplete` (an update stopped while writing it), `failed`, `abandoned`
(set aside at the boot menu) or `inactive`. When it says `the ESP is not mounted at /boot/efi`,
mount that and ask again.

The ESP is readable by root alone. So that the desktop can show the state, every run as root copies
it to `/run/kdos/bootstate.json`, `bootstate.txt`, `boot-entries.json` and `slot.json`. A copy can be
half a minute old.

To work on another disk's boot state, for a repair, set `KDOS_BOOTSTATE` to its file. The firmware
variables of the machine you are on are then left alone, and the menu it rewrites is the one on that
disk's ESP. `theme`, `splash` and `loaders` still act on this machine's menu, unless `KDOS_LIMINE_CONF`
names another. [Putting a kernel back on the
ESP](../../kfs/16-wiki/recovering-an-unbootable-system.md#putting-a-kernel-back-on-the-esp) shows one
such repair.

Every write goes to a temporary file, is flushed and then renamed over the old one, because the ESP
is FAT with no journal and a torn state file could leave the machine unbootable.

### Counting and confirming

A new slot boots on trial. If it does not prove itself, the machine goes back to the old slot with
no help: after one boot on UEFI, and after `try`'s count of boots on BIOS or where the firmware
refuses [`BootNext`](#one-boot-through-bootnext).

The count is kept in the initramfs, not in `rcS`, so a kernel that boots into a broken system still
spends an attempt. `kdos-bootctl select` runs before the root is mounted:

| State | Boots |
|---|---|
| No candidate | The active slot |
| A candidate with attempts left | The candidate, and one attempt is spent |
| A candidate with none left | The active slot, and the candidate is recorded as `failed` |

`kdos-sysupdated` keeps the new slot by running `kdos-bootctl mark-good`, once two marks exist under
`/run/kdos/bless/`. It then writes `confirmed` there.

| Mark | Written when |
|---|---|
| `userspace` | `rcS` has run every service script |
| `graphical` | Plasma has stayed up for a minute, within fifteen minutes of starting |

#### The graphical mark

`kdos-notice --bless` asks for it from the session. polkit allows `io.kdos.slots.bless` only to the
person at the machine, so another login cannot forge it.

- **With no automatic login**, a login screen that stays up for a minute writes the mark instead,
  until the first desktop login of that boot. A console login does not count as one. After a desktop
  login only the desktop counts, so a login screen that returns after a crash does not confirm the
  slot that crashed.
- **Such a machine keeps an update whose desktop breaks after the login.** Go back with System
  Versions > Start This Version Next Time.
- **With no display manager** in `/etc/inittab`, or no `/usr/bin/sddm`, the first mark is enough.
- **With no `kdos-sysupdated`**, or with it disabled, `rcS` runs `mark-good` itself.

`mark-good` leaves alone a trial armed during this same boot. It rolls back a trial that ran on
another slot's kernel (`kdos_slot=`). When the command line names `bootstate=` and the file cannot
be read, it prints `is the ESP mounted?` and exits 1, and the boot stays unconfirmed.

The first confirmed boot of a slot also looks for [other systems' loaders](#other-systems-loaders),
once. After you install or remove another system, run `kdos-bootctl loaders` yourself.

### A slot knows its own container

On an encrypted machine each slot's filesystem is inside a LUKS container, and the command line can
name only one `cryptdevice=`. So the state file records a container per slot, in `crypt_a` and
`crypt_b`. The initramfs chooses the slot first, then asks for its container, and opens that one
under the name `kdosroot`.

A slot that names no container leaves `cryptdevice=` as the command line has it. That is right for
an unencrypted machine, and for two slots that share one container.

### One kernel per slot

A kernel can load only the modules built for it, and they are in its own slot's root. So each slot
boots a kernel of its own from the ESP:

```
EFI/kdos/a/vmlinuz              slot A's kernel
EFI/kdos/a/initramfs.cpio.gz    and the initramfs built with it
EFI/kdos/a/release              the version slot A holds
EFI/kdos/b/...                  slot B's, on an A/B install
EFI/kdos/bootstate              the state file above
```

The installer creates a 512 MiB ESP, which has ample room for both. It warns when it reuses a
smaller one that cannot hold a second kernel.

`kdos-bootctl` keeps the `/KDOS` entries of `limine.conf` in step with the state. It keeps every
other line, and your own words on the first entry's command line.

| Entry | Boots |
|---|---|
| `/KDOS <version>`, `(verbose)` and `(single user)` | The active slot. During a trial without `BootNext`, the candidate |
| `/KDOS <version> (slot <X>)` | The other slot, when it has a root and a kernel and is not `unfilled` |

You can always pick the other slot by hand. It boots just this once, and nothing is confirmed. Two
picks also change the state:

- Picking the confirmed slot while an update is on trial sets the update aside. It is recorded as
  `abandoned`, and no notice says that it failed. On BIOS this is the way back from a new kernel that
  dies too early to be counted.
- Picking a candidate again after its last attempt still counts as the trial, and can confirm it.

An update of one slot never changes the other's kernel or initramfs, so the slot to fall back to
keeps the pair that is known to work.

### A new kernel

The `linux` package installs its kernel as `/boot/vmlinuz-kdos`. Nothing boots that file until
`kdos-bootctl deploy` has copied it to the ESP.

The package's own install script builds the initramfs for it, `/boot/initramfs-kdos.cpio.gz`: the
image's `/boot/initramfs.cpio.gz`, with the new kernel's modules from the list in
`/boot/initramfs.modules` appended. If that build fails, `deploy` refuses this root until one
succeeds, and the slot keeps the kernel it had.

The modules are in `/lib/modules/<release>`, named by the release the kernel itself reports, as
`uname -r` does. That is not always the port's version: Linux 7.4 reports `7.4.0`. When the script
cannot read the release, or finds no modules for it, it stops, and neither builds an initramfs nor
deploys.

| Installed into | Deployed by |
|---|---|
| The running system | The install script, at once, when `/boot/efi` is mounted. The next boot runs the new kernel |
| The inactive slot | `kdos update apply`, after every package is in and before the trial |

`deploy` writes nothing when the ESP has no room, or when the initramfs has no modules for this
kernel. Such an initramfs could not read the boot state, and so could never roll back.

Old module trees are removed at the same time. The trees of every kernel on the ESP stay, and so
does the running kernel's.

### One boot through BootNext

`BootNext` is a UEFI firmware setting that names what to start on the next boot only. A kernel that
panics or hangs early cannot spend an attempt, so on UEFI the menu never leads with an update. `try`
asks the firmware for one boot of it instead:

```
EFI/kdos/trial/BOOTX64.EFI   a copy of the loader
                             (BOOTIA32.EFI on 32-bit firmware)
EFI/kdos/trial/limine.conf   a menu of its own, led by the update
Boot####  "KDOS update trial"
                             a firmware entry for that loader,
                             not in BootOrder
BootNext  = ####             one boot of it
```

The firmware deletes `BootNext` before it starts the loader. So whatever happens in that boot, a
panic, a hang or a press of the reset button, the next one starts the confirmed slot. `panic=10` on
the update's entry restarts a panicking kernel without you.

`mark-good` makes the new slot the active one, and removes the firmware entry and
`EFI/kdos/trial/`.

On a BIOS machine, or where the firmware refuses, `try` says
`no UEFI BootNext — slot <x> is led by the menu instead`, or only
`will boot slot <x> up to <n> time(s)`. The menu then leads with the update for that many boots. If
its kernel dies before the initramfs runs, pick the confirmed slot's `(slot <X>)` entry yourself.

## Activating volume groups

A root on an LVM logical volume boots with the ordinary command line: `root=` is the filesystem's
UUID, and nothing names LVM. The initramfs activates every volume group it finds, before the unlock,
after it, and again while it waits for the root. So a container can be on a logical volume, and a
volume group can be inside a container.

Thin, cached, write-cached and snapshot volumes work as a root too. `lvm` checks a thin pool or a
cache with `thin_check` or `cache_check` before it activates it.

When activation fails, the splash marks `VOLUME GROUPS` failed and the boot goes on. If the root was
in that group, the root is then reported missing. A live boot activates volume groups later, from
the `03_lvm` service script.

The installer makes this layout; see [kinstall](../04-programs/kinstall.md#a-root-on-lvm).

## Unlocking an encrypted root

The command line of an encrypted machine names two things, and the installer writes both:

```
cryptdevice=UUID=<container>:kdosroot  root=UUID=<filesystem inside it>
```

The initramfs waits up to ten seconds for the container, then the splash asks for
`DISK PASSPHRASE (attempt N of 3)`. Nothing appears as you type. Without `quiet` the same question
is plain text on tty1. After three wrong passphrases you get [the rescue shell](#the-rescue-shell);
Ctrl+Alt+Del restarts, for three more tries.

**The keyboard layout at the prompt** is the one named in `EFI/kdos/keymap` on the ESP, because
`/etc/keymap` is still locked away. The installer writes it, and
[kdos-settingsd](../04-programs/daemons.md#kdos-settingsd) keeps the two equal. Without a valid name
in it you get the US layout. Layouts with no console keymap, such as Arabic and the Asian scripts,
also get the US one here. Choose a passphrase you can type on that layout.

The passphrase reaches `cryptsetup` on its standard input, never as an argument that other processes
could read.

## Hibernation

Hibernation saves memory to swap and powers the machine off. The next start puts it back. Ask whether
this machine offers it:

```sh
sudo kdos-bootctl hibernate
```

When it does not, the answer says why. All of this must hold:

- The largest swap area that is not zram is at least as big as the memory (`MemTotal` in
  `/proc/meminfo`).
- That swap area is encrypted when the root is. Otherwise the disk's key would be written to the disk
  in the clear.
- The next start would boot the running slot on the running kernel. An update that is armed or not yet
  confirmed turns hibernation off.
- The initramfs that started this machine can wake a session.
- There is no software RAID array, and no LVM RAID, mirror, thin, cached or snapshot volume.
- The display is not virtio-gpu, and the command line has no `noresume`.

`40_elogind` works the answer out at boot, and every `kdos-bootctl` command that changes the boot
state works it out again. It is in `/run/elogind/sleep.conf.d/55-kdos-hibernate.conf`, and the
desktop reads it at login, so a Hibernate button appears or goes at the next login.

**Do not start another system in between.** A live medium or another system that writes to KDOS's
filesystems while a session is saved is not noticed, and waking the session then damages them. To
drop a saved session first, start KDOS with `noresume` or from its `(single user)` entry. The
installer's [Repair](../04-programs/kinstall.md#repairing-an-installed-system) is the exception: it
drops the session itself.

Going down, KDOS writes a note to the ESP, `EFI/kdos/hibernate`, naming the slot, the swap area and
the kernel, and makes the ESP read-only. When something fails at this point the session comes back
at once, and the reason is in the system log on a line that starts `hibernate:`. After the session
wakes, the ESP is mounted for writing again. If a program is holding it open, it stays read-only until
the next restart, and the log says so.

Coming back, the initramfs wakes the session only when the note matches the slot and the exact
kernel that is starting, and only from encrypted swap when it opened a container. `noresume`,
`single` and `emergency` refuse the session too.

The note is deleted before the one attempt, so a session that hangs the machine is tried once. A
session that is refused is dropped, and the boot goes on as an ordinary one. Wrong passphrases do not
cost you the session.

There is no `resume=` on the command line, and you should not add one. The kernel would act on it
before the container is open, and would accept an image another kernel wrote.

## Finding the root

On an installed machine the initramfs looks for the UUID in `root=` once a second, for up to ten
seconds.

On the live medium it scans `/dev/mapper/ventoy`, `/dev/sr*`, `/dev/sd*`, `/dev/vd*`, `/dev/nvme*` and
`/dev/mmcblk*`, for up to ten seconds. The medium is the first device that is an ISO 9660 filesystem,
holds `system.sfs`, and carries the right id. It never mounts any other disk, because a mount at that
moment would stop Ventoy from setting up its own device.

When nothing is found, [the rescue shell](#the-rescue-shell) lists each device and what it was:

| Answer | Means |
|---|---|
| `no medium` | An empty drive or card reader |
| `not ISO 9660` | Another disk, or a stick that files were copied to |
| `ISO 9660 without system.sfs` | Some other disc |
| `another KDOS medium (<id>)` | A KDOS stick of another build |
| `ISO 9660 that does not mount` | An ISO image that cannot be read whole |

### The medium id

The id is the first 16 hexadecimal digits of the sha256 of `system.sfs`. The medium carries it in
`kdos-medium.id`, and each of its menu entries passes it as `kdos.medium=`. With two different KDOS
media attached, each boot therefore uses the one it was started from.

Two copies of one build have the same id, and the scan takes whichever answers first. The installer
refuses to erase any disk that carries the id of the medium it runs from. An entry you write by hand
without `kdos.medium=` takes the first medium found.

## The live medium and persistence

The live medium holds the whole system in one read-only compressed image, `system.sfs`. The
initramfs mounts it and puts an [overlay](../06-reference/glossary.md#overlay) on top, so you can
change any file while it runs. Where the changes go decides whether they survive:

- **Normally they are in memory** and are gone at power-off.
- **With a persistence store**, a filesystem labelled `KDOS_PERSIST`, they go there and stay.
  [`kdos persist`](../04-programs/kdos-command.md#kdos-persist) makes one, on the free space of the
  stick or on another disk.
- **With `nopersist`**, the `KDOS Live (clean session)` entry, the store is ignored for this boot. Use
  it when a saved change stops the desktop from coming up, then run `kdos persist reset`.

The store must be a filesystem with extended attributes and hard links. ntfs, iso9660, squashfs, vfat
and exfat are refused. When the store cannot be used for any reason, the session comes up in memory.

The boot looks for the store for up to ten seconds while USB disks are still appearing, so it may be
on a second stick. A store that is on the boot stick itself is mounted through a loop device, because
the kernel holds the whole stick as the medium.

While the system runs, the medium is at `/mnt/iso` and the store at `/mnt/persist`. Dolphin and the
Device Notifier do not list the medium, since it is in use and could not be ejected
(`/etc/udev/rules.d/70-kdos-live-medium.rules`). On a Ventoy stick, Ventoy's own data partition is
still listed.

## Checking the root

An ext2, ext3 or ext4 root is checked with `e2fsck -p` before it is mounted. Small damage is repaired
and the boot goes on. When errors are left, the splash shows
`ROOT FILESYSTEM HAS ERRORS - RUN e2fsck` and the boot still goes on, so that you can work from a
running system. Check the root from the live medium, where it is not mounted.

btrfs, xfs and f2fs check themselves when they are mounted, and the installer gives them pass number
0 in `/etc/fstab`.

Every other filesystem with a pass number is checked by `rcS` before it is mounted, the ESP among
them. One on a logical volume that appears later is checked by `03_lvm`. Both write to
`/run/kdos-fsck.log`.

## Tools that must be util-linux's

This section is for anyone changing what the initramfs carries. `switch_root`, `mount`, `umount`,
`losetup`, `dmesg`, `setsid` and `blkid` must be util-linux's, and the build stops when one is not.
Other projects ship programs of these names that pass every build step and fail only at boot.

On the installed root too, util-linux's copies are in `/usr/sbin`. Do not add a second one under
`/usr/bin`: a login shell would find that first.

### `blkid`

Every lookup by UUID in the initramfs is `blkid -U <uuid>`: the root, the ESP and the LUKS container.
None has a fallback. With a `blkid` that cannot answer, an installed machine stops with
`Root device with UUID=… not found!`, slots are silently never selected, and an encrypted root never
asks for its passphrase. A live boot without a store still works, which hides the fault.

### `switch_root`

util-linux's `switch_root` moves the new root onto `/` before it calls `chroot()`. A simpler one
leaves the move out. The machine then boots perfectly, but every process is chrooted, the kernel
refuses it a user namespace, and no [box](../06-reference/glossary.md#box) can start.

`readlink /proc/self/root` prints `/newroot` on such a machine, and `kdos doctor` warns about it.

## rcS and the service scripts

KDOS's init is sysvinit. Its one configuration file is `/etc/inittab`, and its default
[runlevel](../06-reference/glossary.md#runlevel) is 3, the running system. `S` is single-user, `0`
powers off and `6` reboots. An entry marked `respawn` is started again whenever its program exits. One
that exits ten times within two minutes is stopped for five minutes, with `respawning too fast` in
the log.

At boot init runs `/etc/init.d/rcS`. In order, `rcS`:

1. Sets `PATH` to `/sbin:/usr/sbin:/bin:/usr/bin:/usr/local/sbin:/usr/local/bin`, and raises the hard
   limit on open files to 524288 for every service.
2. Gives the splash its number of stages and the accent in `/etc/kdos/accent`. On a machine with less
   than 2.75 GiB of usable memory it adds a failed stage, such as `MEMORY 442 MIB, NEEDS 4 GB`, and
   boots on.
3. Checks the filesystems of `/etc/fstab` that have a pass number, mounts them all, and remounts `/`
   with the options its line there gives.
4. Mounts `efivarfs` on UEFI, makes `/run/lock`, brings up the loopback interface, makes `/tmp`
   writable for everyone, turns swap on, and links `/etc/localtime` to UTC if nothing is there.
5. Makes `/` a shared mount, which containers need.
6. On a machine with two slots, runs `kdos-bootctl carry-services` and `carry-data`.
7. Runs each executable `/etc/init.d/NN_name.sh` with `start`, in order of its number. A script with
   a marker in `/etc/service.disabled/` is left out.
8. Waits for the bus names that a script left for later, ten seconds each at most.
9. Writes the first [boot mark](#counting-and-confirming).
10. Hands the screen to the login screen with `kdos-splash handoff`, or ends the splash on a
    single-user boot.

init starts the login screen only after `rcS` has returned, so the login screen never draws at the
same time as the splash.

### The service scripts

The base system ships these:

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

A package can install more, so `ls /etc/init.d` on your machine is the complete list, and
`service list` shows what each one is doing.

The order matters when you add one. The system bus is `40`. elogind, polkit and the accounts service
follow it, because they answer on the bus. `65_turnstiled` starts each person's own services, and the
login screen cannot start without it. Nothing that makes a cgroup may run before `15_cgroups`, or the
memory and CPU limits of a box are accepted and never enforced.

To stop a service from starting at boot, disable it. This makes an empty marker file named after the
script, without its number:

```sh
sudo service disable cups      # makes /etc/service.disabled/cups
```

Using services is in [Administration](../02-user-guide/administration.md#services), and how
[`ksvc`](../06-reference/glossary.md#ksvc) supervises a daemon is in
[The daemons](../04-programs/daemons.md#the-shape-they-share).

Each script's output is in `/run/kdos-init.<name>.log`, and a supervised daemon's own in
`/run/kdos-svc.<name>.log` and syslog. A script that finds nothing to start prints a `[SKIP]` line
with the reason, and the splash shows `SKIP`. That is normal: `46_hostapd`, `54_thermald` and the
local servers below are enabled but wait for a program that is not on the base image.

**Do not restart elogind or the system bus under a desktop.** The desktop loses its hold on the
screen and stays black, and the session has to be ended. At the login screen a restart is safe: SDDM
is started again by itself.

### The local servers

Three scripts serve offline data to this machine alone, on `127.0.0.1`. Each one skips until its
program is installed with `sudo kdos update install <port>` and there is data to serve. Then start it
with `sudo service start <name>`, or restart the machine.

| Service | Port to install | Address | Data it needs |
|---|---|---|---|
| `kiwix-serve` | `kiwix-tools` | `http://127.0.0.1:8080` | An archive listed in `/var/lib/kiwix/library.xml`, which `kiwix-manage` writes |
| `kolibri` | `kolibri` | `http://127.0.0.1:8081` | A channel in `/var/lib/kolibri/content/databases` |
| `llama-server` | `llama.cpp` | `http://127.0.0.1:8082`, an OpenAI-compatible API | A `.gguf` model in `/usr/share/llama.cpp/models` |

`kiwix-serve` and `llama-server` run as `nobody`, and `kolibri` as its own account. `llama-server`
loads one model at a time, when a request names it. To offer the Kiwix library to your network, use
the route in the shipped Caddyfile rather than changing the script.

### Login records

`who`, `w`, `uptime`, `users`, `last` and `runlevel` read the records of who is logged in. musl, KDOS's
C library, stores none, so [utmps](https://skarnet.org/software/utmps/) keeps them, in two daemons
that `06_utmps` starts:

| Service | File | Records |
|---|---|---|
| `utmpd` | `/run/utmps/utmp` | Who is logged in now, the boot time and the runlevel |
| `wtmpd` | `/var/log/wtmp` | Every login, logout, boot and shutdown |

When `utmpd` is down, `who` and `users` print nothing. Only root can record somebody's login with
`utmpd`.

A port that reads or writes login records must be built with `CPPFLAGS=-I/usr/include/utmps` and
`-lutmps -lskarnet`. Built against musl's own headers it uses another record layout, and misreads
the file without an error. Two ports need more. [util-linux](../../../ports/core/base/util-linux/kfs.md)
carries a patch for the files' paths. `procps-ng` links with `-Wl,--no-as-needed`; without it `uptime`
counts no users.

### Single-user and emergency mode

Single-user mode is one root shell on the console, for a repair. There are three ways in:

- **The menu's `(single user)` entry**, or the word `single` on the kernel command line. Every enabled
  service starts, and then `sulogin` asks for root's password.
- **The word `emergency` on the command line.** `sulogin` runs before `rcS`, so only the root, `/dev`,
  `/proc` and `/sys` are mounted and nothing is started. This shell does not find `kdos` by name; type
  `exec bash -l` first.
- **`telinit S` on a running system.** This ends every session first.

Leave the shell to go on to the normal system.

**Root's password must be set.** The installer locks root unless you ask it not to, and then `sulogin`
says `Cannot open access to console, the root account is locked`, waits for Enter, and the boot goes on. Your own
password does not open it. Set one while the machine still works:

```sh
sudo passwd root
```

### Shutdown

`poweroff`, `reboot`, `shutdown`, Ctrl+Alt+Del at a text console and Plasma's own buttons all end at
init. It ends the consoles and the login screen, with every session under it, and then runs these in
order:

1. `/etc/init.d/rcK` runs each enabled service script with `stop`, last one first.
2. `/etc/init.d/killprocs` ends every process that is left: `TERM`, and `KILL` three seconds later.
3. Swap is turned off, the live medium's store is made read-only, and everything is unmounted.
4. `/etc/init.d/killpower` tells a UPS to cut the power, when NUT shut the machine down for a low
   battery.
5. `halt` or `reboot`.

A service gets five seconds to stop before it is killed. PostgreSQL gets 30 and Samba 15. People's
own services and boxes are stopped first and get up to 60.

The firewall is the one service `rcK` leaves running, so that the machine is never on the network
without it.

If you write a service that holds data, give it a `stop` that works, and a longer grace with
`supervise --stop-grace` when five seconds is not enough. Never send init a `SIGUSR2`: it closes
`/run/initctl`, and then no `telinit`, `shutdown` or `reboot` reaches init until the next boot.

### One DHCP client on the link

NetworkManager asks for the addresses. `30_network`, which starts `dhcpcd`, stands aside with
`[SKIP] dhcpcd: NetworkManager owns the interfaces`, because two clients would fight over the routes
and `/etc/resolv.conf`.

When you disable NetworkManager, `dhcpcd` takes over at the next boot. That suits a server with no
connection manager:

```sh
sudo service disable networkmanager
```

The firewall, `25_nftables`, starts before either of them.

## Mount points that must be right

`/etc/fstab` ships with these lines. The installer adds the root, the ESP and swap above them. Keep
them all:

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

A wrong one fails in a way that points somewhere else:

| Path | Made by | What you see when it is wrong |
|---|---|---|
| `/tmp`, mode `1777` | `fstab` and `rcS` | Graphical programs are slow or never open |
| `/tmp/.X11-unix`, `/tmp/.ICE-unix` | `rcS` | No X11 program opens, in a box or out of one |
| `/run/lock`, mode `1777` | `rcS` | picocom says `cannot lock`, or two programs share a serial port |
| `/sys/firmware/efi/efivars` | `rcS`, on UEFI | No firmware boot entries, no firmware updates, and no `BootNext` trial |
| `/sys/kernel/tracing`, `debug`, `security` | `fstab` | `bpftrace`, `perf trace` and `powertop` find nothing |
| `/dev/mqueue` | `16_mqueue` | A box with `devices = private` and `ipc = shared` cannot be created |
| `/run/media` | `16_run-media` | After a restart, a box does not start until a USB stick has been mounted |
| `/var/run`, `/var/lock`, links into `/run` | The build | Programs say that a running service cannot be reached |
| `/etc/mtab`, a link to `../proc/self/mounts` | The image | `lvextend -r` fails with `status code 5`, and `mount.nfs4` never returns |

## The display manager

SDDM shows the login screen and starts the desktop. init runs it on tty1 through a short script,
`kdos-dm`:

```
1:2345:respawn:/usr/local/sbin/kdos-dm
```

Its log is `/var/log/sddm.log`, and the previous boot's is `sddm.log.old`.

`kdos-dm` gives a password prompt on tty1 instead when `sddm` is not installed, when there is no
`sddm` account, or when SDDM has exited three times within a minute. syslog says which, under
`kdos-dm`. That prompt is never an automatic login. After a login there ends, SDDM is tried again.

If SDDM runs but nothing is drawn, `kdos-dm` cannot tell. Press `Ctrl+Alt+F2` and log in on tty2.

SDDM reads `/usr/lib/sddm/sddm.conf.d`, then `/etc/sddm.conf.d/` in name order, then
`/etc/sddm.conf`. The last value wins.

| File | Holds |
|---|---|
| `/etc/sddm.conf.d/00-kdos.conf` | KDOS's settings: a Wayland login screen on `kwin_wayland`, the session wrapper, the `kdos` theme, accounts from 1000 to 60000, and no X11 sessions |
| `/etc/sddm.conf.d/kde_settings.conf` | The automatic login. The installer and System Settings' Login Screen page write it |
| `/etc/sddm.conf.d/99-plasma-setup.conf` | Written only while the first-boot wizard is waiting |

The login screen runs as the `sddm` account, whose home is `/var/lib/sddm`. Its colours, cursor and
background are in that home too, and `kdos theme` replaces them with the accent's. It has no
PipeWire, so its screen reader (`Meta+Alt+S`) plays straight to the sound card.

**Automatic login.** The live medium logs the `kdos` account in, and again after a Log Out. An
installed machine shows the login screen, unless it has one account and an encrypted root and you
asked for it. A machine can also log in by itself [behind the lock screen](security-model.md#the-login-stacks).

**Which terminal.** The login screen and an automatic login are on tty1. A session started with a
password gets the next free terminal, which is tty3 while tty2 holds its prompt.

**The first-boot wizard.** A machine installed for somebody else has no account yet.
`62_plasma-setup` then has SDDM open a wizard that makes the first one. It comes back at every boot
until it is finished and `/etc/plasma-setup-done` exists. `service status plasma-setup` says where it
stands.

### A login that comes straight back

You type the right password and the login screen returns. The session ended as it started. SDDM logs
only `sddm-helper exited with N`; the reason is in syslog under `kdos-session`, and in
`~/.local/share/sddm/wayland-session.log`.

Each login writes one line per stage, with its pid. The last line tells you where it ended:

| Last line | What ended it |
|---|---|
| None | The session command never ran |
| `login <pid>: entered as <user> under shell …` | The login shell or a profile script: `/etc/profile`, a file in `/etc/profile.d`, or your own |
| `login <pid>: the previous login's teardown … is still running` | The last logout had not finished after 60 seconds |
| `login <pid>: profile read; …`, then an error | No runtime directory, no session bus, or a session command that names no program. The error says which |
| `login <pid>: starting <command>` | Plasma itself; read the session log |

Log in on tty2 to move a broken profile out of the way. A session ended by `SIGKILL` leaves no line,
only `exited with 9`.

## The console

| Console | What you get |
|---|---|
| `tty1` | The login screen, or a password prompt when SDDM cannot run |
| `tty2` | A text login, never automatic: the recovery console |
| `ttyS0` | The serial port at 115200 baud. Live medium: root, with no password. Installed: a login prompt |

`Ctrl+Alt+F2` reaches tty2 from the desktop or the login screen. At tty2, `Alt+F1` goes back to the
login screen or an automatic login's session, and `Alt+F3` to a session started with a password.

A text login is a full login: it has the same limits as a desktop one, and it starts your own
services, sound among them.

`/etc/inittab` starts tty1's fallback and tty2 through `kdos-getty`:

```
kdos-getty TTY GETTY [ARGS...]
```

It waits until its terminal is on the screen, loads the font `ter-kdos32n` (16 by 32 pixels), the
colours in `/etc/vtrgb` and the keyboard layout in `/etc/keymap`, and then runs the getty. Do not put
a `setfont` in `rcS`: the kernel resets the font when it first draws text on a screen, which is
later. When the font, the colours or the layout are wrong, read `/run/kdos-getty.<tty>.log`.

If the getty cannot be run, `kdos-getty` runs plain `agetty` instead, so there is always a way to log
in. On a machine with no serial port the `ttyS0` entry sleeps.

## The login banner

`kdos-banner` prints the logo and the system summary when you open a terminal or log in at a text
console. `/etc/bash.bashrc` runs it in the first shell only, and not in a box. Any key skips the
animation.

| Command | Effect |
|---|---|
| `kdos-banner` | Animate, then leave the banner on the screen |
| `kdos-banner --plain` | Print it at once |

| Variable | Effect |
|---|---|
| `KDOS_NO_ANIM` | Set to anything: no animation |
| `KDOS_BANNER_DELAY` | Seconds between frames, 0.012 by default |
| `KDOS_BANNER_LOGO` | Another logo file in place of `/usr/share/kdos/logo.txt` |

It also prints plainly when the output is not a terminal, when `TERM` is unset or `dumb`, and when the
banner is as tall as the screen. On a short screen it leaves the logo out, and then the last sections
of the summary. Without `kdos-banner` you get `fastfetch`, or `/etc/motd`.

![The login banner at a text login on tty2](../../screenshots/tty-banner.png)

The logo is generated from the boot splash's own picture by `src/art/kdos-splash/genlogo.py`.

## See also

- [The session](session.md): everything after the login screen
- [A/B slots and rollback](../../kfs/16-wiki/ab-slots-and-rollback.md): what to type
- [Administration](../02-user-guide/administration.md#services): using the services
- [The daemons](../04-programs/daemons.md): what `rcS` starts
- [Theming](../02-user-guide/theming.md): the boot menu, splash and console colours
- [kinstall](../04-programs/kinstall.md): the installer, its partition plans and LVM
- [Configuration](../06-reference/configuration.md): `fstab`, `inittab` and the rest
- [Known gaps](../06-reference/known-gaps.md): what the boot path does not do

<!-- book-nav -->
---

*Part III — Architecture, chapter 13.* Previous: [12. Architecture overview](overview.md) · [Contents](../README.md) · Next: [14. The session](session.md)
