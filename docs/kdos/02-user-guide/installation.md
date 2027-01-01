# Installation

This chapter shows you how to put KDOS onto a computer's disk so that the computer starts KDOS by
itself. You install from the *live system*, which is KDOS running from the USB stick or disc you
started the computer with. The installer copies that running system onto the disk you choose, sets
the copy up for its new machine and makes the disk able to start. The disk starts on both kinds of
firmware, the program built into a computer that runs first when you switch it on: UEFI, and the
older legacy BIOS.

The installer comes in two forms that do the same work:

- **Install KDOS** is a window on the live desktop. Most people use this one.
- `kinstall` is the same installer full-screen in text: on a bare console, in a terminal window or
  over a serial line. It also installs a machine unattended, with nobody answering questions, from
  an *answer file* that holds the answers.

Read [Getting started](getting-started.md) first if you do not yet have a booted live image. Terms
this chapter does not define are in the [Glossary](../06-reference/glossary.md).

The chapter follows the order in which you meet things:

1. [Before you start](#before-you-start): what to decide, and what the installer needs.
2. [Installing from the desktop](#installing-from-the-desktop): the window, page by page.
3. [Running the installer](#running-the-installer) and [The pages](#the-pages): `kinstall`,
   screen by screen.

The sections after that are reference: the filesystem choices, encryption, the A/B root slots,
answer files for unattended installs, the inspection modes, and every file the installer writes.
How the installer works inside is in [kinstall](../04-programs/kinstall.md).

## Before you start

This section covers what the installer changes and when, the two choices you cannot change
afterwards, and what the machine needs before an install can succeed.

### When the disk is changed

Nothing reaches your disk until you confirm on the last page before the install. Every page before
that only records an answer. You can go back to a page and find it unchanged, and if you quit, the
machine is as you found it.

There is one exception: partitioning by hand, which means dividing the disk into sections
(*partitions*) yourself. **Partition Manager…** in the window, and `Open cfdisk` in `kinstall`,
write a partition table the moment you apply it there. Under `kinstall --dry-run`, which rehearses
an install, the `cfdisk` button is disabled and the page says why, so a rehearsal writes nothing to
any disk.

### What to decide first

Settle two answers before you begin, because changing either one later means installing again:

- **The root filesystem.** The *root* is the part of the disk that holds the system itself, and a
  *filesystem* is the format files are stored in. The window and `kinstall` both offer ext4,
  btrfs, xfs and f2fs. See [The root filesystem](#the-root-filesystem).
- **Whether the system is encrypted.** Encryption is applied when the partition is created, so it
  cannot be added to or removed from an existing install. See
  [Encrypting the root](#encrypting-the-root).

If you want to keep another operating system on the disk, make room for KDOS before you start: the
installer uses free space and never shrinks a partition. See [Beside another
system](#beside-another-system).

### What you need

- **Administrator rights.** The live account is an administrator, and the window asks nothing more
  on the live medium. `kinstall` runs with `sudo`, the command that runs another command as the
  administrator.
- **A target disk that is not the medium you booted from.**
- **A disk large enough.** [How large a disk](#how-large-a-disk) below gives the two sizes that
  matter.
- **Secure Boot off in the firmware.** With it on, the firmware refuses the medium itself, with a
  message such as `Access Denied`, `Secure Boot Violation` or `Invalid signature`, and nothing of
  KDOS appears (see [Known gaps](../06-reference/known-gaps.md#secure-boot-is-not-supported)). If
  Windows is on the same computer and uses BitLocker, find its recovery key before you change the
  setting: Windows asks for the key at its next start after Secure Boot is turned off. It is
  usually saved in the Microsoft account, at `account.microsoft.com/devices/recoverykey`.
- **A network**, if you choose native groups, and for any firmware this machine needs that the
  medium does not carry. (Firmware in this sense is the small programs some devices, such as
  Wi-Fi cards, need loaded into them before they work.) Without a network the install completes,
  records the groups, and says to run `sudo kdos firmware sync` after the first boot. From an
  account that is not an administrator the command is `su -c 'kdos firmware sync'`, with root's
  password.

The installer checks each of these and names the one that failed. Memory it reports and never
refuses: the installer runs in the live system, which needs 4 GB, and on a machine under that the
Welcome page says so and the install goes on (see
[Known gaps](../06-reference/known-gaps.md#a-machine-under-the-memory-minimum-has-been-measured-only-in-a-virtual-machine)
for what such a machine does). To install in a virtual machine, set the
machine up as in
[Try it in a virtual machine first](getting-started.md#try-it-in-a-virtual-machine-first),
VirtualBox's type, graphics controller and disk controller included.

### How large a disk

Two sizes matter.

**The least the installer accepts** is the payload plus 768 MiB plus 2 GiB:

- The *payload* is the live tree as the installer walks it. It counts every name of a hard-linked
  file (one file that appears under several names), so it is somewhat more than the *install size*
  the Welcome page shows, which is what the copy actually writes.
- The 768 MiB holds the boot partitions and the copy's metadata.
- The 2 GiB stays free after the install, for the filesystem's reserve, its journal, the logs and
  the first logins.

A smaller disk is refused, and the refusal gives both figures in MiB.

A live session that holds a container store (the container images the session has pulled or built
for boxed applications) adds it to the install size. The Welcome page gives the split, such as
`6.5 GiB — 4.6 GiB system and 1.9 GiB boxed-app store`. The system alone is copied when the store
is left out: unticked, under an account not named `kdos`, or on an OEM install (see
[the alien app library](#the-alien-app-library)).

**The least for two copies of the system** is about 30.5 GiB with the default 4 GiB swap and
26.5 GiB with none. Two copies are the default layout, and they are what lets an update be undone
(see [A/B root slots](#ab-root-slots)). Each copy is at least 11 GiB, half again the install, or 30%
of the disk past the swap, whichever is largest, and a home of at least 4 GiB sits beside them. A
disk smaller than that is installed with one copy and cannot undo an update. The window's Disk page
says beside each disk which it gets. `kinstall --dump probe` prints both figures for the medium in
hand (with `--json`, as `need_bytes` and `ab_need_bytes`).

Two more things use the system copy's room:

- Native groups chosen on the Applications page, and every program installed later, are written
  into the system copy and use its room to grow. A machine meant to carry much of the native
  catalogue wants a larger disk than the minimum.
- On a disk that gets one copy the swap must fit beside the install too. *Swap* is disk space the
  system uses as extra memory. A swap too large is refused before anything is written, and the
  refusal names the largest size that fits (see [Swap](#swap)).

### What gets installed

The base, with the core KDE applications and Firefox ESR, is always copied. Everything else is
optional, chosen as groups on the Applications page (see [8. Applications](#8-applications)):

- **Native groups** are downloaded ready to run from the release's *package server* (the binary
  host, which holds the release's packages ready-built) into the new system while it installs. The
  [offline media](../03-architecture/packaging.md#the-offline-media), the full offline ISO and a
  stick with the application volumes, carry the packages themselves, so with one of them they
  install with no network. Open such a stick in the file manager before you start the installer. On
  a medium that names no package server,
  or with no network to reach one, they are only recorded. `sudo kdos update install --pending`
  installs them once a package server answers (`su -c 'kdos update install --pending'` from an
  account that is not an administrator).
- **Boxed groups**, from the application catalogue, are recorded on the new disk and built after
  the first login.

## Installing from the desktop

The **Install KDOS** window is the installer most people use. It asks its questions a page at a
time, shows you a summary, and starts the install only when you press **Install…** and confirm.

You can start it from three places: its icon on the live desktop, the Welcome tour's live page, and
the application menu (Kickoff) under System. On the live medium it starts, and can open Partition
Manager, without asking for a password, because a permission rule for the live session allows it.
That rule is written onto the live medium at every boot and is never copied to an installed
system.

The window does none of the installing itself. It asks `kinstall` what this machine holds. When
you confirm, it runs `kinstall` as root (the administrator account), hands it your answers,
passwords among them, on its standard input (the channel a program reads its input from), and
reads its progress back. The window and `kinstall` therefore cannot disagree about what an install
does, and the Summary page shows `kinstall`'s own plan for your answers. The exact commands are in
[kinstall](../04-programs/kinstall.md).

The pages are listed down the window's side, in order, as a boot log lists its steps: `[ OK ]`
beside a page you have answered, `[ .. ]` beside the one shown and `[    ]` beside the ones ahead.
Click a page you have already answered to go back to it.

The window wears KDOS's terminal look, in the colours of your accent: headings, facts and the
console are in the fixed-width font, each page's heading reads as a prompt (`> Disk`), and facts
are listed as a system-information tool lists them, a key and its value on each line.

Every page works from the keyboard alone:

- `Tab` and `Shift+Tab` move between controls.
- `Space` chooses a row or ticks a box.
- The arrow keys move between the accent cards on the Look page.

The focused row or card is framed in the focus colour. Each page's keys are in
[kinstall](../04-programs/kinstall.md#the-graphical-installer).

The pages, in order, and what each one shows or asks:

**Welcome**

- The KDOS banner and the release's name, such as `KDOS 0.3 — Winter edition`, in block letters
  drawn with text characters. A screen too narrow for the installer's smallest window leaves the
  banner out.
- Which release goes on the disk, such as `This installs KDOS 0.3.`, in the form `kdos version`
  and the boot splash use.
- The time zone, from tzdata's list with UTC first. (tzdata is the standard database of the
  world's time zones.) Type part of a name to narrow the list. A single match is chosen, and the
  local time there is shown. A filter that leaves the chosen zone out keeps it chosen until you
  pick a match, and the line under the list says so: `No zone matches the filter; <zone> stays
  chosen.` or `<zone> is not among the matches; choose one to change it.`
- What the installer measured about this machine, beside the banner under *This computer*: CPU,
  Memory, Disks (how many of the disks it found can take the install), Boot (the firmware) and
  Install size.
- *What works on this computer*: Wi-Fi, Bluetooth, sound, camera and the rest, each `Works` or
  with what is wrong. When a device lacks firmware, a warning says how to get it. This stops
  nothing; it tells you before the disk is touched.
- A Secure Boot warning, when Secure Boot is on. The installer can only be running with it on when
  a boot manager that skips the firmware's check started it. The Boot line then ends
  `, Secure Boot on`, and the warning says the installed computer will not start until Secure Boot
  is turned off in the firmware setup.
- A memory warning, on a machine that reports less than 2.75 GiB, the line under which the boot
  splash fails its `MEMORY` stage: the computer has less than the 4 GB KDOS needs, and when memory
  runs out KDOS closes the largest application. **Next** is not held back by it.
- **Next** waits until some disk can take the install. When none can, as on a laptop whose only
  disk in sight is the stick you started from, the page says why, such as
  `No disk here can take the install: /dev/sda is the medium this runs from.`

**Keyboard**

- The keyboard layout, found with a search field by its English name, and its variant. A search
  that matches nothing says *No layout matches*.
- The console keymap for the layout is chosen for the text consoles: the one that types the most of
  the layout's characters on the same keys. (A *keymap* is the table that says which character
  each key types.)
- The choice switches the live session to that layout at once, with US kept second. The names and
  passwords you type on the later pages therefore hold the same characters the same keys will type
  at the installed machine's login screen.
- The **Test** field, *Type here to try the layout*, is for trying the keys and keeps nothing.

**Disk**

This page asks four things in turn: which disk, how to lay it out, which root filesystem, and what
swap.

*Which disk.* The page lists every disk by model, size and device. Under each it says what the disk
holds, so that you can tell two disks of one size apart:

- its partitions, by type, label and size;
- what covers the whole disk, such as `LVM physical volume (volume group kdos)` (a partition that
  is an LVM physical volume is named by its group the same way) or, on a written KDOS stick,
  `ISO 9660 image “KDOS_0_3” on the whole disk, 1.7 GiB`;
- a Ventoy stick's small boot partition, as in
  `Holds: exfat “Ventoy” 8.0 GiB, Ventoy's boot partition 32.0 MiB` (Ventoy is a tool that starts
  a computer from image files copied onto a USB stick);
- or `Empty`.

A disk that cannot be chosen says why on its row: it is the medium you started from, it holds a
copy of that medium (`holds a copy of the medium this runs from`: the two cannot be told apart),
it is read-only, or it is too small (its size and the least the install needs).

When only one disk can take the install it is chosen for you. **Look Again** looks for disks
again after you attach one. On the live medium it looks as root, which also activates the LVM
volume groups of a disk attached after the boot. (LVM is Linux's logical volume manager; see
[5. Layout](#5-layout).)

*The layout*, one of three:

- **Erase the disk and install KDOS**, with **Two system slots** ticked. A *slot* is one copy of
  the system; see [A/B root slots](#ab-root-slots).
  - A line says whether this disk holds two. When it holds only one, a warning says an update
    cannot be undone. Left ticked, the box still puts the system on an LVM volume group, so a
    second slot can be added later.
  - Erasing a disk that holds partitions adds a warning naming each one
    (`Erasing this disk destroys: ntfs “Windows” 18.0 GiB, ext4 “linuxhome” 11.0 GiB.`).
  - Erasing a disk that is itself an LVM physical volume warns that its volume group's volumes
    are destroyed.
  - Choosing a disk with no partitions selects this layout.
- **Use partitions that already exist**: choose the EFI system partition (the partition UEFI
  firmware starts a system from), whether to format it, and the root, which is always formatted.
  - A disk's only EFI system partition is chosen for you. A lone FAT partition that is not typed
    as one, which may hold data, waits for you to choose it.
  - A disk with no EFI system partition says
    `This disk has no EFI system partition: make one with Partition Manager, or erase the disk.`
    and its list is disabled.
  - A disk with nothing a root can go on says so. When its LVM volumes are not active yet, it says
    that Look Again activates them.
- **Partition Manager…** opens KDE Partition Manager. When it closes, the disks are looked at
  again. The page turns to the existing partitions if the chosen disk now holds some, or stays on
  erasing it if it still holds none. If Partition Manager cannot be started, the page says so and
  the layout is left as it was.

*The root filesystem*: ext4, btrfs, xfs or f2fs.

*The swap*: none, a file or a partition, and its size.

- The existing-partitions layout offers none or a file.
- Two system slots offer none or a volume, since both slots share one swap volume.
- A swap too large for a one-slot disk is refused under the size field, with the largest size that
  fits.
- After each change to the swap, **Next** waits for the moment the check takes.

**Encryption**

- Whether to encrypt, and the passphrase twice, with a strength hint. The eye button beside the
  first field shows or hides it.
- The page names the console keymap the passphrase prompt at boot types with for the Keyboard
  page's layout (see [Encrypting the root](#encrypting-the-root)).
- When the passphrase holds a character that keymap types on another key, or cannot type, the page
  names it, and on a layout that is not Latin it warns about every passphrase. **Next** then waits
  until you change the passphrase or tick *I can type this passphrase at the boot prompt*.
- On an erased disk everything KDOS writes is inside the encrypted container. On partitions you
  made, the root is.
- A passphrase is at most 127 bytes: 127 letters a–z, fewer in other scripts, whose letters take
  two to four bytes each. A longer one is refused rather than shortened.
- A swap partition chosen on the Disk page beside one system copy is refused here: it would lie
  outside the container, with memory written to it unencrypted. Choose a swap file or none; on two
  copies the swap is inside the container.

**Account**

- Who sets the machine up. Either you give your details now, or you choose **Let the first person
  to start it set it up (OEM)**, which makes no account (see
  [Preparing a machine for someone else](#preparing-a-machine-for-someone-else)).
- Your details: your full name, user name and password (twice, with a strength hint), whether you
  are an administrator, and, on an encrypted machine, whether to log in automatically after the
  disk passphrase.
- The computer's name, and whether root is locked or has a password of its own. A root password
  gets the same strength hint as yours.

The page checks the names as you type them:

- The user name is lowercase letters, digits, `-` and `_`, starts with a letter or `_`, and is at
  most 32 characters. A name the system already uses is refused: every account and group of the
  system, such as `root`, `wheel`, `avahi` or `postgres`, including those of programs installed
  later.
- The computer's name is letters a–z (no accented letters such as `ü`), digits and dashes, does
  not start or end with a dash, and is at most 63 characters. Left empty, the page asks "Give the
  computer a name."
- The full name is at most 63 bytes and each password at most 127. A byte holds a letter a–z;
  letters of other scripts take two to four. A longer value is refused with its limit rather than
  shortened, since a shortened password is not the one you would type at the login.

**Look**

- The accent, which is the colour set the system is drawn in. Each is a card drawn in its own
  colours.
- The desk, which is how the panels are laid out. Each is shown by a small drawing of its screen
  with a line saying how it lays out the panels.

**Applications**

One list holds everything you can add, as a tree you can search:

- **KDOS applications**, the native groups, each opening onto its programs, which KDOS builds
  itself. They are downloaded into the new system during the install, or, from the full offline
  ISO or a stick with the application volumes, installed with no network.
- **Boxed applications**, the catalogue's groups, each opening onto its applications, recorded for
  after the first login. Each application names the runtime it comes with.

Tick a whole group, or open it and tick single programs; a group you have ticked only part of
shows a partly filled box. A program already in the live system says so and is installed anyway.
Every row gives its size, read from the release's package list, before you tick anything; with
no network and no package server on the medium, the sizes of KDOS applications are not known.
The installer fetches that list once, when it first looks at the disks, so a network you join
later brings no sizes to this page until you press **Look Again** on the Disk page and come back;
the install itself fetches the list either way.
Type in the search field to find a program by name or description. With the keyboard, Up and Down
move through the list, Right opens a group, Left closes it, and Space ticks.

The **Will be installed** panel beside the list (under it on a screen 1024 pixels wide, or in a
window narrower than about 1,060 pixels) shows what your choice brings. Beside the list it is as
tall as the window allows and stays in view while you scroll the list; when your boxed picks make
it taller than the window, scrolling down brings its bottom, with the totals, into view and keeps
it there. It lists every package that
will be installed, each with its size and why: picked by you, or needed by something you picked.
Each ticked row says how many more packages it brings ("+3 packages"). A program in the list that
something you ticked needs is ticked for you, says "needed by" what needs it, and cannot be
unticked while that is ticked. A program the package server does not hold is listed apart, under
*Not installed now*, with the reason; the install warns about it and records it for later. At the
bottom are the totals: the download, the size on disk, and the free space left on the new disk
after the system and your choice. A size that is not known says "unknown"; with no network and no
package server on the medium, no size is known, and the panel says so.

With the keyboard, Tab from the list moves into the panel's packages, where Up and Down, Page Up and
Page Down, and Home and End move through them, and a screen reader reads each one with why it
comes.

- When the medium names no package server, or there is no network to reach one ("No network was
  found"), the text above the list says the KDOS applications are only recorded. It gives the
  command that installs them later: `sudo kdos update install --pending` for an administrator or
  an OEM install, `su -c 'kdos update install --pending'` otherwise.
- When there is a package server but no network, **Connect to a Network…** opens the network
  settings. Once they close, the page checks again, and a network joined there makes the
  programs a download during the install.
- Whether to keep the live session's box images.

See [8. Applications](#8-applications) for both lists.

**Summary**

- Everything above as the installer plans to carry it out. The disk is named by model, size and
  device, and what will be erased is in the warning colour:
  - on the erase plan,
    `Everything on <model>, <size> (<device>) is erased when the install starts:` and the disk's
    partitions;
  - on the existing-partitions plan, the root and, when it is to be formatted, the EFI system
    partition.
- The swap and its kind (`4096 MiB, a file in the root`, `a partition` or `a volume in the group`).
- The boxed groups by description and the boxed applications picked alone by name, with how many
  applications they hold and their estimated size, recorded for the first login to build.
- The native groups by title and the ports picked alone by name, with how they arrive: "installed
  from this medium during the install", "downloaded during the install",
  "recorded; installed after the first boot once there is a network", or, on a medium with no
  package server, "recorded; this installs it once a package server answers:" and the command.
- The steps that will run, each marked `[    ]`, or `[SKIP]` for a step this install skips.
- A warning when the disk gets one system slot, and one when the system will have less than
  4 GiB free after the install.
- The **Install…** button. Its confirmation names the disk and what is on it, or the partitions it
  formats.

Answers the installer would refuse are refused on the Summary with the reason. Among them are a
reused root too small for the install, a swap that does not fit beside a one-slot install, and a
volume group named `kdos` already on another disk.

Moving through the window:

- `Alt+Left` and `Alt+Right` move back and on, as **Back** and **Next** do. Neither starts the
  install; only **Install…** and its confirmation do. The confirmation opens with **Cancel**
  focused, so `Space` or `Escape` closes it and **Install** is one deliberate `Tab` away.
- **Quit** closes the window. Once you have gone past Welcome it asks first (*Leave the
  installer?*), with **Keep Going** focused. Quit has no `Alt+Q` shortcut, because one would fire
  from inside a text field.
- While a page is incomplete, the line beside **Quit** says why. A screen reader announces that
  reason once you pause typing, and reads it as the description of **Quit** and of the disabled
  **Next** when the focus reaches them. While **Quit** has the focus its description stays as it
  was when the focus arrived, so a changing reason is spoken once, not twice.

While the install runs, the install page shows each step and its progress under one bar for the
whole install, each marked as it goes: `[ .. ]` while it runs, then `[ OK ]`, `[SKIP]` or
`[FAIL]`. The copy reads like `364 MiB of 4.1 GiB, 25 MiB/s, about 0:03:15 left`, with
`estimating time left` for its first seconds. Warnings are listed as they arrive.

Beside the steps is the console: every command the install runs (`$ mkfs.ext4 …`), what each
printed, each step as it begins (`==> Copy system`), the warnings and, if it comes to that, the
failure, in the fixed-width font as a terminal would show them.

- It keeps to the newest line. Scroll up, or press `Up`, `Page Up` or `Home` in it, to read back
  without the text moving; **Follow** or `End` returns to the newest line.
- **Maximise** lets it fill the page, with the progress bar at its top; **Restore** brings the steps
  back. In a narrow window it sits under the steps.
- **Save Log…** saves everything it received to a file of your choosing, `kinstall.log` in your
  home folder unless you pick another.
- A screen reader is told when a step begins, of each warning and of a failure, and reads the
  lines themselves only when you move through them.

**Installing with the screen reader.** When Orca is on in the live session, from the medium's
**KDOS Live (screen reader)** entry or `Meta+Alt+S`, the installed machine speaks too: its login
screen starts Orca as it appears, and your account logs in with Orca on (on an OEM install, the
account made at the first start). The plan says `screen reader on, from the login screen`. Turn
Orca off in the live session first to install a silent machine, or set `screen_reader` in an
answer file. See [kinstall](../04-programs/kinstall.md#the-screen-reader).

The last page says how the install ended, lists the warnings, and offers to restart:

- On an encrypted machine with automatic login it says the session starts after the disk
  passphrase, locked behind your password if you chose *Start the session locked*.
- When the install failed it shows `kinstall`'s reason and the console, at its last lines, so
  what ran just before the failure is in sight.
- **Save Log…** saves the console's lines, as on the install page.
- **Open the Log** opens `/var/log/kinstall.log` in the text editor.
- Cancelling the permission prompt ends with "Permission to install was not given." and no log,
  because nothing ran.

Closing the window behaves differently before and after the install starts:

- While the install still waits for permission, closing the window asks first, then cancels the
  install. Nothing has been written.
- Once the install has started, the window cannot be closed until it ends. Trying says so, and
  gives the log's path.

Only one installer window opens at a time. Starting it again brings the open one forward.

Everything the window does not ask for takes `kinstall`'s default, and the services of
[Services](#services) stay at their defaults. Use `kinstall` for any other choice.

## Running the installer

`kinstall` is the full-screen text installer. Use it when you want a choice the window does not
offer, when you work on a bare console or over a serial line, or when you install from an answer
file. Start it from a terminal on the live system:

```sh
sudo kinstall
```

`sudo` runs it as the administrator, which an install needs. On the desktop the command opens the
installer inside Konsole, the terminal window.

### On a text console of its own

A *text console* is one of the full-screen text screens Linux keeps beside the desktop, named
`tty1`, `tty2` and so on. You switch to one with `Ctrl+Alt` and its function key. There are two ways
to run the installer on one:

- Switch to the recovery login on `tty2` with `Ctrl+Alt+F2`, log in there and run `sudo kinstall`.
- Start it from Konsole on a console that has no login prompt, such as `tty4`:

  ```sh
  sudo sh -c 'kinstall < /dev/tty4 > /dev/tty4 2>&1'
  ```

  This runs `kinstall` in a root shell and connects its input and output to `tty4`. Then switch to
  that console with `Ctrl+Alt+F4`, where the installer is drawn. Konsole shows nothing while it
  runs. On the live medium `Ctrl+Alt+F1` returns to the desktop, which is the automatic login on
  `tty1`.

The redirections (`<` and `>`) sit inside the root shell because a virtual console belongs to
root. Opened by your own shell before `sudo` runs, they fail with `Permission denied` and the
installer never starts.

Choose a console nothing else is on:

- On the live medium `tty1` holds the desktop and `tty2` the recovery login.
- On an installed machine `tty1` holds the login screen, `tty2` the recovery login, and a desktop
  started from the login screen normally takes `tty3`, as [Log in](getting-started.md#log-in) lays
  out.
- `tty4` is free in both.

### The screen and the keys

Before it takes over the screen, the installer prints `kinstall: measuring the live system...` and
walks the whole live tree once to measure how much it will copy. On a large live session this takes
a few seconds.

The interface works with both keyboard and mouse:

- On a bare text console it reads the mouse directly from `/dev/input`, so clicking works with no
  mouse daemon (a background program that would otherwise supply the mouse).
- It needs a terminal of at least 62 columns by 18 rows. Below that it shows only a message asking
  for a larger one. Ctrl+Q or Ctrl+C leaves from that message, unless an install is running.
- The sidebar that lists the pages appears at 78 columns and wider. Its foot shows the accent, the
  mouse source (`evdev`, read from the kernel's input devices; `sgr`, reported by the terminal; or
  `off`) and the colour depth the installer detected.
- A page taller than the screen scrolls, and a scroll bar marks it.

| Key | Action |
|---|---|
| `Tab` / `Shift+Tab` | Move between controls |
| `↑` `↓` `←` `→` | Move inside a list or a field |
| `Enter` / `Space` | Activate, toggle, choose |
| `Alt+B` / `Alt+N` | Previous and next page; `Alt+←` / `Alt+→` too where the terminal passes them through. On a text console the kernel takes `Alt+←` and `Alt+→` to switch consoles, so the bottom bar names `Alt+B/N` |
| `Esc` | Back a page, or close the key card |
| `PgUp` / `PgDn`, mouse wheel | Scroll a page taller than the screen |
| `Ctrl+U` | Clear the field you are in |
| `Ctrl+W`, `Ctrl+Backspace` | Delete the word before the caret; `Ctrl+←` / `Ctrl+→` move by word |
| `F1` | Show or hide the key card |
| `L` | Toggle the full log on the Install page; open the log in a pager on the Done page |
| `Ctrl+Q`, `Ctrl+C` | Quit. The installer always asks first, and during an install it warns that the target is left half written |

Two safeguards keep a slip of the keys from erasing a disk:

- Every question the terminal installer asks (quit, stop the install, erase the disk, reboot)
  opens on its safe answer. `Enter` straight away keeps going, stays or goes back. `←` or `Tab`,
  then `Enter`, gives the other answer. `Esc` always gives the safe one.
- Pressing `Next` on the Summary page does not start the install. It tells you to press
  `BEGIN INSTALL`, and `BEGIN INSTALL` asks once more, naming the disk. Neither a stray
  page-forward keystroke nor a doubled `Enter` can erase a disk.

### Command-line options

These options change what `kinstall` does when you add them to the command.

| Option | Effect |
|---|---|
| `--config FILE` | Read answers from `FILE`; `-` reads them from standard input. See [Installing unattended](#installing-unattended) |
| `--save FILE` | Write the current answers to `FILE` and exit without installing |
| `--unattended` | Skip the wizard and install from the answers loaded with `--config` |
| `--events json` | With `--unattended`: draw nothing, and print one JSON event per line on standard output, as the window reads them |
| `--dry-run` | Run the wizard and the install, logging every install command and executing none. See [Looking without installing](#looking-without-installing) |
| `--dump probe` | Print the machine as the installer sees it, and exit |
| `--dump plan` | Print the steps these answers would run, and exit |
| `--dump apps` | Print the application groups, ticked as the answers have them, and exit |
| `--dump resolve` | Print the packages the chosen native groups and ports would install, what needs each and their sizes, and exit |
| `--dump look` | Print the accents and desks the answers may name, and exit |
| `--dump keymap` | Print the console keymap the disk passphrase prompt types with for the answers' layout, and the characters a passphrase on that layout would be typed differently there, and exit |
| `--json` | Print `--dump` output as JSON |
| `--payload-kb N`, `--appbox-kb N` | With `--dump` only: take `N` KiB as the size of the tree an install copies, and of the box store within it, instead of measuring. The desktop window passes the figures it has already measured |
| `--theme NAME` | Draw the installer in this accent and preselect it for the installed system: `phosphor`, `amber`, `ice`, `bone`, `norton`, `borland`, `perfect` or `paper` |
| `--no-mouse` | Keyboard only |
| `--ascii` | Draw boxes with `-`, `\|` and `+`, for terminals that cannot show line-drawing characters |
| `--version`, `--help` | Print and exit |

A few rules hold for all of them:

- An unknown option prints the usage and exits with status 1, as does a `--config` file that
  cannot be read.
- `--save` and `--dump` act before the screen is taken over and before the root check, so neither
  needs root. `--dump` still probes the machine; see
  [Looking without installing](#looking-without-installing) for what it can and cannot read
  without root.
- Every install, including a `--dry-run` rehearsal and every install the window starts, appends to
  the log `/var/log/kinstall.log`.

## The pages

This section goes through `kinstall` one page at a time: what each page asks, what it refuses, and
what the install then writes for that answer.

`kinstall` has eleven pages, always in this order.

- The sidebar marks the page you are on and the pages behind you. Click a finished page to go back
  to it. Pages ahead cannot be clicked, because nothing has checked them yet.
- `Next` runs the page's checks, and a refusal appears in the bottom line for eight seconds.
- On the Applications page the `Next` button reads `Review`, to mark the end of the questions.

### 1. Welcome

This page shows what the installer measured about this machine: the processor and its thread
count, memory, the number of disks visible, the *install size* (how much the install will copy),
and the firmware.

On a machine that reports less than 2.75 GiB of memory, the line under which the boot splash fails
its `MEMORY` stage, the memory row is drawn in the warning colour and reads, for example,
`1.9G, under the 4 GB KDOS needs: the largest application is closed when memory runs out`. It
refuses nothing.

Below that is a preflight list, a set of checks made before anything starts. Each line reads as a
pass, or, marked `!`, says what is wrong and what it costs:

| Passing | Failing |
|---|---|
| running as root | not running as root — start it with sudo kinstall |
| at least one writable disk | no writable disk — nothing to install to |
| rsync present | rsync missing — nothing can be copied |
| mkfs.ext4 and mkfs.vfat present | mkfs.ext4 or mkfs.vfat missing — the target cannot be formatted |
| Limine payload present | no Limine payload (BOOTX64.EFI, limine-bios.sys) in /usr/share/limine — the disk would not start |

Under the list, **HARDWARE** names each device with a fault, such as Wi-Fi whose firmware is not on
the medium. It stops nothing. `kdos hardware` in a terminal lists every device.

In that table `rsync` is the program that copies the system, `mkfs.ext4` and `mkfs.vfat` are the
programs that format partitions, and Limine is the bootloader, the program that starts KDOS when
the machine is switched on.

The installer checks the machine at three points:

- **On this page.** **Next** refuses when the installer is not running as root (`must run as root
  — try: sudo kinstall`) or when it found no disk at all.
- **On the Summary.** It checks every line again. While any fails, it shows that line in red above
  `BEGIN INSTALL`, the button cannot be pressed, and the bottom line reads "fix the marked Welcome
  line first", which is also what **Next** says there. A `--dry-run` rehearsal, which writes
  nothing, still runs.
- **In the install's first step.** It checks `mount`, `umount`, `mkfs.vfat`, `rsync`, the chosen
  filesystem's `mkfs` and the Limine payload (`BOOTX64.EFI` and `limine-bios.sys` in
  `/usr/share/limine`) again, and refuses before anything is written. An unattended or graphical
  install, which has no Welcome page, therefore stops there too. On a machine that booted in
  legacy BIOS mode it also checks for the `limine` program.

The two disk figures on the page count different things:

- The disk count at the top counts every disk found, read-only ones included. It leaves out loop,
  RAM, optical, zram, device-mapper, software RAID, floppy and network block devices.
- The disk line in the preflight list counts only disks the installer can write.

A machine whose only disks are read-only therefore shows the failing disk line here and is stopped
on the Disk page, which refuses a read-only disk.

The firmware line is information, never a refusal. A disk the installer partitions starts on both
firmwares whichever this machine booted as. The line can read:

- `legacy BIOS`: this machine booted that way. The install writes the BIOS boot code as on any
  machine, and a failure to write it stops the install, because this machine has no other way to
  start the disk. Reusing partitions on a GPT disk (one whose partition table is a GUID partition
  table) needs a BIOS boot partition on it; see [The reuse plan](#the-reuse-plan).
- `UEFI  (32-bit firmware)`: a 64-bit processor with 32-bit UEFI firmware, as on some early Atom
  tablets. The firmware boot entry then names the 32-bit EFI loader.
- `(Secure Boot enabled)`: shown only where something started the installer past the firmware's
  check, such as a boot manager that skips verification (Ventoy's secure-boot mode); a firmware
  that enforces Secure Boot refuses the medium before the installer runs. The install completes,
  but the installed machine will not start until you turn Secure Boot off in firmware setup.
  Limine's EFI loader is unsigned and KDOS enrols no keys; see
  [Known gaps](../06-reference/known-gaps.md#secure-boot-is-not-supported).

### 2. Keyboard

This page chooses the console keymap, the table that says which character each key types on the
text consoles. The login screen and the desktop follow the same choice.

The list holds every map under `/usr/share/keymaps` and `/usr/share/kbd/keymaps`, with a filter
box because the list is long. Moving through the list applies each map with `loadkeys`, the
command that loads a keymap, so you can try it in the box beside the list. On an image without
`loadkeys` the preview is skipped, the page says so, and the choice is still saved.

The install writes the choice to `/etc/keymap`. `kdos-getty`, the program that runs the login on
each text console, loads that file on every console.

For the login screen and the desktop, the install leaves the graphical layout unset. The machine's
locale service, `kdos-settingsd`, reads an unset layout as "the layout nearest the console
keymap":

- `uk` becomes `gb`;
- `sg` becomes `ch`;
- `dvorak` becomes `us` with the `dvorak` variant;
- most other names are cut to their first two letters.

The login screen takes its layout from that service before anybody types, and every session starts
with it.

An answer file, or the window's Keyboard page, can name the graphical layout itself (`xkb_layout`,
`xkb_variant`). The console keymap is then the one that types the most of its characters on the
same keys. You can change the layout later on
System Settings' Keyboard page.

### 3. Time

This page asks for a time zone by name. The zone sets the clock, and its country also sets the
formats for dates and numbers and the Wi-Fi country.

The list is tzdata's `zone1970.tab` sorted by name, from `Africa/Abidjan`, with a filter box. A
filter that matches nothing says "(no zone matches the filter)". The page shows the chosen zone and
the current local time there beside the list. A zone name too long for the list ends in `…`. An
image with no zone data offers `UTC` alone.

**The clock.** The install records the zone in two places that always agree:

- `/etc/localtime` becomes a symbolic link (a file that points at another file) to the zone file;
- `/etc/profile.d/20-timezone.sh` exports `TZ=':/etc/localtime'`.

The leading colon makes the C library, the system library every program uses, read that same
file, so the link and the variable cannot describe different rules. The hardware clock is left as
it is. If there is no zone file for the name you picked, the install log says so and the machine
keeps UTC. System Settings' Date & Time page, and `kdos timezone`, change the zone later the same
way.

**The formats.** The zone's country also sets how dates, times, numbers, currency, units and paper
sizes are written, in English. `Europe/Berlin` gives a 24-hour clock, day-first dates, metric
units, A4 and the euro.

- The install writes it to `/etc/xdg/plasma-localerc` as `LANG=en_<country>.UTF-8`, so it holds
  for every account. System Settings → Region & Language changes it for yours.
- A country for which Qt, the toolkit the desktop is built with, has no English locale (a named
  set of such formats) keeps the United States' formats, and UTC writes nothing.
- Changing the zone later leaves the formats as they are.

**The Wi-Fi country.** Each country allows different radio channels and power, and the kernel
calls that set of rules the wireless regulatory domain. The installer looks up the zone's country
in tzdata's `zone.tab` and writes it to `/etc/modprobe.d/kdos-regdom.conf` as that domain
(`options cfg80211 ieee80211_regdom=<country>`). Without it the radio stays in the restrictive
"world" domain, with the 5 GHz channels that need radar detection closed and transmit power capped.
A zone with no country, such as `UTC`, writes nothing.

### 4. Disk

This page asks which disk to install on, and nothing else. Each row shows the device, its size,
its connection type and its model. The first disk that is neither the boot medium, a copy of it,
nor read-only is selected when you arrive.

Below the list, the disk's current partitions are drawn as a bar in proportion to their sizes and
listed with their size, type, label and mount point, so you can see what is about to go. Each
segment of the bar carries the number of its partition. The ESP (the EFI system partition, which
UEFI firmware starts a system from) is drawn in the warning colour, and free space shows as shade.
Under that are the disk's capacity and what this install needs.

The page refuses four kinds of disk:

- The medium you booted from, marked `[boot medium]`, because installing onto it would pull the
  running system out from under the installer.
- Another disk holding a copy of that medium, marked `[medium copy]`, because nothing tells the
  two apart.
- A read-only disk.
- A disk smaller than the payload plus 768 MiB plus 2 GiB:
  `<disk> holds <X> MiB; the install needs at least <Y> MiB`.

### 5. Layout

This page decides how the chosen disk is used. It asks for the plan, the root filesystem, swap,
the two system slots and encryption. The slots are on LVM, Linux's logical volume manager, which
divides a partition into resizable volumes.

| Plan | What happens |
|---|---|
| Erase the whole disk | A new GPT (GUID partition table): a 512 MiB EFI System Partition (ESP), a 1 MiB BIOS boot partition, a swap partition if you asked for one without the two slots, then the rest |
| Install beside what is there, in free space | New partitions in the largest unallocated space on the disk: a 512 MiB ESP of KDOS's own, a swap partition if you asked for one without the two slots, then the rest. Every partition already on the disk is kept as it is. It needs a GPT disk and a machine started in UEFI mode |
| Use partitions that already exist | You choose the ESP and the root; every other partition on the disk is left alone and the Partition step is skipped. The root can be a partition or an existing LVM logical volume, and whichever you choose is always reformatted |
| Partition it myself | `Open cfdisk` hands the screen to `cfdisk`. Create an EFI System partition and a Linux partition, and a 1 MiB partition of type *BIOS boot* for the disk to start on legacy BIOS too; write the table and quit. The installer rereads the disk and switches to the reuse plan, where you assign the ESP and the root |

The four plans are called the erase plan, the beside plan, the reuse plan and partitioning by hand
in the rest of this chapter.

You choose the root filesystem on every plan. A filesystem whose `mkfs`
tool (the program that formats a partition with it) is missing from the image is still listed,
labelled `no mkfs on this image`, and the install refuses it before writing anything.

#### The erase plan

The erase plan gives the whole disk to KDOS. The page offers swap, the two slots and encryption,
and draws what will be written: the partitions and volumes by name and size, as a bar and as a
list in matching colours.

- The ESP is always partition 1, the BIOS boot partition 2, a swap partition 3 when there is one,
  and the rest the last.
- The last partition is drawn in the accent colour. With two slots it splits into slot A in the
  accent colour, slot B shaded, the swap volume and the shared home.

The BIOS boot partition holds no filesystem. It is the raw space Limine's legacy-BIOS stage is
written into, and it is what lets the disk start on both firmwares.

#### Swap

Swap is disk space the system uses as extra memory. It can be a file on the root filesystem, a
partition of its own, or none. The size starts at 4096 MiB, and the page shows how much RAM the
machine has beside it. With the two slots, the swap is a volume of its own that both slots use,
whichever of file or partition you picked.

To be able to hibernate the machine, make the swap at least as large as that RAM; a smaller one
leaves Sleep only (see [Hibernation](../03-architecture/boot-and-init.md#hibernation)).

Beside one root the swap takes room the install needs. On the erase plan without two slots the
disk must hold the payload, 768 MiB, the 2 GiB the system keeps free, the swap, and 32 MiB more on
LVM or with encryption. The rules that follow from that:

- A swap that does not fit is refused before anything is written, with the largest size that
  does, rounded down to a multiple of 256 MiB:
  `a 4096 MiB swap does not fit beside the install on /dev/sda: make it at most 2048 MiB, or none`.
  (That example is a 10 GiB disk on LVM with a payload of 5,347,738 KiB; the largest size moves
  with the payload of the medium.)
- With less than 256 MiB of room, the smallest size the graphical installer's field takes, the
  message ends `…: choose no swap` instead, as it does on an 8 GiB disk with the same payload.
- When the system will have less than 4 GiB free after the install and its swap file, the Summary
  warns `The system will have <N> free after the install: too little for application groups or
  boxed apps`. The install still goes ahead.
- The swap file is made before `fstab` names it. When it cannot be made whole, the partial file is
  deleted, the install goes on with a warning that the machine has no swap, and `fstab` has no
  swap line.

#### LVM

`Two system slots for safe updates (LVM)` is ticked by default. It gives the machine two copies of
the system, slots A and B, so that an update is written into the copy you are not running and can
be undone; [A/B root slots](#ab-root-slots) explains how.

LVM uses three terms. A *physical volume* is a partition handed to LVM, a *volume group* is the
pool of space made from physical volumes, and a *logical volume* is a resizable piece of that pool
that holds a filesystem. The checkbox makes the rest of the disk the single physical volume of a
volume group named `kdos` and lays it out for A/B updates:

| Volume | Holds |
|---|---|
| `kdos/root_a` | Slot A, the system you boot first |
| `kdos/root_b` | Slot B, a copy of slot A, where the first update is written |
| `kdos/swap` | The swap, used by both slots |
| `kdos/home` | Everything left: `/home` for both slots, with the pack store beside the homes |

**How large each slot is.** Each slot is half as large again as the install or 30% of the disk
the swap leaves, whichever is larger. The figure is rounded up to a whole GiB and is never under
11 GiB: room for the next release with the largest native group, `office`, and about 2 GiB to
spare. With the default 4 GiB swap:

| Disk | Each slot | Home |
|---|---|---|
| 40 GiB | 11 GiB | 13.5 GiB |
| 256 GiB | 76 GiB | 99 GiB |

**What else uses a slot.** The programs you install go into the slot as well, with their
downloaded packages kept beside it for the next update's deltas (a *delta* is a download that
holds only what changed). The slot is therefore not sized for every native group at once:

- A 31 GiB disk gets two 11 GiB slots, and the fresh system leaves about 5.6 GiB free in the
  running one.
- Prebuilt, the 27 native groups are from 2 MiB to 2.7 GiB to download and from 9 MiB to 3.6 GiB
  unpacked, 6.8 GiB and 17.3 GiB all together.
- With its downloads kept beside it, `games` takes 6.2 GiB of the slot and `science` 4.6 GiB, so
  on that 31 GiB disk `games` does not fit beside the system and `science` fits alone.
- Every other group takes 3.4 GiB or less, and they fit one or a few at a time.

**When two slots do not fit.** On a disk where two slots, the swap and a 4 GiB home (plus the live
container store, when it is copied) do not fit, `root_a` takes the whole group with the home on
it. There is no second slot, and the page and the Summary say so in a warning. See
[A/B root slots](#ab-root-slots) for what the layout does.

**With encryption.** With encryption on as well, the volume group sits inside the encrypted
container, so one passphrase opens both slots, the home and the swap.

**What the page refuses.** The page refuses LVM in two cases:

- On an image without the `lvm` tool.
- When a volume group named `kdos` already has any part of itself on another disk, because
  creating the new group would then fail after this disk had been erased. The message is `a volume
  group named kdos is already on another disk — rename it with vgrename, or untick Two system
  slots`. The window's Summary refuses it too. Rename the old group with `vgrename`, or untick the
  slots.

**After the install.** When an install on the erase plan finishes, the new disk's group is
deactivated and its encrypted container closed, so the disk can be unplugged or looked at again.

Unticked, the erase plan makes one plain root partition. How the installed machine finds a root on
a logical volume at boot is in
[Activating volume groups](../03-architecture/boot-and-init.md#activating-volume-groups).

#### Encryption

Encryption scrambles what is on the disk so that it can be read only after a passphrase is typed
when the machine starts. `Encrypt the root filesystem (LUKS2)` puts LUKS2, the standard Linux
disk-encryption format, on the root. On the erase plan with the two slots it goes on the whole
volume group.

Tick the checkbox and two passphrase fields appear. They must match, and a passphrase is at most
127 bytes. An image without `cryptsetup`, the tool that sets LUKS up, is refused on this page, and
so is a dedicated swap partition beside one root, which would sit outside the encrypted container
with memory written to it in the clear; a swap file, or the two slots' swap volume, is inside it.

The checkbox is drawn on the erase and beside plans only, because encrypting a partition destroys what is on
it and the reuse plan exists for people who are keeping something. The tick, though, is kept if
you then switch to the reuse plan, or pick *Partition it myself*, which switches to the reuse plan
after `cfdisk`. The root you choose there is then encrypted, destroying what was on it, although
the reuse plan shows no checkbox. The Summary's `encryption` line says so. If you do not want
that, untick encryption on the erase plan before you switch.

An encrypted install of the two-slot layout has been booted in a virtual machine, on UEFI and on
BIOS firmware; the one-root layout and physical hardware have not. See
[Known gaps](../06-reference/known-gaps.md#an-encrypted-root-has-been-booted-only-on-the-two-slot-layout-in-a-virtual-machine).

#### The reuse plan

The reuse plan installs into partitions that already exist and leaves the rest of the disk alone.
The page shows two lists, the ESP and the root, and a checkbox to reformat the ESP as FAT32.

- **The reformat checkbox** starts ticked. Untick it when another operating system boots from the
  same ESP, or reformatting erases that system's boot files.
- **The root list** shows the disk's partitions, then every LVM logical volume on the machine,
  named `vg/lv`. The installer activates every volume group when it starts, so volumes on this
  disk appear.
- **Thin and cached volumes**, two special kinds of LVM volume, are offered as ordinary volumes,
  and the initramfs (the small system the kernel starts first, which finds and mounts the root)
  carries `thin_check` and `cache_check` for them. Their internal volumes are not listed.

Plain, encrypted, thin and cached LVM roots, and a volume group over two disks, have been booted
in a virtual machine, and none on physical hardware; see [Known
gaps](../06-reference/known-gaps.md#a-root-filesystem-on-lvm-has-been-booted-only-in-a-virtual-machine).

The reuse plan refuses as the root:

- the ESP you chose, or any partition typed as an EFI system partition;
- an LVM physical volume (choose one of its logical volumes instead);
- a partition or volume that something else holds open, such as an open encrypted container or an
  active volume group;
- a partition smaller than the install and the 2 GiB the system keeps free, together with the
  swap file when the install makes one (`<root> holds <X> MiB, smaller than the <Y> MiB this
  install and its swap file needs with 2048 MiB left free`).

It also refuses:

- the disk's BIOS boot partition, as either the ESP or the root;
- a partition whose device node points at another device, such as Ventoy's boot partition
  (`/dev/sda2 is mapped to ventoy — it cannot be written`), as either;
- an ESP something holds open;
- an ESP you chose not to reformat that holds no FAT filesystem.

The window's lists offer only what these rules allow. An ESP is a partition typed as one or
holding FAT. The root list leaves out ESPs, the BIOS boot partition and physical volumes. Neither
list holds a remapped partition.

These rules are `kinstall`'s own. The page, the window's Summary, an unattended run and the
install's first step all ask them, so no route takes a target another refuses.

**Which firmwares the disk starts on.** The page says this under the lists. It depends on the
disk's partition table, which is either GPT (the GUID partition table) or the older MBR:

- A GPT disk with a partition of type *BIOS boot* gets Limine's legacy-BIOS stage in it. The disk
  starts on UEFI and on legacy BIOS.
- A disk with an MBR (dos) partition table gets it after the boot sector. The disk starts on UEFI
  and on legacy BIOS.
- A GPT disk with no BIOS boot partition starts on UEFI only, because this plan makes no
  partition. On a UEFI machine the page says so. On a machine that booted in legacy BIOS mode the
  page refuses the plan, because the result could not start there. Add a 1 MiB BIOS boot partition
  with *Partition it myself*, or erase the disk.

**Slots and swap.** The reuse plan installs one slot. A software RAID array and an opened LUKS
container are not offered as the root.

In `kinstall` the reuse plan shows no swap choice. The swap setting it installs with is the one
the erase plan last showed, which is a 4096 MiB swap file unless you changed it. A swap
*partition* is only created by the erase and beside plans, so on the reuse plan that setting installs no swap
at all, and the Summary and `--dump plan` say `none`.

The window's existing-partitions layout offers only no swap or a file, and turns a swap partition
chosen before into a file.

#### Beside another system

This section is for keeping Windows or another Linux on the same disk as KDOS. **Install beside
what is there, in free space** adds KDOS's partitions in space no partition uses. It writes nothing
to any partition already on the disk, the Windows ESP included, and it never shrinks one: only
Windows itself resizes a Windows partition safely, and only Windows can while BitLocker is on.

1. **Back up the other system.** The disk's partition table is about to change.
2. **Make room in Windows.** Right-click **Start**, open **Disk Management**, right-click the `C:`
   partition and choose **Shrink Volume…**. Leave what it frees as *Unallocated*: do not make a new
   volume in it. Windows offers less than the free space when files it cannot move lie in the way.
   - *With BitLocker.* Shrinking works while the drive is unlocked, which it is whenever Windows is
     running. Find the recovery key first, at `account.microsoft.com/devices/recoverykey`: turning
     Secure Boot off, which KDOS needs, makes Windows ask for it once.
   - *Another Linux.* Shrink its partition with its own tools, or with **Partition Manager…** on the
     Disk page.
3. **Shut Windows down fully**: in a Command Prompt run as administrator, `shutdown /s /t 0`.
   Otherwise Windows' Fast Startup leaves its volumes hibernated.
4. Turn Secure Boot off in the firmware setup, and start the KDOS medium in UEFI mode.
5. Choose the disk and **Install beside what is there, in free space**. The page says how large the
   free space is and whether it holds two system slots. When there is too little it says so, and on
   a disk with Windows it repeats step 2.

The result is the machine the erase plan makes, inside the free space: two system slots when the
space holds them, and encryption if you ask for it. Only the largest unallocated space is used, so
smaller ones stay as they are.

The plan is refused on a dos (MBR) disk, on a machine started in legacy BIOS mode, and on a disk
whose partition table is damaged or changed after the installer read it. The [reuse
plan](#the-reuse-plan) covers those that can take KDOS: make the partitions first and choose them.

If the install fails after the partitions were made, **Retry step** goes on with them. Leaving the
installer instead takes them out again, and the disk is as it was. The table from before the install
is kept on the installed system as `/var/lib/kdos/partition-table-before.sfdisk`.

**Starting the other system.** The Limine menu lists it after the KDOS entries. The installer
searches the KDOS ESP and every other ESP on a GPT disk for another system's loader (Windows Boot
Manager, or a distribution's shim, GRUB, systemd-boot or rEFInd) and writes an entry that starts it.
A system installed later, or one removed, gets or loses its entry when you run `kdos-bootctl
loaders` as root. A machine with two root slots also looks again at the first confirmed boot after
each update. The firmware's own boot menu lists both as well.

**The clock.** KDOS keeps the computer's hardware clock in UTC, and Windows keeps it in local time,
so each sets it wrong for the other. Tell Windows to use UTC: in a Command Prompt run as
administrator, on one line,

```
reg add "HKLM\SYSTEM\CurrentControlSet\Control\TimeZoneInformation" /v RealTimeIsUniversal /t REG_DWORD /d 1 /f
```

#### Taking KDOS off a Windows machine

On UEFI, KDOS leaves these behind on a disk it shares with Windows: a firmware boot entry named
`KDOS`; on the ESP, the folder `EFI\kdos`, the files `limine.conf` and `limine-bios.sys` (Limine's
second stage for a legacy BIOS boot), its own copy of the removable-media loader
`EFI\BOOT\BOOTX64.EFI`, and `EFI\BOOT\BOOTIA32.EFI`, the same loader for 32-bit firmware, which
is written whatever the machine's firmware is; and its root partition, plus the ESP or *BIOS boot*
partition you made for it, if you made one. The beside plan gives KDOS an ESP of its own, so all of
those files are on it and Windows' ESP holds none. To give the disk back to Windows:

1. Start Windows, from its entry in KDOS's boot menu or from the firmware's boot menu.
2. In a Command Prompt run as administrator, `bcdedit /enum firmware` lists the firmware's boot
   entries; delete the one described `KDOS` with `bcdedit /delete {its identifier}`.
3. `mountvol S: /s` mounts the ESP as `S:`. Delete the folder `S:\EFI\kdos` (`rmdir /s /q
   S:\EFI\kdos`) and the files `S:\limine.conf`, `S:\limine-bios.sys` and
   `S:\EFI\BOOT\BOOTIA32.EFI` (`del`), then put Windows' own loader back as the removable-media
   one:
   `copy S:\EFI\Microsoft\Boot\bootmgfw.efi S:\EFI\BOOT\BOOTX64.EFI`. `mountvol S: /d`
   unmounts it. Skip this step if KDOS had an ESP of its own, which goes in the next step instead.
4. In Disk Management, delete KDOS's root partition (`KDOS`), its swap partition if it has one, and
   its own ESP (`KDOS EFI`) or *BIOS boot* partition if it had one, then extend the Windows partition
   into the free space.
5. To turn Secure Boot back on, do it in the firmware setup; with BitLocker, Windows may ask for
   the recovery key once more.

### 6. Accounts

This page names the computer and sets up who can log in to it. Its fields are:

- **Hostname**, the computer's name on a network: letters a–z, digits and dashes, not starting or
  ending with a dash (`letters a–z, digits, inner -`).
- **Who sets it up**: *Set up my account now*, the default, or *Let the first person to start it
  set it up (OEM)*, which makes no account and hides the fields below; see
  [Preparing a machine for someone else](#preparing-a-machine-for-someone-else).
- **Full name and user name**: the user name is lowercase letters, digits, `-` and `_`, and starts
  with a letter or `_`, never a digit or `-`, at most 32 characters, and not a name the system
  holds. The full name is UTF-8 of at most 63 bytes, with no colon or control character. A value
  over its limit is refused with the limit named, never shortened.
- **Password**: required, typed twice, with a strength meter that rates it by length alone, as the
  desktop's installer does: under 8 characters `short`, 8 to 15 `fair`, 16 and over `long, good`.
- **Administrator**: ticked by default.
  - Ticked, the account is in the `wheel` group, the group of administrators, and can use `sudo`
    and the administrator's actions in System Settings and Discover.
  - Unticked, the account is taken out of `wheel`. It still has the desktop, and can suspend,
    power off, reboot, connect to networks and mount removable media, because those are granted to
    whoever is at the machine rather than to a group.
  - `sudo` refuses an account that is not an administrator. The installer's warnings and the first
    login's notices therefore name `su -c '<command>'` with root's password instead, and the
    install then needs a root password.
  - `su -c 'usermod -aG wheel <name>'`, or System Settings → Users after root's password, makes it
    an administrator from its next login (see
    [Users and groups](administration.md#users-and-groups)).
- **Login**: on an encrypted root, *Log in automatically after the disk passphrase*, and under it
  *Start the session locked*, unlocked with this password, ticked by default. On a plain root the
  page says the login screen asks for the password, and offers nothing.
- **Lock the root account**: ticked by default. Root is the built-in administrator account, and
  locked means nobody can log in as it. Unticked, you set a root password, typed twice.

Root locked together with a non-administrator account would leave nobody able to gain privileges,
so `Next` refuses that combination.

**Automatic login.** The login screen asks for your password on every installed machine but one:
an encrypted machine whose account chose automatic login. The passphrase typed at boot already
asks who is at the machine, so the session then starts by itself. With *Start the session locked*
it starts behind the lock screen, which takes the account's password.

The choice is written to `/etc/sddm.conf.d/kde_settings.conf`, the file System Settings' Login
Screen page edits too, so either can change it later. With automatic login the password store,
KWallet, has no login password to open with, and asks for its own the first time a program stores
a secret.

**Root's login on the installed machine.** Two things about the live image's root account do not
reach the installed machine:

- The serial console `ttyS0` asks for a login on the installed machine. The live image logs root
  in there with no password, and the installer removes that from the installed copy of
  `/etc/inittab`.
- The live image's root password is never carried over. The root entry in `/etc/shadow` is always
  rewritten, locked or with the password you set, and the backup copies `/etc/passwd-`,
  `/etc/shadow-` and their kin are not copied.

**The user name.** The live account is called `kdos`, and a user name other than `kdos` is a real
rename. The installer rewrites:

- `/etc/passwd` (name, full name and home directory);
- `/etc/group` (the membership lists and the primary group's name);
- `/etc/shadow`;
- the owner of the `/etc/subuid` and `/etc/subgid` ranges that rootless containers use.

It moves `/home/kdos` to the new name.

### 7. System

This page has four settings: the accent, the desk, the live container store, and which services
start at boot.

#### Accent

The accent is the set of colours the system is drawn in. There are eight accents, and the
installer repaints itself in the one you select, so you choose by colour rather than by name. The
installed machine's desktop, login screen, lock screen, splash, boot menu and text consoles all
start in it. See [Theming](theming.md).

#### Desk

The desk is how the first login lays out its panels. There are three:

- *KDOS*: one bottom panel with the menu, the tasks, the meters, the tray and the clock.
- *Dock*: a top bar and a floating dock.
- *Tiling*: a top bar, with windows tiled as they open.

The graphical installer draws each beside its name in the colours of the running theme: a screen
with the panel along its bottom, one with the bar along its top and the dock floating below, and
one with the bar and three windows tiled side by side. See [The desks](desktop.md#the-desks);
every account can change it later.

#### The alien app library

The checkbox is `Install the alien app library`. An *alien app* is a graphical application that
KDOS does not compile itself and runs in a container instead; see
[Applications](applications.md#what-an-alien-app-is).

This checkbox, shown with its size, decides whether the boxed applications the live session
installed are copied to the disk: the live account's container store,
`/home/kdos/.local/share/containers` (the images Podman keeps), with each box's own directory and
profile and the launchers that start it. The medium ships no prebuilt container images, so the
store holds only what the live session has itself pulled or built, often nothing.

The store is copied only when your account keeps the live account's name, `kdos`. Every box in it
was made for `/home/kdos`, and Podman refuses a store moved to another home, so under any other
name it stays on the medium and the Summary says `left out: the account is not kdos`. An OEM
install makes no account, so it leaves the store out too, and the Summary says `left out: OEM, no
account yet`. Install those applications again from Discover or with `kdos app install` after the
first login.

Leaving it out does not stop you installing applications later. The natively built applications
are part of the system itself and are copied with it whatever this checkbox says.

#### Services

A *service* is a program the system starts at boot and keeps running in the background. Five
services are a choice rather than part of the system:

| Service | Name | Default |
|---|---|---|
| NetworkManager (wired, Wi-Fi and VPN) | `networkmanager` | On |
| Bluetooth | `bluetooth` | On |
| ALSA state (restore mixer levels at boot) | `alsa` | On |
| CUPS (printing) | `cups` | On |
| OpenSSH server | `sshd` | Off |

A service you turn off becomes an empty flag file `/etc/service.disabled/<name>` on the installed
machine, and the boot scripts skip it. CUPS's marker also covers `cups-browsed` and `ipp-usb`,
which only hand printers to it and run only while `cupsd` does, and with `ipp-usb` an IPP-over-USB
scanner. Any of them can be changed later with `service enable` or `service disable`; see
[Administration](administration.md#services).

### 8. Applications

This page chooses which optional applications the new system gets. It is one list of groups of two
kinds: the native groups first, marked `native`, then the boxed groups of the catalogue. The base
the installer copies, with the core KDE applications and Firefox ESR, is on the new disk whatever
you choose here; see [Applications](applications.md#where-applications-come-from).

#### Native groups

A native group is a set of native ports, software that KDOS compiles itself, that the release's
binary host holds prebuilt. The groups are read from `/ports/groups`.

None is ticked by default, since each one downloads, with one exception: the language group your
keyboard or time zone points at. Any of these ticks `lang-zh`, `lang-ja`, `lang-ko` or `lang-in`:

- a Chinese (`cn`, `tw`), Japanese (`jp`), Korean (`kr`) or Indian (`in`) keyboard layout;
- the Japanese console keymap;
- a time zone such as `Asia/Shanghai`, `Asia/Taipei`, `Asia/Tokyo`, `Asia/Seoul` or
  `Asia/Kolkata`.

The page says why ("Ticked for the Japanese keyboard"; the terminal wizard's `language` line).
Untick it if you do not want it. An answer file with a `groups` line gets only what it names.
An answer file can also pick single native ports with `ports` and single boxed applications by id
in `apps` (see [Installing unattended](#installing-unattended)).

Each row shows the group's title and how many ports it installs. Some groups have a single member
that is a *meta port*, a port that only pulls in others: `kde-games` is one, whose one member
`kde-gear-games` pulls in every KDE game. Such a group counts the ports that meta port depends on.
`kdos update groups` on a running KDOS shows the same groups with their download sizes.

| Group | Ports |
|---|---|
| `kde-games`, `kde-education`, `kde-pim`, `kde-multimedia`, `kde-graphics`, `kde-utilities`, `kde-devtools` | KDE Gear's games, education, mail and calendar, multimedia, graphics, utilities and development tools, each the Gear set of that name |
| `kde-network` | KTorrent, KRDC, Krfb, Google Drive in Dolphin, the online-account providers, Samba sharing |
| `kde-system` | Filelight, Sweeper, KFind, KSystemLog, KWalletManager, KCharSelect and the Help Center; the base already carries Filelight, KFind, KWalletManager and KCharSelect |
| `kde-artwork` | The KDE wallpaper collection and the Oxygen theme |
| `kde-extras` | Krusader, Kid3, KPhotoAlbum |
| `everyday` | LibreOffice and Thunderbird, the office suite and the mail program the ISO leaves out |
| `office` | LibreOffice, Calibre, TeXstudio, Xournal++ |
| `graphics` | GIMP and its manual, Krita, Inkscape, darktable, Blender |
| `internet` | Thunderbird, Chromium, LibreWolf, the Nextcloud sync client, Fractal |
| `multimedia` | VLC, mpv, OBS Studio, Audacity, Shotcut, HandBrake, Kodi, Easy Effects, qpwgraph, Mixxx, Subtitle Composer |
| `games` | SuperTux, SuperTuxKart, Neverball, Wesnoth, Xonotic, OpenTTD, Freeciv, Crawl, Brogue, NetHack, The Powder Toy, Chocolate Doom with Freedoom, Luanti, ScummVM, and RetroArch's menu artwork and game database |
| `science` | Octave, QGIS, Stellarium, KStars, FreeCAD, KiCad, OpenSCAD, wxMaxima |
| `development` | Rust, Go, Node.js, Zig, gdb, Valgrind, strace, LLDB, podman-compose, Cutter with Ghidra's decompiler, Godot |
| `windows` | Wine |
| `gaming` | GameMode, the MangoHud overlay, Winetricks, Wine and Moonlight |
| `hardware` | Solaar, for Logitech keyboards and mice |
| `build-tools` | GCC with binutils, make, CMake, Meson, Ninja, pkgconf, autotools, bison, flex, fortify-headers (so a build here is hardened as the binhost's is), and the development files of `gcc`, `musl` and `linux`: a working `cc` with the C library's and kernel's headers |
| `lang-zh`, `lang-ja`, `lang-ko` | Chinese, Japanese or Korean input for fcitx5, its GTK modules and Noto CJK fonts |
| `lang-in` | fcitx5's Indic tables and Sinhala Sayura, with its GTK modules; the base already types the Indic scripts through m17n |

**How they are installed.** The install's Packs step installs the ticked ones, in two stages:

1. It takes the release index and binary host index of the release the medium belongs to
   (`kdos update fetch --binhost-only`). The download cache is on the new disk rather than in the
   live system's memory.
2. It runs `kdos update install --prebuilt --keep <MiB> --root /mnt/kinstall <id>` for each group,
   then for each port an answer file picked alone (`ports`) that no ticked group holds. `--keep` is
   the room the new disk keeps free: 128 MiB, and the swap file's size when the install makes one,
   since the swap file is made after the groups.

Each port the group adds joins the new system's world set, the list of what was installed on
purpose, so the installed machine updates it like anything else installed on purpose. A member the
base image already holds is left as it is.

**When they cannot be installed.** The ids are written to `/var/lib/kdos/groups-pending` on the new
disk with a warning, and the install goes on, in any of these cases:

- the medium names no binary host, or the machine has no network (the Applications page and the
  Summary say so, in both front ends);
- the release's binary host index cannot be fetched;
- a group or port does not install: it is refused, its download fails, it does not fit beside
  the swap file, its command crashes, or it prints nothing and downloads nothing for 30 minutes
  and is stopped.

The system then boots without them. Once the machine is online, this command installs every
recorded group and port, and each one that installs leaves the file:

```sh
sudo kdos update install --pending
```

From an account that is not an administrator, use `su -c 'kdos update install --pending'` with
root's password. The first login's notice names the groups still waiting and this command, and
goes once they are installed.

#### Boxed groups

A boxed group is a set of applications that run in containers. These are the application groups
this medium's catalogue can build. None of them is ticked: each boxed application is built on the
installed machine after the first login, from the network, and the base system already opens every
common document.

The catalogue is `/usr/share/kdos/appstore/catalogue`, or the boot medium's
`/mnt/iso/appstore/catalogue` where the live root has none. The groups and their descriptions come
from it, and a group none of whose members is in the catalogue is not shown. The shipped catalogue
has six, each the boxed half of the native group of the same name and title above
([Groups](applications.md#groups)).

| Group | Description | Applications |
|---|---|---|
| `office` | Office and documents | 1 |
| `graphics` | Graphics, photos and 3D | 6 |
| `multimedia` | Audio and video: players, recording and editing | 3 |
| `development` | Programming, debugging and electronics | 7 |
| `science` | Science, maps and engineering | 7 |
| `gaming` | Game tools, stores and launchers | 3 |

`Space` or a click toggles a group. The size total under the list updates as you go and is
labelled an estimate: it counts each application once, however many ticked groups hold it, and
no shared runtime. The Summary's application count is counted the same way. The shared runtimes
are not choices; each application brings the one it is built on.

**How they arrive.** The page also says how the applications arrive, which matters more than the
size: the installer builds none of them. The groups you tick are recorded in
`/var/lib/kdos/apps-pending` on the new disk. There are two reasons the installer does not build
them:

- Building needs the container engine and a network on the installed machine.
- The installer's own `kdos-appbox` would write into the live session's pack store and container
  storage, which end with the live medium.

**After the first login.** After your first desktop login a notification, *Software chosen during
install is not installed yet*, says how many selections are waiting.

- Discover, the software centre, lists them under **Selected during install** and installs them
  from there. `kdos app install --pending` builds them from a terminal.
- The notification stays until you dismiss it, is not repeated while the waiting set stays the
  same, and goes once nothing is left waiting.
- Building takes minutes per application, which is why this waits for you rather than starting a
  build unannounced at first boot.

An exported set (a `.ktar` file) is imported on the installed machine with `kdos-appbox import`;
see [Applications](applications.md#carrying-a-set-to-another-machine).

On a medium with no groups file and no catalogue the page says so and there is nothing to choose.
Install applications later from Discover.

### 9. Summary

This page is the last one before the install. It shows your answers on one screen, before anything
is written:

- keymap, time zone, hostname, the user or the OEM choice, the login and the root account;
- accent, desk, whether the alien app library is copied, the native groups, the boxed application
  groups and how they arrive, and the enabled services;
- the target disk, named by model, size and device, the plan, and on the reuse plan the root and
  the ESP;
- the slot layout (`slots A and B of N each, /home shared`, or `one slot` in the warning colour);
- which firmwares the disk will start on: `UEFI and legacy BIOS`, or `UEFI only` for a reused GPT
  disk with no BIOS boot partition;
- the swap (on the two-slot layout a `swap volume` row, `shared by both slots`);
- encryption, as part of the LVM line when there is one, and otherwise as an `encryption` line
  reading `root inside LUKS2`;
- a `root space` row in the warning colour when the system will have less than 4 GiB free after
  the install.

The destructive parts are in the error colour, and a rule across the page reads `EVERYTHING ABOVE
THIS LINE IS STILL REVERSIBLE`. Under it, on the erase plan, the page names what the install
destroys: each partition by type, label and size (`ntfs “Windows” 18G, ext4 “linuxhome” 11G`), and
an LVM physical volume by its group.

Two buttons sit under it:

- `BEGIN INSTALL`: asks *Erase the disk?*, naming the disk by model, size and device and what is
  on it (on the existing-partitions plan, *Format <root>?*, naming the partitions it formats), and
  starts writing to the disk on **Erase and install** (**Format and install** on the
  existing-partitions plan). The question opens on **Back**. Under
  `--dry-run` the button reads `REHEARSE INSTALL` and starts the rehearsal at once.
- `Save answer file`: writes your answers to `/tmp/kinstall.conf` and installs nothing.

Once confirmed, the install starts in the background and moves to the Install page, which has no
way back: the Summary and its button are not reachable again while the install runs. `Ctrl+Q`
warns that the target would be left half written while the install is running.

The log, `/var/log/kinstall.log`, records every command as it runs and, when a step fails, the
reason. You can follow it from another console with `sudo tail -f /var/log/kinstall.log`, which
prints each new line as it is written. The log is root's and the `wheel` group's (mode `0640`,
which lets those two read it and nobody else) and holds no password.

The log is kept only in the live session, until it restarts; the installed system gets no copy.
To report a failed install, run [`sudo kdos report`](../04-programs/kdos-command.md#kdos-report)
in the live session before you restart, and copy the file it writes to a USB stick or another
machine. The report carries the log's last 400 lines.

### 10. Install

This is the page an install runs on, interactive or unattended (see [Installing
unattended](#installing-unattended)). It shows the work: an overall progress bar, one line per
step and the tail of the log. The install runs in a separate process, so the screen stays
responsive during a multi-gigabyte copy. Each step is marked as it starts, finishes, is skipped
(`not needed`) or fails.

The two copy steps show the amount copied out of the whole, the rate and the time left:

- The rate reads `--` in the first second.
- The time left reads `estimating time left` until its estimate has settled, usually before a
  fifth of the copy.
- Once shown, the time left only counts down. It stands still only while the copy has stopped
  moving, and near the very end it can sit at `0:00:01` for several seconds while the last small
  files go.

`L` switches to the full log, where `PgUp` and `PgDn` scroll. The window's install page shows the
same steps, with the same log lines in its console.

The steps run in this order:

| Step | What it does | Skipped when |
|---|---|---|
| Prepare | Checks the tools and the target (the answers and target checks again, the swap rule among them), stops swap on disks (the compressed swap in memory stays on), unmounts the target and anything on the disk, and on the erase plan takes down volume groups and containers on it | |
| Partition | Wipes the disk's signatures, writes the GPT layout (the ESP, the BIOS boot partition, a swap partition when one was chosen, and the root, or the LVM volume for the system slots, encrypted when encrypting) and zeroes the BIOS boot partition | The plan is not "erase" |
| Format | Encrypts and creates the volume group and its volumes if asked, then makes the root filesystem, slot B's and the home's, the ESP (when it is to be formatted) and the swap | |
| Mount | Mounts the root at `/mnt/kinstall`, the home at `/mnt/kinstall/home` with the pack store bound under it, and the ESP at `/mnt/kinstall/boot/efi`; the boot medium at `/mnt/iso` and any stick under `/mnt` stay reachable beside it | |
| Copy system | Copies the live system with `rsync`, leaving out the live session (see [What is not copied](#what-is-not-copied)). The installer and everything it starts run at `oom_score_adj` -900, so the memory guard, `kdos-oomd`, passes over the copy however long it stalls memory | |
| Packs | Installs the native groups and single ports you chose from the release's package server when the medium names one (from the medium itself when it carries it), or records them for `sudo kdos update install --pending` when it names none or there is no network, and records the boxed groups and applications you chose for the first login; the Summary's line for the step says which | No native group or port was chosen, and no boxed group or application (or the medium has no catalogue) |
| Firmware | Installs the firmware packages this machine's devices need and the medium does not carry, with `kdos firmware sync --root /mnt/kinstall`, from the same release's package server; the log lists what it installed | |
| Configure | The swap file first, then `fstab` (with the swap file's line only when the file was made whole), hostname, `/etc/hosts`, time zone, Wi-Fi country, keymap and keyboard layout, the formats, the login screen's automatic login, the serial console's login, DNS resolver and services | |
| Accounts | Users, passwords, the administrator choice, and the new home filled from `/etc/skel`; on an OEM install, the live account removed instead | |
| Theme | The accent and the desk the first login takes, the accent of the splash and the consoles, and the login screen's look | |
| Slot B | Copies slot A, as configured, into slot B, with slot B's own root in its `fstab` | The layout has one slot |
| Bootloader | Limine on the ESP, the BIOS boot code into the BIOS boot partition, on UEFI firmware the firmware boot entry (the Summary's line names it only there), and each slot's version record (`EFI/kdos/a/release`, and `EFI/kdos/b/release` with two slots) | |
| Finish | Flushes and unmounts; on the erase plan, then deactivates the `kdos` volume group and closes the encrypted container | |

**When a step fails.** A failed step stops there and offers four buttons:

- `Retry step` continues the install from the failed step.
- `View log` shows the log.
- `Shell` opens a root login shell on the console under the line "A root shell. Type exit to
  return to the installer."; `exit` returns, after an Enter, to the failed step. A fixable
  failure, such as a missing tool or a device that went away, can be fixed there and the install
  continued from the failed step with `Retry step`.
- `Abort` leaves the installer.

**When every step has finished**, `Continue` appears and leads to the Done page. An unattended run
draws none of these buttons and ends by itself after five seconds.

**The bottom line** says whether the disk has been touched. While the Prepare step runs, it reads
"preparing — nothing written yet"; from the next step on it reads "writing to disk", then
"finished" or "stopped".

**Warnings.** A *warning* names something the installed system will lack, while the install
carries on. Each is listed under `WARNINGS` as it arrives and written to the log with a `warning:`
prefix. The warnings are:

- no `BOOTIA32.EFI`, so the disk will not start on 32-bit UEFI;
- no BIOS boot code, on a UEFI machine: a reused GPT disk with no BIOS boot partition, no `limine`
  program, or a failed `limine bios-install`;
- no partition number for the firmware boot entry;
- an ESP too small for a second slot's kernel;
- native groups or ports not installed, each recorded for `sudo kdos update install --pending`:
  the list of the release's packages could not be fetched, the medium names no package server at
  all, or a group or port did not install;
- firmware that could not be looked for or installed (run `sudo kdos firmware sync` after the first
  boot);
- a swap file that could not be made;
- a choice of applications that could not be recorded.

The wording of a warning tells you more:

- A failed fetch's warnings name `/var/log/kinstall.log`, which says why it failed.
- With no network they begin "no network was found, so the list of the release's packages could
  not be fetched".
- A medium that names no package server says "this image names no package server" instead, since
  nothing was fetched.
- For an account that is not an administrator, these warnings and the `groups-pending` file's
  header give each command as `su -c '<command>'` with root's password, since `sudo` refuses that
  account.

### 11. Done

This page ends the install. It shows what was installed, where, and how long it took, and the
warnings again under `FINISHED WITH WARNINGS` when there were any. Its buttons are `Reboot now`
(which asks first), `Back to the live desktop` and `View log`; `L` opens the same log pager.

To restart into the installed system, do the two things in this order:

1. Choose `Reboot now`.
2. Take the boot medium out when the screen goes dark, before the firmware starts it again.

The order matters because the live system runs from the medium. With the medium out nothing on it
can run, and `reboot`, `sudo reboot` and Ctrl+Alt+Del fail. If the medium is already out,
`Reboot now` tries the restart system call once `reboot` fails. Put the medium back and choose it
again if the machine does not restart.

The graphical installer's Done page says the same. An unattended run does not show this page.

After a `--dry-run` rehearsal the page reads `REHEARSAL COMPLETE` and says nothing was written to
the disk. It has no `Reboot now`, since the disk holds nothing to start; `Back to the live desktop`
and `View log` remain.

## Preparing a machine for someone else

Use this when the machine is for another person, and you want them to choose their own name and
password the first time they switch it on. This chapter calls it an OEM install.

To ask for it, tick *Let the first person to start it set it up*, or put `oem = 1` in an answer
file. The installer then installs a machine with no account:

- The live account is removed.
- Root, the system's all-powerful administrator account, stays locked unless you gave it a
  password on the Account page (or `root_password` in an answer file).
- The file `/etc/plasma-setup-done` is left absent.

That missing file is the signal. At every boot while it is absent, the boot step `62_plasma-setup`
arms Plasma's first-start wizard, plasma-setup. The login screen logs the wizard's own account in,
and the wizard greets the person who switched the machine on with *Welcome to KDOS* on a panel
over the Bone wallpaper. Its pages are:

1. **Keyboard**: the layouts in alphabetical order (a search lists the best match first), then the
   layout's variants, the plain layout first. This replaces the layout chosen on the installer's
   Keyboard page, for the console, the login screen, the session and the lock screen alike.
2. **Account**: their name, user name and password, beside their initials in the accent colour.
   The account is an administrator.
3. The computer's name, while it is still the default.
4. **Time**: the time zone. A machine installed in UTC opens this page with no zone chosen.
5. On a machine with Wi-Fi, the network.
6. A last page that finishes.

Two pages are absent on purpose. There is no language page, since the image ships one language.
There is no theme page, since its one control would apply the Breeze or Breeze Dark global theme
in place of the KDOS accent.

When the wizard finishes, it writes `/etc/plasma-setup-done`, and from the next boot the machine
shows the ordinary login screen. Every install that makes an account writes that file, so the
wizard never appears there.

## The root filesystem

A filesystem is the format a partition stores its files in, and the *root* filesystem is the one
that holds the system itself. You choose it once: changing it later means installing again.

The installer offers four. Your choice sets four things together, so they cannot disagree:

- the `mkfs` command, which creates the filesystem;
- the mount options, the settings the system attaches the filesystem with;
- the `fstab` line (`/etc/fstab` is the file that lists what to mount at boot);
- how the swap file is made.

The root filesystem is always labelled `KDOS`, and the home volume of the two-slot layout takes the
same filesystem.

| Filesystem | Mount options | `fstab` pass | Swap file made with | Suited to |
|---|---|---|---|---|
| `ext4` | `defaults,noatime` | 1 | `fallocate` | The default: journalled, well understood, built into the kernel |
| `btrfs` | `defaults,noatime,compress=zstd:3` | 0 | `btrfs filesystem mkswapfile` | Snapshots and transparent zstd compression |
| `xfs` | `defaults,noatime` | 0 | `dd` | Large files and parallel I/O. It cannot be shrunk |
| `f2fs` | `defaults,noatime` | 0 | `dd` | Flash storage: a stick, an SD card, a low-cost eMMC |

**The `fstab` pass.** Only ext4 gets a non-zero `fstab` pass number, which asks for a filesystem
check at boot. The other three have no boot-time checker worth running.

**The swap file.** It is made differently on each filesystem for two reasons:

- xfs and f2fs refuse to swap on a file created with `fallocate`.
- btrfs needs a file that is not copy-on-write and not compressed.

The refusal would only show at the next boot, as a machine with no swap and no message. Where
`fallocate` or the `btrfs` tool is missing, the swap file is made with `dd` instead.

**Kernel support.** ext4, btrfs and xfs are built into the kernel. f2fs is a module, a part of the
kernel loaded from a file when it is needed, and the
[initramfs](../06-reference/glossary.md#initramfs) carries it.

## Encrypting the root

Encryption stores the system on the disk in a form that cannot be read without a passphrase you
choose.

Ticking encryption puts LUKS2, the standard Linux disk encryption format, on the root partition,
or on the whole volume group of the two-slot layout. Three things follow:

- The passphrase is asked for at every boot.
- There is no recovery key and no way into the machine without the passphrase.
- Encryption cannot be added or removed afterwards without installing again.

An encrypted install of the two-slot layout has been booted in a virtual machine, on UEFI and on
BIOS firmware: the passphrase typed at the splash opened the container, and both slots booted from
it. The one-root layout and physical hardware have not been booted encrypted. See
[Known gaps](../06-reference/known-gaps.md#an-encrypted-root-has-been-booted-only-on-the-two-slot-layout-in-a-virtual-machine).

An image without `cryptsetup`, the tool that sets LUKS up, refuses encryption on the Layout page,
before anything is written.

### How the disk is encrypted

The installer runs `cryptsetup luksFormat --type luks2`, which creates the encrypted container, and
then `cryptsetup open`, which unlocks it. It feeds the passphrase on standard input both times.
Passing it as an argument would expose it, through `/proc/<pid>/cmdline`, to every process on the
machine while `cryptsetup` runs.

The installer passes no cipher or key option, so the container takes the defaults compiled into
the image's `cryptsetup`:

- the data is encrypted with `aes-xts-plain64` and a 512-bit key, which XTS uses as two 256-bit
  AES keys;
- the header's hash is `sha256`;
- the passphrase is turned into a key with `argon2id`, tuned to take 2 seconds on the installing
  machine with at most 1 GiB of memory and 4 threads. `cryptsetup` lowers the memory to half the
  machine's RAM (to half its free memory on a machine under 4 GB with no swap) and the threads to
  its processor count.

Unlocking asks for that memory again, so a disk moved to a machine with less RAM than the one it
was installed on may fail to open there. `sudo cryptsetup luksDump <partition>` prints what a
container got: `cipher:` under `Data segments`, `Key:`, `PBKDF:`, `Memory:` and `Threads:` under
each keyslot, and `Hash:` under `Digests`.

The opened container is `/dev/mapper/kdosroot`. Everything after that (the `mkfs`, the mount, the
`fstab` entry and the copy) works on that one name. With LVM on as well, the container is the
volume group's physical volume instead, and those steps work on the logical volumes inside it.

The boot options then carry two different UUIDs (a UUID is the unique identifier of a filesystem
or a container), and it is easy to confuse them:

```text
cryptdevice=UUID=<the LUKS container>:kdosroot
root=UUID=<the filesystem inside it>
```

The second exists only once the first is unlocked.

### Typing the passphrase at boot

At boot, the passphrase prompt appears in two places:

- on the splash screen, as `DISK PASSPHRASE (attempt N of 3)`;
- on `tty1`, the first text console, as `Disk passphrase (attempt N of 3): `.

The keystrokes are read from `tty1`, where the keyboard is. Nothing is shown as you type, not
even asterisks.

After three wrong passphrases the boot stops at a rescue shell rather than a reboot loop, with the
reason `Wrong passphrase three times. Ctrl+Alt+Del restarts and asks again.` `Ctrl+Alt+Del`
restarts the computer at once and gives three more tries.

**Which keys the prompt uses.** The prompt types with the console keymap the installer chose for
the layout on the Keyboard page (`de-latin1-nodeadkeys` for German, `trq` for Turkish). A keymap is the table that says which
character each key types. The installer writes it to the ESP as `EFI/kdos/keymap`, because the
initramfs cannot read `/etc/keymap` before the root is unlocked. `kdos keymap <map>` rewrites that
copy, as does the first-boot setup of an OEM install, both through
[kdos-settingsd](../04-programs/daemons.md#kdos-settingsd).

The keymap is the one that types the most of the layout's characters on the same keys, measured
key by key against kbd, the package that supplies the console keymaps. Most of a passphrase is
therefore typed on the same keys at boot as in the installer, but not always all of it:

- On many Latin layouts kbd's map puts a few characters on other keys, or has no key for them:
  often `^`, `` ` `` or `~`, which the layout itself types with a dead key, and on some layouts a
  few AltGr symbols. The installer knows which, and a passphrase holding one is installed only
  after you tick *I can type this passphrase at the boot prompt* on the Encryption page.
- A layout that is not Latin (Greek, Russian, Hebrew, Arabic, the Indian and Asian scripts) gets
  kbd's map of its own where there is one, which starts on Latin letters and changes script on its
  own switch key, and the US map otherwise. The installer cannot check a passphrase typed on it, so
  every passphrase on such a layout needs the same tick. One of Latin letters and digits, typed
  with a Latin layout chosen for the installer, is the safe choice.

An answer file says the same with `luks_console_ack = yes`, and is refused without it.

## A/B root slots

An installed KDOS machine keeps two root filesystems, *slot A* and *slot B*. They are there so
that an update is written into the slot you are not running, and a version that fails to start is
rolled back to the one that worked.

### What the installer sets up

On the default layout the installer makes both slots:

- Slot A is the system it copied and configured.
- The Slot B step then copies slot A, as it stands after the Configure, Accounts and Theme steps,
  into slot B, rewriting only the root line of slot B's `fstab`.

Both slots therefore hold the same system when the machine first boots, and the first update has
a slot to go into.

The installer also records the slots where the boot path can find them, on the ESP (the small
partition the firmware starts the machine from):

- The initial boot state goes to `EFI/kdos/bootstate`: both slots, each slot's encrypted container
  (if any) recorded beside it, and `bootstate=UUID=<esp>` added to the kernel options.
- Each slot's kernel and initramfs go into their own ESP directory, `EFI/kdos/a/` and
  `EFI/kdos/b/`.
- Each menu entry names its slot with `kdos_slot=a` or `kdos_slot=b`.

### What the slots share

- **`/home` is one volume both slots mount**, so your files are the same whichever slot is
  running. The pack store lives there too, as `/home/.kdos/packs`, bound onto `/var/lib/kdos/packs`
  by a line in each slot's `fstab`, so packs and the boxes built on them are never inside a slot and
  survive every switch.
- **`/etc` and `/var` belong to each slot.** Sharing them would share init scripts and package
  records across two versions and break the rollback.

Each slot is a whole system of its own: programs installed and system settings changed in one slot
since the last update are not in the other, and files under `/home` are the same in both.

An update carries this machine's state into the new slot when it is armed:

- A configuration file you have not edited takes the new version's default, including the files
  KDOS itself puts in `/etc`.
- A configuration file you edited keeps your copy. The new default is left beside it as
  `<file>.kdos-new`. Inside a directory whose name ends in `.d`, it is left as the hidden
  `.<file>.kdos-new` instead, because a program reading every file of the directory would
  otherwise read the new default too. `kdos update notes` lists these files.
- The account databases are merged by name. An account the new version adds comes in, and one
  this machine removed stays removed: the live account `kdos`, which the installer renamed to the
  name you chose, never comes back.
- Machine state such as the network connections, Bluetooth pairings, the login screen's state and
  the crontabs follows.

The rest of the running slot stays where it is:

- **The rest of `/var`, and `/opt`, `/srv` and `/usr/local`, are not carried.** Virtual machines
  under `/var/lib/libvirt/images`, a database under `/var/lib`, and programs you put in `/opt` or
  `/usr/local` stay in the slot they were made in, and the new version starts without them. An
  update written from a release's slot image erases from its slot everything the image does not
  name, so the next update into that slot erases them there too. A `carry =` line in
  `/etc/kdos/update.conf` names a path to bring along on every update (see
  [the reference](../06-reference/configuration.md#etckdosupdateconf)). A separate filesystem
  mounted at one of those paths is not in either slot and is never erased.
- **A deleted shipped file comes back.** The carry copies the files the running slot has, and a
  deletion is not a file. Services are the exception: one you switched on, such as the SSH server,
  stays on in the new version.

### How an update is tried

Updates come through Discover or `kdos update`: the next release is written into the inactive slot,
its kernel put in that slot's ESP directory, and the slot marked to be tried; see
[Keeping it current](administration.md#keeping-it-current). A trial works like this:

1. On UEFI, the candidate slot is booted once through the firmware's `BootNext` setting. Every boot
   after that starts the confirmed slot, so even a kernel that crashes before its initramfs is
   rolled back with no help. On BIOS, or where the firmware setting cannot be written, the boot
   menu leads the trial instead, for up to three boots.
2. The initramfs counts the attempt before anything is mounted.
3. The slot is promoted to confirmed only when the boot scripts have reached their end *and* a
   Plasma session has run for a minute without the shell restarting, or, on a machine
   [SDDM](../06-reference/glossary.md#sddm) (the program behind the login screen) does not log in
   automatically, the login screen has been up for a minute. There the login screen is the check,
   and a desktop that breaks only after a login is kept.

### Going back to the other slot

There are three ways back, depending on how much of the machine still works:

- **From the desktop.** System Settings' System Versions page lists both slots and starts the
  other one on the next boot. **Start This Version Next Time** on the other slot is how you go
  back to the previous version by hand, and the way back from a desktop that breaks after a login.
- **From the recovery console.** Where that desktop is too broken to open System Settings,
  `sudo kdos-bootctl try <slot>` on the recovery console (`Ctrl+Alt+F2`) arms the same trial.
- **From the boot menu.** The boot menu's `KDOS <version> (slot <X>)` entry boots the other slot
  once and keeps nothing (see [The boot menu](#the-boot-menu)).

Going back starts the other slot as it was left, and carries nothing into it. What that means:

- **Your home folder is not rolled back.** `/home` is shared, so the previous version opens every
  file and setting the newer one wrote there. A program may refuse what a newer release of it
  changed: Firefox and LibreWolf refuse a profile that a newer major version last opened, and
  offer only to quit or to make a new profile. Starting the program once with `--allow-downgrade`
  opens the profile anyway, with whatever the newer version changed in it.
- **Accounts and passwords belong to their slot.** Each slot has its own `/etc/passwd` and
  `/etc/shadow`. A password changed on one version is not the password on the other, and an
  account made on one does not exist on the other, although its home folder does. The next update
  carries the accounts of the slot it runs on.
- **The system settings are the other slot's own.** A network, a printer or a service changed on
  one version is as it was on the other.
- **The next update is written over the slot you left.** Whatever that slot alone holds outside
  `/home`, under `/var`, `/opt`, `/srv` or `/usr/local`, is erased by one written from a release
  image (see [What the slots share](#what-the-slots-share)).

### Disk room, and a machine with one slot

Two slots need a disk that holds all of these:

- the two slots, each half again the install or 30% of the room past the swap, whichever is
  larger, rounded up to a whole GiB, at least 11 GiB;
- the swap;
- a 4 GiB home, and in it the live session's boxed-app store when the install keeps it (the
  account named `kdos`, the box images wanted, no OEM install);
- the ESP and the BIOS boot partition.

That comes to about 30.5 GiB with the default 4 GiB swap and 26.5 GiB with none, while half again
the install stays under 11 GiB, as it does for the base the medium installs. A disk sold as 32 GB
holds 29.8 GiB: it gets two slots with a swap of 2 GiB or none, and one with the default 4 GiB.
`kinstall --dump probe`
prints the figure for the medium in hand (`ab_need_bytes`), and the window's Disk page says beside
the disk whether it holds two. The Disk page comes before the account is named, so on a disk that
holds one it names the store's size beside the need, as what it adds if the account is `kdos`.

A disk too small for two slots, the reuse plan, and an install with the slots unticked all get one
slot. Such a machine has nowhere to write an update but over itself: `sudo kdos update fetch`, then
`sudo kdos update apply`, updates the running root, with no rollback.

A second slot can be made by hand later:

1. Make a filesystem for it.
2. Copy the system into it.
3. Record it with `kdos-bootctl set-slot b <filesystem-uuid> [<luks-uuid>]`.

The second UUID is needed only when slot B is encrypted: it names the LUKS container, and the first
names the filesystem inside it. `blkid` gives both. `set-slot` with fewer arguments prints its
usage and exits with status 2 (the exit status is the number a command returns to say how it
went).

### Slots and encryption

Recording a container per slot is what lets A/B work with encryption. The kernel command line can
name only one `cryptdevice=`, so the initramfs looks up the chosen slot's container after it has
picked the slot. [Boot and init](../03-architecture/boot-and-init.md#ab-slot-selection) describes
the whole mechanism.

## Installing unattended

An unattended install runs with nobody answering questions. The answers come from an *answer
file*: plain `key = value` lines, with `#` starting a comment line. Write one, check it, then
install from it:

```sh
kinstall --save answers.conf                   # a file of the default answers; installs nothing
kinstall --config answers.conf                 # preload them, still interactive
kinstall --config answers.conf --dump plan     # check what they would do
sudo kinstall --unattended --config answers.conf    # install with no questions
```

The options work like this:

- `--save` on its own writes a template of the defaults.
- `--config` with `--save` writes the loaded answers back out in the same form.
- `--config -` reads the answers from standard input, the stream a program reads its input from,
  which another program can feed. That is how the desktop's installer hands its answers over.

To capture a real set of answers, walk the wizard to the Summary page and press
`Save answer file`, which writes `/tmp/kinstall.conf`. Copy that file off the machine and hand it
back with `--config`.

### The keys

The table below lists every key the installer reads.
[kinstall](../04-programs/kinstall.md#answer-files) gives the same keys with what each one writes
and which plan honours it.

A key not in this table has no effect. The installer names it on standard error, the stream
programs print their error messages to (`kinstall: <file>: unknown key '…' ignored`), and carries
on. A misspelt key therefore installs that setting's default.

| Key | Value | Default |
|---|---|---|
| `keymap` | A console keymap name, as `/etc/keymap` holds it | `us` |
| `xkb_layout`, `xkb_variant` | The graphical keyboard layout and variant. With a layout and no `keymap`, the console keymap is the one that types the most of its characters on the same keys | none: the layout nearest the keymap |
| `timezone` | The `TZ` value. The wizard always writes `:/etc/localtime` | `:/etc/localtime` |
| `timezone_label` | The zone name `/etc/localtime` links to, such as `Europe/Berlin` | `UTC` |
| `disk` | The whole-disk device, such as `/dev/sda` | none |
| `plan` | `wipe`, `beside`, `reuse`, `manual` or `repair`; anything else is refused. An unattended run has no `cfdisk` step, so `manual` installs exactly as `reuse` does | `wipe` |
| `repair` | With `plan = repair`: any of `boot`, `check` and `password` ([Repairing an installed KDOS](#repairing-an-installed-kdos)) | none |
| `esp`, `root` | On the `reuse` plan: the ESP partition, and the root as a partition or a logical volume (`/dev/<vg>/<lv>`). With `repair`, `root` names the system when there are several | none |
| `format_esp` | `1` to format the ESP as FAT32, `0` to keep it. It applies on every plan: `0` keeps an existing ESP on the `reuse` plan, and leaves the new ESP unformatted on the `wipe` plan, where the install then fails at the Mount step | `1` |
| `fstype` | `ext4`, `btrfs`, `xfs` or `f2fs`; anything else reads as `ext4` | `ext4` |
| `swap` | `file`, `partition` or `none`; any other value means `none` | `file` |
| `swap_mb` | Swap size in MiB | `4096` |
| `luks` | `1` for an encrypted root | `0` |
| `lvm` | `1` for the two-slot layout on LVM, `0` for one plain root; honoured on the `wipe` and `beside` plans only | `1` |
| `luks_passphrase` | The encryption passphrase, in plain text, at most 127 bytes | none |
| `luks_console_ack` | `yes`, `true` or `1`: the passphrase can be typed at the boot prompt. With an XKB layout, a passphrase the console keymap types differently, or any passphrase on a layout that is not Latin, is refused without it (see [Encrypting the root](#encrypting-the-root)) | off |
| `hostname` | The machine's name, at most 63 bytes | `kdos` |
| `oem` | `yes`, `true` or `1` to make no account and let the first person to start the machine set it up | off |
| `username`, `fullname` | The account: at most 32 and 63 bytes | `kdos`, `KDOS User` |
| `password` | The user's password, in plain text, at most 127 bytes | none |
| `admin` | `yes`, `true` or `1` for an administrator (in `wheel`); anything else for an account outside it | `yes` |
| `autologin` | `yes`, `true` or `1` for automatic login after the disk passphrase. Refused without `luks = 1`, and with `oem` | off |
| `autologin_lock` | With `autologin`: `yes`, `true` or `1` to start the session behind the lock screen | `yes` |
| `screen_reader` | `yes`, `true` or `1` for Orca from the login screen and the first login; anything else for none | on when Orca is on in the live session |
| `root_locked` | `1` to lock root, `0` to set `root_password`. `0` with no `root_password` is refused | `1` |
| `root_password` | The root password, in plain text, at most 127 bytes | none |
| `theme` | An accent name, such as `bone` | `bone` |
| `desk` | `kdos`, `dock` or `tiling` | `kdos` |
| `alien_apps` | `1` to copy the live session's box store (its container images, boxes and their launchers), `0` to leave it out. `1` copies it only when `username` is `kdos` and `oem` is not set; see [the alien app library](#the-alien-app-library) | `1` |
| `groups` | Space-separated native group ids from `/ports/groups`, such as `office kde-pim`, or `none`; empty reads as `none` | `none` |
| `ports` | Space-separated native ports, such as `gimp krita`, or `none`; empty reads as `none` | `none` |
| `apps` | Space-separated boxed group ids and application ids from the catalogue, such as `office app.scribus`, or `none`; empty reads as `none` | `none` |
| `services` | Space-separated names from `networkmanager bluetooth alsa cups sshd`; a service not named does not start | `networkmanager bluetooth alsa cups` |
| `reboot` | `1` to reboot when an unattended install worked, `0` to exit; a failed one always exits | `1` |

Things to watch for:

- **Automatic login is off unless you ask for it.** An answer file that asks for it without an
  encrypted root is refused. The live medium logs in automatically; an installed machine shows the
  login screen.
- **`groups` and `apps` are separate keys**, because ids such as `office` and `science` name a
  native group and a boxed one. An id `groups` does not know is dropped (see below).
- **`ports` and `apps` take single programs.** `ports` names native ports one by one, installed
  beside the groups; a port that a chosen group already holds goes in once. `apps` takes a boxed
  application's id, such as `app.scribus`, as well as a group id, and an answer that names every
  application of a group is that group.
- **A name the installer does not know is dropped, not refused.** A misspelt group, port or
  application id is left out rather than failing the install over it, and the ids that match are
  still chosen. Each is named on standard error: a port the tree has no recipe for as
  `kinstall: ports: no port named '<name>' in /ports; dropped`, a group as `kinstall: groups: no
  group named '<id>'; dropped`, and an application as `kinstall: apps: no group or application
  named '<id>'; dropped`. A list longer than its key holds (8 KiB for `ports`,
  room for every port the groups offer several times over; 1 KiB for `apps` and `groups`) keeps
  its whole names, and each one left off is named, `kinstall: ports: '<name>' does not fit;
  dropped`. The install writes each such line into `/var/log/kinstall.log` too, before its first
  step, so a program missing from the new system is explained in the log.
- **`luks = 1` is honoured on the `reuse` plan as well.** The wizard draws the checkbox on the
  erase and beside plans only, but an answer file that sets `luks = 1` with `plan = reuse` encrypts the chosen
  root, destroying what was on it.
- **`swap = partition` installs no swap on the `reuse` plan.** See [5. Layout](#5-layout).

### Passwords

The installer never writes a password to an answer file. `--save` and the Summary button both
leave out `password`, `root_password` and `luks_passphrase`, and the file's header says so.

An unattended install gets its passwords when you add those keys yourself. Doing so puts a
plain-text password on whatever medium the file lives on.

Set `password` for an unattended run that makes an account. Nothing asks for one, and the answers
check refuses an account with none.

The desktop's installer never writes a file: it hands its answers to `kinstall` on standard input.

### What an unattended run checks

An unattended run skips the wizard, but it still passes the two checks that every route into an
install shares. Nothing is written when either one refuses. The wizard's pages, the window's
Summary, `--dump plan` and the Prepare step of every install ask both.

**The answers check** looks at the answers by themselves. It refuses:

- an accent or desk that does not exist;
- a value longer than its limit: 63 bytes for the hostname and the full name, 32 for the user
  name, 127 for each password and the passphrase;
- a hostname, user name, full name or time zone the pages would reject;
- a user name the system already uses: an account or group of the live system, or of a port
  (`/ports/accounts`);
- a missing or mismatched password or passphrase;
- a reuse plan with no ESP or root;
- an unlocked root with no root password;
- a locked root with no administrator;
- automatic login without an encrypted root.

**The target check** then holds the answers against the machine. It refuses:

- a disk that is not there, is the boot medium, is read-only or is smaller than the install plus
  768 MiB plus 2 GiB;
- on the erase plan with one root, a swap that does not fit beside the install (see
  [Swap](#swap));
- on the reuse plan, a root smaller than the install, 2 GiB and the swap file;
- encryption with a swap partition beside one root;
- encryption without `cryptsetup` and LVM without `lvm` on the image;
- a volume group named `kdos` with any part of itself on another disk;
- on the reuse plan, every ESP and root rule of [The reuse plan](#the-reuse-plan);
- on a machine booted in legacy BIOS mode, a reused GPT disk with no BIOS boot partition.

**The Prepare step** also checks three things of its own:

- that the installer runs as root;
- that the required tools are present (`mount`, `umount`, `mkfs.vfat`, `rsync`, the chosen
  filesystem's `mkfs`, and `limine` on a machine booted in legacy BIOS mode);
- outside a `--dry-run`, that the Limine payload is in `/usr/share/limine`.

Check an answer file with `--dump plan` and a `--dry-run` before you trust it with a disk. Both
are described in [Looking without installing](#looking-without-installing).

A rehearsal never reboots: `kinstall --dry-run --unattended` exits when it finishes, whatever
`reboot` says in the answer file, and leaves the live session and its log to read.

Beyond that:

- **A typo in a filesystem or a group id does not stop the install.** An unknown filesystem falls
  back to ext4, and an unknown group id is dropped.
- **An unattended run always ends by itself**, whether the install worked or failed. It shows the
  Install page for five seconds so a watcher can see what happened. Then it reboots or exits
  according to `reboot` when the install worked, and exits when it failed or was a `--dry-run`.
  With `--events json` it draws nothing and prints its progress instead.
- **The exit status says how it went**: 0 when the install worked and 1 when it failed. Only an
  install that worked reboots under `reboot = 1`. A failed one exits 1 whatever `reboot` says, so
  the live session, its log among it, stays up.
- **A failed run says why.** It prints the reason and the log's path on standard error once the
  screen is gone, for example `kinstall: set a password for kdos` and `kinstall: the log is
  /var/log/kinstall.log`.

## Looking without installing

Three modes of `kinstall` show what the installer sees and what it would do, without installing.
Use them to check a machine or an answer file before an install, and to gather what a bug report
needs:

```sh
kinstall --dry-run                    # log every command, execute none
kinstall --dump probe                 # the machine as the installer sees it
kinstall --dump plan                  # the steps that would run, including the skips
kinstall --dump plan --json           # the same, machine-readable
```

No password appears in either dump; the plan says only whether the root account is locked.

**`--dump probe` describes the machine.** It is what an installer bug report needs, and
[`sudo kdos report`](../04-programs/kdos-command.md#kdos-report) writes it into one redacted file
with the logs beside it. It prints:

- the firmware, processor and memory;
- whether this is the live session;
- the install size, and what a disk must hold for the install and for two slots;
- every disk, partition and logical volume, with the reason a disk would be refused and whether
  it gets only one slot.

Run as root, it first activates every LVM volume group, so that logical volumes appear. Run
without root, it reads what it may not open from the database of udev, the service that keeps
track of the machine's devices, so the filesystem types, labels and the ESP and BIOS boot marks
are still shown.

**`--dump plan` lists the steps an install would run.** It probes the machine as the install does
(the firmware, the disks and the install size) and uses the same planner as the wizard, so its
step list and skips are the real ones:

- Choosing `reuse` skips the Partition and Slot B steps.
- A disk too small for two slots skips Slot B.
- No native group or port and no boxed group or application chosen (or no catalogue on the
  medium) skips the Packs step.

The plan also prints:

- the ESP, the root and the BIOS boot partition the install will use, or that the disk will start
  on UEFI only;
- on LVM, whether there are two slots and how large each is;
- the `mkfs` command and the root's `fstab` line the filesystem choice turns into;
- the boxed groups and applications, their route and their estimated size, and the native groups
  and ports chosen.

Its `refused` line is the first refusal of the answers check or the target check. It therefore
says whether the disk is large enough, is the boot medium or is read-only, and whether a reused
ESP and root are acceptable.

**`--dry-run` rehearses an install.** It runs the whole wizard and the whole install, logging
every install command and executing none; the log is still written. A rehearsal differs from a
real run in these ways:

- What only a real run learns, such as the new root's UUID, is logged as not read.
- What the copy would carry, such as the login screen's set for the accent, is looked up on the
  live system.
- The header shows `DRY RUN` and the Summary button reads `REHEARSE INSTALL`, so the mode is
  visible on every page.
- `Open cfdisk` on the Layout page is disabled, since `cfdisk` writes its table itself. The page
  says so and points to the reuse plan, which rehearses with the partition table as it is.

The one thing a dry run does do is the unattended ending: combined with `--unattended` and the
default `reboot = 1`, it reboots the machine when the rehearsal finishes.

## What the installer writes

This table lists what the installer writes and where, for when you want to know which file holds
a choice you made. ESP is short for EFI System Partition, the small partition the firmware starts
the machine from, and Limine is the bootloader, the program that loads the kernel.

| Where | What |
|---|---|
| The ESP | Formatted FAT32 with the label `KDOS_EFI` (on the reuse plan, only when you asked for it). Limine: both EFI loaders, `EFI/BOOT/BOOTX64.EFI` and `EFI/BOOT/BOOTIA32.EFI`, the BIOS second stage `limine-bios.sys`, and the generated `limine.conf`, all at fixed paths. Each slot's kernel and initramfs in `EFI/kdos/a/` and `EFI/kdos/b/`, with a `release` record beside them naming the version that slot holds (read from its `/etc/kdos-release`), the A/B boot state `EFI/kdos/bootstate`, memtest86+ as `EFI/kdos/memtest.efi`, and the menu's font and wallpaper (`EFI/kdos/font.bin`, `EFI/kdos/wallpaper.png`) where the medium has them |
| The disk | Limine's BIOS boot code: its boot sector in the disk's first sector, and its second stage in the BIOS boot partition (on a dos partition table, in the gap after the boot sector) |
| Firmware | A boot entry labelled `KDOS`, on a machine booted through UEFI |
| Root | The system, copied from the live medium with `rsync`; with two slots, slot B is a copy of slot A |
| `/etc/fstab` | Prepended to, never replaced: the root, the ESP at `/boot/efi` (`umask=0077`), the shared `/home` and the bind of `/home/.kdos/packs` onto `/var/lib/kdos/packs` on the two-slot layout, and the swap volume, partition or `/swapfile`, above the shipped entries, which include the `/tmp` mount graphical applications depend on |
| `/etc/hostname`, `/etc/hosts` | The hostname, and the `127.0.1.1` line that resolves it locally |
| `/etc/keymap`, `/etc/kdos/xkb.conf`, `/etc/xdg/kxkbrc` | The console keymap; the graphical layout, when one was named, for the login screen, the session and its lock screen, and System Settings. `kdos-settingsd` rewrites `xkb.conf` and `kxkbrc` on every locale1 layout change, plasma-setup's on an OEM machine included |
| `/etc/localtime`, `/etc/profile.d/20-timezone.sh` | The time zone, as a link and as `TZ` |
| `/etc/modprobe.d/kdos-regdom.conf` | The zone's country, as the Wi-Fi regulatory domain |
| `/etc/sddm.conf.d/kde_settings.conf` | The `[Autologin]` group: the account, on an encrypted machine that asked for it; otherwise none, so the login screen is shown |
| `/etc/kdos/autologin-xdg/kscreenlockerrc` | With automatic login and *Start the session locked*: the setting that starts that session behind the lock screen, read by an automatic login alone |
| `/etc/plasma-setup-done` | Written by every install that made an account; left absent by an OEM install, which arms plasma-setup |
| `/etc/inittab` | The serial console's `S0` line, with its automatic root login removed; every other line as shipped |
| `/etc/xdg/kdeglobals` | The global theme of the chosen accent, `org.kdos.<accent>.desktop`, which every new account's first login applies |
| `/etc/xdg/kdosrc` | The desk the first login of every account lays out |
| `/etc/kdos/accent`, `/etc/vtrgb` | The accent of the boot splash and the sixteen colours of the text consoles |
| The `sddm` account's home | The login screen's colours, style and pointer for the chosen accent |
| `/etc/passwd`, `/etc/group`, `/etc/shadow` | The account, renamed and with its password hashed (SHA-512 `crypt`); in `wheel` only if you chose administrator; root locked or with its password. On an OEM install, the live account removed |
| `/etc/subuid`, `/etc/subgid` | The account's subordinate ID ranges, under its new name |
| The new home directory | Filled from `/etc/skel`, as a new account's is |
| `/etc/service.disabled/` | One flag file per service you turned off |
| `/etc/resolv.conf` | Copied from the live system, so the installed machine resolves names on first boot |
| `/swapfile` | The swap file, when you chose one on a one-slot layout and it was made whole |
| `/var/lib/kdos/packs` | The pack store, with the `staging` directory an import goes through and the `mnt` directory packs are mounted under; on the two-slot layout it is `/home/.kdos/packs`, bound there |
| `/var/lib/kdos/apps-pending` | The boxed application groups and applications you chose, one id a line, which your first login offers to build |
| `/var/lib/kdos/groups-pending` | The native groups and ports chosen during the install and not installed by it, for `sudo kdos update install --pending`: on a medium with no binary host every one chosen |
| `/var/lib/kdos/world`, `/var/lib/kdos/origin` | The ports the native groups and single ports added, as installed on purpose (a member the base image already held is not recorded), and the way each package the install added came (`prebuilt`) |
| `/var/lib/kdos/binhost` | The release's binary host index, fetched for the native groups and the firmware |

### What is not copied

The installed system is a copy of the live one, but some things belong to the live session alone
and stay on the medium.

**Directories copied empty.** The copy leaves out the contents of `/dev`, `/proc`, `/sys`, `/tmp`,
`/run`, `/mnt` and `/media`. The directories themselves are created, `/tmp` with mode 1777. It
also leaves out `/lost+found`.

**The live box store** (the container images, each box's directory and profile, and the
launchers, icons and commands that start them) is copied only when the alien app library is
ticked, the account keeps the name `kdos` and the install is not OEM; otherwise it is left out
(see [the alien app library](#the-alien-app-library)).

**The traces of the live session:**

- Every file under `/var/log` and `/var/cache` (the directories are kept), the installer's own log
  among them. The installed system's log and `last` therefore start at its first boot.
- Root's shell and atuin history and its caches.
- The whole live home, `/home/kdos`, apart from the box store when it is copied and the `bat`
  cache the image ships.

The live home holds the desktop that ran the install: its panels, its wallet, its file index, the
Welcome tour marked as seen. Carried over, the installed account would find the desk already laid
out and the tour already shown, so the Accounts step fills the new home from `/etc/skel` instead.

**The installer's own entry.** The **Install KDOS** entry and the live session's installer polkit
rule are left out, so an installed system never offers to install itself over its own disk. (polkit
is the service that decides which users may carry out administrative actions.)

**The machine's identity.** Two files are deliberately left out as well:
`/var/lib/dbus/machine-id` and the SSH host keys in `/etc/ssh/`. Each installed machine makes its
own: the machine ID on first boot, and the host keys the first time the SSH server starts. If they
were copied, every machine installed from one medium would share the same identity and the same
host keys.

### The ESP and the bootloader

This section explains where the installer puts the files that start the machine, and why.

**The kernel lives on the ESP.** The kernel and [initramfs](../06-reference/glossary.md#initramfs)
are copied onto the ESP, and `limine.conf` points at them there. Limine reads only FAT and ISO9660,
not xfs, f2fs or anything encrypted, all of which the installer offers as a root. Keeping the
kernel on the ESP is what keeps every choice bootable. Each root slot boots its own kernel from
its own directory; see
[One kernel per slot](../03-architecture/boot-and-init.md#one-kernel-per-slot).

The log records how much space the ESP has left against what a second slot's kernel needs. The
512 MiB ESP the erase plan creates holds several. A small ESP kept on the reuse plan may not, and
A/B updates are then refused.

**The menu file.** `limine.conf` sits at the root of the ESP rather than beside `BOOTX64.EFI`,
because that is the one location Limine searches on both firmware types. Its colours come from the
accent you chose.

**Starting on UEFI.** Both EFI loaders are installed, and firmware runs only the one it can
execute. `BOOTIA32.EFI` costs about a hundred kilobytes and makes the disk start on 32-bit UEFI
firmware. If the Limine build has no 32-bit loader, the install continues without it.

The firmware boot entry names one loader, chosen from `/sys/firmware/efi/fw_platform_size`, and
the ESP's partition number, read from the kernel. Where that number cannot be read, no entry is
written and the disk starts through the removable-media path instead.

**Starting on legacy BIOS.** The BIOS boot code is written whichever way the installing machine
booted, so one disk starts on both firmwares. `limine bios-install <disk> 2` puts Limine's second
stage into the erase plan's BIOS boot partition, and Limine then finds `limine-bios.sys` and
`limine.conf` at the root of the ESP. What a failure here does depends on how the installing
machine booted:

- On a machine that booted in legacy BIOS mode, it stops the install, because that machine has no
  other way in.
- On UEFI it is a warning on the Install and Done pages, and Limine's own `error:` lines are in
  `kinstall.log`.

A system installed this way has been booted on SeaBIOS (a legacy BIOS) in a virtual machine to the
login screen and a session, from slot A and from slot B picked in the menu.

**On the reuse plan**, the ESP's `EFI/BOOT/BOOTX64.EFI` and `EFI/BOOT/BOOTIA32.EFI` are replaced
with Limine's, as is the disk's BIOS boot code where the disk has room for it (a BIOS boot
partition, or a dos partition table). The installer then runs `kdos-bootctl loaders` on the new
menu, which adds an entry for each other system's EFI loader on that ESP or any other GPT ESP,
after the KDOS entries; see
[Boot and init](../03-architecture/boot-and-init.md#other-systems-loaders).

### The boot menu

The boot menu is the list of entries shown when an installed machine starts. It counts down for
ten seconds before booting `KDOS <version>`, titled with the release the slot holds (`KDOS 0.3`).
Press Up or Down to stop the countdown and choose another entry. Enter, Space or Right boots the
highlighted entry at once.

| Entry | Boots |
|---|---|
| `KDOS <version>` | The normal system, with a quiet console |
| `KDOS <version> (verbose)` | Every kernel and boot message on the screen, no splash. On an encrypted root the passphrase prompt is printed on the screen rather than drawn by the splash |
| `KDOS <version> (single user)` | Described in the menu as *A root shell for root's password, no desktop*. A verbose boot to single-user mode: the services start, then root's password is asked for on the console and a root shell opens, with no desktop and no other consoles. Leaving the shell continues to the normal system. See [Single-user and emergency mode](../03-architecture/boot-and-init.md#single-user-and-emergency-mode) |
| `Memory Test (memtest86+)` | memtest86+. Shown on UEFI only |

With two slots, `kdos-bootctl` writes an entry for the other slot as well, so the previous version
can be booted from the menu. A machine that will not boot needs one of these entries, which is why
the countdown is long enough to catch.

## Repairing an installed KDOS

When KDOS is on the disk and does not start, or its password is forgotten, start the live medium and
open the installer: **Repair…** on its first page (**Repair** in `kinstall`) puts the installed system
right and installs nothing. Your files, applications and settings stay.

1. Choose the system. It is named by its release, host name and disk. An encrypted disk shows what
   is on it once you type its passphrase.
2. Choose what to do:
   - **Make it start again** puts back the boot loader, its menu, the record of which slot starts and
     the kernels. Use it when the firmware does not find KDOS, as after another system's installer,
     a firmware reset or a deleted file on the EFI system partition. Parts that are right are left
     alone, your own kernel parameters among them.
   - **Check and repair its file systems** mends what can be mended without losing a file. Damage
     that needs a decision stops the repair and names the command; copy your files off first. A
     btrfs root is only checked.
   - **Set a new password** gives one account a new password. The password store, KWallet, still
     opens with the old one, and without it the passwords saved there stay locked. It cannot
     recover the passphrase of an encrypted disk.
3. Press **Repair** and restart when it ends, with the medium taken out.

A system that was hibernated loses its saved session, and anything not saved to a file with it: the
repair changes filesystems that session still has open. If the machine can still start, start it
and shut it down before you repair it.

What each part does exactly, and how to run a repair from an answer file, is in
[kinstall](../04-programs/kinstall.md#repairing-an-installed-system). A system that starts but whose
last update is bad needs no repair: choose the other slot in the boot menu (see [Going back to the
other slot](#going-back-to-the-other-slot)).

## See also

- [Getting started](getting-started.md): building and booting the image you are installing from
- [How KDOS is built](../05-developer/how-kdos-is-built.md): how the live image the installer
  copies is produced from source
- [kinstall](../04-programs/kinstall.md): how the installer works inside, and both of its front ends
- [Administration](administration.md): services, users, storage and updates after the install
- [Boot and init](../03-architecture/boot-and-init.md): A/B slots, encryption and the boot path
- [Applications](applications.md): installing applications after the install
- [Known gaps](../06-reference/known-gaps.md): what has not been booted or is not supported
- [The ports catalogue](../06-reference/ports-catalogue.md): the ports that provide the tools the
  installer checks for, such as `rsync`, `cryptsetup`, `lvm2` and `limine`

<!-- book-nav -->
---

*Part II — Using KDOS, chapter 6.* Previous: [5. Getting started](getting-started.md) · [Contents](../README.md) · Next: [7. The desktop](desktop.md)
