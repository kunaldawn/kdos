# Boot menu and kernel parameters

This page is for anyone who needs to start KDOS in a different way. You might want to pick another
entry at power-on, add a kernel parameter for one boot or for every boot, change the countdown, or
work out why the menu looks or behaves wrongly.

The [boot menu]{.idx} is the list of choices that appears when the machine starts. KDOS's menu is
drawn by the [Limine]{.idx} boot loader. A kernel parameter is a word handed to the Linux kernel
as it starts, such as `quiet`. The whole line of such words is the kernel command line. The page
lists the entries the menu offers on the live medium and on an installed machine, and which file
each menu is read from.

This page gives the procedures. The reasons are in
[Boot and init](../../kdos/03-architecture/boot-and-init.md#limine-and-the-kernel-command-line):
why KDOS boots through Limine, where the kernel is kept and what each parameter means to the
[initramfs](../../kdos/06-reference/glossary.md#initramfs), the small system the kernel runs first.

## Installation

A [boot loader]{.idx} is the program the machine's firmware starts, and its job is to load the
kernel. In KDOS it is [limine](#port-limine), and it is the only one in the tree. From one source,
its recipe builds:

- the [BIOS]{.idx} stage;
- the BIOS and [UEFI]{.idx} El Torito images, which are what make a disc image bootable;
- both EFI loaders, `BOOTX64.EFI` and `BOOTIA32.EFI`.

BIOS and UEFI are the two kinds of firmware a PC can have. The recipe installs all of these under
`/usr/share/limine`, together with the `limine` program whose `bios-install` verb writes the BIOS
boot code. Limine has no service script, so no part of it runs at boot on the running system.

The menu is a text file named `limine.conf`. Three programs write a `limine.conf`, and nothing
else does:

| Writer | File | When |
|---|---|---|
| `script/phases/70_image/110_iso.sh` | `boot/limine/limine.conf` on the ISO9660 filesystem of the medium | Image build |
| `kinstall`, from [kdos-installer](#port-kdos-installer) and its backend `src/system/kinstall-core` | `limine.conf` at the root of the installed machine's EFI system partition (ESP), [`/boot/efi/limine.conf`]{.idx} on the running system | Install |
| [`kdos-bootctl`]{.idx}, from [kdos-tools](#port-kdos-tools) | The `/KDOS` entries, `default_entry` and the [theme]{.idx} keys of that same file; during a UEFI update trial, also a copy at `EFI/kdos/trial/limine.conf`; and the entries that start other systems' EFI loaders, after the `/KDOS` entries | Every change of the [A/B]{.idx term="A/B slots"} boot state (`set-slot`, `try`, `deploy`, `select` in the initramfs, `mark-good` once the boot is confirmed), and every `kdos theme`. The other systems' entries: `kdos-bootctl loaders`, which the installer runs and you run after adding or removing a system, and `mark-good` once at each root's first confirmed boot ([Other systems' loaders](../../kdos/03-architecture/boot-and-init.md#other-systems-loaders)) |

The [ESP](../../kdos/06-reference/glossary.md#esp) is the partition UEFI firmware loads its boot
program from. A/B refers to the two [root slots](../../kdos/06-reference/glossary.md#root-slot),
A and B, that an installed disk can hold.

Two more pieces depend on other ports:

- The memory test entry is added only when [memtest86plus](#port-memtest86plus) is installed.
- On a machine installed through UEFI, the installer writes the firmware boot entry labelled
  `KDOS` with [efibootmgr](#port-efibootmgr). A reinstall onto the same ESP, or over a disk whose
  old ESP is gone, replaces that entry rather than adding a second one. Another disk's live `KDOS`
  entry is kept.

## Configuration

### The live medium's menu

The live [medium](../../kdos/06-reference/glossary.md#medium) is the USB stick or disc image KDOS
boots from. Its menu is a heredoc, a block of text held inside a shell script, in the ISO step.
The step writes it into the ISO tree and never into the root filesystem:

<!-- kfs:include script/phases/70_image/110_iso.sh lines=359-439 pin=327b291417b4 -->

The build fills in the three variables at the head of that text:

- `$BOOT_THEME` is the output of `kdos-bootctl theme --print` for the [accent]{.idx} the image is
  built in; see [accent](../../kdos/06-reference/glossary.md#accent) in the glossary.
- `$WALLPAPER` and `$FONT_LINES` name the backdrop and the converted Terminus face, when the build
  found them. "Face" here means the font the menu is drawn in.

The memory test entry is appended after it:

<!-- kfs:include script/phases/70_image/110_iso.sh lines=453-467 pin=7b1027ac2506 -->

The medium is ISO9660, the filesystem of optical discs, and it is read-only. You therefore cannot
edit this file on a written stick. To change something for one boot, use Limine's editor (see
[Usage](#usage)). A lasting change is a change to `110_iso.sh` and a new image.

### The installed machine's menu

`kinstall` writes the installed menu at the root of the ESP. The text comes from
`src/system/kinstall-core/install.c`, where each `%s` is a gap the installer fills in. In each
`cmdline:` line, the two `%s` between `kdos_slot=a` and `root=` become `bootstate=UUID=<esp>` and,
on an encrypted install, `cryptdevice=UUID=<luks>:kdosroot`:

<!-- kfs:include src/system/kinstall-core/install.c lines=4456-4488 pin=d3c3c16c8cf7 -->

The other gaps are filled like this:

- `KI_QUIET` is `quiet loglevel=3 vt.global_cursor_default=0`. With it, no kernel message below an
  error and no text cursor is drawn between the splash and the login screen.
- The `%s` at the head of each entry's title becomes `KDOS <version>` from the target's
  `/etc/kdos-release` (`KDOS 0.3`, `KDOS 0.3 (verbose)`, `KDOS 0.3 (single user)`), or plain
  `KDOS` when the target has no record.
- The `%s` in the first entry's comment becomes `, KDOS <version>`
  (`Start this computer (slot A, KDOS 0.3)`) or nothing.
- The next-to-last `%s` is the `/KDOS <version> (slot B)` entry, written only on the A/B layout.
  It boots the second root once with nothing confirmed. Its title names its release the same way
  as the others (`KDOS 0.3 (slot B)`).
- The last `%s` is the memory test entry.

The file is `/boot/efi/limine.conf`. The ESP is mounted with `umask=0077`, as the installer's
`fstab` line says, so only root can read or change anything under `/boot/efi`. (`/etc/fstab` is
the file that lists which filesystems are mounted where.) That is why the commands on this page
that touch the file use `sudo`.

The installed menu carries the medium's colours, backdrop (`EFI/kdos/wallpaper.png`) and face
(`EFI/kdos/font.bin`, with the `term_font` lines). The installer copies the face from one of two
places:

- `/mnt/iso/boot/limine/font.bin` on the live medium, which stays readable because the target is
  mounted beside it at `/mnt/kinstall`;
- the running system's own ESP, when the installer is run from an installed KDOS.

Without either, the menu is drawn in Limine's built-in face. The entries and colours are
unaffected.

### What kdos-bootctl rewrites

`kdos-bootctl` owns the boot state, which is kept on the ESP. It regenerates every entry whose
title starts with `/KDOS`, and `default_entry`, from that state. It writes the file only when the
text differs.

While the state marks the other slot `unfilled`, that slot's entry is left out. A slot that an
update stopped writing therefore cannot be picked by hand until the update finishes it (see
[A/B slots and rollback](ab-slots-and-rollback.md#updating-through-the-inactive-slot)).

`kdos-bootctl` builds every `/KDOS` command line from the **first** `/KDOS` entry's, less the
words it sets per entry:

<!-- kfs:include src/system/kdos-tools/bootctl.c lines=966-1021 pin=c32ce6375367 -->

Every other word carries over. This has two consequences:

- A word you add to the first entry's `cmdline` reaches every `/KDOS` entry the next time the menu
  is regenerated.
- A word you add only to another entry is dropped.

`timeout`, `wallpaper`, `term_font`, the memory test entry and every line that is not part of a
`/KDOS` entry or a theme key are left as they are.

The theme keys are the ones `kdos-bootctl theme` owns: `interface_branding`,
`interface_help_hidden`, `interface_help_colour`, `interface_help_colour_bright`, `backdrop`,
`term_background`, `term_foreground`, `term_palette`, `term_palette_bright`, `term_margin`,
`term_margin_gradient`, `wallpaper_style` and `term_font_scale`.

A [restamp](../../kdos/06-reference/glossary.md#restamp), which is `kdos-bootctl theme` rewriting
these keys in place, also removes `interface_branding_colour`, `term_background_bright`,
`term_foreground_bright` and the `_color` spellings of the colour keys, which the shipped block
does not set. A hand edit of any of them lasts until the next accent change. How the restamp
places them is in
[Restamping an installed machine](../../kdos/03-architecture/boot-and-init.md#restamping-an-installed-machine).

### Module options

A module is a driver the kernel loads as a separate file when it is needed. You can give such a
driver its parameters without touching the menu. Put an `options` line in a file under
`/etc/modprobe.d/`, or keep the module from loading with a `blacklist` line. The file is read
whenever the module loads.

KDOS ships one such file of its own, a blacklist. Any other file there comes from the package that
owns the driver's tools. Two examples are `nvdimm-security.conf` from ndctl, which the ISO
carries, and `stlink_v1.conf` from stlink, once it is installed. This is the KDOS file:

<!-- kfs:include fs/etc/modprobe.d/kdos-sdr.conf -->

The installer and kdos-settingsd, on a time-zone change, write an `options` file,
`/etc/modprobe.d/kdos-regdom.conf`, described on [Microcode and firmware](microcode-and-firmware.md#the-regulatory-database-and-the-country).

## Usage

### Reaching the menu

1. Start the machine. The menu counts down for the number of seconds `timeout:` names.
2. Press Up or Down during the countdown. The countdown stops and the menu waits. Enter, Space
   and Right boot the highlighted entry at once, even during the countdown.
3. Choose an entry with the arrow keys and press Enter.

These are the entries each menu offers:

| Live medium | Installed machine |
|---|---|
| `KDOS Live` | `KDOS <version>` |
| `KDOS Live (screen reader)`: adds `kdos.screenreader`, and Orca speaks from the start of the session | `KDOS <version> (verbose)`: `loglevel=7`, no `quiet` and no splash |
| `KDOS Live (clean session)`: adds `nopersist` | `KDOS <version> (single user)`: `loglevel=7 single`, no splash |
| `KDOS Live (verbose)`: `loglevel=7`, no `quiet` and no splash | `KDOS <version> (slot <X>)`, when the other root slot has a root and a kernel and is not marked `unfilled` |
| `Memory Test (memtest86+)`, UEFI only | `Memory Test (memtest86+)`, UEFI only |

The entries differ in where boot messages go. A `console=` word names a place the kernel prints
its messages: `tty0` is the screen and `ttyS0` is a serial line.

- The live medium's quiet entries carry `console=tty0 console=ttyS0,115200n8`. The kernel prints
  its messages on both. The last one named, the serial line at 115200 baud, becomes
  `/dev/console`, where the initramfs and `rcS` (the script that brings the system up at boot)
  print theirs.
- `KDOS Live (verbose)` names them the other way round, so there the screen is `/dev/console`.
- An installed machine's entries carry `console=tty0` alone, so everything prints on the screen.

Every live entry also carries `kdos.medium=<id>`, the id in the medium's `kdos-medium.id`. It
makes the initramfs mount this medium and not another KDOS medium attached to the machine. An
entry edited in Limine's editor keeps it.

An entry without `quiet` runs no splash, and its console log level stays the one `loglevel=` set
for the whole boot. See
[the table of parameters](../../kdos/03-architecture/boot-and-init.md#command-line-parameters-kdos-reads)
for every word KDOS reads.

### Adding a parameter for one boot

Use this to try a parameter without committing to it. It works on the live medium and on an
installed machine alike, and changes no file.

1. Stop the countdown and highlight the entry.
2. Press `E`. Limine opens its editor on the entry, with the cursor on its first line,
   `comment:`.
3. Move down to the `cmdline:` line (the fifth), press `End`, and add the word, separated by a
   space. A line longer than the editor wraps, marked with arrows at both edges.
4. Press `F10` (or `Ctrl+X`) to boot the edited entry, or `Esc` to discard the edit.

The editor names these two keys at its top, as `ESC Discard and Exit` and `F10/CTRL+X Boot`. The
menu itself shows no key list, because the KDOS theme sets `interface_help_hidden: yes`.

### Adding a parameter to every boot of an installed machine

1. Open the menu as root, for example `sudo nano /boot/efi/limine.conf`. The command opens the
   file in the nano text editor, and `sudo` is needed because only root can read the ESP.
2. Add the word to the `cmdline:` line of the **first** `/KDOS` entry. Leave `kdos_slot=`,
   `bootstate=`, `root=` and `cryptdevice=` as they are.
3. Save the file and run `sync`, which writes pending changes to the disk. The ESP is FAT and has
   no journal.
4. Reboot. Once the boot is confirmed, `kdos-bootctl mark-good` regenerates every `/KDOS` entry
   from the first, and the others carry the word as well.
5. Check it: `cat /proc/cmdline`. This prints the command line the running kernel was given.

A boot is confirmed when `rcS` has finished and the desktop session has answered for a minute.
On a machine where [SDDM](../../kdos/06-reference/glossary.md#sddm), the program that shows the
login screen, does not log in automatically, the login screen answering for a minute counts instead.
`kdos-sysupdated`, the root daemon behind updates, runs `kdos-bootctl mark-good` then (see
[A/B slots and rollback](ab-slots-and-rollback.md)).

The regeneration puts the added word in front of the words it sets per entry. So
`… console=tty0 quiet loglevel=3 vt.global_cursor_default=0 foo=1` comes back as
`… console=tty0 foo=1 quiet loglevel=3 vt.global_cursor_default=0`.

Leave `quiet`, `single`, a `loglevel=` and a `vt.global_cursor_default=` out of that line:
`kdos-bootctl` removes those words from the template, which is the first entry's line, and sets
them per entry. `kdos.splash=` is `kdos-bootctl splash`'s to write (see
[Theming](../../kdos/02-user-guide/theming.md)).

### Changing the countdown

Edit `timeout:` in `/boot/efi/limine.conf` as root. `kdos-bootctl` never rewrites it. The value is
in seconds, with two special cases:

- `no` draws the menu and waits with no countdown.
- A value of `0` boots the default entry without drawing the menu at all, so the verbose,
  single-user and memory test entries cannot be reached.

Limine's own description of the key is in `/usr/share/doc/limine/CONFIG.md`.

### Changing the colours

`kdos theme <accent>` repaints the menu along with the rest of the desktop. The root daemon
`kdos-powerd` runs `kdos-bootctl theme <accent>` for it, which rewrites only the theme keys of the
menu and the console palette in `/etc/vtrgb`.

Between two accents only the five colour lines differ (`interface_help_colour`,
`interface_help_colour_bright`, `term_foreground`, `term_palette`, `term_palette_bright`).
`backdrop` and `term_background` are the backdrop image's neutral floor under every accent,
because Limine cannot retint the image. The `paper` accent has dark text that cannot be read on
that floor, so it writes the same block as `bone`.

Run as root, `sudo kdos-bootctl theme <accent>` does the same without the session. It prints
`text consoles are now <accent> at the next login prompt` and `boot menu is now <accent>`.

To see the block an accent would write without changing anything:

```bash
kdos-bootctl theme --print amber
```

See [Theming](../../kdos/02-user-guide/theming.md#the-boot-menu-the-splash-and-the-text-consoles)
for what can be changed and what cannot.

## Tips

- `cat /proc/cmdline` prints the command line the running kernel was given, which is the quickest
  way to tell which entry booted and whether an edit took.
- `kdos-bootctl` regenerates `default_entry` to point at the first `/KDOS` entry, so a hand edit
  of it lasts only until the next boot that reaches `mark-good`.
- On the live medium, the clean-session entry is the way past a persistence store that stops the
  desktop; see [Live persistence](live-persistence.md).
- `emergency` has no menu entry. Add it in the editor for one boot; see
  [Emergency mode](recovering-an-unbootable-system.md#emergency-mode).
- The menu shows a memory test only on UEFI, because the payload is an EFI program and the entry
  carries `if_fw_type: UEFI`.
- The initramfs reads no `init=` word: it always hands over to `/sbin/init` on the root.

## Troubleshooting

**The firmware finds nothing to boot.** What to check depends on the firmware.

On UEFI:

- Check that Secure Boot is off in the firmware setup: Limine's EFI loader is unsigned.
- Then, from a working system or the live medium, check that `EFI/BOOT/BOOTX64.EFI` exists on the
  ESP and that `efibootmgr` lists a `KDOS` entry. The installer puts that entry first in
  `BootOrder`. Its line ends in `KDOS HD(<n>,GPT,…)/\EFI\BOOT\BOOTX64.EFI`, where `<n>` is the
  ESP's partition number (1 in the installer's erase layout) and the loader is `BOOTIA32.EFI` on
  32-bit firmware.

On BIOS:

- The boot code is written by `limine bios-install <disk> 2`, which puts Limine's stage into
  partition 2, the 1 MiB BIOS boot partition of the installer's layout.
- The second stage, `limine-bios.sys`, is found by name at the root of the ESP, where the
  installer puts it.
- Restoring both is a step of
  [Recovering an unbootable system](recovering-an-unbootable-system.md#putting-the-boot-loader-back).
- `sudo sfdisk -d <disk>` lists that partition with
  `type=21686148-6449-6E6F-744E-656564454649`; a GPT disk without one starts only on UEFI firmware.

**The menu appears in Limine's own font and colours, with no backdrop.** Limine falls back to its
own terminal when the theme leaves it fewer rows than it needs. Check `term_margin` against the
ceiling in [The margin ceiling](../../kdos/03-architecture/boot-and-init.md#the-margin-ceiling);
`kdos theme <accent>` writes the shipped value back. A missing `EFI/kdos/font.bin` or
`EFI/kdos/wallpaper.png` changes only the face or the backdrop, never the entries.

**The menu shows only `Limine <version> (x86-64, UEFI)` in cyan and `[config file contains no
valid entries]` or `[config file not found]`.** The two messages have different causes:

- The first is a `limine.conf` that is empty or has no entries. An ESP left unflushed by a power
  cut can show this after the boot's `fsck -A -a` has repaired it.
- The second is a missing `limine.conf`.

In both cases, write the entries back from the live medium; see
[Putting the boot loader back](recovering-an-unbootable-system.md#putting-the-boot-loader-back).

**The menu is gone: the machine boots straight into KDOS.** `timeout:` is `0`. Set it back as
root in `/boot/efi/limine.conf`.

**A parameter added to the file is missing from `/proc/cmdline`.** It was added to an entry other
than the first `/KDOS` entry, or it is one of the words `kdos-bootctl` sets per entry, and the
regeneration at the end of the last boot replaced it. Add it to the first `/KDOS` entry.

**The menu shows a `KDOS <version> (slot <X>)` entry, or its first entry's comment speaks of an update or a trial.**
The other root slot has a root and a kernel, or an A/B trial is in progress. The comment speaks of
an update when the candidate is newer than the confirmed slot, and of a trial of this version when
it is older or equal. See [A/B slots and rollback](ab-slots-and-rollback.md).

**`kdos-bootctl theme` reports no bootloader configuration and an unchanged boot menu.** It printed
`bootctl: no bootloader configuration at /boot/efi/limine.conf — boot menu unchanged` on standard
error and exited 1, after repainting the consoles. It found no `limine.conf` there, which is the
case on the live medium and on a machine whose ESP is not mounted. Check `findmnt /boot/efi`, which shows whether
anything is mounted there.

## Known gaps

- [Secure Boot is not supported](../../kdos/06-reference/known-gaps.md#secure-boot-is-not-supported)
- [32-bit UEFI is built and has never been booted](../../kdos/06-reference/known-gaps.md#32-bit-uefi-is-built-and-has-never-been-booted)
- [Per-slot kernels have been booted on virtual firmware only](../../kdos/06-reference/known-gaps.md#per-slot-kernels-have-been-booted-on-virtual-firmware-only),
  which covers the menu `kdos-bootctl` regenerates

## See also

- [Limine and the kernel command line](../../kdos/03-architecture/boot-and-init.md#limine-and-the-kernel-command-line):
  where the kernel is kept, the menu, and every parameter KDOS reads
- [The boot menu](../../kdos/02-user-guide/installation.md#the-boot-menu): the installed menu,
  from the installer's side
- [kdos-bootctl](../../kdos/04-programs/kdos-command.md#kdos-bootctl): every verb
- [Theming](../../kdos/02-user-guide/theming.md#the-boot-menu-the-splash-and-the-text-consoles)
- [A/B slots and rollback](ab-slots-and-rollback.md): the boot state behind the slot entries,
  trials and rolling back
- [The initramfs and the rescue shell](initramfs-and-rescue.md): what reads the kernel command
  line first, and the shell it opens when a boot cannot finish
- [Recovering an unbootable system](recovering-an-unbootable-system.md): finding where a boot
  stopped and repairing it, including a boot loader that is gone
- [Modules and sysctl](modules-and-sysctl.md): module options and kernel parameters set from files
  instead of the command line
- [Init and runlevels](init-and-runlevels.md): `/etc/inittab`, single-user and emergency mode

<!-- book-nav -->
---

*Part XVI. System administration, chapter 397.* Previous: [396. Users and groups](users-and-groups.md) · [Contents](../README.md) · Next: [398. The initramfs and the rescue shell](initramfs-and-rescue.md)
