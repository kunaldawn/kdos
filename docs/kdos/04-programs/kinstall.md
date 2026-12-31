# kinstall

`kinstall` is the KDOS installer. It copies the running live system onto a disk and makes that
disk bootable. The live system is the KDOS you start from the
[medium](../06-reference/glossary.md#medium), the USB stick or disc image, before anything is
installed.

**If you only want to install KDOS**, read [Installation](../02-user-guide/installation.md)
instead. It walks through the installer page by page without the detail.

This chapter is the installer's reference. It is written for administrators who script installs
and for contributors who change the installer. It covers:

- the command-line options and keys;
- what each page asks;
- what each install step writes;
- the answer-file keys for unattended installs. An answer file holds the installer's answers in
  advance, and an unattended install runs from one with nobody at the keyboard;
- the repair of a KDOS already installed;
- the event stream the graphical installer reads;
- the reasons behind the design.

The installer has two front ends over one backend. A front end is the part you see and answer; the
backend is the part that does the work.

- **Install KDOS**, the graphical installer on the live desktop. It is a
  [Kirigami](../06-reference/glossary.md#kirigami) window that runs `kinstall` through `pkexec`,
  the program that starts another program as root on a desktop session's behalf, and draws its
  progress.
- **`kinstall`** itself, a full-screen terminal wizard. It works on a bare Linux console, inside
  Konsole and over a serial line, and it can install unattended from an answer file.

Both collect the same answers, check them by the same rules and run the same install steps.

Four terms recur throughout. The [glossary](../06-reference/glossary.md) defines the others, and
[Boot and init](../03-architecture/boot-and-init.md) explains the boot path the installer
prepares.

| Term | Meaning |
|---|---|
| **ESP** | The EFI system partition: the FAT32 partition the firmware and the bootloader read |
| **Slot** | One of the two root filesystems, A and B. An update is written into the slot that is not running; see [The A/B layout](#the-ab-layout) |
| **Point of no return** | The Summary page's install button. Nothing is written to any disk before it |
| **Plan** | How the chosen disk is used: `wipe` erases and repartitions it; `beside` adds partitions in its free space and keeps every one it has ([Beside another system](#beside-another-system)); `reuse` keeps its partitions and formats only the root; `manual` lets you partition it first and then reuses the result (with `cfdisk` in the terminal wizard, with Partition Manager in the graphical one) |

## How the installer works

This section is the map of the installer: which programs it is made of, when it first writes to a
disk, and how the part that installs reports to the part you see. Read it before the detailed
sections, which assume it.

The installer is three pieces:

| Piece | Where | What it is |
|---|---|---|
| `kinstall-core` | `src/system/kinstall-core` | The probe, the answers and the two checks every front end applies to them (the answers, and the target they name), the install steps, the files that make the machine a KDOS Plasma desktop, the dumps and the event stream. It uses `libkbase` and `libkcolor` and nothing that draws |
| `kinstall` | `src/system/kdos-installer` | The terminal wizard, drawn with `libktui`, linked with `kinstall-core` into one binary, `/usr/bin/kinstall` |
| `kdos-installer-gui` | `src/desktop/kdos-installer-gui` | The graphical installer, C++ and QML on Kirigami. It never installs anything itself: it reads `kinstall --dump … --json` and runs `pkexec /usr/bin/kinstall --config - --unattended --events json`. See [The graphical installer](#the-graphical-installer) |

**The pages only collect answers.** The pages of either front end fill in a configuration: the
keyboard, the time zone, the disk and plan, the account, the look, the services and the
applications. None of them writes to a disk. Everything waits for the Summary page's install
button, the point of no return; see [Nothing is written before the
summary](#nothing-is-written-before-the-summary).

There is one exception, on a real run. The manual plan opens a partition editor, and that editor
writes whatever partition table you save in it. A dry run, a rehearsal started with `--dry-run`
that executes no install command, does not open it.

**The install runs as a separate process.** The install itself is thirteen steps, and a
[repair](#repairing-an-installed-system) six of its own. They run in a
forked child process: a second copy of the installer that the first one starts and watches. The
child reports over a pipe, a one-way channel between two processes, one line per event. Each line
starts with a letter that says what it is: a step started or skipped, progress, a note, a log
line, a warning, a failure, or done.

Those lines feed everything you see:

- the terminal wizard draws the screen from them;
- `--events json` turns each into one JSON line on standard output, the stream a program writes
  its results to;
- both write `/var/log/kinstall.log`.

See [The install runs in a child process](#the-install-runs-in-a-child-process).

**A warning does not stop the install.** A warning, the letter `W`, is a condition the installed
system will lack while the install carries on. It is written to the log with a `warning:` prefix
and listed on the Install page and again on the Done page.

## Starting the installer

There are two ways in: the **Install KDOS** entry on the live desktop, and the `kinstall` command
in a terminal.

**The graphical installer.** On the live desktop, **Install KDOS** on the desktop and in the
application menu starts the graphical installer, `kdos-installer-gui`. The welcome tour's live
page opens the same entry.

The entry exists only on the medium. At every live boot, the boot step
`/etc/init.d/63_live-installer.sh` copies it from `/usr/share/kdos/installer` into
`/usr/share/applications` and onto the live account's desktop. With it the step copies the polkit
rule that lets the live session start an install without a password. (polkit is the service that
decides whether a desktop program may do something that needs root.) The copy of the system leaves
both out. An installed machine therefore offers no **Install KDOS**, and running the program there
asks for an administrator's password.

**The terminal wizard.** The terminal wizard needs root and a terminal. Root is the administrator
account, and `sudo` runs one command as root; the wizard needs it because it partitions and
formats disks. From Konsole on the live desktop, or from a console, this starts it:

```sh
sudo kinstall
```

Before it takes over the screen, the wizard prints `kinstall: measuring the live system...` on
standard error, the stream a program writes its messages to. It then walks the whole root
filesystem to measure how much it will copy. The walk does not cross filesystem boundaries, so
`/proc`, `/sys`, `/dev`, `/run` and `/tmp` are never entered. It takes seconds on the live image
and much longer on a development machine.

**A console of its own.** To keep the wizard away from anything else on the console, give it a
terminal of its own. The command below starts the wizard on the third virtual console,
`/dev/tty3`. A virtual console device is owned by root, so the redirection has to be made by a
root shell, not by an ordinary user's. That is why `sudo` runs `sh -c` with the whole command
rather than `kinstall` alone:

```sh
sudo sh -c 'kinstall < /dev/tty3 > /dev/tty3 2>&1'
```

Then switch to that console with Ctrl+Alt+F3.

A full-screen program redraws the whole terminal constantly. Whatever terminal you give it, a
spare VT (virtual terminal) or a serial line, carries nothing else for the whole install. The
disk-install harness, `testing/install-to-disk.sh`, runs its unattended install on `/dev/tty3`
this way; see [The other harnesses](../05-developer/testing.md#the-other-harnesses).

## Synopsis

This section lists every command-line option, then how the options are read, where the log goes,
which options need root, and what the exit status means.

```
kinstall [options]
```

| Option | Does |
|---|---|
| `--config FILE` | Read answers from `FILE`; `-` reads them from standard input, which is how the graphical installer passes the passwords without a file. Options later on the command line still apply |
| `--save FILE` | Write the current answers (the defaults, any `--config` file and any `--theme`) to `FILE` and exit; a file it cannot write is named on standard error with the reason ("kinstall: cannot write <FILE>: No such file or directory") and the exit status is 1 |
| `--unattended` | Skip the wizard and install from the answers |
| `--events json` | With `--unattended`: draw nothing, and write one JSON event per line on standard output. See [The event stream](#the-event-stream) |
| `--dry-run` | Log every install command and execute none. The header shows **DRY RUN**, and the Layout page's **Open cfdisk** is disabled: see [Trying it without installing](#trying-it-without-installing) |
| `--dump probe` | Print what the installer sees on this machine, and exit |
| `--dump plan` | Print the steps these answers would run, and exit |
| `--dump apps` | Print the boxed application groups and the native groups, ticked as the answers tick them, and the route the boxed ones would take, and exit |
| `--dump resolve` | Print the packages the chosen native groups and ports would install, what needs each and what they cost, and exit |
| `--dump repair` | Print the KDOS systems on this machine's disks and the encrypted partitions still locked, and exit. Root only. See [Repairing an installed system](#repairing-an-installed-system) |
| `--dump look` | Print the accents and desks the answers may name, and exit |
| `--dump keymap` | Print the console keymap the boot prompt types with for the answers' layout, whether a passphrase on that layout can be judged, and the characters the keymap types on other keys (`differ`) or alike (`same`), and exit |
| `--json` | Print `--dump` as JSON instead of text |
| `--payload-kb N` | With `--dump`: take `N` KiB as the size of the system the install copies instead of walking the tree, for the probe's sizes and the plan's checks. The graphical installer passes the figure its last root probe measured; see [The graphical installer](#the-graphical-installer). Without `--dump` it is refused: the install always measures its own |
| `--appbox-kb N` | With `--payload-kb`: of which `N` KiB is the box store |
| `--theme NAME` | The accent: `phosphor`, `amber`, `ice`, `bone`, `norton`, `borland`, `perfect` or `paper`. The default is `bone`. The wizard draws itself in it, and the install gives it to the installed machine; see the `theme` key under [Answer files](#answer-files) |
| `--no-mouse` | Keyboard only |
| `--ascii` | Draw boxes with `-`, `\|` and `+`, for terminals without line-drawing characters. It sets `KDOS_ASCII=1`, the lowest glyph tier of [libktui](../05-developer/c-libraries.md#libktui) |
| `--version` | Print `kinstall` followed by its version (`KI_VERSION` in `kinstall-core.h`) and exit |
| `--help`, `-h` | Print the usage and exit |

**How the options are read.** Options are read left to right.

- `--config` loads its file at the point it appears, so an option after it overrides the file.
- `--save` and `--dump` act only after the whole command line is read.
- An option that needs an argument and is last on the line counts as unknown.
- An answer file is read whole from a file, however long. From standard input it is read whole
  up to 32 KiB, more than twice the longest file `--save` writes, and a longer one is refused rather than
  read in part, because a cut line is a key with half a value.

**The log.** The log of a run is `/var/log/kinstall.log`. It is opened for appending, so a later
run adds to it. At every open it is set to mode `0640`, owner root, group `wheel` (`0600` where
the image has no `wheel` group). Those permissions let root and the members of `wheel` read it, so
the live account, an administrator, can open it from the window's Done page.

The log holds commands and their output and no secret. Passwords and the passphrase reach their
programs on a pipe, never in an argument, and nothing logs them. Each line carries an `[HH:MM:SS]`
stamp. A command longer than a line of about 1,000 bytes goes on in the next ones, indented and
broken between arguments. On the Install page `L` shows it in full, and on the Done page `L` opens it in the same
pager as **View log**.

**Where programs are found.** `PATH` is the list of directories a program name is looked up in. At
start `kinstall` sets `PATH` to `/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin`,
whatever it inherited. Every program the install runs is looked up by name, and `kdos` is in
`/usr/local/bin`. `pkexec`'s `PATH` leaves that directory out and `sudo`'s keeps it. Setting the
list means the graphical installer's runs find the same programs a terminal run does. A program
the install cannot execute is logged as `cannot run <program>: <error>` and counts as exit status
127.

**What needs root.** Only `--dump`, `--save`, `--help` and `--version` work without root. The
wizard, `--dry-run` included, stops on its first page with "must run as root — try: sudo kinstall"
until it runs as root. An `--unattended` run does not pass through that page; its first step,
Prepare, fails with "kinstall must run as root" instead.

**The exit status.** The exit status is the number a program hands back when it ends, which a
script can test.

| Exit status | Means |
|---|---|
| 0 | Finished: help, version, a dump, a saved answer file, a completed install, or the wizard quit |
| 1 | An unknown option, an unreadable `--config` file, a `--save` that could not be written, `--dump repair` without root, `--events` without `--unattended` or with anything but `json`, or an `--unattended` install that failed |
| 2 | `--dump` given something other than `probe`, `plan`, `apps`, `resolve`, `look`, `keymap` or `repair`, or, under `--events`, answers refused before anything was written |

## Keys

These are the keys of the terminal wizard, followed by the screen size it needs and what the mouse
does.

| Key | Does |
|---|---|
| Tab, Shift-Tab | Move between controls |
| Arrows | Move inside a list or a field |
| Enter, Space | Activate, toggle, choose |
| Alt+B, Alt+N | Previous or next page. Alt+Left and Alt+Right do the same on a terminal that passes them through; on a Linux virtual console the kernel's keymap takes them to switch consoles, so the bottom bar names `Alt+B/N` |
| Esc | Back a page, or close the help |
| PgUp, PgDn | Scroll a page taller than the screen; in the full log, scroll ten lines |
| F1 | Show or hide the key help |
| L | The full log: drawn in the page on the Install page, in `less` (or `more`) on the Done page |
| Ctrl+U | Clear a text field |
| Ctrl+W, Ctrl+Backspace | Delete the word before the caret; Ctrl+Left and Ctrl+Right move by word |
| Ctrl+Q, Ctrl+C | Quit the installer. It asks first, and while an install is running it warns that stopping leaves the target half written. The question opens on **Stay** (**Keep going** during an install), so Enter keeps the installer; Left or Tab, then Enter, quits. On the screen-too-small notice it quits without asking, as **The screen size** below says |

Alt+B, Alt+N, the two arrows with Alt and Esc do nothing on the Install and Done pages, which have
no navigation buttons.

**The screen size.** The installer needs a terminal of at least 62 columns by 18 rows. Below that
it shows a screen-too-small notice instead of the wizard. A Linux console cannot be resized from
inside it, so Ctrl+Q and Ctrl+C still work on the notice. No question fits on it, so with no
install running either key quits at once. A running install is not stopped from the notice: the
key does nothing until it has finished. The sidebar listing the pages appears only at 78 columns
or wider.

At 80 columns the page beside the sidebar is 54 cells wide and a key's value column 37. No line is
cut at the edge: on every page a value, a note or a description wraps under its own column, and a
list row longer than its column ends in an ellipsis. `testing/selftest.sh` draws every page at
80x33 and refuses one that cuts a line (see [selftest.sh](../05-developer/testing.md#selftestsh)).

On the 25-row Linux console some pages are taller than the screen. PgUp, PgDn and the mouse wheel
scroll them, a scroll bar marks the overflow, and moving the focus with Tab scrolls the focused
control into view.

**The mouse.** The mouse works everywhere, including on a bare console (see [The mouse works on a
bare console](#the-mouse-works-on-a-bare-console)). Clicking a finished page in the sidebar walks
back to it. Clicking a page ahead does nothing, because pages ahead have not been checked yet.

The sidebar's footer names three things: the accent, the mouse source (`evdev`, `sgr` or `off`)
and the colour mode (`24-bit`, `256`, `vt palette` or `ansi`).

## The pages

This section goes through the terminal wizard page by page: what each page shows, what it asks,
and what it refuses. A table of the pages comes first, then one entry per page in order.

The terminal wizard is eleven pages, and a twelfth, the
[repair](#repairing-an-installed-system)'s, that the **Repair** button on Welcome opens. Each has a fixed identifier, and an unattended install finds
the Install page by that identifier rather than by its position. The graphical installer's pages
are in [The graphical installer](#the-graphical-installer).

| # | Identifier | Title | Asks for |
|---|---|---|---|
| 1 | `welcome` | Welcome | Nothing; shows the processor, memory, storage, firmware and how much space the install needs |
| 2 | `keyboard` | Keyboard | The console keymap |
| 3 | `time` | Time | The time zone |
| 4 | `disk` | Disk | Which disk |
| 5 | `layout` | Layout | The plan, then the partitions, filesystem, swap, LVM and LUKS2 encryption |
| 6 | `accounts` | Accounts | Hostname; then your account now, or an OEM install that leaves it to the first person to start the machine; the login |
| 7 | `system` | System | Accent, desk, the boxed-application container library, services |
| 8 | `apps` | Applications | Which native groups the install downloads, and which boxed application groups this machine builds |
| 9 | `summary` | Summary | Nothing; the point of no return |
| 10 | `install` | Install | Nothing; shows progress |
| 11 | `done` | Done | Reboot |

Pressing **Next** runs the page's checks. When a check refuses, the page stays and the refusal is
shown in the bottom bar for eight seconds ("no disk found to install to" on a machine with no
disk). The bar's message runs to the column before **Back**, and one longer than that ends in an
ellipsis. The button on the page before the Summary reads **Review** rather than **Next**.

**Welcome.** This page shows the machine, so you can see what the installer found before you
answer anything:

- the processor and thread count;
- the memory. Under `KI_MEM_LOW_KB`, 2.75 GiB of `MemTotal` and the line `rcS` fails its `MEMORY`
  stage at, the row adds "under the 4 GB KDOS needs: the largest application is closed when memory
  runs out" in the warning colour. It refuses nothing (`ki_mem_low()`);
- the number of disks;
- the install size. This is what the copy writes, `ki_copy_bytes()`, split into the system and the
  box store when there is a store. The box store is what a boxed application installed in the live
  session stands on, under the live account's home (**Copy system** under [The install
  steps](#the-install-steps) lists it); a
  [box](../06-reference/glossary.md#box) is the container a boxed application runs in;
- the firmware, the software built into the machine that starts the operating system: `UEFI` or
  `legacy BIOS`, with "32-bit firmware" and "Secure Boot enabled" added when they apply. A
  firmware that enforces Secure Boot refuses the unsigned medium before the installer runs, so
  that one appears only where a boot manager skipped the check.

Under those, a preflight list checks what the install cannot do without. It marks each item that
fails with `!` and words it as the failure and its cost:

| Check | Failing line |
|---|---|
| running as root | not running as root — start it with sudo kinstall |
| a disk that is not read-only | no writable disk — nothing to install to |
| `rsync` | rsync missing — nothing can be copied |
| `mkfs.ext4` and `mkfs.vfat` | mkfs.ext4 or mkfs.vfat missing — the target cannot be formatted |
| `/usr/share/limine/BOOTX64.EFI` and `/usr/share/limine/limine-bios.sys` | no Limine payload (BOOTX64.EFI, limine-bios.sys) in /usr/share/limine — the disk would not start |

Limine is the bootloader KDOS installs, the program the firmware starts and which in turn starts
the kernel. Its payload is the two files named in the last row.

Last is a **HARDWARE** list, one line per device that [`kdos hardware`](kdos-command.md#kdos-hardware)
warns of, or a line saying that no device with a fault was found. It takes the rows the page has
left; past those one line says how many more there are. It decides nothing, and it is left out when
the report could not be read.

The page refuses to continue without root or without a disk that is not read-only.

The Summary runs the same checks. While one fails:

- it draws the failing line in the error colour above **BEGIN INSTALL**;
- the button is disabled;
- the status line reads "fix the marked Welcome line first".

Each of these items is needed after the disk has been erased. An install started past a failing
one would wipe the target and stop with no system on it, which is why the button is disabled.
**REHEARSE INSTALL** writes nothing and is not refused. A line that starts or stops failing while
the Summary is up leaves the focus on the control it was on.

The Prepare step asks for the Limine payload again, so a front end with no Welcome page refuses
before writing as well. Neither firmware is refused or warned about: a disk the installer
partitions starts on both (see [Both firmwares](#both-firmwares)).

**Keyboard.** This page sets the console keymap, the table that says which character each key
types. It lists every keymap under `/usr/share/keymaps` and `/usr/share/kbd/keymaps`, with a
filter field. A name too long for the list ends in an ellipsis, and a filter that matches nothing
leaves "(no keymap matches the filter)" in the list.

Moving the selection applies the map at once with `loadkeys`, and a test field shows what the keys
produce. The choice is written to `/etc/keymap` on the target, and the login screen and the
session take the graphical layout nearest it (see
[What the rest of the tree provides](#what-the-rest-of-the-tree-provides)).

**Time.** This page sets the time zone. It lists the zones in `/usr/share/zoneinfo/zone1970.tab`
(`$KDOS_ZONEINFO` replaces the directory, for testing) sorted by name, from `Africa/Abidjan`, with
a filter. A name too long for the list ends in an ellipsis, and a filter that matches nothing
leaves "(no zone matches the filter)" in the list. The note above the list says the zone can be
changed later in System Settings.

Beside the list, **SELECTED** holds the chosen zone and its `local time`, each label on a row of
its own with the value wrapped under it. The Summary names the zone alone. The `TZ` value the
install writes (`:/etc/localtime`) is not shown on either page.

When the zone changes:

- A filter that leaves one zone chooses it.
- Otherwise the zone changes only when the selection is moved or a row is chosen. Tabbing through
  the list therefore leaves the chosen zone (UTC, which the table does not list, included) as it
  was.

The hardware clock is left as it is. An image with no zone table offers `UTC` alone.

**Disk.** This page is where you choose the disk to install to. It lists the disks you can install
to, with each one's size, transport (`sata`, `nvme`, `usb`, `virtio` or `mmc`) and model, and
draws the selected disk's current partition table. Loop, RAM, optical, zram, device-mapper, MD,
floppy and NBD devices are never listed. (device-mapper is the kernel layer that builds one block
device on top of others, and MD is Linux software RAID.) The page preselects the first disk that
is neither the boot medium nor read-only.

How a disk is named:

- **The model.** The model is the one sysfs reports (sysfs is the kernel's own listing of devices,
  under `/sys`). Where udev's `ID_MODEL_ENC` is longer and starts with the sysfs one, the page
  uses that. (udev is the service that sets up device nodes and records what it learns about each
  device.) The value is read from `/run/udev/data/b<major>:<minor>`, its `\xNN` escapes decoded. The
  reason is that libata's sysfs model is the 16 bytes of a SCSI INQUIRY reply, which cuts a longer
  ATA name such as `Kingston-SA400S37` mid-word.
- **A disk with no model.** A disk whose driver reports no model (virtio-blk is one) is named by
  its transport, `Virtual disk`, `NVMe disk`, `Memory card` or `USB disk`, with its serial number
  where the driver has one.
- **A mapped partition.** In the partition table, a partition the probe marks `remap` reads
  `Ventoy` in its type column for Ventoy's boot partition, or `mapped` and the mapping's name for
  any other mapping.
- **A written USB stick.** Under the table of a written USB stick a line names the image it holds,
  such as `ISO 9660 image “KDOS_0_3” on the whole disk, 1.7G` (the probe's `iso_image`; see [the
  dumps](#checking-before-installing-the-dumps)).

The page refuses four kinds of disk:

- **The medium KDOS is running from**: the disk holding an ISO 9660 or squashfs mount. ISO 9660
  is the filesystem of a disc image, and squashfs is the compressed read-only image that holds the
  live root. On a Ventoy stick the medium is mounted as `/dev/mapper/ventoy`, and the disk is
  found through that device-mapper device's `slaves`.
- **Any other copy of the same medium**: a disk whose ISO 9660 image carries the medium id the
  boot's `kdos.medium=` names ("<disk> holds a copy of the medium this runs from"). Two copies of
  one build cannot be told apart. The [initramfs](../06-reference/glossary.md#initramfs), the
  small system the kernel runs first to find the real one, mounts whichever answers first, which
  need not be the one the firmware started. The id is read from the image's Volume Set Identifier.
  For a disk the probe cannot open (as when the graphical installer probes as the session's user),
  it is read from the Publisher Identifier udev records as `ID_FS_PUBLISHER_ID`.
- **A read-only disk.**
- **A disk that is too small**: smaller than the payload plus 768 MiB plus 2 GiB.
  - The 768 MiB (`KI_DISK_MARGIN`) covers the ESP, the BIOS boot partition and the copy's
    metadata.
  - The 2 GiB (`KI_ROOT_FREE_MB`) is what the root keeps free after the copy, for ext4's 5%
    reserve, the journal, the logs and the first logins.
  - The rule is `ki_disk_check()` on `ki_need_bytes()`, which the graphical installer and every
    install share (see [Fallbacks, and how an unattended run
    ends](#fallbacks-and-how-an-unattended-run-ends)).
  - The refusal reads "<disk> holds <X> MiB; the install needs at least <Y> MiB". The disk is
    rounded down and the need rounded up, so a refused disk never appears to hold what it needs.

A disk the page would refuse is drawn in the warning colour in the list, and the **install needs**
line is drawn in the error colour exactly when the selected disk is too small.

The page does not check which controller a disk is behind. A disk on a Fibre Channel, FCoE or
iSCSI adapter, or on one of the four old SCSI cards whose drivers need firmware, takes an install
whose root the initramfs never finds; see
[Known gaps](../06-reference/known-gaps.md#a-disk-behind-a-network-storage-adapter-or-a-firmware-loading-scsi-card-installs-and-never-boots).

The **payload** is the amount the size check above counts. It is what the live root holds, with
every name of a hard-linked file counted, so it is larger than the install size the Welcome page
shows. (A hard-linked file is one file stored once under several names.) Three points about it:

- It is the whole live root, less the box store when the store is not carried: **Install the alien
  app library** unticked, an OEM install, or a user name other than `kdos`.
- A native group ticked on the Applications page is downloaded into the target and is not counted.
- The answers that decide whether the store is carried come after this page: the user name and
  the OEM choice on the Accounts page, the alien-app box on the System page. The page counts the
  store as they stand when it is drawn (the default name `kdos` and the box ticked carry it), so a
  change there moves the requirement only when you pass the Disk page again. The install's own
  target check counts it with the final answers before anything is written.

**Layout.** This page decides how the chosen disk is divided. It offers four plans:

- **Erase the whole disk and lay it out for KDOS** (`wipe`): a GPT table with a 512 MiB ESP, a
  1 MiB BIOS boot partition, an optional swap partition and the root. GPT is a partition table
  format; a partition table is the list on a disk that says where each partition is. The page
  offers:
  - the filesystem;
  - swap (none, a file or a partition, with its size in MiB). Swap is disk space the kernel uses
    when memory runs short;
  - **Two system slots for safe updates (LVM)**, which is ticked by default and is what gives the
    machine two root slots (see [A root on LVM](#a-root-on-lvm)). The line under it gives each
    slot's size on a disk that holds two ("slots A and B, 11G each; the swap and /home are shared
    by both"), and on one that does not what two would need ("two slots need 29G; this disk holds
    one only — updates will have no second root");
  - **Encrypt the root filesystem (LUKS2)** with its passphrase typed twice.

  A bar and a table show exactly what will be written. The bar numbers each partition in its
  on-disk order, as the Disk page's bar does. The root is drawn in the accent. The partitions and
  volumes beside it are drawn in whichever bar fill, `KT_MID` or `KT_TEXT`, stands further from
  the accent in the chosen scheme, so the root's edges show in every scheme. On the Disk page's
  bar a partition that ends within half a cell of the disk's end reaches the end of the bar; free
  space of half a cell or more shows as shade.
- **Install beside what is there, in free space** (`beside`): the same choices as the erase plan,
  laid out in the largest unallocated space of the disk, which the bar draws beside the partitions
  that are kept. On a disk with a BitLocker volume the page says to save the recovery key first,
  whether KDOS fits or not. Where the plan is refused the page says why, and on a disk that holds
  Windows it adds how to make room there: Disk Management's **Shrink Volume…**. See
  [Beside another system](#beside-another-system).
- **Use partitions that already exist** (`reuse`): two lists, the ESP and the root, each row named
  as the Disk page's table names it. The root list holds the disk's partitions and then every
  logical volume on the machine (see [A root on LVM](#a-root-on-lvm)). **Reformat the ESP as
  FAT32** is ticked by default; leave it off when another operating system boots from the same
  ESP. The root is always reformatted. A line under the lists says where Limine's BIOS stage will
  go: the disk's BIOS boot partition, the gap after a dos table's MBR, or nowhere ("no BIOS boot
  partition: this disk will start on UEFI only").
- **Partition it myself first (cfdisk)** (`manual`): an **Open cfdisk** button runs `cfdisk`, a
  partition editor, on the chosen disk. When `cfdisk` exits, the installer re-reads the disks and
  switches to `reuse`. Under `--dry-run` the button is disabled, and the page says that `cfdisk`
  would write a real partition table and points to **Use partitions that already exist** to
  rehearse with the table as it is. The page asks for an EFI System partition, a Linux partition
  and, for legacy BIOS, a 1 MiB BIOS boot partition.

**Swap on the reuse plan.** The reuse plan shows the filesystem but no swap controls, and the swap
choice made on the erase plan still applies. That gives a swap file of the chosen size (4096 MiB
by default) on the reused root. When a swap partition was chosen it gives no swap at all, because
the reuse plan makes no partitions.

**The swap must fit beside one root.** On the erase and beside plans without two slots, a swap file
or partition comes out of the same room as the install. The disk, or its free space, must hold:

- the payload;
- 768 MiB;
- the 2 GiB the root keeps free;
- the swap;
- when the root is on LVM or inside LUKS, 32 MiB for their metadata.

The largest swap offered is therefore one that still leaves the root 2 GiB free.

A plan that does not fit is refused before anything is written. The refusal names the largest swap
that does fit, rounded down to a multiple of `KI_SWAP_MIN_MB` (256 MiB, the graphical Swap size
field's minimum and step): "a <N> MiB swap does not fit beside the install on <disk>: make it at
most <M> MiB, or none", or "…: choose no swap" when less than 256 MiB fits.

For example, with an install of about 5.1 GiB, an 8 GiB disk on LVM leaves room for only 121 MiB
of swap and is told to choose none, while a 10 GiB disk leaves 2169 MiB and is advised at most
2048 MiB. The largest swap moves with the payload the probe reports, so the figures differ from
medium to medium.

The terminal installer's swap size field accepts a size that does not fit; leaving the Layout page
runs the target check, which refuses it there. The A/B layout counts its swap volume in `ki_ab()`
instead (see [The A/B layout](#the-ab-layout)).

**Encryption carries over to the reuse plan.** The encryption checkbox is drawn on the erase plan
only, but its value is not cleared when the plan changes. A tick made on the erase plan and
followed by a switch to `reuse` (directly, or through `cfdisk`) encrypts the reused root, with no
checkbox on the page to show it. The Summary names LUKS2 on every plan, in the erase plan's LVM
line or else in an **encryption** line, so it is the place to check. Untick the box before leaving
the erase plan if the reused root is to stay unencrypted.

Under the passphrase pair the page names the console keymap the boot prompt types with, the one
chosen on the Keyboard page, and says that a character it has no key for cannot be typed there.
The passphrase is typed here on that keymap itself, so nothing else is checked; an answer file
that also names an XKB layout is judged as [The keyboard](#the-keyboard) describes.

**What the Layout page refuses.** The page first refuses five things of its own:

- a passphrase longer than 127 bytes ("the passphrase is longer than 127 bytes — make it
  shorter"), which is refused rather than cut, since a cut passphrase is not the one typed at the
  boot prompt;
- an empty or mismatched passphrase;
- a swap size of zero;
- the `manual` plan before `cfdisk` has run;
- a reuse plan with no ESP or root.

It then asks `ki_target_check()`, the target check every install shares (see [Fallbacks, and how
an unattended run ends](#fallbacks-and-how-an-unattended-run-ends)). That check refuses:

- encryption with a swap partition beside one root ("an encrypted root cannot have a swap partition
  outside it, where memory is written unencrypted — choose a swap file, or none"). That partition
  lies outside the LUKS container, and memory paged out to it, the open container's key among it,
  would be on the disk unencrypted. On the A/B layout the swap is a volume inside the container,
  and a swap file is inside the encrypted root, so both are accepted;
- encryption on an image without `cryptsetup`;
- LVM on an image without `lvm`;
- a volume-group name clash (see [A root on LVM](#a-root-on-lvm));
- on the beside plan, everything [Beside another system](#beside-another-system) lists;
- a swap that does not fit beside one root (above);
- an ESP and root that are the same partition;
- the disk's BIOS boot partition, or a partition the probe marks `remap`, chosen as the ESP or the
  root ("<node> is mapped to <name> — it cannot be written");
- an ESP that is held or, when it is not to be formatted, holds no FAT filesystem;
- a root that is an EFI system partition, an LVM physical volume or held;
- a root smaller than the install, its swap file and the 2 GiB of `KI_ROOT_FREE_MB` ("<root> holds
  <X> MiB, smaller than the <Y> MiB this install and its swap file needs with 2048 MiB left free",
  or "…this install needs with 2048 MiB left free" without a swap file);
- on a machine that booted in legacy BIOS mode, a reuse plan on a GPT disk with no BIOS boot
  partition, which could not start there.

**Accounts.** This page names the machine and decides who can log in to it. It asks first for the
hostname, the machine's name on a network: letters a–z, digits and `-`, neither starting nor
ending with `-`, at most 63 characters. The hint beside it reads "letters a–z, digits, inner -".
Then comes **Who sets it up**:

- **Set up my account now**. The page asks for:
  - the full name;
  - the user name: lowercase letters, digits, `-` and `_`, starting with a letter or `_`, at most
    32 characters. The hint reads "lowercase, no leading digit or -";
  - the password twice, with a strength meter. The meter rates the password by its length alone,
    as the graphical installer's hint does: under 8 characters `short`, 8 to 15 `fair`, 16 and
    over `long, good`. It is a 12-cell bar lit in three steps.

  **Administrator (member of wheel, may use sudo)** is ticked by default. Under **Login**, **Log in
  automatically after the disk passphrase** is offered only when the root is encrypted, and with it
  **Start the session locked**, ticked by default (unlocked with this password). On an unencrypted
  root the page says that the login screen asks for this password.
- **Let the first person to start it set it up (OEM)**: no account is made. The first time the
  machine is started, the setup wizard asks for the keyboard, time zone and network and makes the
  account. See [An OEM install](#an-oem-install).

**Lock the root account** is ticked by default (log in as yourself and use sudo). Unticked, a root
password is asked for twice.

The page refuses:

- a value longer than its limit, before any other rule, with the limit named ("the password is
  longer than 127 bytes — make it shorter"): 63 bytes for the hostname and the full name, 32 for
  the user name, 127 for the password and root's password. A limit counts bytes of UTF-8, so a
  letter outside a–z takes two to four of them. A longer value is never cut: a cut password is not
  the one typed at the login. Each field takes a few bytes past its limit, so what is typed past
  it is kept and refused rather than dropped;
- a malformed hostname ("a host name is letters a–z, digits and dashes, and does not start or end
  with a dash");
- a malformed user name ("a user name is lowercase letters, digits, - and _, and starts with a
  letter or _");
- a full name holding `:`, a control character or bytes that are not UTF-8: the first two would
  split the `/etc/passwd` line, and every program that shows the name reads it as UTF-8;
- an empty or mismatched password;
- an empty or mismatched root password while root is unlocked (whether or not the install is OEM);
- a user name the system already holds ("<name> belongs to the system — choose another user
  name"), flagged beside the field as you type. See [Names the system holds](#names-the-system-holds);
- a non-administrator while root is locked ("root is locked and <user> is not an administrator —
  nobody could ever gain privileges").

**System.** This page sets the look of the installed machine and what it runs from the start. It
has these parts:

- **The accent**, as eight radio buttons. An [accent](../06-reference/glossary.md#accent) is one
  of KDOS's eight colour palettes. Choosing one repaints the installer in it. On a terminal with
  24-bit or 256-colour SGR each radio has a swatch of that accent's own accent, mid and warning
  colours. A Linux console and a plain ANSI terminal show only their eight palette colours, so
  they draw no swatch, and the repaint is the preview.
- **The desk**, the panel layout the first login lays out: `kdos` (the default), `dock` or
  `tiling`, the last with KWin's auto-tiling script on from the first login. Each radio names the
  desk and its description wraps under it.
- **Install the alien app library** (the live session's box store, with its size), ticked by
  default. The store is carried only when the account keeps the name `kdos`, which the paragraph
  under the box says.
- **The five services** of [the service table](#answer-files). Each is a checkbox named by the
  service, with the name `service` takes in brackets (`NetworkManager (networkmanager)`) and what
  it is wrapped under it. A note says that each can be changed later with
  `sudo service enable <name>` or `sudo service disable <name>`, the name being the one in
  brackets (see [`service`](kdos-command.md#ksvc-and-service)).

**Applications.** This page chooses the extra software. There are two kinds. A
[native application](../06-reference/glossary.md#native-application) is compiled by KDOS and
installed on the system itself; a boxed application runs in a
[box](../06-reference/glossary.md#box). Both come in groups.

The page is one list: the native groups first, each marked `native` with its number of ports, then
the catalogue's boxed groups. Under the list, labelled lines say what the selection amounts to.
They count what an answer file named alone too, single applications and single ports, which have
no row of their own:

- `boxed` is the estimated size of the boxed selection and how many applications it holds, in the
  ticked groups and alone, each counted once ("92M, 1 application (an estimate)").
- `how` is the route the boxed applications take: "nothing ticked", or "recorded; the first login
  offers to build it" (or "them").
- `native` is how many native groups are ticked and ports chosen ("1 group and 2 ports"), and what
  happens to them. The wording depends on
  the binary host, the source of prebuilt packages (see
  [binhost](../06-reference/glossary.md#binhost)), and on the network:

  - "installed from this medium during the install" when the binary host is on the boot medium or
    on a mounted stick or disk (the [offline media](../03-architecture/packaging.md#the-offline-media));
  - "downloaded during the install" when a binary host is named and there is a network;
  - "recorded; installed after the first boot once there is a network" when a binary host is named
    and there is none;
  - otherwise "recorded for later (no package server)".

  In the last two cases the paragraph above the list says which ("No network was found" or "This
  system names no package server") with the command that installs them on a line of its own above
  the list. The command is `sudo kdos update install --pending` when the account is an
  administrator or the install is OEM, and `su -c 'kdos update install --pending'` when
  Administrator is unticked.
- `language`, when the keyboard or the time zone points at a language group, says which one and
  why (`lang-ja ticked for the Japanese keyboard`).

Every text the person reads calls the binary host a *package server* and a prebuilt package one
*ready to run*. The page reads the network again each time it opens (see [Native
groups](#native-groups)). See [The applications step](#the-applications-step) and [Native
groups](#native-groups).

**Summary.** This is the last page before anything is written. It shows every answer on one
screen, above a line reading "EVERYTHING ABOVE THIS LINE IS STILL REVERSIBLE".

*Starting the install.* The install starts from the **BEGIN INSTALL** button (**REHEARSE INSTALL**
under `--dry-run`) and only from it. **Next** is refused here: "press BEGIN INSTALL to start —
Next does not", "press REHEARSE INSTALL …" under `--dry-run`, and "fix the marked Welcome line
first" while a preflight line fails.

**BEGIN INSTALL** asks once more before it writes:

- On the erase plan: *Erase the disk?*, "Everything on <model>, <size> (<device>) is erased:
  <contents>. There is no undo.", with **Erase and install** and **Back**.
- On the beside plan: *Install beside what is there?*, naming the size of the unallocated space,
  that the partitions already there are left alone, and that a backup is wanted because a partition
  table is about to change, with **Install beside** and **Back**.
- On the existing-partitions plan: *Format <root>?*, naming the root and, with **Reformat the
  ESP** ticked, the ESP, with **Format and install** and **Back**.

The dialog opens on **Back**, so the Enter that reached the page, or a doubled one, writes
nothing. **REHEARSE INSTALL** executes nothing and starts at once. **Save answer file** writes the
answers to `/tmp/kinstall.conf` and installs nothing.

*What the page names.* The `applications` row counts the boxed groups ticked whole and every
boxed application chosen, in them or alone, each once, with the estimated size ("0 groups, 1
app, ~92M at first login"). The `native groups` row names the ticked native groups by title, and
a `native ports` row names each port an answer file chose alone, so the screen confirmed before
the erase lists everything the Packs step installs. The target row names the disk by model, size
and device. Under the line:

- The erase plan names what it destroys, by `ki_disk_contents()`: up to three partitions by type,
  label and size (an LVM physical volume as `LVM physical volume (volume group kdos)`, the
  graphical installer's words) and a count of the rest (`, and 27 more partitions`). It names
  fewer when the review leaves too few rows under it, down to none, so BEGIN INSTALL stays on an
  80x33 screen. On a whole disk with no partitions it names the signature.
- The existing-partitions plan names the root it reformats and, with **Reformat the ESP** ticked,
  the ESP too.

The Summary also says which firmwares the disk will start on.

Its swap row uses the Layout page's words: `swap volume` and `shared by both slots, <size> MiB` on
the A/B layout, `swap` and `swap file, <size> MiB` or `swap partition, <size> MiB` on one root.

When one root will keep less than 4 GiB (`KI_ROOT_LOW_BYTES`) free after the install and a swap
file in it, a `root space` row in the warning colour reads "<size> free after the install: too
little for application groups or boxed apps". With more, the row is not drawn.

**Install.** This page shows the install as it runs. It draws:

- a bar over the whole install, each step counted by its [weight](#the-event-stream);
- each step with its state and time;
- the elapsed time, which stops when the install finishes or stops;
- the warnings so far under **WARNINGS**;
- the tail of the log.

The status line under the page reads `preparing — nothing written yet` while the Prepare step
runs, `writing to disk` from the next step on, and `finished` or `stopped` at the end.

The warnings are a bulleted list, one bullet each, a repeated one once. Each starts with a capital
and is shown without the backticks round its commands, with a blank row between two when the page
has room.

How long lines are fitted:

- The running step's note (the copy's `364 MiB of 4.1 GiB, 25 MiB/s, about 0:03:15 left`) and a
  failed step's reason wrap under the column they start in.
- A log line wider than the page ends in an ellipsis, and **L** shows it whole.
- A line on the page has each tab set as spaces to the next multiple of 8 and every other control
  character dropped. `/var/log/kinstall.log` and the event stream keep every command's line as a
  terminal draws it: a backspace steps back one character and a carriage return to the line's
  start, and what follows is written over what was there, so a count mke2fs keeps in place
  (`0/144` and its backspaces) is logged as what it ends on. For a command whose lines are read
  as progress (rsync, `kdos update`), a carriage return ends the line instead. Blanks at a line's
  end are dropped, a line left empty is not logged, and tabs and other control characters stay
  as the program wrote them.

When a step fails, four buttons appear:

| Button | Does |
|---|---|
| **Retry step** | Runs the install again from the failed step, its elapsed time still counted from the first start |
| **View log** | Opens the full log |
| **Shell** | Runs a login `bash` on the console under the line "A root shell. Type exit to return to the installer." (through `ktui_run_console_note`, so the shell starts with `SHLVL=2` and `bash.bashrc` draws no banner over that line) |
| **Abort** | Quits |

When every step has finished, **Continue** appears and moves to the Done page. An unattended run
draws none of these buttons, only a line saying it ends by itself.

**Done.** This page reports the finished install and offers the restart. It shows:

- the time taken, the figure the Install page's elapsed time stopped at, in words that agree with
  their numbers (`took 1 minute 11 seconds`, `took 45 seconds`);
- the disk and the log path;
- the warnings under **FINISHED WITH WARNINGS** as the Install page lists them, when there were
  any;
- the order to restart in: choose **Reboot now**, and take the boot medium out when the screen
  goes dark;
- three buttons: **Reboot now** (after a confirmation) and **Back to the live desktop** (quit) on
  one row, and **View log** (in `less`, or `more` where `less` is missing) on the row under them.

After a dry run the page reports a rehearsal instead. Its heading reads **REHEARSAL COMPLETE**,
its status line `rehearsal: nothing written`, and its disk row `rehearsed on`. In place of the
order to restart it says nothing was written to the disk and the log names every command the
install would have run. It has no **Reboot now**, which would restart the live machine, and the
log in its RAM with it, for a disk with nothing to boot. **Back to the live desktop** takes the
first row and the focus, and **View log** stays under it.

The live root is a squashfs, a compressed read-only filesystem image, read from the medium, so
once the medium is out no program on it can start. Entering the page locks kinstall's mapped pages
in memory (`mlockall(MCL_CURRENT)`) while the medium is still in, so the system-call fallback
below can run without it.

**Reboot now** works down three steps:

1. It syncs the disks and runs `reboot`.
2. When `reboot` cannot run or exits with a failure, it tries the `reboot(RB_AUTOBOOT)` system
   call, which reads no file.
3. When that fails too (without `CAP_SYS_BOOT`), it prints `kinstall: could not restart:` and the
   reason, and exits.

**How the last pages are found.** The Summary's install button, the Install page's Continue button
and an unattended run all find their page by its identifier (`install`, `done`) rather than by its
position, so adding a page in front of them sends none of them to the wrong screen. The Install
page has no way back, so the Summary and its button are not reached again while the child runs. An
unattended run stays on the Install page and ends from there five seconds after the last step (see
[Fallbacks, and how an unattended run ends](#fallbacks-and-how-an-unattended-run-ends)).

## The install steps

This section says what the install does to the disk once the Summary's button is pressed. Read it
when an install fails at a step, or when you want to know where a file on an installed machine
came from. A table of the steps comes first, then one entry per step in order.

The install is thirteen steps, run in order in a child process (see [The install runs in a child
process](#the-install-runs-in-a-child-process)). A step that does not apply is marked skipped
rather than run.

| # | Step | Does | Skipped when |
|---|---|---|---|
| 1 | Prepare | Checks the target and the tools, stops every swap area but zram, takes down anything holding the disk | — |
| 2 | Partition | Writes the GPT layout: a 512 MiB ESP, a 1 MiB BIOS boot partition, an optional swap partition, then the root, or with LVM the physical volume that holds the root (both slots' roots on the A/B layout), inside a LUKS container when encrypted. The plan's line for the step says which, in at most 80 characters, which the graphical Summary's value column wraps inside itself ("write the GPT layout: ESP, BIOS boot, LVM volume for both system slots", with "encrypted LVM volume" when encrypted and "the root" on one slot). On `beside` it adds the same partitions but the BIOS boot one to the table that is there | The plan is `reuse` |
| 3 | Format | Encrypts and creates the volume group and its volumes if asked, then makes the filesystems | — |
| 4 | Mount | Mounts the root at `/mnt/kinstall`, the ESP at `/mnt/kinstall/boot/efi`, and on the A/B layout the shared home and the pack store | — |
| 5 | Copy system | Copies the live tree with `rsync`, without the live session | — |
| 6 | Packs | Installs the chosen native groups and ports into the target when the medium names a binary host and the network answers, records them for `sudo kdos update install --pending` otherwise, and records the chosen boxed applications for the first login. The plan's line for the step says which, in at most 80 characters: "native groups downloaded and installed, boxed apps recorded for the first login", or "native groups and boxed apps recorded; the first login says how to install each", the first login's notice naming the command | No native group or port chosen, and no application catalogue or no boxed group or application chosen |
| 7 | Firmware | Installs the firmware this machine's devices need and the medium does not carry, with `kdos firmware sync --root /mnt/kinstall` ([The firmware step](#the-firmware-step)) | — |
| 8 | Configure | The swap file, `fstab`, hostname, time zone, keyboard, login screen, services, serial console | — |
| 9 | Accounts | Users, passwords, groups, the new account's home | — |
| 10 | Theme | Writes the accent and the desk the first login takes, the splash's and console's accent, and the login screen's look, seeds `/etc/skel` and the new home in the accent, and with `screen_reader` on turns Orca on for the login screen and the account (see [The screen reader](#the-screen-reader)) | — |
| 11 | Slot B | Copies slot A, as it now stands, into the second root | The machine has one root |
| 12 | Bootloader | Limine on the ESP, kernel and initramfs for each slot, the menu, the BIOS boot code ([Both firmwares](#both-firmwares)), and on UEFI firmware the NVRAM entry. The plan's line for the step names what this firmware gets: "Limine on the ESP, the BIOS boot code, the UEFI boot entry" on UEFI, "Limine on the ESP and the BIOS boot code" on BIOS | — |
| 13 | Finish | Flushes and unmounts; on the erase and beside plans, lets go of the disk's volume group and LUKS container | — |

**Prepare** checks that the install can finish, then frees the disk. The step fails when:

- no disk is chosen;
- the answers check refuses the answers;
- the disk has gone;
- the installer is not root;
- the target check refuses the target (both checks are in [Fallbacks, and how an unattended run
  ends](#fallbacks-and-how-an-unattended-run-ends));
- a tool is missing: `mount`, `umount`, `mkfs.vfat`, `rsync`, the chosen filesystem's `mkfs`,
  `cryptsetup` when encrypting, `lvm` for a root on LVM, and `limine` on a machine that booted in
  legacy BIOS mode;
- outside a dry run, `/usr/share/limine/BOOTX64.EFI` or `/usr/share/limine/limine-bios.sys` is
  missing ("no Limine payload (BOOTX64.EFI, limine-bios.sys) in /usr/share/limine — the disk would
  not start"). The copy's source is the running root, and the Bootloader step finds the payload
  there or nowhere.

All of it is asked before anything is written. The step then frees the disk:

1. It runs `swapoff` on every entry of `/proc/swaps` except `/dev/zram*`. A swap partition or file
   on the disk then does not keep it busy, while the live session's compressed swap in memory
   stays on through the copy.
2. It unmounts everything under `/mnt/kinstall` and `/mnt/kinstall` itself, and lazily unmounts
   every mount whose device name begins with the disk's. The boot medium at `/mnt/iso` and a stick
   mounted at `/mnt/<name>` are beside the target, not under it, so this leaves them mounted.
3. On the `wipe` plan it takes down whatever holds the disk (see [A root on
   LVM](#a-root-on-lvm)); on `reuse` it unmounts the chosen root by device number.

**Partition** writes the new partition table. On the `beside` plan it adds to the one that is there,
as [Beside another system](#beside-another-system) describes. On `wipe`, in order, it:

1. runs `wipefs -a` on the disk, which removes the signatures of whatever was on it;
2. feeds `sfdisk --wipe always` the layout: ESP type `U` as partition 1, the BIOS boot type
   `21686148-6449-6E6F-744E-656564454649` as partition 2, swap type `S` as partition 3 when swap
   is a partition, and the root last, type `L`, or `V` for an LVM physical volume;
3. runs `partprobe` and `udevadm settle`, and waits up to five seconds for the root's node to
   appear;
4. writes zeros over the BIOS boot partition, because `limine bios-install` refuses one whose
   first sector still reads as FAT or NTFS from an earlier layout.

Partition names follow the kernel's rule: a disk whose name ends in a digit gets a `p` before the
number (`nvme0n1p1`), any other does not (`sda1`).

**Format** makes every filesystem the install needs. It:

- opens LUKS and builds the volume group when asked (see [An encrypted root](#an-encrypted-root)
  and [A root on LVM](#a-root-on-lvm));
- makes the root filesystem with the label `KDOS`, and on the A/B layout slot B's with `KDOS_B`
  and the home's with `KDOS_HOME`;
- formats the ESP with `mkfs.vfat -F 32 -n KDOS_EFI` when `format_esp` is set;
- runs `mkswap` on a swap partition or the swap volume (`KDOS_SWAP`).

Every filesystem is made here, so every UUID the boot state and `fstab` name exists before either
is written. A UUID is the identifier a filesystem is given when it is made, and `fstab`
(`/etc/fstab`) is the table of filesystems a system mounts when it starts.

**Mount** attaches the new filesystems where the copy will write. It mounts the root at
`/mnt/kinstall` and the ESP at `/mnt/kinstall/boot/efi`. On the A/B layout it then mounts the home
volume at `/mnt/kinstall/home` and binds its `.kdos/packs` onto
`/mnt/kinstall/var/lib/kdos/packs`, as `fstab` binds it at every boot. The box store and the packs
the copy carries therefore land on the volume both slots share.

**Copy system** copies the live system onto the new root. It runs `rsync`, a file-copying program,
from `/` to `/mnt/kinstall/`; `<rules>` stands for the include and exclude rules that leave out
what is listed below:

```sh
rsync -aHAX -x --numeric-ids --info=progress2 --no-inc-recursive \
      <rules> / /mnt/kinstall/
```

The copy leaves out:

- the contents of `/dev`, `/proc`, `/sys`, `/tmp`, `/run`, `/mnt` and `/media`, and `/lost+found`;
- every file under `/var/log` and `/var/cache`, this run's own log among them, so the installed
  system's log and `last` begin at its own first boot. The directories are kept: packages own them,
  and `kpkg check` reports one that is missing;
- root's `.bash_history`, `.cache` and `.local/share/atuin`;
- **the live session.** The live account's home is the desktop that ran the install: its panel
  layout, its wallet, its file index, the welcome tour marked as seen, its recent files and
  history. Carried over, the installed account's first login would find a layout already laid out,
  the desk chosen here never applied, and the tour already shown. Two things are kept: bat's
  syntax cache, which the image built, and the box store (`ki_store_paths`). The store is kept when
  the alien app library is wanted, the install is not OEM and the account keeps the name `kdos`.
  It is `.local/share/containers` and `.config/containers` (the images and containers and the
  engine's settings), `.local/share/kdos/boxes` (each box's writable layer and the `bin` the box
  binds over `~/.local/bin`, without which it does not start), `.config/kdos/boxes` (the
  profiles), `.local/share/kdos/alien-apps` (the launcher table), and the launchers, icons and
  shims under `.local/share/applications`, `.local/share/icons`, `.local/share/pixmaps` and
  `.local/bin`. Under any other name none of it is copied: every container in the store was made
  for `/home/kdos`, bound at that path and given that home, and Podman refuses a store whose
  recorded paths are not the home it is opened from, so a renamed account could start no box at
  all, a new one included. The Accounts step fills the rest of the home as a new account's is;
- what the live boot step `63_live-installer.sh` added: the **Install KDOS** entry in
  `/usr/share/applications` and the polkit rule `/etc/polkit-1/rules.d/49-kdos-installer-live.rules`.
  On an installed system the entry would offer to rerun the installer over the disk the machine
  boots from, and the rule would let any session do it unasked;
- what must be unique to each machine, `/var/lib/dbus/machine-id` and `/etc/ssh/ssh_host_*`, which
  the installed system generates on its first boot;
- the account files' backup copies, `/etc/passwd-`, `/etc/group-`, `/etc/shadow-` and
  `/etc/gshadow-`, which shadow's tools write beside each file they change and which would carry
  over a password set in the live session.

`rsync` exit status 24 ("some files vanished") is accepted, since files come and go on a running
live system. The excluded directories are then created empty, `/tmp` with mode `01777`.

The step's note is the line of progress you see while the copy runs. It has three forms:

- `<copied> of <total>, <rate>, about <H:MM:SS> left` ("364 MiB of 4.1 GiB, 25 MiB/s, about
  0:03:15 left");
- `<copied> copied, <rate>, about … left` when the install size is unmeasured;
- `<copied> of <total>, <rate>, estimating time left` until the time left has settled (below).

Sizes are in the units the graphical installer's other pages use: KiB under a mebibyte, whole MiB
under a gibibyte, GiB to one decimal.

The paragraphs from here to **The copy and low memory** explain how those figures are worked out.
They matter to someone changing the progress code, and can be skipped otherwise.

**What the total counts.** rsync's own percentage cannot be shown as it is. With `-H` its total
counts every name of a hard-linked file, but it copies only the first name and makes the others
links at no cost. On the live tree those extra names are about 15% of rsync's total, so its
percentage stops near 85% as the copy ends.

The payload walk therefore adds up the bytes of every name after a file's first (`st_nlink` above
1, counted once per inode). kinstall works with the total less those bytes:

- The note's `<total>` is the payload less those bytes, the install size the Welcome page shows.
  It is the walk's own figure and stays put. One worked out from rsync's whole-number percentage
  would move by a tenth of a GiB from line to line.
- The bytes left are worked out from rsync's total less those bytes. rsync's total is derived from
  its percentage once that is 10% or more, and from the payload before then. The bytes left are
  never less than the bytes done, so the bytes shown reach the total as the copy ends.

**What is read from rsync.** Only three things are taken from `--info=progress2`: the byte count,
the percentage and the file counts. The file counts are `to-chk=<left>/<total>`, which
`--no-inc-recursive` makes rsync print from its first line; `ir-chk=`, a list still growing, is
never read.

The rate and the time left are kinstall's own, measured on the monotonic clock (a clock that only
moves forward and is not changed when the time of day is set). kinstall measures them because
rsync's time field is the time taken by the file that just ended. The rate is the bytes over the
seconds since rsync started (`45 MiB/s`), and `--` in the first second.

**The progress bar follows the time, not the bytes.** Once there is a time estimate, the step's
fraction done is the seconds so far over those plus the time left (the figure shown, or the
estimate while no figure is shown yet). Before that it is the fraction of bytes. It never moves
backwards.

The reason is that the live tree's bytes are not spread like its time: two thirds of them go in
the first third of the copy. A bar of bytes would stand near its end through the last half minute
of small files and links. The time shown reaches 0 as the copy ends, and the step reaches 100%
with it.

**How the time left is estimated.** The time left is the bytes still to go at a cost per byte plus
the files still to go at a cost per file. Both costs are needed. A live tree copies its large
files at the disk's speed and ends in many small ones, where the per-file cost sets the pace.
Scaled from bytes alone, that tail would read as seconds when it takes a minute. Scaled from files
alone, the copy would read two or three times as long as it is.

- The two costs, and an intercept for the seconds rsync spends listing the tree before its first
  progress line, are fitted by least squares on up to 64 samples of the seconds, bytes and files
  done. The samples are thinned so they stay spread over the whole copy, and each weighs half as
  much for every 20 seconds it is older than the newest, so the costs are those of the part of the
  tree being copied now.
- Both costs are fitted only once bytes and files have each moved by a two-hundredth of their total
  without moving in step. Until then one cost is fitted with the other held at a floor (0.1 ms a
  file, or 2 ns a byte, below the 0.35 ms and 4 ns measured on a virtual disk), and the lower of
  the two estimates is used.
- There is no estimate until the samples span a second.
- A cost the copy has not shown yet cannot be known. In a tree whose large files all come before
  its small ones, the estimate is low until the small files start; since a figure once shown never
  rises, it then counts down more slowly and reads low through the tail. The live tree mixes the
  two from its first seconds.

**When a figure first appears.** No figure is shown until the estimate has settled; until then the
note says `estimating time left`. Early fits are low on a slow disk or before the small files
start, and high after a slow start. A figure shown from them would have to rise or stand still to
meet the copy.

The copy's fraction here is the seconds so far over those plus the estimate. The estimate has
settled in either of two cases:

- that fraction reaches 0.08 and the estimates of the last two seconds lie within 30% of the
  lowest of them;
- that fraction reaches 0.16, whatever the estimates do.

That fraction is of the estimate, not of the real copy. The forced settle therefore comes before a
fifth of the copy while the estimate is at most 1.31 times the real time left. A higher estimate
whose last two seconds still spread by more than 30% keeps the note at `estimating time left` past
a fifth.

The first figure shown is the estimate at that moment. From then on only the countdown moves it,
while the bar keeps following the estimate.

**How the figure counts down.** Once shown, the time left never rises, because a figure that
climbs while bytes go by reads as a copy going backwards. It is steered towards the estimate (the
highest one of the last tenth of a second):

- above the estimate, the figure falls to it at between one and eight times the clock's speed, so a
  high figure is corrected within a second or two;
- below the estimate, it counts at the clock's speed while within 6%, more slowly the further below,
  and at 0.58 of the clock's speed from 16% below, which lets the copy catch up with a low figure;
- rsync prints a line as each file ends and once a second through a large file, so when no line
  has come for 0.2 s, kinstall counts the figure down by itself. A front end that redraws once a
  second therefore never shows the same figure three times while the copy moves;
- a copy whose bytes and files have not advanced for 1.5 s is not moving and keeps its figure;
- the figure never drops below one second until rsync's last line (`to-chk=0/N`, or nothing left),
  so `0:00:00` is never shown on a copy still running.

**Slot B's copy** works the same way against slot A as it stands after the Packs and Firmware steps.
The step first walks slot A (`measuring slot A`) for its total, its hard-link bytes and its
profile. The native groups installed into slot A are therefore counted, and the bytes copied never
pass the total. That walk reads a tree just written, from the page cache. A dry run writes no tree
and keeps the live walk's figures for the system without the box store.

**Files are counted by what they cost.** rsync's `to-chk` counts every entry of its list, but a
directory, a symbolic link or a later name of a hard-linked file costs a fraction of a regular
file: about 0.1 ms against 0.35 ms, so each counts as 0.3 of a file. The live tree keeps some
twenty-five thousand links in its icon themes past the middle of its list. Charged a full file's
cost, they would make the rest of the copy read up to half again as long as it is.

The payload walk visits the tree in rsync's own order: in each directory, the entries that are not
directories by name, then each directory by name followed by everything under it. It records the
cost done after each 1/128 of the entries, with the box store and without it. The files done and
left that the fit sees are that cost, read at the same fraction of rsync's list.

**Recording and replaying a copy.** A copy can be recorded on one machine and its time estimate
checked on another. With `KINSTALL_COPY_TRACE=<file>` in its environment, kinstall appends every
line each copy's rsync prints to that file as `<seconds since the copy started> <line>`. Each copy
starts with a `# root` or `# slot-b` line holding the total and the hard-link bytes, followed by a
`# prof` line holding the walk's profile.

The selftest's `harness copy` replays such a trace on the host exactly as the installer worked out
its time left, so a copy recorded on real hardware can be checked without that hardware. Eight
thinned traces, five installs onto 30 GiB disks (both slots) and three onto 12 GiB (one slot), are
kept under `testing/fixtures/kinstall/`.

The selftest replays each, also slowed two, three and five times, and holds the figures a front
end would show to fixed bounds:

- no `--:--:--`;
- no figure that rises;
- from a fifth of the copy on, no figure more than a quarter above the real time left (a third for
  slot B's copy in `e2e10-30`, which no single set of constants brings under a quarter) or below
  about 0.6 of it.

With `KI_HARNESS_TICKS` in its environment the replay also gives the 0.2 s ticks kinstall's reader
gives when no line comes, so the countdown between lines is checked too.

Two files hold the detail. `testing/fixtures/kinstall/README` lists each trace, the exact bounds
the selftest holds and which copy sets each of them. `kinstall-core.h` names the range in which
each constant keeps every replay passing, and what fails past it. A disk or a tree unlike these
copies can still stray: because a figure never rises, a low start stays low to the end, and a
copy whose pace changes partway reads high or low through the change. Both copies of a recorded
A/B install of 0.3 are such ([Known
gaps](../06-reference/known-gaps.md#the-installers-copy-time-left-strays-on-an-ab-install-and-its-overall-bar-weighs-slot-b-by-the-live-system)).

**The copy and low memory.** The copy streams the tree through the page cache and can fire
`kdos-oomd`'s pressure trigger on a machine with little memory. `kdos-oomd` is the KDOS daemon
that kills the process that is starving the machine of memory. The daemon kills nothing while most
of memory is still available, and it never picks the copy, for this reason:

- When an install starts (other than a dry run), `kinstall` sets its own `oom_score_adj` to -900.
  That score tells the kernel how readily to kill a process when memory runs out: the lower the
  score, the less likely the process is to be chosen.
- The install child and every program it runs (`rsync`, `cryptsetup`, `mkfs`) inherit the score.
- The daemon passes over any process at or below -500 (see
  [kdos-oomd](daemons.md#how-it-decides)).

-900 is above the kernel's "never kill", so the kernel's own OOM killer (OOM is short for "out of
memory") can still end the install when memory is truly gone.

**Configure** writes the installed system's own settings. It first makes the swap file, on one
root only. It then writes the files listed in [What the rest of the tree
provides](#what-the-rest-of-the-tree-provides) and copies the live `/etc/resolv.conf`. Last, it
removes the automatic root login from the serial console, so that port asks for a login on the
installed machine (see [The login](#the-login)).

The swap file comes before `fstab` because `fstab` names it only once it is whole. A file
`fallocate`, `dd` or `btrfs filesystem mkswapfile` could not finish is deleted, never given to
`mkswap`. The install then goes on with no swap and the warning "the <N> MiB swap file could not
be made (exit <rc>), so this machine has no swap; the log says why".

The `fstab` lines it puts in front of the shipped file are:

```
UUID=<root>  /          <fs>  <options>            0 <pass>
UUID=<esp>   /boot/efi  vfat  defaults,umask=0077  0 2
UUID=<home>  /home      <fs>  <options>            0 <pass>   # A/B
/home/.kdos/packs  /var/lib/kdos/packs  none  bind  0 0       # A/B
UUID=<swap>  none       swap  defaults             0 0  # swap device
/swapfile    none       swap  defaults             0 0  # swap file
```

Not every line is written on every install:

- The two lines marked A/B are written for the A/B layout alone.
- The swap partition's or volume's line is written for a swap device.
- The swap file's line is written for a swap file made whole, on one root only.

The home's pass is 2 where the root's is 1, and 0 otherwise. Slot B gets the same file with its own
root's UUID on the first line; every other line names a volume both slots share.

**Accounts** makes the installed system's accounts. It:

- hashes the passwords with SHA-512 `crypt()` and a random salt, so the files hold a hash and not
  the password;
- renames the live account when the user name changed;
- rewrites `/etc/passwd`, `/etc/group`, `/etc/shadow`, `/etc/subuid` and `/etc/subgid`.

The root entry in `/etc/shadow` is always rewritten: locked (`!`) or with the root password. The
live image's root password never reaches the installed system: neither the image nor the copy
carries the `-` backups of these files.

The account's home is then made a new account's:

- `/etc/skel`, the template every new home is copied from, is laid under whatever the copy kept;
- the folders `/etc/xdg/user-dirs.defaults` lists are made (the first login's
  `xdg-user-dirs-update` writes the file over them);
- everything is handed to the account by number, because the target's `/etc/passwd` is not the
  live system's.

An OEM install instead takes the live account out of every database: its `passwd` and `shadow`
lines, its own group, its memberships and its subordinate ranges.

**Theme** gives the installed machine the accent and the desk the answers name. The look has two
halves.

*The machine's half* is written as files the first login takes. startplasma applies the global
theme at the first login, and the theme's layout script lays out the desk, so the account starts
exactly as a new account on this machine would. The table below lists the files.

*The account's half* is:

- the accent file, the terminal programs' colours, `LS_COLORS`, qt5ct and the Konsole profile,
  which a text console or an SSH login reads before any Plasma login;
- the lock screen's wallpaper, which no global theme carries.

The account's half is written by `kdos theme --account <accent>`, run with `env -i` and the home's
`HOME` and XDG directories, the target's `XDG_CONFIG_DIRS`. The command runs twice:

- once into the target's `/etc/skel`, so every account made later starts in the accent.
  `/etc/skel` stays root's;
- once into the new account's home, whose `.config`, `.cache` and `.local` are then handed to the
  account by number.

An OEM install has no account yet and seeds `/etc/skel` alone. A run that fails is a warning: the
first Plasma login brings the account into step.

| File | Holds |
|---|---|
| `/etc/xdg/kdeglobals`, `[KDE] LookAndFeelPackage` | The global theme, `org.kdos.<accent>.desktop`: colours, Plasma style, icons, cursor, splash, fonts and the window decoration |
| `/etc/xdg/kdosrc`, `[Desk] Layout` | The desk the theme's layout script lays out |
| `/etc/xdg/kwinrc`, `[Plugins] krohnkiteEnabled=true` | The tiling desk only: KWin loads its scripts before the first login's layout writes the same key into `~/.config/kwinrc`, so without it auto-tiling would start at the second login |
| `/etc/kdos/accent` | The boot splash's accent, read by `rcS` |
| `/etc/vtrgb` | The text consoles' palette |
| The `sddm` account's `kdeglobals`, `plasmarc`, `kcminputrc` and `kdos-background.png` | The login screen's look, copied from `/usr/share/kdos/greeter/<accent>/` and handed to the account |

The `/etc/xdg` files are the installer's and nobody else's. Settings are read from three places,
and the later ones in this list outrank the earlier:

1. KDOS's own defaults live in `/usr/share/kdos/xdg`, last in `XDG_CONFIG_DIRS`.
2. `/etc/xdg` is the machine owner's. The installer puts the owner's answers there, where they
   outrank the distribution's.
3. Each person's own settings outrank both.

Each file is edited in place where the image ships one, the key it owns replaced and every other
line and comment kept. An accent no `libkcolor` scheme names becomes the default, and an unknown
desk becomes `kdos`, so the step never names a theme the image does not carry. The boot menu's
colours are written with `limine.conf` itself.

**Slot B** makes the second root a copy of the first, on a machine with two slots. It:

1. mounts the second root at `/mnt/kinstall-b`;
2. copies slot A into it with `rsync -aHAX -x`. The `-x` keeps the copy on slot A's own
   filesystem, so the shared home and the ESP mounted under the target are not copied into a
   slot;
3. rewrites the root line of slot B's `fstab` to slot B's own UUID;
4. unmounts it.

Both slots then hold the same system, configured, with its accounts and its accent, and the first
update has an inactive slot to be written into.

**Bootloader** is described in [What the bootloader step writes](#what-the-bootloader-step-writes).

**Finish** flushes and unmounts the target. It runs `sync`, which flushes data still held in
memory to the disks, and unmounts everything under `/mnt/kinstall`, then `/mnt/kinstall` itself.

On the erase and beside plans it then lets go of the disk as Prepare takes it down: `lvm vgchange -an kdos`
and the LUKS container closed. Left active, the group's name would stand on this disk, and an
install onto another disk from the same live session would refuse it as a clash. A reused disk may
hold volumes the live session still uses, so the reuse plan leaves it as it is.

## Answer files

An answer file holds the installer's answers in advance, so an install can run with nobody at the
keyboard. You care about it when you install many machines the same way, or when you want to
rehearse an install before it touches a disk.

The file is plain text, one `key = value` per line. A line that starts with `#` is a comment, and
spaces around the key and the value are trimmed. Two options work with it:

- `--save` writes one, with every key except the three secrets (the passwords and the disk
  passphrase).
- `--config` reads one, from a file or, with `-`, from standard input.

The usual sequence is to save the defaults, edit them, look at what they would do, and then run
them:

```sh
kinstall --save answers.conf                 # the defaults, to edit
kinstall --config answers.conf --dump plan   # what they would do
kinstall --config answers.conf --unattended  # do it
```

A key the installer does not recognise is ignored. The installer names it on standard error,
`kinstall: <file>: unknown key '<key>' ignored`, before anything else runs. A misspelt key
therefore shows up in `--dump plan`, and does not install that key's default unnoticed. The
install writes the same line, without its `kinstall: `, into `/var/log/kinstall.log` before its
first step, and sends it as a log line of `--events json`. An unattended or graphical install's
standard error is read by nobody, and the log is where a missing program is looked for. Every
name the fallbacks below drop is logged the same way, each once.

A yes-or-no key is on when it is written `yes`, `true` or `1`, and off for anything else. Six keys
are read as a number instead (`format_esp`, `luks`, `lvm`, `root_locked`, `alien_apps`, `reboot`),
and for those `1` is on.

A text value longer than its limit in the table is refused by the answers check with the limit
named, never cut. The limits count bytes of UTF-8.

The table lists every key. LUKS is Linux's disk encryption, LVM is its logical volume manager, and
XKB is the keyboard layout system the graphical session uses.

| Key | Values | Default | Notes |
|---|---|---|---|
| `keymap` | A console keymap name | `us` | Written to `/etc/keymap` |
| `xkb_layout` | An XKB layout, such as `de` or `us,ru` | none | The graphical keyboard. Empty: the login screen and the session take the layout nearest `keymap`. See [The keyboard](#the-keyboard) |
| `xkb_variant` | An XKB variant | none | With `xkb_layout` |
| `timezone` | A `TZ` value | `:/etc/localtime` | Written to `/etc/profile.d/20-timezone.sh`. Keep the default: the colon form makes [musl](../06-reference/glossary.md#musl), the C library, read the same file `/etc/localtime` points at |
| `timezone_label` | A zone name, `Area/City` | `UTC` | `/etc/localtime` is linked to `/usr/share/zoneinfo/<zone>`, and the Wi-Fi country is taken from it |
| `disk` | A whole-disk device, such as `/dev/nvme0n1` | none | Required |
| `plan` | `wipe`, `beside`, `reuse`, `manual` or `repair` | `wipe` | Any other value is refused before anything is written, so a misspelt `beside` never erases the disk. `manual` behaves as `reuse` in an unattended run |
| `repair` | Any of `boot`, `check` and `password`, separated by spaces | none | What `plan = repair` does; see [Repairing an installed system](#repairing-an-installed-system) |
| `esp` | A partition device | none | The EFI system partition, for `reuse` |
| `root` | A partition or logical-volume device | none | The root, for `reuse`; for `repair`, either root of the system to repair, needed only where more than one is found |
| `format_esp` | `1` or `0` | `1` | Format the ESP as FAT32. It applies to `wipe` and `reuse`; with `wipe` the new ESP has no filesystem until it is formatted, so leave it at `1`. `beside` always formats the ESP it adds |
| `fstype` | `ext4`, `btrfs`, `xfs` or `f2fs` | `ext4` | An unknown name falls back to `ext4` |
| `swap` | `file`, `partition` or `none` | `file` | **Any other value means `none`**. A swap partition is made only on the `wipe` and `beside` plans; on `reuse`, `partition` means no swap at all. On the A/B layout either is a swap volume |
| `swap_mb` | Megabytes | `4096` | |
| `luks` | `1` or `0` | `0` | Encrypt the root with LUKS2. The wizard offers it on the `wipe` and `beside` plans; an answer file applies it to whichever root the plan names. Refused with `swap = partition` beside one root, whose swap partition would be outside the container |
| `luks_passphrase` | Text, at most 127 bytes | none | Never written by `--save` |
| `luks_console_ack` | `yes`, `true` or `1` | off | The passphrase can be typed at the boot prompt. Without it a passphrase the console keymap types differently is refused; see [The keyboard](#the-keyboard). Never written by `--save` |
| `lvm` | `1` or `0` | `1` | Put the root on LVM, with the `wipe` and `beside` plans. This is what gives the machine two root slots; see [A root on LVM](#a-root-on-lvm) |
| `hostname` | Text, at most 63 bytes | `kdos` | |
| `oem` | yes or no | no | Make no account; the first person to start the machine makes one. See [An OEM install](#an-oem-install) |
| `username` | Text, at most 32 bytes | `kdos` | The live account is renamed to this. A name the system holds is refused; see [Names the system holds](#names-the-system-holds) |
| `fullname` | UTF-8 text, at most 63 bytes | `KDOS User` | No `:` and no control character |
| `password` | Text, at most 127 bytes | none | The user's password. Never written by `--save`. **See the warning below** |
| `admin` | yes or no | yes | Keep the user in `wheel` |
| `root_password` | Text, at most 127 bytes | none | Used only when `root_locked = 0`. Never written by `--save` |
| `root_locked` | `1` or `0` | `1` | A locked root has no password and cannot log in |
| `autologin` | yes or no | no | See [The login](#the-login). Refused unless `luks = 1`, and on an OEM install |
| `autologin_lock` | yes or no | yes | With `autologin`: the session starts behind the lock screen |
| `screen_reader` | yes or no | the live session's | Orca speaks from the login screen and the first login. The default is whether Orca is on in the live session; see [The screen reader](#the-screen-reader) |
| `theme` | An accent name | `bone` | One of the eight `libkcolor` schemes. The answers check refuses any other name; the terminal wizard given one draws itself in `bone` |
| `desk` | `kdos`, `dock` or `tiling` | `kdos` | The panel layout the first login lays out. The answers check refuses any other name |
| `alien_apps` | `1` or `0` | `1` | Copy the live session's box store; it is carried only when `username` is `kdos` and the install is not OEM |
| `apps` | Space-separated group ids and application ids, or `none` | `none` | The catalogue's boxed groups, and single applications by id (`app.scribus`). Empty or absent means `none`, and an id the catalogue does not have is dropped and named on standard error and in `/var/log/kinstall.log`. See [The applications step](#the-applications-step) |
| `groups` | Space-separated native group ids, or `none` | `none` | The groups of `/ports/groups`, installed during the install. Empty means `none`, and an id no group has is dropped and named on standard error and in `/var/log/kinstall.log`. See [Native groups](#native-groups) |
| `ports` | Space-separated native port names, or `none` | `none` | Single ports of the tree `/ports/groups` stands in, installed beside the groups. Empty means `none`, and a name the tree has no recipe for is dropped and named on standard error and in `/var/log/kinstall.log`. See [Native groups](#native-groups) |
| `reboot` | `1` or `0` | `1` | Reboot when an unattended terminal install ends |
| `services` | Space-separated service names | `networkmanager bluetooth alsa cups` | A listed service is on when its name appears anywhere in the value; every other listed service is disabled |

The services an answer file can turn on or off, and whether each is on by default:

| Name | Service | Default |
|---|---|---|
| `networkmanager` | NetworkManager — wired, Wi-Fi and VPN | on |
| `bluetooth` | The bluez daemon | on |
| `alsa` | Restore mixer levels at boot | on |
| `cups` | The printing daemon | on |
| `sshd` | The OpenSSH server, which accepts remote logins | off |

Each name matches an init script `/etc/init.d/NN_<name>.sh`, one of the scripts
[`rcS`](../06-reference/glossary.md#rcs) runs at boot. A disabled service gets an empty file
`/etc/service.disabled/<name>` on the installed system, and `rcS` skips a service that has one.
Removing the file turns the service back on.

Two of the markers do more than their name says:

- `cups`'s marker also covers `cups-browsed` and `ipp-usb`. Both only hand printers to `cupsd`, so
  `80_cups` starts and stops them with it and they skip while it is not running. An IPP-over-USB
  scanner goes with `ipp-usb`.
- The live image ships `sshd`'s marker, and choosing the SSH server here is what removes it on the
  installed system. Port 22 stays closed in the firewall until `ssh` is opened there (see
  [firewall](daemons.md#firewall)).

Other services (udev, D-Bus, elogind, the display manager and the rest) are not choices and cannot
be turned off here.

**Passwords in an answer file are in plain text.** `--save` never writes `password`,
`root_password` or `luks_passphrase`, and the file's header says so. Add them yourself only if you
accept that credential sitting on the medium the file lives on. The graphical installer never
writes a file: it hands the answers to `kinstall` on standard input.

**An answer file without `password` installs nothing.** The answers check, which the Prepare step
applies to every install, refuses an account with no password (`set a password for <user>`) before
anything is written. It does so in a terminal `--unattended` run, on the wizard's Accounts page
and under `--events json` alike. An OEM install makes no account and needs no password. Always set
`password` in an answer file that makes an account.

### The login

This section says how the installed machine asks who you are: on the graphical login screen, and
on the serial console.

The installed machine boots to the login screen of [SDDM](../06-reference/glossary.md#sddm), the
display manager. Automatic login is set in one place: the `[Autologin]` group in
`/etc/sddm.conf.d/kde_settings.conf`. System Settings' Login Screen page writes the same file, so
the installer and that page never disagree. The image ships the live medium's group (the live
account, `Relogin=true`), and every install replaces it:

- **With `autologin` on an encrypted root**, the group names the account with `Relogin=false` and
  `Session=plasma`. The disk's passphrase is the question the boot already asked, so the login
  screen does not ask again.

  With `autologin_lock` on (the default), the installer also writes
  `/etc/kdos/autologin-xdg/kscreenlockerrc` with `LockOnStart=true`. SDDM's autologin PAM stack
  puts that directory first in `XDG_CONFIG_DIRS` for an automatic login and for nothing else.
  (PAM is the library that carries out the steps of a login, a stack is its list of steps for one
  kind of login, and `XDG_CONFIG_DIRS` lists the directories a program searches for system-wide
  settings.) The session therefore comes up behind the lock screen. Because the setting is tied to
  automatic login alone, turning autologin off later in System Settings cannot leave every
  password login starting locked as well.
- **Anywhere else** the group is removed and the login screen asks for the password. An unencrypted
  machine that logged in by itself would open for whoever switched it on, so `autologin` without
  `luks` is refused.

Every install that makes an account writes `/etc/plasma-setup-done`, which keeps the first-boot
wizard asleep. An OEM install leaves the file absent.

The same step makes the serial console ask for a login. The image's `/etc/inittab` runs
`serial-getty --autologin root … ttyS0` on the `S0` line. `serial-getty` hands its arguments to
`agetty`, the program that prints a login prompt on a terminal, and so logs root in on the serial
port with no password. That is right for a live medium. On an installed machine it would be a root
shell for anyone who plugs into the port.

The installer cuts `--autologin root` from that one line of the target's copy and keeps the rest
of the file as it ships, so `ttyS0` on the installed system is a plain `agetty` login prompt.
tty1's display manager and tty2's recovery prompt are not touched.

### The keyboard

A Linux machine has two keyboard settings: a keymap for the text consoles, and an XKB layout for
the graphical session. The installer asks once, and that one choice sets both. The time zone, in
turn, sets the regional formats.

**The console.** `/etc/keymap` is the console's keymap, which `kdos-getty` loads on every text
console. An answer that named only an XKB layout gets the console keymap of its first layout and
variant from `libkbase`'s table, the one `kdos-settingsd` uses too (see
[Console keymaps](../05-developer/c-libraries.md#console-keymaps)): the kbd map that types the
most of the layout's characters on the same keys. German gives `de-latin1-nodeadkeys`, Turkish
`trq`. A pair the table does not hold, or a map that is not installed, gives `us`. The Bootloader
step copies the name to the ESP as `EFI/kdos/keymap`, for the disk passphrase prompt.

**The passphrase at the boot prompt.** That prompt types with this console keymap, and a
passphrase it types differently from the layout the passphrase was typed on cannot be entered
there; with no recovery key the machine never opens. So with an XKB layout and `luks = 1`, the
answers check refuses the install, unless `luks_console_ack` is set, when:

- a character of the passphrase is one the table row says the keymap types on another key, or has
  no key for, or is a non-ASCII character it does not type alike ("the boot prompt's console
  keymap de-latin1-nodeadkeys types the passphrase differently from the layout de; choose one it
  types alike, or set luks_console_ack once it can be typed there"). The refusal reaches the plan
  dump, the install log and the `--events` line, so it names no character of the passphrase;
  `--dump keymap` lists the characters the keymap types differently;
- the layout is not Latin (Russian, Greek, the Indian scripts), the table holds no row for it, or
  `keymap =` names another map than the row's ("…which cannot be matched to the layout ru; set
  luks_console_ack once it can be typed there").

With no XKB layout the passphrase is typed on the console keymap itself, as in the wizard, and
nothing is refused. `kinstall --dump keymap --json` gives the keymap and the row's sets, which the
graphical installer judges a passphrase by as it is typed.

**The session, with an XKB layout.** Two files carry the layout:

- `/etc/kdos/xkb.conf` holds it for `kdos-settingsd`, which serves it as locale1's keyboard.
  (locale1 is the standard interface through which programs ask for the system's locale and
  keyboard. It is reached over D-Bus, the message bus the programs on one machine talk across.)
  The login
  screen's KWin reads it before anybody types, and startplasma hands it to every session.
- `/etc/xdg/kxkbrc` carries the same layout as the Keyboard page of System Settings shows it. KWin
  and the lock screen read it before that environment.

`kdos-settingsd` rewrites `/etc/xdg/kxkbrc` on every locale1 layout change. On an OEM machine the
layout picked in plasma-setup therefore replaces the installer's. A machine that never changes the
layout through locale1 keeps the installer's.

**The session, without an XKB layout.** `xkb.conf` is left as the image ships it, with an empty
layout. `kdos-settingsd` reads an empty layout as the layout nearest the console keymap. No
`kxkbrc` is written.

**The formats.** The time zone's country sets the formats:

- `/etc/xdg/plasma-localerc` gets `[Formats]` with `LANG=en_<CC>.UTF-8`. `<CC>` is the country
  `zone.tab` gives the zone, or failing a row there the first code of its `zone1970.tab` row
  (`ki_zone_country`).
- startplasma exports the group's keys into every session. Europe/Berlin therefore gives a 24-hour
  clock, day-first dates, metric units, A4 paper and the euro, in English.
- The Region & Language page of System Settings shows it, and a person's choice there outranks it.
- Qt formats by its own locale data. A country for which it has no English locale gets the United
  States' formats, as with no file.
- A zone with no country (UTC) removes the file.
- Changing the zone later does not rewrite it.

### An OEM install

An OEM install prepares a machine for somebody else: the system is installed, and the person who
first switches it on makes their own account. You ask for it with `oem = yes` in an answer file,
or with **Let the first person to start it set it up** on the Accounts page.

No account is made. The live account is taken out of every database, for two reasons: one left
behind would be a second login with the image's published password, and plasma-setup skips its
account page on a machine that already has a user. Root stays locked unless a root password is
given (the window's Account page offers one under OEM as well), and automatic login is refused.

`/etc/plasma-setup-done` is left absent. The boot step `/etc/init.d/62_plasma-setup.sh`, which
runs before SDDM starts, arms plasma-setup's first-boot wizard while the file is missing. It
prepares the wizard's account and home and runs plasma-setup's boot utility, which has SDDM log
that account in.

The wizard removes that automatic login as it starts, then:

1. asks for the keyboard, time zone and network;
2. makes the first real account, an administrator;
3. writes `/etc/plasma-setup-done`.

A wizard closed before it finishes leaves no automatic login behind; the boot step arms it again at
the next boot, and at every boot until `/etc/plasma-setup-done` exists. Once it exists the next
boot shows the login screen, and the boot step does nothing.

### The screen reader

An install made with Orca on lands on a machine that speaks from its first screen. `screen_reader`
defaults to the live session's own setting: on when the live account's `~/.config/kaccessrc` has
`[ScreenReader] Enabled=true`, which the medium's **KDOS Live (screen reader)** entry and
`Meta+Alt+S` both write (the last `Enabled` line of that group decides, as in KConfig). An answer
file's `screen_reader = yes` or `no` overrides it, and `--dump plan` says which (`screen reader`,
`"screen_reader"`).

With it on, the Theme step writes `[ScreenReader] Enabled=true`, keeping every other key of an
existing file, into:

- the `sddm` account's `~/.config/kaccessrc` (`/var/lib/sddm`), which the KDOS login screen reads
  as it appears, starting Orca as `Meta+Alt+S` there would;
- the new account's `~/.config/kaccessrc`, the key Plasma's screen reader module reads at login to
  start Orca;
- on an OEM install, `/etc/skel/.config/kaccessrc` instead, so the account plasma-setup makes
  starts with it.

Each file is handed to its account, mode 0644: the login screen reads its file as `sddm`, and one
it cannot read leaves Orca to `Meta+Alt+S`. `Meta+Alt+S` turns Orca off in a session as on any
machine; the login screen's file is changed with `kwriteconfig6` as root and then handed back to
`sddm` (see [Installing with speech](../02-user-guide/accessibility.md#installing-with-speech)). A
file that cannot be written is a warning, not a failed install. With it off nothing is written, and the login screen
and the session start silent until `Meta+Alt+S`.

### Fallbacks, and how an unattended run ends

This section covers what happens to a wrong answer: which mistakes are refused, which are quietly
replaced by a default, and how a run with nobody watching finishes.

**The answers check.** Every front end applies one check to the answers, `ki_answers_check()` in
`kinstall-core`, before anything is written. It refuses:

- no disk, or a disk path too long to hold;
- an accent or a desk that is not one of the names above;
- an XKB layout or variant holding a character XKB does not use;
- a value longer than its limit: 127 bytes for the disk passphrase and the root password, 63 for
  the hostname. Each field holds a few bytes past its limit, so a longer value is still longer
  when it is checked and is refused with the limit named rather than cut short. This comes before
  every rule below, which would otherwise judge a shortened value;
- a malformed hostname;
- a time zone that is not a zone name: `..`, an absolute path, a quote or a control character.
  The reason is that the `TZ` value is written between single quotes into a script every login
  shell sources;
- a missing or mismatched passphrase on an encrypted root;
- a reuse plan with no ESP or root;
- a swap size of zero;
- an unlocked root with no root password or two that differ;
- an OEM install with automatic login, since it makes no account to log in.

Unless the install is OEM, it also refuses:

- a user name, full name or password longer than its limit: 32, 63 and 127 bytes;
- a malformed user name, or a name the system holds: every user and group of the live root, every
  account `/ports/accounts` numbers and a fixed set (see
  [Names the system holds](#names-the-system-holds));
- a full name with `:`, a control character or bytes that are not UTF-8;
- a missing or mismatched password;
- a non-administrator with root locked;
- automatic login on an unencrypted root.

**The target check.** A second check, `ki_target_check()`, then holds the answers against the
machine as the probe saw it. It passes when:

- the disk is one the probe found, and by `ki_disk_check()` it is not the boot medium, not
  read-only and at least the payload plus 768 MiB plus 2 GiB;
- on the beside plan, the free space takes the install (see [Beside another
  system](#beside-another-system));
- an encrypted root has no swap partition: on the erase plan with one root a swap partition lies
  outside the LUKS container, and memory paged out to it is written unencrypted, so only a swap
  file or none passes (on the two-slot layout the swap is a volume inside the container);
- the tools the plan needs (`cryptsetup` for an encrypted root, `lvm` for the erase plan on LVM)
  are on the image;
- no volume group named `kdos` has a physical volume or an active volume on another disk;
- on the erase plan with one root, the swap fits beside the install;
- on the reuse plan, the ESP and root pass the rules the Layout page lists.

**Where each check is asked.**

- `--events json` asks the answers check before the install starts and exits 2 on a refusal.
- The Prepare step asks both in every install, the terminal wizard's, a terminal `--unattended`
  run's and an `--events json` run's included. It fails the install before anything is written.
  In an `--events json` run that is status 1, with the reason in step 0's `F` line.
- The wizard's Disk and Layout pages ask the target check before they let you on.
- `--dump plan` prints the first refusal of either. That is how the graphical installer's Summary
  page refuses what the install would.

### Names the system holds

The install renames the live account `kdos` to the person's account in place. A name that
`/etc/passwd` or `/etc/group` already holds would leave two lines of that name, and the first, the
system account's, with its locked password and `/sbin/nologin`, is the one every login finds: the
person could never log in. The answers check therefore refuses as a user name:

- every user and group of the live root the copy is made from (`/`);
- every name `/ports/accounts` gives a number to, which covers the accounts of ports installed
  after the install: `useradd -r` would fail on a name a person holds;
- `root`, `bin`, `daemon`, `sys`, `adm`, `nobody`, `messagebus`, `sddm`, `polkitd`, `sshd` and
  `plasma-setup` on any machine.

`kdos`, the live account, is left out, since it is the account renamed. The list is read once per
run, sorted, and printed as `reserved_names` by `--dump look`. The window's Account page reads that
list and refuses the name too. The Accounts step checks the target's own `passwd` and `group`
again before it rewrites either, and fails with "<name> already names an account of the system in
/etc/passwd — choose another user name" rather than write a second line.

`$KDOS_LIVE_ROOT` names a directory to read in place of `/`, for a test: its `etc/passwd`,
`etc/group`, `ports/accounts` and the live account's `kaccessrc` (see
[The screen reader](#the-screen-reader)).

**The fallbacks.** Three kinds of mistake fall back rather than fail. Each is read before the
point of no return, and refusing there would leave nothing installed over a spelling mistake:

- an unknown filesystem becomes `ext4`;
- an `apps` id that names no group or application is dropped and named on standard error and in
  the install's log (`kinstall: apps: no group or application named '<id>'; dropped`), a `ports`
  name the tree has no recipe for likewise, and a `groups` id that names no group likewise
  (`kinstall: groups: no group named '<id>'; dropped`);
- an `apps`, `groups` or `ports` value longer than the key holds (1 KiB, 1 KiB and 8 KiB; every
  native member of the tree picked singly is 2.4 KiB) keeps its whole words, and each word left
  off is named, `kinstall: <key>: '<word>' does not fit; dropped`. A word is never cut into
  another name;
- an unknown `plan` is no plan, and the install is refused; an empty or missing one is `wipe`,
  which erases the disk;
- an unknown `swap` becomes `none`. Check both with `--dump plan` before running unattended.

**How an unattended run ends.** A terminal unattended run ends by itself whichever way it went.
When the install finishes or fails, the last screen stays up for five seconds, then:

- an install that worked reboots the machine with `reboot = 1` (the default) and exits with status
  0 with `reboot = 0`; a `--dry-run` that worked exits with status 0 either way;
- an install that failed exits with status 1 whatever `reboot` says. Once the terminal is
  restored it prints `kinstall: <reason>` and `kinstall: the log is /var/log/kinstall.log` on
  standard error. A reboot would take the reason and the live session's log with it.

A failed run ends too, because a run that waited for success alone would sit on its error screen
indefinitely, and that is the run somebody most needs an answer from.

An `--events json` run never reboots. It exits with the install's status and leaves the reboot to
the front end that started it.

## Checking before installing: the dumps

```sh
kinstall --dump probe [--json]
kinstall --dump plan  [--json]
kinstall --dump apps  [--json]
kinstall --dump resolve [--json]
kinstall --dump look  [--json]
kinstall --dump keymap [--json]
kinstall --dump repair [--json]
```

A dump prints what the installer knows or would do, and installs nothing. Use one to check an
answer file before you run it, to see why a disk is refused, or to collect details for a bug
report. There are seven: `probe` shows the machine, `plan` shows what the answers would do, `apps`
lists the application groups, `resolve` lists the packages the chosen groups and ports bring,
`look` lists the accents and desks, `keymap` shows the console keymap the boot prompt types with,
and `repair` lists the KDOS systems already installed.

None needs a terminal, none writes to a disk, and each prints to standard output only. Run as root,
`--dump probe` and `--dump plan` first activate the machine's LVM volume groups, so that the volumes
on them can be listed. Only `resolve`, and `probe` run as root, write at all: the release's index,
into the cache in RAM that `resolve` describes. Each prints plain text, or JSON with `--json`. The
graphical installer builds its pages from them, with `--config -` for the answers so far.

The JSON form is a rendering of the same data in the same pass, not a second walk. Its
`"firmware_bits"` is the firmware's width, `32` or `64`, and `0` when the machine booted in legacy
BIOS or its kernel does not report the width.

**No password appears in any form**: the plan says whether root is locked and whether the root is
encrypted, never a password or passphrase. `testing/selftest.sh` checks this with a sentinel
value, and checks that `--save` never writes one either.

The rest of this section describes each dump in turn.

- **`probe`** is the machine as the installer sees it, and it is what to paste into a bug report.
  The sizes in it follow the answers given with `--config`: the swap, and whether the box store is
  copied.

  *The machine.* The probe reports:

  - the firmware, with Secure Boot, and in the text form its width when it is 32-bit;
  - the processor with its thread count. The text form prints `(8 threads)`; the JSON key is
    `cores`, which the window reads;
  - the memory, `memory_kb` in the JSON, with `memory_low_kb`, the `KI_MEM_LOW_KB` line under which
    a front end warns. The text form adds `(under the 4 GB KDOS needs)` under it;
  - whether the session is live.

  *The sizes*, at the top:

  - what the copy takes (`install_bytes`);
  - what the copy writes (`copy_system_bytes` and `copy_store_bytes`). This is the payload less
    every hard-link name after a file's first, which the copy makes a link at no cost. (A hard
    link is a second name for the same file.) These are the totals the progress line counts to
    and the text form's `copies` line. They are null when the payload was given with
    `--payload-kb`;
  - what a reused root must hold (`root_need_bytes`: the copy plus the 2 GiB of
    `KI_ROOT_FREE_MB`);
  - what a disk must hold (`need_bytes`);
  - what two slots need (`ab_need_bytes`).

  *Each disk.* For each disk the probe reports:

  - whether it is removable, read-only or the boot medium;
  - `boot_copy` (the text form's `BOOT MEDIA (copy)`) for a disk whose image carries the running
    medium's id. The id is read from its primary volume descriptor's Volume Set Identifier, or
    from udev's `ID_FS_PUBLISHER_ID` for a disk the probe cannot open;
  - whether the install fits (`fits`, with the reason in `problem`, by `ki_disk_check()`);
  - whether two slots do (`ab_fits`, by `ki_ab()` on that disk erased onto LVM). The text form
    prints a refused disk's reason, and `one slot`, under it;
  - the largest unallocated space, in `free`: its size (`bytes`), whether the beside plan can use
    it (`fits`, with the reason in `problem`) and whether two slots fit there (`ab_fits`). The text
    form's line is `beside:`;
  - whether an NTFS or BitLocker partition is on it (`windows`), and whether one is locked by
    BitLocker (`bitlocker`), from the volume's boot sector.

  It also reports the signature written on the whole device, with or without partitions:

  - `fstype` as blkid names it (`LVM2_member` for a physical volume, `iso9660` for a written
    stick) and its `label` (an ISO 9660 image's volume id);
  - for a physical volume, its group in `vg`, read from the `slaves` of an active volume in
    `/sys/block`, or from `lvm pvs` as root, and empty where neither knows it;
  - for an ISO 9660 image, its size in `fs_bytes`, from its primary volume descriptor, or from where
    its last partition ends when the device cannot be read (0 when neither is known);
  - `iso_image`, true when that image is what the disk holds. That is the case when every
    partition is one of its hybrid windows (holding FAT, ISO 9660 or no filesystem) and ends
    inside the descriptor's size. With the descriptor unread, it is the case when some partition
    starts inside the first MiB, where an image's windows do and no partitioning tool puts one. A
    stick repartitioned after it was written keeps the stale descriptor, and so its `iso9660`
    `fstype`, but not `iso_image`, and every front end lists its partitions as what an erase
    destroys.

  The text form prints the signature as `whole disk: LVM2_member, volume group kdos` or `whole
  disk: iso9660 KDOS_0_3`.

  *Each partition.* The probe reports its filesystem and label, and whether it is an ESP (typed as
  one in GPT, or 0xef in an MBR, as on a written stick), a BIOS boot partition or mounted. A
  partition that is a physical volume carries its group in its own `vg`, read the same way as a
  disk's.

  `remap` (the text form's `remap <name>`) marks a partition whose `/dev` node answers for another
  device than sysfs's partition. Its value is `ventoy` for the node Ventoy's hook points at the
  ISO's mapping, and the dm name otherwise. (dm is device-mapper, the kernel layer that builds one
  block device on top of others; LVM and LUKS both use it.) Such a node is never read, since it
  would read the other device. Neither is udev's record for the partition's device number, which
  udev probed through the same node. The partition is read from its whole disk at its own offset
  instead, so Ventoy's boot partition reads as `vfat VTOYEFI`, and it is never an ESP.

  An exFAT or NTFS filesystem is named by its boot sector, with its label and uuid taken from
  udev's record, since neither keeps the label in the boot sector. A filesystem no signature matches
  takes udev's type, label and uuid.

  *The logical volumes.* Run as root, the probe first activates every LVM volume group, as the
  wizard does, so the volumes it lists are the ones the reuse plan would offer. Run as an ordinary
  user, it lists only those already active.

  *Running as an ordinary user.* A device the probe may not open, which is every disk when it runs
  as an ordinary user, is described from udev's world-readable database instead,
  `/run/udev/data/b<major>:<minor>`. From there it takes:

  - `ID_FS_TYPE`, `ID_FS_LABEL` and `ID_FS_UUID` for the filesystem;
  - `ID_PART_ENTRY_TYPE` for the ESP and BIOS boot types;
  - `ID_PART_TABLE_TYPE` for the table.

  The graphical installer, whose dumps run as the session's user, sees what is on each partition
  this way.

  The probe measures the live system by walking the root filesystem, so the test suite runs it only
  with `--payload-kb`, which takes the size given and walks nothing.
- **`plan`** runs the same planner the wizard does, so the steps and their skips are the real
  ones. It probes the firmware and the disks as the wizard does. Whenever the answers name a disk
  the probe found, it also measures the live system, because the target check, the A/B decision
  and the slot size depend on it, or takes the size given with `--payload-kb`, as `probe` does.

  *The verdict.* The plan prints the verdict of the answers check and then the target check (see
  [Fallbacks, and how an unattended run ends](#fallbacks-and-how-an-unattended-run-ends)) as
  `refused`. The JSON also carries:

  - `swap_problem`, the target check's swap rule alone (a swap that does not fit beside the
    install on a disk that gets one system), or null. It is reported whatever else is refused
    first, and the graphical installer's Disk page shows it where the swap is chosen;
  - `root_free_bytes`, what one root keeps free after the copy and a swap file in it (null on the
    A/B layout). The text form prints it as `root free`;
  - `root_low_bytes`, the 4 GiB under which a front end warns of it;
  - `screen_reader`, whether Orca will speak from the login screen and the first login (see
    [The screen reader](#the-screen-reader)). The text form prints it as `screen reader`.

  *The filesystem and services.* The plan prints the `mkfs` command and the root's `fstab` line
  that the filesystem choice becomes, and the services turned off.

  *The keyboard.* The `keymap` and `keyboard` lines, and the JSON's `"keymap"`, name the console
  keymap the install writes to `/etc/keymap`: for answers that name only an XKB layout, the
  layout's own (`de` gives `de-latin1-nodeadkeys`; see [The keyboard](#the-keyboard)), and a
  `keymap` named in the answers over it. The `keyboard` line adds the session's layout.

  *The applications.* For the boxed applications it prints the selection, the route and an
  estimated size. The JSON's `"apps"` array lists the selection as it is recorded: a group ticked
  whole as `{"id", "apps", "bytes"}`, then each application chosen alone the same way with
  `"apps": 1`. It prints the native groups chosen as `groups` in the text form and as a `"groups"`
  array of ids in the JSON, and the ports picked alone as `ports` and a `"ports"` array of names.
  Beside those arrays the JSON carries three values:

  - `"binhost"`, true when `kdos update` has a [binhost](../06-reference/glossary.md#binhost) to
    fetch them from and false when they would only be recorded;
  - `"network"`, true when the machine has a default route, IPv4 or IPv6, on an interface that is
    up with a carrier. (A default route is where traffic goes for every network the machine is
    not directly on, and a carrier is a live link on the cable or radio.) The probe's text form
    prints the same as its `network` line;
  - `"medium"`, true when that binhost is on the boot medium or on a mounted stick or disk, and its
    `kdos-update.idx` names the release the TREE stamp names. (The TREE stamp is the file
    `/ports/TREE`.) The places are those of
    [The offline media](../03-architecture/packaging.md#the-offline-media), read by the same
    `medium.c` as `kdos update`;

  With a binhost, no network and no such medium the groups are recorded too, and the Packs step's
  line says so.

  *The partitions.* The plan names the partitions the install will use: the erase plan's ESP, BIOS
  boot partition and root by their device names, and on the reuse plan the disk's own BIOS boot
  partition, the MBR gap, or `none: the disk starts on UEFI only`. (The MBR gap is the unused
  space between the disk's first sector and its first partition.)

  *What it could not check.* Run as an ordinary user on the erase plan with LVM it says what it
  could not check, in `not checked` (`not_checked` in the JSON; see [Volume-group name
  clashes](#volume-group-name-clashes)).

  *The swap.* The swap it reports is the one the install makes: on the reuse plan a
  `swap = partition` answer makes none, and the plan says `none`. The text form prints it once: on
  the A/B layout with swap as the `swap volume   lvm kdos/swap, N MiB` line alone, and otherwise
  as `swap          file 4096 MiB` (or `partition`, or `none`).
- **`apps`** lists the catalogue's groups, each with its number of applications, its size and
  whether the answers tick it. Then it prints the route the ticked ones take: `pending` when any
  group or application is ticked, `none` otherwise. In the JSON each group carries `"members"`,
  an array of `{"id", "name", "runtime", "bytes", "chosen"}`: the application's catalogue id and
  name, the runtime row it is built on (`rt-qt`; empty for one built on the base alone), its size
  estimate or null where the catalogue gives none, and whether it is chosen, by its group or
  alone.

  The native groups follow. The text form prints a `native groups <n>` line and a row for each,
  ticked or not, with its id, its number of ports and its title, and `(for the Japanese
  keyboard)` after a language group the answers point at. A member that is a meta port, a recipe
  with no `source =` whose `build.sh` runs no command, such as `kde-gear-games`, counts as the
  ports in its `depends`, read from `core/<shelf>/<name>/kpkgbuild` beside the groups file. A port
  with no source whose `build.sh` writes files, such as `noto-cjk-prefer-zh`, is a member of its
  own. The JSON carries a `"native"` array of
  `{"id", "title", "ports", "chosen", "why", "bytes", "members"}`, `why` being that reason (`the
  Japanese keyboard`, `the time zone Asia/Tokyo`) or empty, and `members` the ports counted, each
  `{"name", "desc", "bytes", "present"}`: its recipe's description, its package's installed size,
  and whether the live root's package database already holds it. A present port is copied with
  the system, so `resolve` never lists it and a pick of it brings nothing. The sizes come from the
  release's package index in the resolution's cache (`$KDOS_UPDATE_CACHE`, or
  `/run/kinstall/binhost`): a member's is its own package's `I:`, and a group's is the sum of its
  members' with a present member counting 0. That is what the group's programs take themselves;
  what they need besides only `resolve` can say, for what is picked. A member the index does not
  hold is `null`, and so is its group's sum. With no index in the cache every native size is
  `null`. A `"ports"` array of the ports the answers pick alone follows; the text form prints
  them as its last line, `ports`.
- **`resolve`** lists every package the chosen native groups and ports would install, once each,
  with what needs it and what it costs. The release's own solver decides the list. `kinstall`
  runs `kdos update install --dry-run --prebuilt <port>` for each port the Packs step would hand
  `kdos update install`: a chosen group's ports one by one, as its line in `/ports/groups` names
  them, and then each port picked alone that no chosen group holds. It merges what those dry runs
  list. A group is asked port by port because its own dry run first measures the whole group
  against the live root's free space, which is RAM, and refuses before it lists anything. The
  live root is what the copy puts on the target, so nothing it already holds is listed.

  The dry runs read the release's index from the cache in `$KDOS_UPDATE_CACHE`, or from
  `/run/kinstall/binhost`, in RAM. `kdos update`'s state goes beside it, as `update.state`, and the
  dump writes nothing anywhere else. With no index there, root fetches the release's into it with
  `kdos update fetch --binhost-only`, when the Packs step could fetch it too (a binhost named, and a
  network or the boot medium's binhost). A `resolve` run as root waits for that fetch. A `probe` run
  as root starts it and does not wait: the fetch runs on, detached, its output discarded, its
  outcome the `binhost` line of `update.state`, and it writes files anybody can read. A dump run as
  another user reads the index root left and fetches none, since `kdos update fetch` needs root. The
  graphical installer runs its first probe as root on the live medium and every resolution as the
  session's user, so the index its Applications page reads is the one that probe fetched. With no
  index to be had, the list is the closure of the recipes' `depends` under `/ports`. It stops at
  what the live root holds and at a port of `ports/buildonly` that nothing names itself, and every
  size in it is unknown.

  The JSON is one object:

  - `"source"` is `"index"` or `"recipes"`, which of the two the list came from;
  - `"packages"` is an array of
    `{"name", "version", "picked", "needed_by", "download", "installed"}`, each package needed
    before what needs it. `version` is `<version>-<release>`. `picked` is true for a port a chosen
    group names or the answers pick alone. `needed_by` names each pick whose dependencies, followed
    through the recipes, reach the package, in the order of the picks. The walk follows the edges
    the solver follows: an edge into a port of `ports/buildonly` only where the index's `N:` line
    for the package names that port, or the package's stanza has no `N:` line, and with no index
    none. A pick is a group's member, with a meta port read as the ports it stands for, or a port
    picked alone. A pick another pick needs is both picked and needed. `download` is the package
    file's size and `installed` the index's `I:` for it, each null where it is not known, never 0;
  - `"download"` and `"installed"` are the sums of the listed sizes, null when one of them is
    null;
  - `"free_after"` is what the target's root keeps free after the system, a swap file in it, and
    the packages with their downloads, which stay in the target's cache. On the A/B layout it is
    the slot less the system, the box store being on the home volume. It is below 0 by what the
    packages lack room for. It is null with no root chosen, or when a size is not known;
  - `"refused"` is an array of `{"name", "why"}`: each port whose dry run listed nothing and
    failed, with the last `kdos update:` line it printed. That is a port the index does not cover,
    for one. The Packs step would record it in `groups-pending`. A refused pick needs nothing in
    the list;
  - `"boxed"` is an array of `{"id", "runtime", "bytes"}`, the boxed applications the answers
    choose, a whole group as its applications, each once, with its runtime row and its size
    estimate or null. They are recorded for the first login and resolve nothing here.

  The text form prints a `source` line, then a row for each package with its version, its sizes
  and `picked` or `needed by …`, then the totals, the room left, a `refused` line for each
  refusal and a `boxed` line for each boxed application. A front end that already has root's
  payload passes `--payload-kb` and `--appbox-kb`, as for `plan`, or the dump walks the payload
  to work out the room.
- **`look`** lists the accents, each with its label and its global theme `org.kdos.<name>.desktop`,
  the desks, the default of each marked, and the user names the answers check refuses
  (`reserved_names`, sorted; see [Names the system holds](#names-the-system-holds)).
- **`keymap`** is the console keymap the disk passphrase prompt types with for the answers' first
  XKB layout and variant (`keymap`, `layout`, `variant`), and what a passphrase is judged by
  against it (see [The keyboard](#the-keyboard)). `latin` is false for a layout that is not Latin.
  `judged` is false when no passphrase on the layout can be judged: a layout that is not Latin,
  a pair the table does not hold, or a `keymap =` other than the table's. Otherwise `differ` holds
  the printable ASCII characters the keymap types on other keys than the layout, or has no key
  for, and `same` the non-ASCII characters it types alike; both are empty when `judged` is false,
  and when the answers name no XKB layout, whose passphrase is typed on the keymap itself.
  It reads no passphrase, and prints none. The text form prints `differ` and `same` only when
  `judged` is.
- **`repair`** is `systems`, each with its `root`, `disk`, release `name`, `hostname`, number of
  `slots`, whether it is `encrypted` and the `users` that can log in, and `locked`, the encrypted
  partitions the answers' `luks_passphrase` did not open. It mounts each root read-only to read it,
  so it runs only as root.

## Trying it without installing

```sh
kinstall --dry-run       # every command logged, none executed
kinstall --ascii         # the lowest glyph tier
kinstall --no-mouse      # keyboard only
# rehearse an answer file
kinstall --config answers.conf --dry-run --unattended
```

A dry run is a rehearsal: the installer goes through the whole install and logs every command it
would run, but runs none of them. Use it to see the wizard, or to test an answer file, without
risk to a disk. The first command above is the dry run; `--ascii` and `--no-mouse` change how the
wizard draws and takes input, and the last command rehearses an answer file.

A dry run still needs root: the Welcome page and the Prepare step both refuse without it. This is
what it does:

- It walks every step and logs each command with "(dry run: not executed)".
- Its install steps write no file on any disk. `/var/log/kinstall.log` is still appended to.
- What a real install would learn from the copied system, it reads from the live root instead. The
  login screen's set for the accent is therefore found as the copy would carry it.
- A fact only a real run produces is logged as such ("root UUID: read back from … after mkfs,
  which a dry run does not run").
- The Packs step says `would record` and `would install group <id>`.
- The Layout page's **Open cfdisk** button is disabled, because `cfdisk` writes its table itself,
  outside every command the rehearsal holds back. The reuse plan rehearses with the disk's table
  as it is.
- The Done page reads **REHEARSAL COMPLETE** and offers no **Reboot now** (see **Done** under
  [the pages](#the-pages)).

An unattended rehearsal never reboots, whatever `reboot` says in the answer file: it exits 0 five
seconds after its last step, so the live session and its log are still there to read.

## The filesystem table

The installer offers four filesystems for the root, the filesystem that holds the installed
system. This section lists what each choice turns into, and why the columns differ.

Every choice about the root filesystem comes from one table row in `conf.c`. The menu, the `mkfs`
command (which makes the filesystem), the `fstab` line (which mounts it at boot) and the swap-file
step all read the same row.

| Filesystem | `mkfs` | Mount options | `fstab` pass | Swap file made with | Offered for |
|---|---|---|---|---|---|
| `ext4` | `mkfs.ext4 -F -L` | `defaults,noatime` | 1 | `fallocate` | The default: journalled, built into the kernel |
| `btrfs` | `mkfs.btrfs -f -L` | `defaults,noatime,compress=zstd:3` | 0 | `btrfs filesystem mkswapfile` | Snapshots and transparent zstd compression |
| `xfs` | `mkfs.xfs -f -L` | `defaults,noatime` | 0 | `dd` | Large files, parallel I/O; it cannot be shrunk |
| `f2fs` | `mkfs.f2fs -f -l` | `defaults,noatime` | 0 | `dd` | Log-structured, for flash: a stick, an SD card, eMMC |

The `mkfs` column is the tool's force flag, which writes over whatever the partition held, and its
label flag, which names the filesystem (`KDOS`, `KDOS_B`, `KDOS_HOME`). f2fs-tools takes `-l`
where the others take `-L`, and a flag a tool does not take fails the Format step after the disk
has been partitioned. The selftest runs each row's command against a stand-in that takes only its
tool's flags, and against the real tool where it is installed.

The Layout page draws each row as the radio, the name and the note on one line of the 54-cell body
an 80-column console leaves, so each note is at most 43 cells. A longer one wraps, and with every
`mkfs` present, as on the medium, the page's diagram falls below an 80x33 screen.

Three columns each prevent a failure that would only show up later:

- **Only ext4 gets a non-zero `fstab` pass.** A non-zero pass asks for a filesystem check at boot,
  and none of the others has a checker worth running then (`f2fs.fsck` exists, but it is a repair
  tool).
- **The swap file is made differently per filesystem.** A swap file is a file the kernel uses as
  extra memory, and `swapon` is the command that turns it on.
  - btrfs needs a file that is not copy-on-write and not compressed, and its `swapon` answers
    `Invalid argument` for one `fallocate` made. (Copy-on-write means a changed block is written
    to a new place instead of over the old one.)
  - `fallocate` leaves unwritten extents, space that is reserved but never written, and whether
    `swapon` takes those on xfs and f2fs depends on the kernel (the KDOS kernel does). On those
    two the file is therefore written out in full with `dd`.

  The wrong method installs cleanly and then boots with no swap and nothing saying why. Where
  `fallocate` or `btrfs` is missing, the step falls back to `dd`.
- **f2fs is a kernel module**, so it is in the module list of the
  [initramfs](../06-reference/glossary.md#initramfs), the small system that finds and mounts the
  root at boot. The list is in `script/phases/70_image/090_initramfs.sh`. ext4, btrfs and xfs are
  built in: `kdos.config` in the `linux` port sets all three to `=y`. The list names xfs as well,
  and copying a built-in driver is a no-op. A root on a filesystem the initramfs cannot load
  installs without error and does not boot.

A filesystem whose `mkfs` is missing from the image is still listed, marked "no mkfs on this
image", and the Prepare step refuses it before anything is written. The row stays visible because
a control that silently snaps back is harder to understand than one that says why.

## Beside another system

`plan = beside` puts KDOS in unallocated space and keeps every partition the disk has. The person's
side of it, making the room in Windows first, is in
[Installation](../02-user-guide/installation.md#beside-another-system). This section is what the
installer holds itself to. The code is `src/system/kinstall-core/gpt.c`, `conf.c`'s
`ki_beside_check()` and `install.c`'s `ki_beside_write()`.

**The space.** `gpt.c` reads the table itself, both headers and entry arrays with their checksums,
at the disk's own sector size, and takes the largest run no entry covers, on 1 MiB boundaries.
Smaller runs are left alone. The plan is refused, before anything is written, when:

- the machine started in legacy BIOS mode;
- the disk has a dos (MBR) table, or a *hybrid* one, whose MBR repeats some of the GPT's partitions
  and would go on describing the old layout;
- either copy of the GPT is damaged, or two entries overlap;
- fewer than three entries of the table are free;
- the largest free run holds less than the install needs (`need_bytes`);
- a volume group named `kdos` exists, on this disk or another.

**The layout** is the erase plan's without the BIOS boot partition: a 512 MiB ESP named `KDOS EFI`,
`KDOS swap` when a swap partition was asked for on one root, and `KDOS`, the root or the LVM
physical volume. The A/B decision, encryption and the volumes are the same as on the erase plan,
over the free run's size. KDOS never shares the ESP that is there: Windows makes one of 100 MiB,
which cannot hold two slots' kernels, and an ESP nobody else writes is one nobody else breaks.

**The write.** The Partition step reads the table again and stops if it is not the one the plan was
made from. It saves `sfdisk --dump`'s copy to `/run/kinstall/partition-table.sfdisk`, then appends
with `sfdisk --append`, naming each partition's number, start and size. It never writes a `label:`
line, which would make a new table, and it has `sfdisk` wipe nothing. It then
checks that every entry that was there still holds the same 128 bytes, and that each new device
node covers the extent just added, before any filesystem is made. The sectors that change outside
the new partitions are the table's own: the two headers and the entries added.

**When it fails.** A step retried after the Partition step finds its partitions and goes on.
Leaving the installer after a failure removes them again (`ki_beside_undo()`), as does an
`--unattended` run that failed. On success the saved table is copied to
`/var/lib/kdos/partition-table-before.sfdisk` on the installed system.

`testing/fixtures/kinstall/beside.py` runs all of it over disk images and compares every sector
before and after.

## Repairing an installed system

A repair puts an installed KDOS right without installing it again: a disk whose boot loader is gone,
a damaged filesystem, a forgotten password. **Repair** on either front end's Welcome page opens it,
and an answer file runs it unattended:

```
plan = repair
repair = boot check password
username = ann
password = the new one
```

**Finding the system.** The repair mounts every root filesystem on the machine read-only, without
replaying its journal, and takes one whose `os-release` says `ID=kdos`. The root it runs from is
never offered. The two slots of one volume group are one system. An encrypted partition is opened
with `luks_passphrase`; without one, or with a wrong one, it is listed as locked. When exactly one
system is found it need not be named; otherwise `root =` names either of its roots. "Without
replaying its journal" is `noload`, `norecovery` or `rescue=nologreplay`, whichever the filesystem
has: a read-only mount alone still replays it, which writes to a disk nobody has chosen yet.

It runs six steps in place of the install's:

| # | Step | Does | Skipped when |
|---|---|---|---|
| 1 | Prepare | Checks the answers, unmounts the system's filesystems and, when the system is [hibernated](../03-architecture/boot-and-init.md#hibernation), drops the saved session with a warning. That session still has these filesystems mounted, and waking it after a repair would damage them, so a session that cannot be dropped stops the repair | — |
| 2 | Check | `check`: `e2fsck -f -p`, `xfs_repair`, `fsck.f2fs -a` or, reading only, `btrfs check`, on both roots and the shared home, and `fsck.vfat -a` on the ESP. Damage a checker would have to choose about stops the repair with the command to run, before anything else is written; in a slot that holds no system it is a warning | `check` not chosen |
| 3 | Mount | Looks for a saved session again, on an ESP that the check may have mended, then mounts the roots and the ESP | — |
| 4 | Bootloader | `boot`: see below | `boot` not chosen |
| 5 | Password | `password`: the account's new password in `/etc/shadow` of both slots. An account made since the other slot was last filled is not in that slot, which is a warning. KWallet still opens with the old one, and asks for it | `password` not chosen |
| 6 | Finish | Flushes, unmounts, and lets go of the volume group and the container | — |

**What `boot` rebuilds.** The ESP is the one the system's `/etc/fstab` mounts, wherever it is. If no
partition has that UUID it is the disk's only ESP, and `fstab` is given its UUID. An ESP that is
empty, its first MiB all zeros, is formatted, with its old volume id. One that shows no filesystem
but is not empty may be a FAT with a damaged boot sector, holding another system's loader: the repair
stops and names the commands. One of several that are not this system's is never guessed at. On it
the step writes:

- Limine's loaders again, `EFI/BOOT/BOOTX64.EFI` included, and the NVRAM entry on UEFI firmware;
- `EFI/kdos/bootstate`, only when it is missing, torn, or names a filesystem that is not there. The
  new one starts the slot confirmed last, told by the date of that root's
  `/var/lib/kdos/loaders-searched`. A slot B whose volume holds no filesystem is left out of it,
  with a warning: the system then has one slot until the volume is formatted and named with
  `kdos-bootctl set-slot b`;
- `limine.conf`, only when no KDOS entry in it starts a root that is there. A menu that is right
  keeps its kernel parameters and any edits;
- each slot's kernel and initramfs, from that slot's own `/boot`, through `kdos-bootctl deploy`.
  When the active slot's cannot be written the step fails; the other slot's is a warning.

The disk's BIOS boot code is written again as the install writes it, except where it belongs to
another system: on UEFI firmware a disk with Windows, and on any firmware a KDOS installed with the
beside plan, told by its `/var/lib/kdos/partition-table-before.sfdisk`.

Files of other systems on a shared ESP are left as they are, except that the removable-media loader
`EFI/BOOT/BOOTX64.EFI` becomes Limine's, as the install makes it.

`--dump plan` with such answers names the system, the refusal if there is one and the six steps. As an
ordinary user it says that the systems were not looked for.

`testing/fixtures/kinstall/repair.sh` holds these decisions over directories and files.

## A root on LVM

LVM, the Logical Volume Manager, lets one partition hold several volumes whose sizes are not fixed
by the partition table. KDOS uses it to give a machine two root slots and a shared home. Three LVM
words recur below: a *physical volume* is a partition handed to LVM, a *volume group* is a pool
made of one or more physical volumes, and a *logical volume* is a piece of that pool that is used
like a partition.

The erase and beside plans can put the root on LVM, and the reuse plan can put it on a logical volume that
already exists. Either way `root=` and the `fstab` line name the filesystem's UUID, as for a
partition, and the initramfs activates every volume group before looking for it; see
[Activating volume groups](../03-architecture/boot-and-init.md#activating-volume-groups).

### The erase plan's layout

The erase plan's layout is fixed:

- The ESP, the BIOS boot partition (which the beside plan does not make) and any swap partition stay
  plain partitions.
- The root partition is typed Linux LVM and becomes the only physical volume of a volume group
  named `kdos`.
- With encryption on, LUKS is opened on the partition and the physical volume is inside it, so one
  passphrase opens the whole group.
- The commands are `lvm pvcreate`, `lvm vgcreate` and `lvm lvcreate`, not the short names, which an
  image need not carry.

### The A/B layout

LVM on the erase plan is the default, because it is what gives the machine two root slots. An
update is written whole into the slot that is not running, and a machine with one root has nowhere
to write it. When the group has room, the Format step makes four volumes:

| Volume | Size | Mounted at |
|---|---|---|
| `root_a` | One slot | `/` when slot A runs |
| `root_b` | One slot | `/` when slot B runs |
| `swap` | `swap_mb`, when swap was asked for (a file or a partition both become this volume) | — |
| `home` | The rest of the group (`-l 100%FREE`) | `/home`, by both slots |

**How big a slot is.** A slot holds the system, what is installed on it and room for its next
version. Its size (`ki_slot_mb()`) is the larger of two figures:

- the live system less the container library, plus half as much again for an update to grow into;
- 30% (`KI_SLOT_SHARE`) of the group's room after the metadata and the swap.

It is never less than 11 GiB (`KI_SLOT_MIN_MB`), and it is rounded up to a whole GiB. The floor is
the next release with the largest native group. 0.3's system copies 5.1 GiB and the `office` group
adds 2.2 GiB in the slot, 7.3 GiB together. With a sixth more for a release's growth, the next
release with the same group is about 8.5 GiB, which ext4 on 11 GiB holds with about 2 GiB left for
the logs and the package cache. Half again the system alone leaves no room for a group, so a slot
sized by it alone fills on the update after a group is installed (the measurement is in
[Known gaps](../06-reference/known-gaps.md#a-v02-machine-with-small-slots-may-have-no-room-for-the-update-after-03)).

With the floor, two slots, the least home and the ESP need a disk of about 26.5 GiB with no swap
and 30.5 GiB with the default 4 GiB swap (`ab_need_bytes` in `--dump probe`). A smaller disk gets
one root.

The share is there because the medium carries the base alone. Every native group a person
installs, at the install or later, goes into the slot, and its downloaded packages stay in the
slot's binhost cache for the next update's [deltas](../06-reference/glossary.md#delta).

**When the group has room.** The group has room when, after 32 MiB for the LUKS header and LVM
metadata, it holds two slots, the swap and a home of at least 4 GiB plus the container library the
copy carries into it (`ki_ab()`). The Layout page, the Summary, `--dump plan` and the Format step
all ask the same two functions, so the layout shown is the layout created.

**What the slots share.** What both slots share lives on the home volume: the homes themselves,
and the [pack store](../06-reference/glossary.md#pack-store), which `fstab` binds from
`/home/.kdos/packs` onto `/var/lib/kdos/packs` at every boot. A slot is replaced whole by an
update, and packs and boxes are never part of one; kept in a slot they would be gone after the
switch. The [Slot B](#the-install-steps) step fills the second root, and the boot state names both
(see [What the bootloader step writes](#what-the-bootloader-step-writes)).

**When it does not fit.** A group too small for that holds one root: `root_a` takes the whole
group, with no `root_b`, no `home` volume and swap as a file. The reuse plan and an erase plan
without LVM give one root too.

### Volume-group name clashes

The erase plan names its volume group `kdos`, so a group of that name on another disk of the same
machine is in the way.

A name clash is refused before the point of no return. If a volume group called `kdos` has any
physical volume on another disk, `vgcreate` would fail after this disk had been erased. A group
wholly on the target disk is no clash, because the erase removes it.

**How the check looks.** It looks in two places:

- It asks `lvm pvs` for every physical volume and its group. This catches a group with no
  volumes, one whose volumes did not activate, and one spanning the target disk and another.
  `pvs` reads the labels only as root.
- It also reads the group's active volumes from sysfs, which needs no privilege. It looks for a
  `/sys/block/dm-*` device whose `dm/uuid` starts `LVM-`, whose `dm/name` is `kdos-<volume>` and
  one of whose `slaves` is off the target disk.

**What an ordinary user's plan misses.** A plan made as an ordinary user therefore refuses a clash
with an active group, and sees no inactive one: that takes root. Such a plan says so wherever it
would make the group (the erase plan on LVM). The text form prints `not checked   as this user:
volume groups on other disks that are not active; the install checks them as root`. The JSON form
carries the same words in `not_checked`, which is `null` in a root plan and in one that makes no
group.

The live medium's `03_lvm.sh` activates the groups it finds at boot. One that is not active,
because it was deactivated since or its disk came later, is seen only as root. The graphical
installer therefore runs its first probe and the Summary's plan as root (see [The graphical
installer](#the-graphical-installer)), so the Summary refuses the clash the install would.

**What the refusal says.** On a disk that gets two slots, the refusal reads "a volume group named
kdos is already on another disk — rename it with vgrename, or untick Two system slots". A disk too
small for a second slot still shows the box, and unticking it turns LVM off there too. There the
refusal names both remedies and adds ", which puts no volume group on this disk" rather than
promise a second slot.

### Taking down what holds the disk

Before a disk can be erased, nothing may be using it. Whatever held the disk is taken down first.

The installer activates every volume group when it probes, so a disk holding an earlier install
reaches the Prepare step with its volumes live. The kernel will not re-read a partition table
under a partition something holds.

On the erase plan, Prepare walks the `holders` of the disk and each partition in `/sys`, top
first:

- a logical volume's whole group is deactivated;
- a LUKS container is closed;
- any other device-mapper device is removed;
- anything mounted is unmounted by device number;
- a holder that is not a device-mapper device, such as an MD array (Linux software RAID), is named
  in the log and left.

The Format step does the same again, so a retried Format meets nothing a failed one left open.

On an unencrypted root, Format then wipes the old physical-volume label from the new partition.
The erase writes the same layout at the same offsets, so `pvcreate` would find the previous
install's label there. An encrypted root needs no wipe, since `luksFormat` has just written over
the partition.

### Listing volumes for the reuse plan

On the reuse plan you may pick an existing logical volume as the root. This is how the installer
finds the volumes it offers.

The reuse plan lists volumes from `/sys`, not from `lvs`. It recognises and names them like this:

- A logical volume is a device-mapper device whose uuid is `LVM-` followed by exactly two
  32-character uuids. Anything with a suffix is an internal layer (a thin pool's `-tpool`, for
  example) and is skipped.
- The device-mapper name `vg-lv`, with each `-` inside a name doubled, gives the two names.
- A volume whose name carries one of LVM's reserved sub-volume suffixes (`_tdata`, `_tmeta`,
  `_cdata`, `_cmeta`, `_corig`, `_cpool`, `_rimage_`, …) is skipped as well.
- Thin and cached volumes are ordinary volumes here.

The list covers every volume on the machine, not only those on the target disk: the root need not
share a disk with the ESP. The activation that makes them visible (`lvm vgchange -aay`, then
`udevadm settle`) runs once per process and only as root, so `--dump probe` run as a user does not
fail on it.

The Layout page refuses a physical volume, and any partition or volume that something holds, as the
root. `mkfs` would fail on a held device after the point of no return. On a physical volume where
it did not fail, it would destroy a volume group.

## An encrypted root

An encrypted root keeps the installed system unreadable until a passphrase is typed at boot, which
protects the data on a machine that is lost or stolen. The encryption is LUKS2, the Linux disk
encryption format, set up with the `cryptsetup` tool. An encrypted partition is called a
*container*; once opened with the passphrase it appears as a second device, the *mapper device*,
which reads and writes in the clear.

**What the Format step does.** With encryption on, whatever the plan (see the Layout page in
[The pages](#the-pages)), the Format step runs
`cryptsetup luksFormat --type luks2 --batch-mode --key-file=-` on the root partition and opens it
as `/dev/mapper/kdosroot`. It names no cipher, key size or key derivation, so the container takes
`cryptsetup`'s compiled-in defaults, listed in
[How the disk is encrypted](../02-user-guide/installation.md#how-the-disk-is-encrypted).

The passphrase goes to `cryptsetup` on its standard input both times, never as an argument. An
argument is readable through `/proc/<pid>/cmdline` by every process on the machine while the
command runs.

From then on the filesystem, the mount, the `fstab` UUID and the copy all use the mapper device.
With LVM, the mapper device becomes the physical volume.

**The two UUIDs.** A UUID is the unique identifier a filesystem or container carries. The boot
entries carry two, and they are different things:

- `root=UUID=` names the filesystem inside the container;
- `cryptdevice=UUID=<container>:kdosroot` names the container itself.

The filesystem's UUID does not exist until the container is open, which is why the initramfs
unlocks first and looks second. The container's UUID is also recorded as `crypt_a` in the boot
state, and on the A/B layout as `crypt_b` too, because both slots are volumes of the one group
inside the one container (see
[What the bootloader step writes](#what-the-bootloader-step-writes)).

**The swap stays inside.** Beside one root a swap partition is a partition of its own, outside the
container, so encryption with `swap = partition` there is refused (see the Layout page in
[The pages](#the-pages)). On the A/B layout the swap is a volume of the group inside the container,
and a swap file lives in the encrypted root.

**The passphrase.** The passphrase is asked for at every boot; there is no recovery key. It is
typed with the console keymap the install chose, which the bootloader step writes to the ESP as
`EFI/kdos/keymap` for the initramfs. A character that map has no key for cannot be typed at the
prompt, so choose a passphrase you can type on that keymap.

## The applications step

The installation medium carries the base system. This section explains how the applications
beyond it are chosen during the install and how they reach the installed machine. They come one
of two ways:

- A **native group** is a set of [ports](../06-reference/glossary.md#port) (a port is one piece
  of software as this repository describes it) that the release's binary host holds prebuilt. The
  binary host, or [binhost](../06-reference/glossary.md#binhost), is a directory of packages that
  were already compiled elsewhere, with a signed index. A native group is downloaded into the
  target during the install; see [Native groups](#native-groups).
- A **boxed group** is a group of the shipped
  [catalogue](../06-reference/glossary.md#catalogue). The container engine builds its
  applications on the installed machine after the first login.

The Applications page lists both, native groups first. It therefore chooses what to download and
what to build, not what to copy.

The installer reads the catalogue from the first of these that exists:

1. the file `$KDOS_CATALOGUE` names, when it is set (the test suite points it at a fixture);
2. `/usr/share/kdos/appstore/catalogue`, the live system's own copy;
3. `/mnt/iso/appstore/catalogue`, on the boot medium.

With no catalogue the page lists the native groups alone. With no groups of either kind it says
that nothing can be chosen. The Packs step is skipped when nothing of either kind is chosen.

**It lists groups, not applications.** Six named bundles is something to read during an
install; the shipped catalogue's 95 applications is not. A tick on the terminal wizard's page is
a whole group; an answer file may also name single applications (below). The catalogue
(`src/system/kdos-appbox/catalogue`, described in [The
catalogue](../03-architecture/packs-and-boxes.md#the-catalogue)) defines the groups below. Each is
the boxed half of a group `/ports/groups` also names, under the same title
([Groups](../02-user-guide/applications.md#groups)):

| Group | Description |
|---|---|
| `office` | Office and documents |
| `graphics` | Graphics, photos and 3D |
| `multimedia` | Audio and video: players, recording and editing |
| `development` | Programming, debugging and electronics |
| `science` | Science, maps and engineering |
| `gaming` | Game tools, stores and launchers |

**None is ticked.** Each boxed application is built on the installed machine after the first
login, hundreds of megabytes from the network each. The base system already carries a viewer for
every common document. A preselected group would therefore queue that download for everyone who
clicks through the page.

**What a row shows.** Each row shows the number of applications and a size estimate; Space, Enter
or a click toggles it. The estimate counts each member once and no
[runtime](../06-reference/glossary.md#runtime) at all, since shared runtime layers are stored once
on disk. A group whose members are all missing from this catalogue is not offered: a tick that
installs nothing is worse than a row that is not there.

**What is not a choice.** The base system and the runtimes are not choices, and the page says so
in one line rather than offering them as rows. Each application pulls in the runtime it needs, so
leaving a runtime out could only produce applications that cannot start.

**In an answer file.** `apps` names group ids and application ids, or `none` for no boxed
applications at all:

- A group id ticks the group whole.
- An application id such as `app.scribus` (or a `data.` row's id) ticks that application in every
  group that holds it, or is kept on its own when no group does: the catalogue has applications
  in no group.
- An application inside a group the same answer ticks is that group's, and an answer that names
  every application of a group singly is that group.
- A name the catalogue does not have is dropped rather than refused, and named on standard error
  and in `/var/log/kinstall.log`: `kinstall: apps: no group or application named '<id>';
  dropped`. The terminal wizard reads
  `apps` before it takes the screen, so the line is readable there too.
- With no `apps` key, or an empty one, nothing is ticked.

The selection is then the groups ticked whole by id, followed by each application chosen alone,
each once. That is the form the wizard's **Save answer file** writes, `--dump plan` lists and the
Packs step records. `--save` writes `apps` as it was given, with any name the catalogue does not
have, because it writes the answers before any of them is checked against the catalogue.

The page's selection logic runs before planning on every path that plans without walking the
wizard (`--dump plan` and `--unattended`), because the selection is what the plan is about.

**How the catalogue is read.** The catalogue is read by compiling `kdos-appbox`'s `catalogue.c`
into the installer rather than by running `kdos-appbox`. That file uses only `libkbase`, so it
costs no extra library, and a live installer cannot assume anything is on the target's `$PATH`.

### Native groups

A native group is installed during the install itself, from packages the binary host holds
prebuilt. This section says where the list of groups comes from, why a language group may already
be ticked, and what the Packs step does with the ticked ones.

**Where the list comes from.** The native groups are read from `/ports/groups` on the live system,
the file [`kdos update groups`](kdos-command.md#install-routes-and-groups) reads (`$KDOS_GROUPS`
names another, for a test). The file holds a `group <id> <title>` line for each group, then its
member ports. Each row on the page shows the title and the number of ports. None is ticked by
default, because each one downloads, except the language group the answers point at.

In an answer file `groups` names their ids, or `none`. It is a key of its own beside `apps`
because ids such as `office` and `science` are both a native group and a boxed one. `--save`
writes it.

**Single ports.** `ports` names native ports one by one (`ports = gimp krita`), or `none`. A name
is taken when the tree the groups file stands in has its recipe,
`<dir>/core/<shelf>/<name>/kpkgbuild`, the tree `kdos update install` resolves a name against. Any
other name is dropped, each once, and named on standard error before anything is planned, and in
`/var/log/kinstall.log` when the install starts:
`kinstall: ports: no port named '<name>' in /ports; dropped`. One answer picks at most 1,024
ports, and a name past that is named the same way (`… is past the 1024 ports one answer picks;
dropped`). The terminal wizard reads it before
it takes the screen and draws no row for the ports; `--save` writes the key as it was given.

A picked port the live root's package database already holds is copied into the new system with
everything else, so the Packs step neither installs nor records it. It logs `port <name> is in the
system already`, and the port is left out of the offline warning and of `groups-pending`, so the
first login does not offer as waiting a program that is installed.

**A group's members.** Each group's members are read with it: the ports on its lines, a meta port
as the ports its `depends` names, each once and with its recipe's `description =`. The number of
ports a row shows is the number of those members, and `--dump apps --json` lists them.

**The language group starts ticked.** The base image carries no Chinese, Japanese or Korean input
method or fonts; the groups `lang-zh`, `lang-ja` and `lang-ko` do. It carries m17n's Indic input
methods, and `lang-in` adds the Indic tables and Sinhala. (An input method is the program that
lets a keyboard type a script with more characters than it has keys.)

One table in `kinstall-core/probe.c` maps a choice to its group:

- the XKB layout `cn` or `tw`, or the time zones `Asia/Shanghai`, `Asia/Urumqi`, `Asia/Hong_Kong`,
  `Asia/Macau` and `Asia/Taipei`, to `lang-zh`;
- the layout `jp`, the console keymap `jp106` or `Asia/Tokyo` to `lang-ja`;
- the layout `kr`, `Asia/Seoul` or `Asia/Pyongyang` to `lang-ko`;
- the layout `in` or `Asia/Kolkata` to `lang-in` ("Ticked for the Indian keyboard").

Each layout of a list such as `us,jp` counts. The installer asks for no locale, so the keyboard
and the time zone are what it has. The keyboard is checked first, so its reason is the one shown.

The session reads the installed machine by the same rule for India. On such a machine it names
Hindi and Tamil in each new account's [input methods](../03-architecture/session.md#input-methods).

The group is ticked only when the answers have no `groups` line. An answer file that names
`groups`, even `groups = none`, gets what it names, and `--save` always writes one. The person can
untick the group.

Each front end says why the group is ticked: the terminal wizard's `language` line, and the
graphical Applications page's "Ticked for the Japanese keyboard" beside the row.

Going back to the Keyboard or Time zone page and changing the choice applies only what changed:

- a group the new choice points at is ticked;
- one the old choice ticked and the new one does not is unticked;
- an untick of a group still pointed at stays.

**How the Packs step installs them.** The Packs step installs the chosen groups and ports in two
stages,
with `KDOS_UPDATE_CACHE` set to the target's `/var/lib/kdos/binhost` and `KDOS_UPDATE_STATE` to
the target's `/var/lib/kdos/update.state`. The cache goes there because the live system's cache is
in RAM and a group of a few gigabytes would fill it. The fetch's outcome goes with the index: on
the live root's `update.state`, a `binhost ok` line with no index beside it would stop
`kdos-sysupdated` fetching one for its `--refresh-after`, and Make It Yours in the same live
session would find no package list.

1. It runs `kdos update fetch --binhost-only`. This takes the medium's own release's binary-host
   index and not a newer release's, whose packages are built against a newer base.
2. It runs `kdos update install --prebuilt --keep <MiB> --root /mnt/kinstall <name>` for each chosen
   group, then for each picked port that no chosen group holds among its members, so a port two
   picks name goes in once. This puts the packages into the target with the target's own world set
   and origin file. (The world set, `/var/lib/kdos/world`, lists what was installed on purpose, and
   the origin file is `/var/lib/kdos/origin` beside it.) The installed machine therefore updates
   them like anything else installed on purpose, and starts with its release's index in place.

**The room the swap file needs is kept.** The swap file is made in the Configure step, after
Packs, so the groups must leave room for it. `--keep` is what the target keeps free past the
groups: 128 MiB, the floor `kdos update install` always keeps, plus the swap file's size when the
plan makes one (`swap = file` on a layout without the A/B swap volume). `kdos update install`
measures each group whole against the target's free space less that, before its first member,
and refuses a group that does not fit
([space is checked before anything is downloaded](kdos-command.md#kdos-update)). Before each group
the Packs step also measures the target itself. When the target has no more free than it keeps,
the group is not run at all, and the warning says why: "group office was not installed: the new
system has 3.9G free, and keeps 4.1G of it for its 4096 MiB swap file and the system; it is
recorded for `sudo kdos update install --pending`".

**What you see while a group goes in.** The step's note names the group and its place among the
chosen groups and ports ("Office and documents (1 of 2)"; a port by its name, "gimp (2 of 2)").
It then names each member as it starts ("office: libreoffice (1 of 3)") and each download and
install inside it ("office: downloading <file> (<size>)", "office: installing libreoffice
(prebuilt)"), read from the lines `kdos update install` prints. The step's fraction is the groups
and ports done plus the members done of the group going in. Every one of those lines also goes
into the install log.

**When a group cannot be installed.** Nothing a group or a port does stops the install. When the
fetch fails, every chosen group and port, and otherwise each one that did not install, is written
to the target's `/var/lib/kdos/groups-pending` with a warning, never a failure. `kdos update
install --pending` takes a port's name there as it takes a group's id. The system is installed
and boots without them, and
[`sudo kdos update install --pending`](kdos-command.md#install-routes-and-groups) installs them
later. The file's header comment names the same command.

A group that did not install gets the warning "group office did not install (<how>); it is
recorded for `sudo kdos update install --pending`", and a port "gimp did not install (<how>); …",
where `<how>` says how `kdos update install` ended:

- `exit 1`: a refusal or a failure, with `kdos update`'s own reason in the install log; a group
  that does not fit is one;
- `killed by signal 9, Killed`, or another signal: the command crashed or was killed;
- `printed nothing and downloaded nothing for 30 minutes and was stopped`: the command and
  everything it started are sent `SIGTERM`, then `SIGKILL` five seconds later. A group's install
  prints a line as each file starts downloading and each package goes in, and nothing while one
  file arrives, so a change in the bytes of the target's download cache counts as output too. A
  file of a gigabyte on a slow line is therefore never stopped, and a download that stalls is ended
  by curl, under 1 KiB a second for 60 seconds, as a failed download (`exit 1`);
- `not started: fork: …`: the installer could not start it.

The fetch of the index gets the same treatment after 5 minutes of silence (`printed nothing for 5
minutes and was stopped`; its cache is not watched), and its warning names every chosen group.
Whatever the command prints, however long its lines and whatever bytes they hold, goes into the
install log, each line as a terminal draws it (see [The pages](#the-pages)). A line is cut at
1,023 bytes, and a byte that starts no whole UTF-8 character becomes `?`, so every line of
[the event stream](#the-event-stream) is valid JSON.

Each of these warnings, and the header, names the root command in the form the new account can
run (`ki_root_cmd`):

- `sudo <command>` for an administrator;
- `su -c '<command>'` (root's password) for an account with Administrator unticked, which is
  outside `wheel`, the group `sudo` accepts, and which `sudo` refuses.

The warning's wording depends on why the list could not be had:

- A failed fetch's warning reads "the list of the release's packages could not be fetched
  (/var/log/kinstall.log says why); the chosen groups (office graphics) are recorded and install
  later with `sudo kdos update install --pending`", and the log holds the fetch's own reason. With
  ports picked it says "the chosen groups and ports (office gimp)", or "the chosen ports" when
  only ports were.
- When the fetch found no network ("the network could not be reached"), the warning begins "no
  network was found, so the list of the release's packages could not be fetched" instead, and
  names no log.
- A medium that names no binary host at all, whose `/ports/TREE` names no release and whose
  `/etc/kdos/update.conf` has no `binhost =` line, is no failed fetch. `kdos update fetch` says
  "no binhost is named", and the warning then begins "this image names no package server"
  instead.

### The firmware step

Firmware is the small program a device such as a Wi-Fi card needs loaded before it works. The
Firmware step gives the installed machine the firmware its own devices need.

The base image carries the firmware of the common graphics, Wi-Fi and sound devices; the rest of
`linux-firmware` is packages in the release's binary host. The Firmware step runs
`kdos firmware sync --root /mnt/kinstall`. That command reads this machine's devices (the live
system runs on the hardware being installed) and installs the firmware packages they name into
the target, prebuilt, with `KDOS_UPDATE_CACHE` at the target's `/var/lib/kdos/binhost` and
`KDOS_UPDATE_STATE` at the target's `/var/lib/kdos/update.state`.

The step uses the index the Packs step fetched, or fetches it with
`kdos update fetch --binhost-only` when no native group was chosen, so it runs only after the
index arrived. Every line the command prints goes into the install log, which is how the log says
what went in, followed by `installed the firmware this machine's devices name`.

**When it cannot run.** The step never fails the install, because the machine boots on the medium's
firmware. It ends with a warning instead, in three cases: when the index cannot be had, when the
command fails, crashes or prints and downloads nothing for 30 minutes (and is stopped, as a group's
install is), or when the medium's `kdos` has no `firmware` command. The warning says to run
`sudo kdos firmware sync` after the first boot, and is listed on the Install and Done pages. When
the command ran, it reads "`kdos firmware sync` did not finish (<how>); …", `<how>` as a group's
warning words it.

For the index, the wording follows the cause:

- A failed fetch: "the list of the release's packages could not be fetched
  (/var/log/kinstall.log says why), so no firmware beyond the medium's was installed; run
  `sudo kdos firmware sync` after the first boot".
- No network: the same, beginning "no network was found, so the list of the release's packages
  could not be fetched".
- A medium that names no binary host: the same, beginning "this image names no package server".

For an account outside `wheel` the command reads `su -c 'kdos firmware sync'` (root's password).

### How the applications arrive

This section is about the boxed groups. The installer records which ones you ticked, and the
installed machine builds them after the first login.

**The installer builds no boxed application.** The selection, the group ids ticked whole and then
each application id chosen alone, one a line, is written to `/var/lib/kdos/apps-pending` on the
installed system; `kdos app install --pending` takes either kind of id. The first session offers
them ([Applications chosen during
installation](../03-architecture/session.md#applications-chosen-during-installation)), and
[`kdos app install --pending`](kdos-command.md#kdos-app) builds them.

The Accounts step hands the file to the account it creates, so that command, run as the person,
can clear it once every application has built. An OEM install creates no account and the file
stays root's.

The Applications page, the Summary and `--dump plan` all say so before anything is written, so
nobody discovers at first boot that nothing was installed. `--dump apps` and `--dump plan` report
the route as `pending`, or `none` when nothing is ticked.

**`kdos-appbox` has no target root**, which is why the install does not run it. Run from the Packs
step it would ask the live `kdos-packd` on `/run/kdos-packd.sock`. Whatever it imported or built
would go into the live system's pack store and container storage and end with the live medium. An
exported set (a `.ktar` file, see [export and import](kdos-appbox.md#export-and-import)) is
imported on the installed machine instead, with `kdos-appbox import`.

**What the log says.** The Packs step logs `recorded <n> group(s) and application(s) for the first
login: <ids>` for the boxed selection, `installing group <id> (<title>)` for each native group and
`installing port <name> (<name>)` for each port picked alone. A list it cannot write
is a warning, not a failure, listed on the Install and Done pages: by then the system is installed
and bootable.

**The store's directories.** Whatever is ticked, the store's directories are created on the
target: `/var/lib/kdos/packs`, `/var/lib/kdos/packs/staging` (mode `01777`) and
`/var/lib/kdos/packs/mnt`. `kdos-packd` sets the staging mode when it starts. The installer sets
it too, because a first boot that found it `0755` would refuse an import until the daemon had run
once, which would look like the feature not working.

## What the bootloader step writes

The Bootloader step is what makes the installed disk start. A bootloader is the small program the
firmware runs first; it shows the boot menu and loads the kernel. KDOS uses Limine. This section
lists every file the step puts on the [ESP](../06-reference/glossary.md#esp), what the boot menu
holds, and what the step does on each kind of firmware.

Everything the bootloader reads lives on the ESP. The ESP is FAT. Limine reads FAT from BIOS and
from UEFI alike, and UEFI firmware can read it by itself. A kernel on the root filesystem would
need a driver for filesystems (xfs, f2fs, LUKS) that no bootloader reads.

**Where the Limine files come from.** The step looks for `BOOTX64.EFI` in `/usr/share/limine` on
the live system first, then in the target's copy of that directory, and takes the Limine files
from whichever holds it. With neither the step fails ("Limine's BOOTX64.EFI is in neither
/usr/share/limine nor the target — no bootloader to place").

**Every copy is checked.** Each copy checks its read, its writes and its close (a full FAT reports
there). What a failed copy costs depends on the file:

- A failed copy of `BOOTX64.EFI`, `limine-bios.sys` or a slot's kernel or
  [initramfs](../06-reference/glossary.md#initramfs) fails the step and names the file. The
  install stops on **Retry step**, so it never reaches the Done page with a disk that cannot
  start.
- `BOOTIA32.EFI`, the typeface, the wallpaper and memtest86+ are optional. A failed copy of one is
  a warning on the Install and Done pages that names it and what the menu loses. `limine.conf`
  then leaves out the line or entry that would name it.

The files, and where each comes from:

| Path on the ESP | From |
|---|---|
| `EFI/BOOT/BOOTX64.EFI` | Limine's 64-bit UEFI loader |
| `EFI/BOOT/BOOTIA32.EFI` | Limine's 32-bit UEFI loader, where Limine provides one |
| `limine-bios.sys` | Limine's BIOS second stage |
| `limine.conf` | The menu, written by the installer |
| `EFI/kdos/a/vmlinuz` | The target's `/boot/vmlinuz-kdos` |
| `EFI/kdos/a/initramfs.cpio.gz` | The target's `/boot/initramfs-kdos.cpio.gz`, else `/boot/initramfs.cpio.gz` |
| `EFI/kdos/a/release` | What slot A holds, from the target's `/etc/kdos-release` (below) |
| `EFI/kdos/bootstate` | The initial boot state |
| `EFI/kdos/keymap` | The console keymap of `/etc/keymap`, one line, which the initramfs loads before the disk passphrase prompt; `kdos-settingsd` keeps it equal to `/etc/keymap` |
| `EFI/kdos/font.bin` | The menu typeface, from the boot medium's `/mnt/iso/boot/limine/font.bin`, else the running system's own `/boot/efi/EFI/kdos/font.bin`, when present. Neither is in a root filesystem, and the medium stays readable because the target is mounted beside it at `/mnt/kinstall` |
| `EFI/kdos/wallpaper.png` | `/usr/share/kdos/boot/kdos-backdrop.png`, else `kdos-banner.png`, when present |
| `EFI/kdos/memtest.efi` | `/usr/share/kdos/memtest86plus/memtest.efi`, when present |

**Slot B's kernel.** On the A/B layout slot B gets its own copy of the kernel and initramfs,
`EFI/kdos/b/vmlinuz` and `EFI/kdos/b/initramfs.cpio.gz`. Every later update replaces one slot's
pair and never the other's, so each slot needs a pair of its own.

**The release record.** Beside each kernel goes `EFI/kdos/<slot>/release`, which says what the
slot holds. That is `EFI/kdos/a/release`, and on the A/B layout `EFI/kdos/b/release` too. Both
come from the target's `/etc/kdos-release`, since slot B is a copy of slot A.

Each record has the shape `kdos-bootctl deploy` writes for every later kernel. It opens with a
two-line comment ("What slot <s> holds. Written by the installer and by kdos-bootctl deploy /
from that root's /etc/kdos-release."), followed by `VERSION`, `BUILD_ID`, `BUILD_DATE`, `TREE` and
`TREE_TIME`. Both writers take that comment from one definition, `KB_SLOT_RELEASE_HEAD` in
`libkbase`, because `deploy` rewrites the file only when its bytes differ: a deploy whose data
matches the installer's record leaves it untouched.

A slot that is not running is named only by this file, because its root is not mounted. With the
record in place, `kdos-bootctl status`, System Versions and the rollback dialog name slot B's
version from the first boot. An image built without a commit carries no `/etc/kdos-release`. Then
no record is written, the log says so, and the running slot is named from its own root.

**The boot menu.** `limine.conf` is the file that describes the boot menu. It sits at the root of
the ESP because that is the one path Limine searches on both firmwares. It sets `timeout: 10` and
`default_entry: 1`. Its colours come from the chosen accent, through the same `libkcolor` function
that writes the medium's own menu. It has three entries, each booting slot A's kernel with
`kdos_slot=a`:

| Entry | Command line after the common part |
|---|---|
| `KDOS <version>` | `rw console=tty0 quiet loglevel=3 vt.global_cursor_default=0` |
| `KDOS <version> (verbose)` | `rw console=tty0 loglevel=7` |
| `KDOS <version> (single user)` | `rw console=tty0 loglevel=7 single` |

The command line is the list of words the bootloader hands to the kernel. The common part is
`kdos_slot=a bootstate=UUID=<ESP> [cryptdevice=UUID=<container>:kdosroot]
root=UUID=<root>`. `<version>` is the release the target's `/etc/kdos-release` names, without its
`+<build>`, and the titles are plain `KDOS` when it has none.

- **The first entry** is the normal boot. Its three quiet words keep the kernel's messages and the
  console's cursor off the boot splash. They are the same words `kdos-bootctl` writes when it
  regenerates the menu.
- **The verbose and single-user entries** carry no `quiet`, so the splash does not run on them and
  the boot's messages are on the screen.
- **The `KDOS <version> (single user)` entry** passes `single`, which the initramfs hands on to
  init: the services start and `sulogin`, the single-user login program, asks for root's password
  on the console, with no desktop. With root locked, the installer's default, `sulogin` gives no
  shell and the boot carries on to the normal system. That entry is therefore useful only once a
  root password is set; see
  [Single-user and emergency mode](../03-architecture/boot-and-init.md#single-user-and-emergency-mode).

Two more entries appear when there is something for them to boot:

- On the A/B layout a fourth entry, **KDOS <version> (slot B)**, boots slot B's kernel with
  `kdos_slot=b`, slot B's root and the quiet words. It is for one boot with nothing confirmed, in
  the shape `kdos-bootctl` gives the other slot.
- When the memtest86+ payload is present a further entry, **Memory Test (memtest86+)**, boots it
  on UEFI only.

The ten-second countdown matches the medium's. The menu is the only way to reach the verbose entry
and the memory test, which a machine that will not boot needs. Up or Down cancels the
countdown; Enter, Space and Right boot the highlighted entry at once.

**The boot state file.** `EFI/kdos/bootstate` holds the boot state: the slots and which of them
is active. The installer records the machine as running slot A, with slot B filled beside it on
the A/B layout:

```ini
slot_a   = <slot A's root filesystem UUID>
slot_b   = <slot B's root filesystem UUID, or empty with one root>
crypt_a  = <LUKS container UUID, or empty>
crypt_b  = <the same container on the A/B layout, or empty>
active   = a
try      =
attempts = 0
```

The installer writes the file directly rather than through `kdos-bootctl`. The tool's default path
is the running system's ESP, and the installer works on a target at `/mnt/kinstall`. From then on
`kdos-bootctl` maintains the file (see [A/B slot
selection](../03-architecture/boot-and-init.md#ab-slot-selection)) and regenerates the `KDOS`
entries on every change of state (see [One kernel per
slot](../03-architecture/boot-and-init.md#one-kernel-per-slot)).

### Room for a second slot

The kernel and initramfs go into slot A's directory, `EFI/kdos/a/`. Later kernels reach the ESP
through `kdos-bootctl deploy` (see [A new
kernel](../03-architecture/boot-and-init.md#a-new-kernel)).

On a machine with one root the installer still checks the ESP's free space, for a second slot made
later. It wants room for a second slot's kernel and initramfs beside the first, plus 1 MiB. The
512 MiB ESP the erase plan makes has plenty; a reused 100 MiB one may not. The free space and the
need are logged. When the room is short, a warning says so on the Install and Done pages.

### Both firmwares

A PC starts through one of two kinds of firmware: UEFI, or the older BIOS. The installer writes
what both need, so a disk written on one machine starts on another.

**UEFI.** Both UEFI loaders go onto the ESP. A 64-bit processor does not imply 64-bit firmware,
and firmware only reads the `BOOT<arch>.EFI` it can run. `BOOTIA32.EFI` is copied where Limine
provides it and skipped where it does not (a Limine built without `--enable-uefi-ia32` has none),
with a warning that the disk will not start on 32-bit UEFI. The install does not fail over it:
that would throw away a working system over a fallback for firmware this machine does not have.

**BIOS.** The BIOS boot code is written whatever firmware the install ran on, so the disk also
starts on the other. `limine-bios.sys` goes to the root of the ESP. Then `limine bios-install`
writes Limine's boot sector into the disk's first sector, and its second stage where the partition
table leaves room:

| The disk | `limine bios-install` is given | Second stage goes |
|---|---|---|
| Erase plan | `<disk> 2` | The 1 MiB BIOS boot partition the layout made |
| Reused GPT disk with a BIOS boot partition | `<disk> <its number>` | That partition |
| Reused dos (MBR) disk | `<disk>` | The gap between the boot sector and the first partition |
| Reused GPT disk with none | Not run | Nowhere: the disk starts on UEFI only |

On a GPT disk the gap after the boot sector holds the partition table itself. That is why Limine
needs a partition there and refuses a GPT disk without one
(`error: Installing to a GPT device, but no BIOS boot partition specified or detected.`). The
partition is recognised by its type GUID, `21686148-6449-6E6F-744E-656564454649`, which
`--dump probe` reports as `BIOS boot`.

**What a failure costs** depends on the firmware the install was booted from.

- *Booted from legacy BIOS*, the BIOS stage is this machine's only way to start the disk. A reused
  GPT disk with no BIOS boot partition is therefore refused on the Layout page and by the Prepare
  step, before anything is written. A failed `limine bios-install`, or no `limine` on the `PATH`,
  fails the Bootloader step.
- *Booted from UEFI*, the EFI path is complete, and each of these is a warning on the Install and
  Done pages. Limine's own `error:` lines are in `kinstall.log`.

**What has been tested.** A disk written by the erase plan starts on SeaBIOS through Limine to the
login screen and a session, from slot A and from slot B picked in the menu. A trial boot of an
update through `kdos-bootctl` has not been tested on BIOS firmware.

### The NVRAM boot entry

UEFI firmware keeps a list of boot entries in NVRAM, the small store of settings on the
motherboard that survives power-off. `efibootmgr` is the command that reads and changes that list.
The installer adds one entry there for the new system.

**Which loader it names.** The NVRAM boot entry, labelled `KDOS`, names the loader this firmware
can run, chosen from `/sys/firmware/efi/fw_platform_size` (a machine that does not report it is
treated as 64-bit). The removable-media fallback path picks between the two loaders by itself.
`efibootmgr --create` cannot, and an entry pointing at the wrong one is a boot option that fails.

**When it is created.** The entry is created only when the install ran under UEFI and `efibootmgr`
is present. A failure of `efibootmgr` is logged and ignored.

**Stale entries are removed first.** Before it creates the entry, the step reads `efibootmgr`'s
listing. It deletes each existing entry, active or inactive, that is labelled exactly `KDOS` and
whose `HD(…,GPT,<guid>,…)` partition is either:

- absent from `/dev/disk/by-partuuid`, such as the old ESP of an erased disk or one on a removed
  disk; or
- the ESP being written.

A reinstall therefore replaces the firmware's `KDOS` entry rather than adding a second one beside
a dead one. An entry naming a live ESP on another disk, such as a second KDOS install, is kept.
So are other labels, including `kdos-bootctl`'s `KDOS update trial`. Without
`/dev/disk/by-partuuid` no entry can be shown to be stale, and nothing is deleted.

**Which partition it names.** The entry names the partition the ESP is actually on. The step reads
the partition's index from `/sys/class/block/<node>/partition` rather than guessing it from the
device name: only the erase plan puts the ESP at index 1, the beside plan gives it the first free
number, and a reuse install takes whichever partition was picked. Where the index cannot be read no
entry is created, and a warning on the Install and Done pages says so. The removable-media fallback
still starts the disk, whereas a
guessed index would be a boot option the firmware cannot load.

### No ownership-preserving copies

Nothing is copied onto the ESP with an ownership-preserving copy, that is, a copy that also tries
to carry over each file's owner. The ESP is FAT, which has no ownership. Such a copy tries to
change the owner of every file, the kernel refuses each one, and the copy fails with a page of
errors naming the *source* paths. That looks like a problem with the boot loader rather than a
filesystem that cannot store what was asked of it.

## What the rest of the tree provides

The installer writes files that other parts of KDOS have to read for its answers to take effect.
The installed system depends on the behaviours below, and each exists because of the installer.

**The keyboard.** `kdos-getty` loads the keymap the installer writes to `/etc/keymap`, with
`loadkeys`. `kdos-settingsd` serves the graphical layout from `/etc/kdos/xkb.conf`, or the one
nearest the keymap (see [kdos-settingsd](daemons.md#kdos-settingsd)).

**Swap.** `rcS` turns swap on after mounting (`swapon -a`), because `mount -a`
ignores swap lines. Without it the swap choice would do nothing.

**The filesystem table.** `fstab` is added to, never replaced. The shipped file carries the
`tmpfs` line for `/tmp` with `mode=1777`, which every graphical application depends on. The
installer's lines go in front of it.

**Renaming the user.** A rename rewrites:

- `/etc/passwd` (the name, the full name and the home directory);
- `/etc/group` (the membership lists and the primary group's own name);
- `/etc/shadow` (when a password is given);
- the home directory itself;
- the owner of the `/etc/subuid` and `/etc/subgid` ranges.

The subordinate ranges are looked up by name. A range left on `kdos` would give the renamed
account no mapping, and no rootless box would start. `[Autologin] User=` in SDDM's settings is
written with the new name.

**Administrator.** Administrator means membership of `wheel` and nothing else. The live image
ships the account in `wheel`. Everything that grants administrator rights keys on that membership:

- the sudo rule `%wheel ALL=(ALL) ALL`;
- the polkit rules in `/etc/polkit-1/rules.d/50-kdos.rules`;
- the root daemons' sockets (`kdos-powerd`'s changes, `kdos-energyd`, `kdos-packd`).

So a non-administrator is taken out of `wheel`, and no separate sudoers file is written. Every
other group the image put the live account in is kept.

What a desktop needs at the machine is the devices, suspend, power-off and removable media.
elogind and polkit grant those to the active local session, not to a group. A non-administrator
therefore keeps all of it and loses sudo and the administrators' actions; see
[Who may ask for what](daemons.md#who-may-ask-for-what).

**The hostname.** The hostname replaces both `/etc/hostname` and the `127.0.1.1` line of
`/etc/hosts`. musl, the C library KDOS uses, resolves the machine's own name from that file before
asking DNS, and the shipped line names `kdos`.

**The time zone.** Setting the time zone:

- writes `/etc/profile.d/20-timezone.sh`;
- links `/etc/localtime`;
- writes the Wi-Fi country from `zone.tab` (or `zone1970.tab`'s first code) to
  `/etc/modprobe.d/kdos-regdom.conf` as `options cfg80211 ieee80211_regdom=<CC>`.

These are the files `kdos-settingsd` keeps when the zone is changed later (see
[kdos-settingsd](daemons.md#kdos-settingsd)). The same country sets the session's formats in
`/etc/xdg/plasma-localerc` (see [The keyboard](#the-keyboard)). A zone the image does not carry is
logged and leaves the machine on UTC. A zone with no country (UTC) writes no regulatory file and
no formats.

## The event stream

The event stream is how another program follows an install as it runs. The graphical installer
reads it to draw its progress and its console.

`kinstall --config <answers> --unattended --events json` installs with no screen and writes one
JSON object per line on standard output. JSON is a plain-text format for structured data that
most programming languages can read. The lines come in this order:

- The first line is the plan, so a front end draws the same steps the install will run, skips
  included.
- Every line the install's child sends after it is the same event in JSON.
- The last is the result.

```text
{"t":"plan","steps":[<step>, …]}           the plan, one <step> per step
{"t":"S","step":4,"title":"Copy system"}   a step begins
{"t":"K","step":1}                         a step is skipped
{"t":"P","step":4,"frac":0.42}             its progress, -1 unknown
{"t":"N","step":4,"text":"1.2G copied …"}  its one-line note
{"t":"L","text":"$ mkfs.ext4 …"}           a log line
{"t":"W","text":"…"}                       a warning; installing goes on
{"t":"F","step":9,"text":"…"}              the failure, with its reason
{"t":"D"}                                  every step finished
{"t":"exit","status":0}                    the last line, always
```

Each `<step>` of the plan is one object, on the plan's one line:

```text
{"index":0,"title":"Prepare","detail":"…","state":"pending","weight":3}
```

**Step weights.** A step's `weight` is the time it is expected to take, in tenths of a second. It
is there for a bar over the install that moves with the clock rather than the step count. The
weights were measured from `kinstall.log`'s timestamps on the live medium's graphical installs
onto a virtual disk:

- Prepare, Partition, Format and Mount take about three seconds between them (0.3, 1, 1.5 and
  0.2 s).
- The steps after the copy take about four seconds in all (Packs 2 s, Firmware, Configure,
  Accounts and Finish 0.3 s each, Theme 0.2 s, Bootloader 0.8 s).
- **Copy system** is weighted as its install size at 90 MiB/s, the box store included when it is
  copied.
- **Slot B** is weighted as the system less the box store, which its copy never enters, at
  190 MiB/s.

The live tree's 4.8 GiB took 50 to 56 seconds and slot B 21 to 28.

**Packs** can weigh more. A [binhost](../06-reference/glossary.md#binhost) can be named in four
places, and `kdos update` looks in them in this order:

1. `binhost =` in `update.conf`;
2. `$KDOS_UPDATE_BINHOST`;
3. the [offline media](../03-architecture/packaging.md#the-offline-media) of the release named in
   `/ports/TREE`: the boot medium's `/sources/binhost`, then a mounted stick or disk;
4. that release itself, which carries its index beside the tree.

When a binhost is named and it can be reached, over a network or on the medium itself, **Packs**
adds 1 s for each port of the chosen native groups and for each port picked alone that they do
not hold, an allowance no install has measured. With no binhost, or no network and no binhost on
the medium, the groups and ports go to `groups-pending`, nothing downloads, and Packs keeps its
2 s.

A reader takes a missing weight as 1.

**The exit status.** Status 0 is a finished install and 1 a failed one. Status 2 means the answers
were refused by the answers check before anything was written, with the reason in an `F` line
whose step is -1. The process exits with the same status. A child that dies without its `F` line
is still reported as failed, with why.

**What a reader can rely on.** Each line is written whole and flushed. The reader is a pipe, and a
half line held in a buffer is a progress bar that stops until the next step. Nothing but these
lines reaches standard output; the child's commands write into the log. Every text is valid UTF-8,
whatever bytes a command printed.

The copies' progress, the **Copy system** and **Slot B** steps' `P` and `N` pair, is sent at most
every 100 ms, and always for rsync's last line. rsync prints a line for each file, and a pair for
each would be over 99 % of an install's several hundred thousand lines, all of which a front end
reads and keeps while the copy waits on the pipe. Every rsync line still goes into the copy's
estimate; only the sending is held back.

Nothing a native group, a port picked alone or the firmware does ends the stream early: the Packs
and Firmware steps end in warnings, never an `F` (see [Native groups](#native-groups)).

A front end that closes the pipe has gone away, and the install goes on to its end, because
stopping a copy half way leaves the disk with no operating system. Its log is still
`/var/log/kinstall.log`.

## The graphical installer

This section describes **Install KDOS** as a program: what each of its pages shows and checks, and
how it talks to `kinstall` underneath. For a walk through using it, read
[Installation](../02-user-guide/installation.md).

**Install KDOS**, `kdos-installer-gui`, is a [Kirigami](../06-reference/glossary.md#kirigami)
window with ten steps down its side. Clicking a step already answered returns to it; a step ahead
cannot be reached that way.

The steps are Welcome, Keyboard, Disk, Encryption, Account, Look, Applications, Summary, Install
and Done. Welcome's **Repair…** turns them into four, Welcome, Repair, Repairing and Done, until
**Back** returns to Welcome.

**The look** is KDOS's terminal style, the text tools' look drawn in Qt (see
[The text tools](../03-architecture/design-language.md#the-text-tools)). It is type and layout,
not a colour scheme: every colour is a `Kirigami.Theme` role of the session's scheme, the
accent reaching text as `linkColor`. The fixed-width font is `Kirigami.Theme.fixedWidthFont`.

- **Step marks.** Each step down the side is a boot-log line (`StepMark`): `[ OK ]` for a step
  answered, `[ .. ]` for the page shown, `[    ]` for one ahead. On Done, Install and Done are both
  `[ OK ]`, or both `[FAIL]` when the install ended without success. The mark and the title are in
  the fixed-width font, the mark in the link colour when done, and the shown row in the selection's
  text colour. A screen reader hears the step and its state in words ("Disk, done"), never the
  brackets.
- **Headings.** The page's heading is a prompt, `> ` in the link colour and the heading after it,
  in the fixed-width font; a screen reader hears the heading alone. A page change is announced as
  the heading and the step ("Keyboard, step 2 of 10"), because **Next** and Alt+Right leave the
  focus where it was and nothing else would say that the page changed. The page's reason for
  holding **Next** back follows at least 1.5 seconds later, since Orca drops an announcement that
  comes close behind another. **Quit** and **Next** carry that reason as their description, which
  holds still while the button has the focus and catches up after the focus has left it: Orca
  speaks a change to the focused object's description at once, ahead of the spaced announcement
  and again with it. The headings, the reasons and the install console's announcements
  keep that gap on one clock, so the Install page's heading comes before the first step and the
  Done page's heading after the failure or warning the console still holds, each 1.5 seconds
  apart. The Done page's message, what to do now or why the install failed and where its log is,
  follows its heading as one announcement on the same clock; it is drawn as Kirigami's
  placeholder draws one but is not a `Kirigami.PlaceholderMessage`, which announces itself the
  moment it is shown, beside whatever else was just said. Every
  `Kirigami.Heading` inside
  a page is set in the fixed-width font by `WizardPage` when the page is made and each time it is
  shown, so a page's section headings and its form labels (which Kirigami's form draws as
  headings) take it without the page asking.
- **Readouts.** Facts are a `Readout`: a title over a rule of dashes, then each key in the link
  colour padded with spaces to one width and its value after it, all in the fixed-width font. A
  value too long for its line wraps under itself. A screen reader reads each row as "key: value".
- **Ligatures off.** The console's lines, the readouts and the step marks turn the font's
  ligatures off, as the Konsole profiles do, so `==>`, `->` and `--pending` read as typed.

**Welcome.** Asks for the time zone and shows the machine.

- **The banner.** The page opens with the KDOS block letters of the tree's source banner
  (`TerminalBanner`), in the fixed-width font and the link colour, over a rule and the release's
  name, `PRETTY_NAME` from `/etc/os-release` ("KDOS 0.3 — Winter edition"), or "KDOS " and the
  release below where it has none (`Backend::readReleaseName`). A screen reader hears the release's
  name alone. The banner is hidden only in a window narrower than the installer's minimum width of
  40 grid units (720 pixels at the default font), which happens only on a screen narrower than
  that.
- **The release.** The line "This installs KDOS %1." names the release on the medium
  (`Backend::release`). That is `VERSION` from `/etc/kdos-release`, or `VERSION_ID` and
  `+BUILD_ID` from `/etc/os-release` on a root with no release record (`Backend::readRelease`).
  It is the same form `kdos version`, the splash and the login screen give. The line is hidden
  when neither file names a release.
- **The time zone.** The list comes from `/usr/share/zoneinfo/zone1970.tab`, with UTC first, and
  a typed filter narrows it. A filter with one match chooses it. A filter that matches nothing
  keeps the chosen zone in the list, with "No zone matches the filter; <zone> stays chosen." on a
  wrapped line under it; a filter whose matches leave out the chosen zone keeps it in the list
  too, no match highlighted, and says "<zone> is not among the matches; choose one to change
  it." there. The local time in the zone is shown with
  it. A screen reader hears the list as "Time zone: <zone>", the chosen zone in its name.
- **The machine.** Beside the banner, the machine is a readout titled "This computer", as a
  system-information tool prints one: CPU (the processor and its threads), Memory, Disks (how many
  of the disks found can take the install), Boot (the firmware) and Install size. On a page with
  less than 24 grid units beside the banner the readout sits under it, and with no banner it
  stands alone.
- **What works here.** Under the banner a second readout, "What works on this computer", is
  [`kdos hardware --json`](kdos-command.md#kdos-hardware) run once as the session's user when the
  wizard starts (`Backend::refreshHardware`). A kind of device that works is one row reading
  "Works"; a device that does not, or was not checked, is a row with its name and why
  (`Backend::hardwareRows`). Keyboards, drives, batteries and other parts are listed only when
  something is wrong with them. When firmware is missing, a warning under it says how to get it.
  Neither holds **Next** back, and neither is shown when the report could not be read.
- **Memory.** When the probe's `memory_kb` is under its `memory_low_kb`, a warning says "This
  computer has <size> of memory, less than the 4 GB KDOS needs. When memory runs out, KDOS closes
  the largest application." (`WelcomePage.memoryLow`). It does not hold **Next** back. A probe with
  no `memory_kb`, or with no `memory_low_kb`, warns of nothing.
- **The install size.** This is what the copy writes, the probe's `copy_system_bytes`. With a box
  store of at least 1 MiB it reads "<whole> — <system> system and <store> boxed-app store"
  (`Backend::installSize`). A smaller store is only its empty directories and is counted in the
  one size. These are the totals the Install page's copy line counts to.
- **Secure Boot.** With Secure Boot on, the Boot row adds ", Secure Boot on". A warning says
  the installed computer will not start until Secure Boot is turned off in the firmware setup,
  because Limine's EFI loader is unsigned and KDOS enrols no keys. The installer sees Secure Boot
  on only past a boot manager that skips the firmware's verification, since an enforcing firmware
  refuses the medium.
- **Next** waits for a disk that can take the install. With no disk found the page says "No disk
  was found to install on.". With disks of which none can take it (as when the stick KDOS runs
  from is the only disk in sight) it says "No disk here can take the install: " followed by the
  first refused disk's `problem` as a sentence ("/dev/sda is the medium this runs from.").

**Repair.** Reached from Welcome's **Repair…**, with no other page answered; see [Repairing an
installed system](#repairing-an-installed-system) for what it does.

- The systems come from `kinstall --dump repair` as root, through `pkexec`. An encrypted partition
  is asked for its passphrase, and **Unlock** runs the dump again with it. A passphrase that opens
  none of the locked partitions is answered until the field changes: beside **Quit**, or under the
  field when another system is already chosen.
- **Make it start again** is ticked; **Check and repair its file systems** and **Set a new
  password**, for one of the system's accounts, are not.
- **Repair** starts it with no further question, since it erases nothing. The Install and Done pages
  show it as they show an install, and after a failure Done leads back to this page.
- The page borrows the Account and Encryption pages' answers and puts back what was typed there when
  it is left.

**Keyboard.** Asks for the XKB layout and variant, from `xkeyboard-config`'s `evdev.lst`. XKB is
the keyboard-layout system the graphical session uses. The console keymap is the one `libkbase`'s
table gives the layout (see [The keyboard](#the-keyboard)).

- **Searching.** A search field filters the layouts by their English names. A search that matches
  none shows *No layout matches "…"* in the list's place.
- **Alt and AltGr in the search field.** `Alt` with a letter types nothing into the field.
  `AltGr` still types, because xkb's default level-3 key (`lv3:ralt_switch`) makes it a level-3
  shift rather than `Alt`, so `AltGr+Q` is `@` on German. An option mapping right Alt to Alt, such
  as `lv3:ralt_alt`, would make it type nothing there.
- **What is listed.** A layout with no file under `xkb/symbols` (such as `custom`) is not listed.
- **The list and the keyboard.** Tab, or a click on a layout, gives the list the keyboard. Up and
  Down then move a layout, Page Up and Page Down as many as the list shows whole, and Home and End
  to the ends, each choosing the layout it lands on. The framed row is always the chosen layout:
  Tab into a search's matches lands on the chosen layout when the search keeps it, and on the first
  match, which it chooses, when the search hides it.
- **The form.** The layout's name and the variant list sit in a form of fixed width, so the
  labels do not move as the layout changes.
- **Trying the keys.** A **Test** field under the form ("Type here to try the layout") tries the
  keys and is never stored.
- **The live session follows.** On the live medium, each choice of layout or variant becomes the
  live session's layout at once. The passwords typed on the Encryption and Account pages therefore
  hold the characters the same keys type at the installed login screen. On an installed machine
  the choice is only the install's answer.

How the live session's layout is changed: the window writes the `[Layout]` group of
`~/.config/kxkbrc` (`LayoutList=<layout>,us`, or `us` alone; `VariantList` to match; `Use=true`)
through KConfig. It then sends KConfig's change notice for it (`ConfigChanged` on `/kxkbrc`,
interface `org.kde.kconfig.notify`), the signal on which KWin reloads its layout list. fcitx5
follows by itself: its XKB override is off, so it decodes keys with the keymap KWin hands it.

**Disk.** Asks which disk, how to use it, the filesystem and the swap.

*The disk list.* Under each disk a line names what it holds, so two disks of one size can be told
apart:

- partition by partition, with each one's type, label and size ("Holds: …"); a partition that is
  an LVM physical volume is named by its volume group;
- for a disk with no partitions, the probe's whole-device `fstype` and `vg` ("Holds: LVM physical
  volume (volume group kdos)", "Holds: ext4 on the whole disk");
- for a written stick, which the probe marks `iso_image`, the image by its `label` and `fs_bytes`
  in place of its hybrid partitions ("Holds: ISO 9660 image “KDOS_0_3” on the whole disk,
  1.7 GiB"); a stick repartitioned since lists its partitions instead;
- a partition the probe marks `remap` as "Ventoy's boot partition 32.0 MiB", or "mapped to <name>
  <size>" for another mapping ("Holds: exfat “Ventoy” 8.0 GiB, Ventoy's boot partition
  32.0 MiB"), and never as an ESP or a root;
- otherwise "Empty".

How the rows behave:

- The rows take keyboard focus. Tab or a click reaches them. Up and Down move between the rows
  that can be chosen, and Home and End to the first and the last; the list is shown whole, so
  Page Up and Page Down go there too. None of them chooses: Space does. The focused row is framed
  in `Kirigami.Theme.focusColor` round both its lines.
- Each disk that cannot take the install says why on its row, from the probe's `problem`. A disk
  too small says so in the page's own units, from the probe's `need_bytes`, with as many decimals
  as keep the two sizes apart.
- When exactly one disk can take the install and none is chosen, the page chooses it on arrival.
- Choosing a disk with no partitions sets the erase plan, since the other plans have nothing there
  to keep.

The page probes the disks again on every visit. It also probes them after a pause whenever the
swap changes or whether the box store is kept does (`Answers::storeKept()`: the box-images
answer, an OEM install, and the user name becoming or ceasing to be `kdos` on the Account page,
which comes after this one), since both move what a disk must hold. **Look Again**
probes them at once, for a disk attached since (see below for what it runs).

*Erase the disk and install KDOS* lays the disk out with `kinstall`, with **Two system slots**
ticked.

- On a disk that holds two slots, a line says how an update uses them and another the size of each
  slot ("This disk holds two slots of 11 GiB each.").
- On a disk that does not, the box stays and a warning says how much two slots need, that this
  disk gets one, and that an update then cannot be undone. The need is the probe's
  `ab_need_bytes`, which counts a kept live box store only once the account is named. Before the
  Account page names it (`Answers::storeUndecided()`: the box-images answer on, no OEM install,
  no user name yet), a live store of 1 MiB or more is named beside the need as what it adds when
  the account is `kdos`. With the box left ticked the system
  still goes on an LVM volume group, so a second slot can be added later.
- Erasing a disk with partitions adds a warning naming each by type, label and size ("Erasing this
  disk destroys: …"), and erasing a physical volume a warning naming its group.

*Install beside what is there, in free space* adds KDOS in the largest unallocated space, by the probe's
`free` (see [Beside another system](#beside-another-system)). A line says how large that space is,
or why the plan cannot be used, which holds Next. When it cannot be used on a disk with Windows, the
page adds how to shrink the Windows partition from Windows. With a BitLocker volume on the disk the
page says that the recovery key is wanted first, whether KDOS fits or not. The slots, encryption,
filesystem and swap are asked for as on the erase plan.

*Use partitions that already exist* offers two lists, each partition named by device, size,
filesystem and label:

- **An ESP.** The list holds partitions typed as one or holding FAT, never the BIOS boot
  partition, with **Format it** beside it (on by default). A disk's only ESP candidate is chosen
  for you when it is typed as an ESP (`Backend::soleEsp`). It is never chosen when it is only a
  lone FAT partition, which **Format it** would wipe. A disk with no ESP disables the list ("No
  EFI system partition on this disk") and holds Next with "This disk has no EFI system partition:
  make one with Partition Manager, or erase the disk.".
- **A root.** The list holds partitions that are not an ESP, the BIOS boot partition or an LVM
  physical volume, and logical volumes. An empty root list says why: no partition a root can go
  on (make one with Partition Manager), or LVM volumes that are not active yet (on the live medium
  Look Again activates them; elsewhere run `vgchange -aay` as root, then Look Again).

*Partition Manager…* opens Partition Manager. When it closes, the disks are probed again. The page
then turns to the existing partitions if the chosen disk now holds partitions, or to the erase
plan if it holds none. If Partition Manager fails to start, the page says so and leaves the plan
as it was.

*Filesystem and swap.* The filesystem is ext4, btrfs, xfs or f2fs. The swap is none, a file or a
partition, with two narrower cases:

- the reuse plan offers none or a file;
- a disk that gets two slots offers none or a volume (the A/B layout's swap, whatever kind was
  asked for).

The size field is shown on every plan and greyed while the swap is None, so the form's labels and
controls keep their place. After a pause on each change, the page runs `--dump plan` as the
session's user and shows its `swap_problem` (the target check's swap rule alone) under the size.
On the erase and beside plans with a swap, Next waits for that plan ("Checking that the swap fits…")
and then until the swap fits. Under a beside plan that is refused itself, neither is shown: no swap
would make it fit.

**Encryption.** Asks whether to encrypt the system with LUKS2, and the passphrase twice.

- Tab and Shift+Tab move between the two fields. While the second is empty the page asks "Type
  the passphrase again."
- A strength hint rates the passphrase by length alone, in the tiers the terminal installer's
  meter uses: under 8 characters the "Short" advice, 8 to 15 "Fair", 16 and over "Long, good". The
  form's field column is wide enough for "Short: a passphrase of several words is far harder to
  guess" to fit on one line, up to the page's width; on a page too narrow for labels and fields
  side by side, as at the window's minimum width, the form stacks them and the advice wraps.
- The page says, before anyone types, that there is no recovery key. With two system slots the
  whole volume group is inside the one container, so one passphrase at every boot opens all of it.
- It also names the console keymap the boot prompt types with for the Keyboard page's layout
  (`kinstall --dump keymap`), and that a character it puts on another key, or has no key for,
  cannot be typed the same way there.
- As the passphrase is typed, the page judges it against that keymap by `libkbase`'s rule. A
  passphrase holding a character the keymap types differently is named in a warning ("At the boot
  prompt the console keymap de-latin1-nodeadkeys types ^ on other keys than this layout…"), and
  on a layout that is not Latin every passphrase is. **Next** then waits for the passphrase to
  change, or for *I can type this passphrase at the boot prompt* to be ticked, which the answers
  carry as `luks_console_ack`. A new passphrase, or a new layout, unticks it.
- It refuses a passphrase over 127 bytes, the backend's limit, and a swap partition chosen on the
  Disk page beside one root, which would lie outside the container ("An encrypted disk cannot have
  a swap partition…"); on two slots the swap is a volume inside it.

**Account.** Asks for your account (full name, user name, password twice, administrator) or an OEM
install, automatic login on an encrypted root, the hostname, and whether root is locked or, if not,
root's password twice.

- Each password has the same strength hint, which keeps its room under its field whether or not
  anything is typed, so the second field never moves. Each second field's placeholder is
  "Password, again"; while it is empty the page asks for it ("Type the password again.", "Type
  root's password again.") rather than saying the two do not match.
- Tab from a first password field goes to its second, past the first field's reveal button;
  Shift+Tab from the second field reaches that button, and Space there shows or hides the text.
- *Set up my account now* and the OEM choice are one radio group under one Tab stop, the chosen
  one. The arrow keys move to the other and choose it; Tab goes on to the form.
- The page applies the backend's name rules. A user name is lowercase letters, digits, `-` and
  `_`, starting with a letter or `_`, at most 32 characters, and must not be a name the system
  holds (`--dump look`'s `reserved_names`). A hostname is letters a–z, digits and dashes, not
  starting or ending with a dash, at most 63 characters; an empty one reads "Give the computer a
  name."
- It applies the backend's byte limits too, each refusal naming its limit: a full name of at most
  63 bytes and each password of at most 127, counted in UTF-8, where a letter outside a–z takes
  two to four bytes.

**Look.** Asks for the accent and the desk. Each desk is drawn as a small screen in the colour
scheme's roles: KDOS's panel along the bottom, Dock's top bar and floating dock, and Tiling's top
bar with three tiled windows.

**Applications.** Reads `kinstall --dump apps`, once without the answers for the boxed
preselection and then with them, into one tree (`AppTreeModel`), and asks `kinstall --dump
resolve` what the choice brings:

- **The tree.** Its two branches are **KDOS applications**, the native groups with their member
  ports (a meta-port member already expanded by kinstall into the ports it stands for), and
  **Boxed applications (built after the first login)**, the catalogue's groups with their
  applications. A medium with no catalogue shows the first branch only.
- **The boxes.** Every row has a tri-state box. A program is ticked or not. A group or branch is
  ticked when all of its programs are, partly ticked when some are, and ticking it ticks every
  program under it, or unticks them when all were ticked. A port in two groups is one program,
  ticked in both. A port the live system already holds reads "already in the system": it is
  installed with the base whatever is picked, so it stays ticked and is never a pick.
- **The search field** narrows the tree to the programs whose name, id or description holds the
  text, with their groups and branch kept around them; a group whose own name matches keeps all
  its programs. While it narrows, every group is open.
- **The language group** the keyboard or time zone points at starts ticked and says "Ticked for
  the Japanese keyboard" (or the matching reason). As in the terminal wizard, the page applies
  only what changed in that answer since its last dump.
- **What a row says.** Each row gives its size, or "size unknown". A native row's size is the apps
  dump's, read from the release's package index, so every row has one before anything is ticked
  while an index is in the cache, and none while there is none. The page asks for the dump and
  the resolution again on entry and whenever the plan changes, so an index the first root
  probe's detached fetch has written since is read then. Only a root probe fetches the index
  (see `resolve` under
  [Checking before installing: the dumps](#checking-before-installing-the-dumps)): a network
  joined while the wizard is open brings none to this page, whose native sizes stay unknown and
  whose resolution comes from the recipes, until **Look Again** on the Disk page probes as root
  and its fetch has landed. The Packs step fetches the index itself either way. A ticked program
  or group says "+N packages", what it brings beyond the base and the other picks. A program
  another ticked program needs is ticked and locked, "needed by X", and Space or a click leaves it
  ticked until X is unticked. A boxed application names the runtime it comes with ("with rt-qt"), which is
  information and not a row. A boxed size is the catalogue's estimate, marked "~".
- **The picks.** The tree's picks go into the answers the moment they change, as kinstall's keys:
  a group whose programs are all ticked as its id in `groups` (native) or `apps` (boxed), and
  every other ticked program singly, a native port in `ports` and a boxed application by its id
  (`app.scribus`) in `apps`.
- **Will be installed.** A panel beside the tree, or under it when the page is narrower than 46 grid
  units (a window under about 1,060 pixels at the shipped font, so a 1024×768 screen and the
  window's opening size of 58 grid units put it under the tree), lists every package of
  `--dump resolve`'s answer with its version, its size and why it comes: "picked", "picked in
  graphics" for a member of a group picked whole (a chosen group holding it among its members), or
  "needed by krita, gimp". A pick the resolution lists as `refused` (the package server does not
  hold it) is named under **Not installed now** with the solver's own line, and the panel says the
  install warns about each and records it for `kdos update install --pending`. Under it are the
  boxed applications with their runtimes, then the totals: Download, On disk, and Free after, the
  room left on the target after the system and the picks. Beside the tree the panel is as tall as
  the part of the tree the page shows, and stays over it while the page scrolls the tree, so the
  totals stay in sight; its package list takes what the rest of the panel leaves, down to 4 grid
  units. The rest is never squeezed: when the refusals, the boxed applications and the totals
  leave the list less than that, the panel is as tall as they need, scrolls with the page until
  its bottom meets the view's, and stays there, so the totals come into view and stay. Under the
  tree the list is kept to 16 grid units. A total not known reads "unknown",
  never 0. Where the resolution came from the recipes, because no package index was on the medium
  or could be fetched, the panel says so and no size is known. A failed resolution is the panel's
  own line and never holds Next back: the picks still install, with what they need.
- **How boxed applications arrive**, a note under the panel read from the answers' `apps` as the
  tree leaves them, so a tick changes it at once: with any boxed pick it says they are recorded
  and the first login offers to build them, and with none that Discover installs applications
  later.
- Whether the live session's box images are kept.

The tree is one Tab stop, the row the keyboard is on, framed in the focus colour. Up and Down move
between the rows shown, Right expands a group or steps into it, Left collapses it or steps out to
its group, Page Up and Page Down move as many rows as the page shows, Home and End go to the first
and last rows, and Space ticks. A click on a row gives it the keyboard as well as the tick. Down
from the search field enters the tree. Each row's accessible name says what it is, whether it is ticked and why, what it
brings, its size, and whether a group is expanded.

The panel's package list is one Tab stop after the tree, framed in the focus colour while it holds
the keyboard. The package the keyboard is on holds the focus, so a screen reader reads its name,
version, reason and size, and the page scrolls to it. Up and Down move one package, Page Up and
Page Down as many as the list shows, and Home and End go to the ends. The list is at most 16 grid
units tall and scrolls inside, so the totals under it stay in sight.

**The resolution.** `Backend::resolve` runs `kinstall --config - --dump resolve --json` as the
session's user, with the answers on standard input and the root probe's payload, as a plan gets
it, so Free after is the plan's free space less the picks. It runs 300 ms after the last request,
so a run of ticks asks once, and every change of the tree's picks requests one; so does opening the
page and a plan that changes while it is shown, as a network joined there does. A request while
one runs waits for it, and that answer, for picks since changed, is dropped for a run with the
picks as they stand. The answer gives the tree its locks, its "+N packages" and the native
programs' sizes, and a size once learnt is kept. Nothing in the window works out a dependency.

How the native programs arrive is said once, above the tree. They arrive in one of three ways:

- *From the medium*, when the plan's `medium` is true. The text says no network is needed.
- *Only recorded*, when the plan's `medium` is not true and either the medium names no binary host
  or the plan's `network` is false. In that case the text says why.
- *Downloaded during the install*, in every other case.

When they are only recorded, the text depends on the cause:

- With a binary host named but no network, it says no network was found and that the programs are
  installed after the first boot once there is a network. A **Connect to a Network…** button
  under it opens System Settings' network page (`kcmshell6 kcm_networkmanagement`, through
  QProcess). The plan is asked for again when that window closes, so a network joined there turns
  the programs back into a download.
- With no binary host named, it says the system names no package server and that the programs are
  installed once one answers.

Either way it gives the command on a line of its own, so the label's wrapping never splits it:
`sudo kdos update install --pending` when the Account page's Administrator is ticked or the
install is OEM, `su -c 'kdos update install --pending'` otherwise.

**Summary.** Shows `kinstall --dump plan` for these answers, so what it shows is what runs, and
refuses answers the backend would refuse (the answers check, then the target check).

- The disk is named by model, size and device. On the erase plan the banner reads "Everything on
  <model>, <size> (<device>) is erased when the install starts: <contents>.", the contents in the
  Disk page's words. On the reuse plan it names the root and, when the plan's `format_esp` is on,
  the ESP as formatted, each as "<device> (<contents>)" (`Backend::partitionNamed`), and says the
  other partitions are kept. The confirmation before the install names the same. It opens on
  **Cancel**, and both its buttons carry that sentence as their accessible description, so a screen
  reader, which names the dialog by its title and then reads the focused button, reads what is
  erased.
- The swap row gives the plan's `swap_mb` and the kind made (`Backend::swapText`): "a volume in the
  group" when the plan's `lvm.swap_mb` is set (the A/B layout), otherwise "a partition" or "a file
  in the root" by its `swap`.
- The plan's boxed picks (`apps`) appear as **Applications**: each group by its description and
  each application picked alone by its name, then how many applications they hold (the plan's
  `apps_count`, each application once however many picks hold it), the plan's `apps_bytes`
  estimate, and that the first login offers to build them.
- The native groups by title and the ports picked alone (`ports`) by name appear as **KDOS
  applications**, shown whenever either is non-empty, with one of four texts:
  - "installed from this medium during the install" when the plan's `binhost` and `medium` are
    true;
  - "downloaded during the install" when its `binhost` is true and its `network` is not false;
  - "recorded; installed after the first boot once there is a network" when a binhost is named and
    the network is false;
  - otherwise "recorded; this installs it once a package server answers:" with the command on a
    line of its own, in the form the plan's `wheel` and `oem` say the first account can run.
- When the plan's `root_free_bytes` is under its `root_low_bytes`, a warning reads "The system will
  have <size> free after the install: too little for application groups or boxed apps".
- The answers are two readouts, Disk and You, their keys padded to one width so the two line up.
- The steps that will run follow as step marks, numbered, with what each does: `[    ]` for a step
  that will run and `[SKIP]` for one the plan skips.

**Install.** A split: the steps on the left, the console on the right.

- **The steps.** Each step and its progress from the event stream, under a bar over the whole
  install. A step is a step mark and its title in the fixed-width font: `[ OK ]` done,
  `[ .. ]` running (in the neutral colour, with its percentage), `[FAIL]` failed (in the negative
  colour), `[SKIP]` skipped and `[    ]` waiting; a state the stream does not send reads as
  waiting. The bar's position is the weights of the steps done plus the running step's fraction
  of its own, over the weights of the steps not skipped. The warnings so far are listed under the
  steps as the Done page lists them.
- **The console** (`ConsoleView`, fed by `EventStream`'s `LogModel`) shows every line the stream
  carries, in the fixed-width font (`Kirigami.Theme.fixedWidthFont`), one kind per colour role:
  - each command, the `L` lines starting `$ `, in `textColor`;
  - what the commands printed, the other `L` lines, in `disabledTextColor`; `kinstall` sends each
    as a terminal draws it, so mke2fs's counters redrawn with backspaces arrive as the line they
    end as;
  - each step begun as `==> <step>`, in bold, and a skipped one as `==> <step>: skipped`;
  - the step's note in `neutralTextColor`; the notes come several a second during a copy, so a
    note that follows a note replaces it, as a terminal's carriage return would, and a note that
    restates the printed line just before it (the Packs step's `<group>: downloading …` after
    `==> downloading …`) is not a line of its own;
  - each warning as `warning: …`, once, in `neutralTextColor`;
  - the failure as `failed: …`, in bold `negativeTextColor`, whether it came in an `F` line, as an
    exit status with no reason, or as the backend stopping with no exit line.

  A block cursor stands after the last line while the install runs, steady when animations are
  off (`Kirigami.Units.longDuration` of 1 ms or less), blinking otherwise.
- **Following.** The console keeps to the newest line. Any move away from the end stops that, so
  a line being read is not pulled away: a drag, the wheel, the scroll bar, or `Up`, `Page Up` or
  `Home` with the console focused. **Follow**, `End`, a move that ends at the bottom, or the log
  cleared for an install run again from the Summary starts it again, so a second failure is shown
  wherever the reader left the first. The jump is instant, with no scrolling animation.
- **Maximise** gives the console the whole page and moves the bar into the console's header;
  **Restore** brings the steps back. On a page narrower than 36 grid units (the window at its
  minimum width) the console sits under the steps instead, and the page scrolls.
- **Save Log…** asks where to save, starting at `~/kinstall.log`, and writes every line the
  console received (`Backend::saveLog`), the ones before the display cap included. A save that
  fails says why in the window's error message, and a later save that works takes it away.
- **Its size.** The console offers a view only the newest 20,000 lines (`LogModel::DisplayCap`) and
  keeps every line for Save Log, so a copy that logs a line per file it cannot read leaves the
  window answering.
- **A screen reader** hears the console's Tab stop as the panel "Install console", whose
  description gives its keys, reads its lines as static text when navigated to, and is never told
  of the stream as it arrives. The view keeps the focus itself and has no current row: a list view
  hands its focus to its current row, and the focus event would name that row, the log's first
  line, which Orca passes over in silence. A step begun, a warning and the failure are announced,
  each at least 1.5 seconds after the one before, the page headings included, because Orca drops
  an announcement that comes close behind another; a step still waiting its turn gives way to the
  step after it, and is dropped once the install has ended, so no step is spoken after the Done
  page's heading. A retry from the Summary resets the stream, which ends that state, and the new
  run's steps are announced again.

**Done.** Says how the install ended.

- On success: "Restart into KDOS, and take the install medium out when the screen goes dark.", the
  warnings (one bullet each, a repeated one once, each starting with a capital and its commands
  set as code) and **Restart Now**.
- On a failure: `kinstall`'s reason, the same console holding every line (once `kinstall` has
  sent an event), at its end so the lines before the failure are in sight, and **Back to the
  Summary**.
- **Save Log…**, whenever `kinstall` ran, saves the console's whole log as the Install page's
  does.
- **Open the Log**, whenever `kinstall` ran and the session may read the log, opens it as
  `text/plain` through KIO in the default text editor, with no application chooser.

A page taller than the window scrolls, and moving the focus with Tab scrolls the focused control
into view, with a spacing to spare.

The rest of this section is how the window works underneath: where it gets its facts, when it
asks for root, and what happens when it is closed or the install fails.

**It is a front end and nothing more.** It learns about the machine from `kinstall --dump
probe|look|apps|plan|resolve --json`, run as the session's user. A dump prints what the
installer knows or would do, and writes nothing to a disk; see
[Checking before installing: the dumps](#checking-before-installing-the-dumps).
The answers so far go in on standard input for `probe`, `plan`, `resolve` and every `apps` dump
after the first. A probe run as the user reads what it may not open from udev's database.

**Three dumps run as root on the live medium.** The window knows it is on the live medium when the
root filesystem is an overlay, which is the probe's own test. There, the first probe, **Look
Again** and the Summary's plan run `pkexec
/usr/bin/kinstall --config - --dump probe|plan --json` under the install's own polkit action,
`io.kdos.installer.run`, which the live rule grants with no password. Root is needed for three
reasons:

- Only a root probe activates the LVM volume groups the live boot leaves inactive, whose volumes
  would otherwise be missing from the root list.
- Only a root plan sees an inactive volume group named `kdos`, which the install would refuse
  (see [Volume-group name clashes](#volume-group-name-clashes)).
- Only a root probe fetches the release's binhost index, which the Applications page's
  resolutions, run as the user, read for their packages and sizes. The probe starts the fetch and
  answers without waiting for it (see `resolve` under
  [Checking before installing: the dumps](#checking-before-installing-the-dumps)).

Where `pkexec` is missing or the request is refused, the dump runs again as the user.

**Both pages use the same size.** The payload walk measures how much the install will copy. Run as
the user, it cannot enter what only root may, so it measures a smaller system than root's. A swap
check made from it would accept a swap a mebibyte larger than the Summary's root plan does.

The window therefore keeps the `payload_kb` and `appbox_kb` of the last root probe. It passes
them, with `--payload-kb` and `--appbox-kb`, to every plan, to every resolution and to every probe
run as the user. The
install itself measures its own.

A probe given the payload walks nothing, so its `copy_system_bytes` and `copy_store_bytes` are
null, and the window puts the root probe's figures in their place (`Backend::withCopyBytes`). A
root probe is given no payload and measures again, so **Look Again** takes in a tree that has
grown since.

**Dumps that overlap.** A probe asked for while the first root probe still runs (the Disk page asks
on every visit) waits for it, so its figures are kept. Until then the Disk page's swap check runs
as root too, as the Summary's does. A resolution asked for while one runs waits for it (see the
Applications page above). Otherwise a newer dump supersedes an older one of its kind, and
a superseded user dump is killed. A root dump cannot be signalled by the session's user, so it runs
to its end and its answer is dropped. Neither the window nor quitting waits for it.

**The erase confirmation** names the disk by model, size and device node and what is on it
("Everything on <model>, <size> (<device>) will be erased: <contents>."). The words are the same
as the Disk page's rows and the Summary's banner, because `Backend` makes them for all three. The
contents are each partition by type, label and size, an LVM physical volume (partition or whole
disk) by its group (`LVM physical volume (volume group kdos)`), or the filesystem on a whole disk
with no partitions.

**The install** is `pkexec /usr/bin/kinstall --config - --unattended --events json`, with the
answers, the passwords among them, written to `kinstall`'s standard input. Every program the window
starts is an argument vector given to `QProcess`, never a shell.

**One window per session.** The program is unique on the session bus, the message bus the programs
of one login session share, as `io.kdos.kdos-installer-gui` (`KDBusService`). Launched again, from
the desktop icon after the Welcome tour, it raises the window already open and exits, so two
installers never run against one disk.

**Keys.** Alt+Left and Alt+Right (and the Back and Forward keys) go back and on. Alt+Right does not
leave the Summary, whose next step is the install and is the **Install…** button's alone. **Quit**
closes the window. Return belongs to the field being typed in. The Quit button has no
`Alt+Q` mnemonic, which would fire from inside a text field.

**Closing during an install** asks first, and the answer depends on how far the install has got:

- While `pkexec` still waits for permission nothing has been written. The dialog says so and
  offers **Close Anyway**, which ends `pkexec` and the request with it.
- Once `kinstall` has sent its first event, the window cannot be closed. The dialog says it stays
  open until the install ends, that the disk is still being written and that the log is
  `/var/log/kinstall.log`, and offers only **Keep Watching**. It closes by itself when the install
  ends.

**Closing before the install.** Once any page past Welcome has been reached, **Quit** or the close
button asks *Leave the installer?*, Back on Welcome included, opening on **Keep Going**. Its
**Quit** closes the window and loses the answers. A window that has shown only Welcome, which
holds the time zone alone, and Done close at once.

**How a failure is named.** The window checks that `/usr/bin/kinstall` exists and that `pkexec` is
installed before it starts the install, and says which is missing. After that, a `pkexec` that
ends before `kinstall` sent an event was refused permission: 126 when the authentication dialog was
dismissed, 127 when polkit did not authorise, which is what the KDE agent's Cancel gives. Either
reads "Permission to install was not given.", with no log named, since none was written. After the
first event a missing exit line is `kinstall` stopping unexpectedly.

**The permission it runs under.** `pkexec` runs `kinstall` under the polkit action
`io.kdos.installer.run`. The action's `exec.path` is `/usr/bin/kinstall`, compiled into the
program and never looked up on `PATH`, because `pkexec` matches the path exactly. Its default is
`auth_admin` for the active session and `no` otherwise.

On the live medium, `63_live-installer.sh` installs `49-kdos-installer-live.rules`, which grants
the active local session three things with no password:

- this action;
- kpmcore's helper for Partition Manager;
- the welcome tour's `kdos persist create` command.

The copy leaves the rule out, so an installed machine asks for an administrator's password.

**Spaces at the ends of a password.** A password or passphrase that starts or ends with a space is
refused on its page, because the answer-file parser trims the ends of every value. A line break
cannot reach a value, so a value can never become a second key.

## How it is built

This section is for contributors. It says which libraries the installer links, where in the KDOS
build it is compiled, and which source file owns what.

### Dependencies

**The libraries.** `kinstall` links `kinstall-core`, `libkbase`, `libktui` and `libkcolor`,
compiled from source into the binary, and no other library, not even a terminal library.
`libkcolor` is on the list because the accents, the boot menu's colours and the console palette
the Theme step writes come from it.

**The backend cannot draw.** `kinstall-core` itself uses only `libkbase` and `libkcolor`. It is
compiled without `libktui` on its include path and archived as `libkinstall-core.a` before the
wizard links it, so a `ktui.h` include or a `libktui` call in the backend fails the build.

**Password hashing** uses `crypt()` from the C library, which musl carries. A glibc host build,
such as the one in `testing/selftest.sh`, adds `-lcrypt`.

**Why the list is so short.** Needing no library beyond its own and the C library is what lets the
installer be cross-compiled in the bootstrap phase of the build
(`script/phases/10_bootstrap/130_kinstall.sh`; see
[How KDOS is built](../05-developer/how-kdos-is-built.md)) and exist on every tree from the first
bootable image onward. Giving `kinstall`, `kinstall-core` or
any of those libraries a new dependency means moving the installer's build to a later phase.

**It is built twice.** The installer is compiled once by a bootstrap step and once as a package:

- The bootstrap step compiles the program first, for the trees before `41_system`, and installs
  it as a file no package owns.
- A recipe (`src/system/kdos-installer/kpkgbuild`, built by `build.sh`) sits beside the sources,
  and `41_system` builds it as the `kdos-installer` package, listed last in its `src-system.txt`.
  The package then adopts `/usr/bin/kinstall` (see [Who owns a
  file](../03-architecture/packaging.md#who-owns-a-file)). The image therefore carries the
  package's copy, and the binhost carries the package, from which a machine updates its installer
  in place.

Both builds must compile every `.c` file in `src/system/kdos-installer` and
`src/system/kinstall-core` by glob, plus `kdos-appbox`'s `catalogue.c`, so the bootstrap installer
and the packaged one are always the same program. Both reach `kinstall-core` and `catalogue.c`
through links in the port's own directory:

- `kinstall-core`, a link to `../kinstall-core`;
- `appbox/`, which holds links to `kdos-appbox`'s `catalogue.c` and its header `kdos-appbox.h`.

**The graphical installer** is its own port, `kdos-installer-gui`, built with CMake in the desktop
phase. It does not depend on the installer's port, because every tree it builds on already has a
`kinstall`.

**When an edit rebuilds the package.** The package's recipe hash follows those links. It covers
`kinstall-core`, `catalogue.c` and its header as well as `src/system/kdos-installer` and
`src/libs`, and an edit to any of them rebuilds the port in `41_system` with no `--rebuild`. An
edit to the rest of `kdos-appbox` does not.

**When an edit reaches the bootstrap copy.** The bootstrap step skips itself when its marker
`build/mark/bootstrap/kinstall` exists, and no change to the sources reaches it because it is not
a port. Removing the marker, or naming the step with `--steps 10_bootstrap:130_kinstall.sh`, runs
it again; see [Known
gaps](../06-reference/known-gaps.md#the-bootstrap-installer-is-compiled-once-per-tree).

**The check for a stale installer.** `testing/preflight.sh` checks that the installer in
`build/fs/usr/bin/kinstall` carries a string `install.c` owns (the Limine path). When it does
not, it says to rebuild `kdos-installer` in `41_system`. The check proves only that the binary
names that path: one built from an earlier edit of the same sources passes it.

### The file split

| File | Owns |
|---|---|
| `kinstall-core/probe.c` | The `/sys` and superblock reader, the partition-table reader, volume-group activation and the logical-volume list, the catalogue and group reader, the native groups reader, the search for an exported application set, and the route decision |
| `kinstall-core/install.c` | The install steps, run in a child process, and the line protocol it reports on |
| `kinstall-core/desktop.c` | The files that make the machine a KDOS Plasma desktop: SDDM's autologin, the look in `/etc/xdg`, the login screen's set, and the keyboard |
| `kinstall-core/conf.c` | The defaults, the answer file, the answers check, the service list, the filesystem table and the slot sizing |
| `kinstall-core/dump.c` | `--dump probe`, `plan`, `apps`, `resolve` and `look` |
| `kinstall-core/resolve.c` | What the chosen groups and ports bring: the dry runs of the release's solver, merged, what needs each package, the recipes' closure when there is no index, and the room left |
| `kinstall-core/events.c` | `--events json` |
| `kinstall-core/kinstall-core.h` | The shared types, the sizing and copy constants, and the version, `KI_VERSION` |
| `kdos-installer/pages.c` | The eleven wizard pages |
| `kdos-installer/main.c` | The header, sidebar and navigation, the event loop, the command line |
| `kdos-installer/kinstall.h` | The wizard's types |

The superblock reader works out what a partition holds by reading the partition itself. It
recognises LUKS, NTFS, FAT, xfs, f2fs, squashfs, ext2/3/4, btrfs, swap and LVM
physical volumes itself rather than parsing `blkid` or `lsblk` output, so the installer does not
inherit another program's output format or exit codes. An ESP is identified by its GPT type GUID,
not by looking like FAT.

The terminal handling, cell buffer, input layer, widgets, dialogs and palette belong to
[libktui](../05-developer/c-libraries.md#libktui).

## Design decisions

This section gives the reasons behind the installer's main design choices, and what each one
prevents.

### Nothing is written before the summary

Every page fills in the configuration and does nothing else. The install is the single point of no
return, which is what makes **Back** safe to press on any page before it.

There is one exception, on a real run: the partition editor of the manual plan, `cfdisk` in the
wizard or Partition Manager in the graphical installer. It writes whatever partition table you
save in it. The wizard's dry run disables it, so a rehearsal writes nothing at all.

The Keyboard page's `loadkeys` changes only the live console, and the graphical Keyboard page
changes only the live session's layout.

### The whole interface is eight colours

The terminal wizard draws everything in eight colours. The reason is the console font. A
512-glyph console font makes the Linux console use the foreground intensity
bit as a ninth glyph bit. The bright colours are then unreachable as foregrounds, and the bold
attribute switches the *font page* instead of the weight, so the installer never emits bold on a
console.

Using eight colour slots means a console and a terminal emulator show the same picture. On a
console the installer saves the palette, installs its own, and restores exactly what was there when
it exits. Elsewhere the same slots are sent as true-colour, 256-colour or basic colour escapes. The
sidebar's footer shows which (`24-bit`, `256`, `vt palette` or `ansi`).

### The mouse works on a bare console

The Linux console has no mouse reporting at all. On a console the input layer therefore reads the
input devices under `/dev/input` directly, with no gpm, and keeps its own pointer:

- relative devices are scaled by the real cell size worked out from the framebuffer's dimensions;
- absolute devices (a tablet, a virtual machine's pointer) are mapped straight through;
- the pointer is drawn as an inverted cell, clamped to the screen, until 8 seconds pass with no
  pointer event.

An absolute pointer left at the screen's right edge sits in the last column, the page's scroll
bar. There its inverted cell is a gap in the thumb or a block on the track, and on a page with no
scroll bar a block in the text colour.

The console's own text cursor is hidden and is hidden again in every frame, since kinstall draws a
field's caret as a cell of its own.

Under a terminal emulator the input layer uses the terminal's ordinary mouse reporting instead and
never touches the input devices. The sidebar footer shows `evdev`, `sgr` or `off`.

### The install runs in a child process

The install is ordinary top-to-bottom code in a forked child, a second copy of the program that
the first one starts. The parent stays a single-threaded loop that keeps drawing and never blocks
on a multi-gigabyte copy.

The child points its own standard streams at `/dev/null` and reports on a pipe of its own, so
nothing but its reporting function can write to that pipe. Each line starts with one letter, and
`--events json` writes each as one JSON line (see [The event stream](#the-event-stream)):

| Letter | Means |
|---|---|
| `S` | Step *n* has started |
| `K` | Step *n* is skipped |
| `P` | Progress within the current step, as a fraction, or `-1` for unknown |
| `N` | A note on the current step |
| `L` | A log line |
| `W` | A warning |
| `F` | Failed, with a message |
| `D` | Done |

**Warnings.** A warning is written to `/var/log/kinstall.log` with a `warning:` prefix. It is also
kept, up to eight of them, for the Install page's **WARNINGS** list and the Done page's **FINISHED
WITH WARNINGS**. A retried step that sends the same warning again adds no second entry. The child
sends a `W` for:

- a missing `BOOTIA32.EFI`;
- on a UEFI machine, a reused GPT disk with no BIOS boot partition, a failed `limine bios-install`
  or a missing `limine` (on a legacy BIOS machine each of those is an `F`);
- a missing ESP partition index;
- an ESP with no room for a second slot;
- an application import or build that fell back to pending.

**Closing steps.** A step starting closes every earlier step still marked running, not only the
one before it. A skipped step often sits between two real ones (no repartition, no second slot),
and closing only the predecessor would leave the real one spinning for the rest of the run. A
child that exits without reporting done or failed is shown as failed with its exit status.

**No shell.** There is no shell and no command string anywhere. Device paths and user names come
from menus or the answer file, and every command runs from an argument list.

### The sidebar does not take focus

The sidebar is drawn before the page. If its rows took ordinary focus positions, every control on
every page would move down the Tab order. The cursor would then start on a decoration, where
typing does nothing. The sidebar's rows instead register as *chrome*, in a separate range that
never joins the Tab order.

### Fields that come and go

Some controls exist only while a box above them is ticked:

- the passphrase pair under *Encrypt the root filesystem*;
- the swap size while there is swap;
- the root password while root is not locked.

A control's focus position is otherwise its place on the page, so ticking the box would renumber
every control after the group. The focus would land elsewhere, and the new passphrase field would
take the swap size field's cursor.

Each such group is therefore drawn in its own named id scope (`ktui_id_push`), which keeps every
control after it where it was. Tab still visits the group's fields in the order they are drawn.

## See also

- [Installation](../02-user-guide/installation.md): using the installer, page by page
- [Boot and init](../03-architecture/boot-and-init.md): what it writes, and what boots it
- [The daemons](daemons.md): what `wheel` membership and the active session grant on the installed
  system, and `kdos-settingsd`, which keeps the files the installer writes for the clock and the
  keyboard
- [The security model](../03-architecture/security-model.md): who is asked for a password when, and
  the polkit action the graphical installer runs under
- [Packs and boxes](../03-architecture/packs-and-boxes.md#the-catalogue): the catalogue the applications page reads, and [what an install carries](../03-architecture/packs-and-boxes.md#what-an-install-carries)
- [The C libraries](../05-developer/c-libraries.md): the three it links
- [Testing](../05-developer/testing.md): the dumps and the disk-install harness
- [How KDOS is built](../05-developer/how-kdos-is-built.md): the build that produces the live system the installer copies
- [How KDOS differs](../01-philosophy/how-kdos-differs.md#updates): the A/B update scheme the installer's layout prepares for

<!-- book-nav -->
---

*Part IV — Programs, chapter 27.* Previous: [26. The daemons](daemons.md) · [Contents](../README.md) · Next: [28. The kdos command](kdos-command.md)
