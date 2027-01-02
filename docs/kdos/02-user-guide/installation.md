# Installation

This chapter puts KDOS on a computer's disk. You start the computer from the KDOS medium (the USB
stick or disc), run the installer, answer its questions and restart.

The installer comes in two forms that do the same work:

- **Install KDOS**, a window on the live desktop. Most people use this one.
- `kinstall`, the same installer full-screen in text. It works on a bare console and over a serial
  line, and it can install from a file of answers with nobody at the keyboard.

If you have no booted medium yet, start with [Getting started](getting-started.md). The installer's
reference, with every option, step and answer key, is [kinstall](../04-programs/kinstall.md).

## Before you start

Nothing is written to your disk until you confirm on the Summary page. Until then you can go back,
change an answer or quit. The one exception is partitioning by hand: Partition Manager and `cfdisk`
write their table the moment you save it there.

Two answers cannot be changed later without installing again:

- **The root filesystem**: ext4, btrfs, xfs or f2fs. See [The root filesystem](#the-root-filesystem).
- **Encryption**: on or off. See [Encrypting the root](#encrypting-the-root).

You need:

- **A target disk** that is not the medium you started from, and large enough (below).
- **Secure Boot turned off** in the firmware setup. With it on, the firmware refuses the medium with
  a message such as `Access Denied` or `Secure Boot Violation`. If Windows on the same computer uses
  BitLocker, find its recovery key first, at `account.microsoft.com/devices/recoverykey`: Windows asks
  for it at its next start. See
  [Known gaps](../06-reference/known-gaps.md#secure-boot-is-not-supported).
- **A network**, if you want native application groups, or if a device such as the Wi-Fi card needs
  a firmware file that the medium does not carry. Without one the install still completes, and the installer names the commands to run
  later.
- **4 GB of memory.** The installer warns when it finds less than 2.75 GiB, and goes on.

To keep another system on the disk, make room for KDOS first. The installer never shrinks a
partition. See [Beside another system](#beside-another-system).

To try the install in a virtual machine, set it up as in
[Try it in a virtual machine first](getting-started.md#try-it-in-a-virtual-machine-first).

### How large a disk

The installer refuses a disk smaller than the system it copies plus 768 MiB plus 2 GiB, and names
both figures. That gives one copy of the system.

The default layout keeps two copies, so that an update can be undone. It needs about 30.5 GiB with the
default 4 GiB swap, or 26.5 GiB with no swap. A smaller disk gets one copy, and the installer says so.
This command prints both figures for the medium in hand:

```sh
kinstall --dump probe
```

Everything you install later goes into the system copy too, so a machine for many native
applications wants a larger disk than the minimum.

### What gets installed

The base system, the core KDE applications and Firefox ESR are always copied. Everything else is a
choice on the Applications page:

- **Native groups** are packages KDOS has already built. They are downloaded during the install, or
  taken from the [offline media](../03-architecture/packaging.md#the-offline-media) when you have
  them. Open a stick with the application volumes in the file manager before you start the installer.
- **Boxed applications** run in containers. Your choice is recorded, and the machine builds them after
  your first login.

## Installing from the desktop

Open **Install KDOS** from the desktop, the Welcome tour or the application menu. On the live medium
it asks for no password.

The pages are listed down the side. Click a page you have answered to return to it. When **Next** is
held back, the line beside **Quit** says why.

1. **Welcome** shows the computer and what works on it, and asks for the time zone. Type part of a
   name to narrow the list. Warnings about missing firmware, little memory or Secure Boot appear here.
2. **Keyboard** sets the layout and its variant. The live session changes to it at once, so the
   passwords you type later match the installed machine's login screen. Try it in the **Test** field.
3. **Disk** asks which disk, how to lay it out, the filesystem and the swap. Under each disk is what
   it holds. A disk that cannot be used says why. **Look Again** finds a disk you have just attached.
   Leave **Two system slots** ticked, so that an update can be undone. The layouts are explained in [5. Layout](#5-layout).
4. **Encryption** asks whether to encrypt, and for a passphrase. There is no recovery key. If the
   page warns about the passphrase at the boot prompt, read
   [Typing the passphrase at boot](#typing-the-passphrase-at-boot).
5. **Account** asks for your name, password and the computer's name, or leaves the account to the
   machine's first user. See [6. Accounts](#6-accounts).
6. **Look** sets the accent, which is the system's colours, and the desk, which is the layout of its
   panels.
7. **Applications** lists both kinds in one tree you can search. Tick a group, or open it and tick
   single programs. The **Will be installed** panel lists every package your choice brings, with the
   download size and the space left. With no network, **Connect to a Network…** opens the network
   settings. If the sizes are still unknown after that, press **Look Again** on the Disk page and come
   back. See [8. Applications](#8-applications).
8. **Summary** shows the plan and what will be erased. If your answers cannot work on this machine,
   it says why. Otherwise press **Install…** and confirm.
9. **Install** shows each step, with a console of every command beside it. **Save Log…** saves the
   console to a file. The window cannot be closed until the install ends.
10. **Done** lists any warnings and offers **Restart Now**. Take the medium out when the screen goes
    dark, not before: the live system runs from it.

Every page works from the keyboard. `Tab` moves between controls, `Space` chooses, and `Alt+Left` and
`Alt+Right` go back and on. `Alt+Right` never starts the install.

If the install fails, Done gives the reason, the console and **Open the Log**. Write a report before
you restart, as [10. Install](#10-install) says: the log is kept only in the live session.

**With the screen reader.** When Orca is on in the live session, from the medium's **KDOS Live
(screen reader)** entry or `Meta+Alt+S`, the installed machine also speaks, from its login screen on.
To install a silent machine, turn Orca off first.

The window leaves the [services](#services) at their defaults. Use `kinstall` to choose them during
the install.

## Running the installer

Start the text installer from a terminal:

```sh
sudo kinstall
```

It measures the live system first, which takes a few seconds.

To run it on a text console, press `Ctrl+Alt+F2`, log in as `kdos` with the password `kdos`, and run
the same command there. To start it
from Konsole on a console of its own, such as `tty4`:

```sh
sudo sh -c 'kinstall < /dev/tty4 > /dev/tty4 2>&1'
```

Then press `Ctrl+Alt+F4`. The redirections must be inside the root shell, because a console belongs to
root. On the live medium `tty1` holds the desktop and `tty2` the recovery login, so use neither this
way. `Ctrl+Alt+F1` returns to the desktop.

The terminal must have at least 62 columns and 18 rows. The mouse works, on a bare console too.

| Key | Action |
|---|---|
| `Tab`, `Shift+Tab` | Move between controls |
| Arrows | Move inside a list or a field |
| `Enter`, `Space` | Activate, tick, choose |
| `Alt+N`, `Alt+B` | Next and previous page |
| `Esc` | Back a page |
| `PgUp`, `PgDn` | Scroll a page taller than the screen |
| `F1` | Show the other keys |
| `L` | Show the full log, on the Install and Done pages |
| `Ctrl+Q` | Quit, after a question |

Every question opens on its safe answer, so a stray `Enter` erases nothing.

The command-line options are in [kinstall](../04-programs/kinstall.md#synopsis).

## The pages

`kinstall` has eleven pages, in this order. The window asks the same questions, so the rules here
hold for both.

### 1. Welcome

This page shows the processor, memory, disks, firmware and install size, and a list of checks. A
check marked `!` has failed. **Next** refuses when the installer is not root or finds no disk at
all. Any other failed check stops you at the Summary.

**HARDWARE** names each device that has a fault, such as a Wi-Fi card without firmware. It stops
nothing. `kdos hardware` in a terminal lists every device.

The firmware line reads `UEFI` or `legacy BIOS`. A disk the installer erases starts on both, whichever
this machine uses.

**Repair** opens the repair of a KDOS already on the disk; see
[Repairing an installed KDOS](#repairing-an-installed-kdos).

### 2. Keyboard

Choose the console keymap. It applies as you move through the list, and you can try it in the box
beside it.

The login screen and the desktop take the layout nearest this keymap: `uk` becomes `gb`, `sg` becomes
`ch`. In the window you choose the graphical layout instead, and the console gets the keymap that
types the most of its characters on the same keys. You can change the layout later in System Settings.

### 3. Time

Choose a time zone by name. The zone sets three things:

- **The clock.** `/etc/localtime` links to the zone. The hardware clock is left as it is, and KDOS
  reads it as UTC.
- **The formats.** Dates, numbers, units and paper size follow the zone's country, in English.
  They are in `/etc/xdg/plasma-localerc`. A country with no English locale in Qt gets the United
  States' formats.
- **The Wi-Fi country**, in `/etc/modprobe.d/kdos-regdom.conf`. Without it the radio keeps to the
  restrictive "world" rules, with fewer 5 GHz channels and less power.

`UTC` has no country, so it sets neither the formats nor the Wi-Fi country. Changing the zone later,
in System Settings or with `kdos timezone`, leaves the formats as they are.

### 4. Disk

Choose the disk. Its current partitions are drawn below the list, so you can see what is about to go.

The installer refuses four kinds of disk: the medium you started from, another disk holding a copy of
that medium, a read-only disk, and a disk that is too small.

### 5. Layout

Choose how the disk is used:

| Plan | What happens |
|---|---|
| Erase the whole disk | A new partition table, all for KDOS |
| Install beside what is there, in free space | New partitions in the largest free space. Every existing partition is kept |
| Use partitions that already exist | You choose the EFI system partition (ESP) and the root. The root is always formatted |
| Partition it myself | Opens `cfdisk` (Partition Manager in the window), then continues with the partitions you made |

The erase plan makes a 512 MiB ESP, a 1 MiB BIOS boot partition and the rest for the system. The BIOS
boot partition is what lets the disk start on legacy BIOS as well as UEFI.

If you partition by hand, make an EFI System partition, a Linux partition and, for legacy BIOS, a
1 MiB partition of type *BIOS boot*.

#### Swap

The swap can be a file, a partition or none. The default is a 4096 MiB file. With two system slots it
is a volume that both slots use, whichever you picked.

To hibernate the machine, make the swap at least as large as its memory. See
[Hibernation](../03-architecture/boot-and-init.md#hibernation).

On a disk with one system copy, the swap takes room the system needs. A swap that does not fit is
refused, and the message names the largest size that does.

When the system will keep less than 4 GiB free, the Summary warns that this is too little for
application groups or boxed applications.

If the swap file cannot be made, the install goes on with a warning and the machine has no swap.

#### LVM

**Two system slots for safe updates (LVM)** is ticked by default. It puts one LVM volume group, named
`kdos`, in the rest of the disk:

| Volume | Holds |
|---|---|
| `kdos/root_a` | Slot A, the system you start first |
| `kdos/root_b` | Slot B, a copy of it, where the first update is written |
| `kdos/swap` | The swap, used by both |
| `kdos/home` | Everything left: `/home` for both slots |

Each slot is half as large again as the system, or 30% of the disk left by the swap, whichever is
larger, and never under 11 GiB. With the default swap, a 256 GiB disk gets two slots of 76 GiB and a
home of 99 GiB.

The native applications you install share the slot with the system. `games`, the largest group, needs
about 6 GiB and does not fit in an 11 GiB slot. `science` needs about 5 GiB and fits there alone.

When two slots do not fit, one takes the whole group, and the page says so.

The installer refuses this layout when a volume group named `kdos` is already on another disk, or on
any disk for the beside plan. Rename that group with `vgrename`, or untick the slots.

Unticked, the erase plan makes one plain root partition, and an update cannot be undone.

#### Encryption

**Encrypt the root filesystem (LUKS2)** asks for a passphrase twice, at most 127 bytes. With two slots
it encrypts the whole volume group: both slots, the swap and `/home`.

Beside one root, a swap partition is refused with encryption, because it would lie outside the
encrypted part. Choose a swap file or none.

In `kinstall`, the box is drawn on the erase and beside plans only, but a tick stays when you switch to
existing partitions. The root you choose there is then encrypted, and what was on it is destroyed. The
Summary's `encryption` line says so. To avoid it, untick the box before you switch.

#### The reuse plan

With **Use partitions that already exist** you choose two partitions, and the rest of the disk is left
alone. The root can also be an existing LVM volume. This plan installs one slot, so an update cannot be
undone.

**Untick the reformatting of the ESP when another system starts from it.** Formatting erases that
system's boot files.

`kinstall` shows no swap choice here. It uses the one the erase plan last showed: a 4096 MiB file
unless you changed it, and none if you had picked a partition.

The plan is refused when:

- the ESP and the root are the same partition;
- the root is an EFI system partition, an LVM physical volume or the BIOS boot partition;
- something else holds the partition, such as an open encrypted container;
- the root is too small for the install, its swap file and 2 GiB of free space;
- an ESP you keep holds no FAT filesystem.

The page says which firmwares the disk will start on. A GPT disk with no BIOS boot partition starts on
UEFI only, and a machine started in legacy BIOS mode refuses it. Add a 1 MiB BIOS boot partition, or
erase the disk.

#### Beside another system

**Install beside what is there, in free space** keeps Windows or another Linux on the same disk. It
needs a GPT disk and a medium started in UEFI mode. It writes to no existing partition.

1. **Back up the other system.** The partition table is about to change.
2. **Make room in Windows.** Right-click **Start**, open **Disk Management**, right-click the `C:`
   partition and choose **Shrink Volume…**. Leave the space *Unallocated*. Windows offers less than
   its free space when files it cannot move are in the way. For another Linux, shrink its partition
   with its own tools or with **Partition Manager…**.
3. **Save the BitLocker recovery key** if the drive uses BitLocker, from
   `account.microsoft.com/devices/recoverykey`. Turning Secure Boot off makes Windows ask for it.
4. **Shut Windows down fully.** In a Command Prompt run as administrator, type `shutdown /s /t 0`.
   Otherwise Fast Startup leaves its volumes hibernated.
5. Turn Secure Boot off, and start the KDOS medium in UEFI mode.
6. Choose the disk and **Install beside what is there, in free space**. The page says how much space
   there is and whether it holds two slots.

Only the largest free space is used. KDOS makes an ESP of its own there and leaves the Windows one
alone. KDOS installed this way starts on UEFI only.

On an MBR disk or a machine in legacy BIOS mode, this plan is refused. Make the partitions yourself and
use [the reuse plan](#the-reuse-plan).

If the install fails and you leave the installer, it removes the partitions it added. The table from
before the install is kept in `/var/lib/kdos/partition-table-before.sfdisk` on the installed system.

**Starting the other system.** KDOS's boot menu lists it after its own entries, and the firmware's
boot menu lists both. After you install or remove another system, run `sudo kdos-bootctl loaders` to
update KDOS's menu.

**The clock.** KDOS keeps the hardware clock in UTC and Windows keeps it in local time, so each sets it
wrong for the other. Tell Windows to use UTC, in a Command Prompt run as administrator, on one line:

```
reg add "HKLM\SYSTEM\CurrentControlSet\Control\TimeZoneInformation" /v RealTimeIsUniversal /t REG_DWORD /d 1 /f
```

#### Taking KDOS off a Windows machine

1. Start Windows.
2. In a Command Prompt run as administrator, `bcdedit /enum firmware` lists the firmware's boot
   entries. Delete the one described `KDOS` with `bcdedit /delete {its identifier}`.
3. **Only if KDOS shared Windows' ESP**, which happens on the reuse plan: mount it with
   `mountvol S: /s`, then remove KDOS's files and put Windows' loader back:

   ```
   rmdir /s /q S:\EFI\kdos
   del S:\limine.conf S:\limine-bios.sys S:\EFI\BOOT\BOOTIA32.EFI
   copy S:\EFI\Microsoft\Boot\bootmgfw.efi S:\EFI\BOOT\BOOTX64.EFI
   mountvol S: /d
   ```

4. In Disk Management, delete KDOS's partitions: `KDOS`, its swap, and its own ESP (`KDOS EFI`) or
   *BIOS boot* partition. Then extend the Windows partition.
5. Turn Secure Boot back on if you want it. Windows may ask for the recovery key again.

### 6. Accounts

- **Hostname**: letters a–z, digits and dashes, at most 63 characters, with no dash at either end.
- **Who sets it up**: you now, or the first person to start the machine. See
  [Preparing a machine for someone else](#preparing-a-machine-for-someone-else).
- **User name**: lowercase letters, digits, `-` and `_`, starting with a letter or `_`, at most 32
  characters. A name the system uses, such as `root` or `postgres`, is refused.
- **Full name**: at most 63 bytes, with no colon.
- **Password**: required, typed twice, at most 127 bytes. A letter outside a–z takes two to four bytes.
  The window refuses a password that starts or ends with a space.
- **Administrator**: ticked by default. It puts the account in the `wheel` group, which may use
  `sudo` and change the system in System Settings and Discover.
- **Lock the root account**: ticked by default. Unticked, you set a password for root.

Without **Administrator**, the account can still suspend, power off, join networks and mount removable
media. `sudo` refuses it, so administration takes root's password: `su -c '<command>'`. The installer
therefore refuses a locked root together with an account that is not an administrator. To make the
account an administrator later, run `su -c 'usermod -aG wheel <name>'` and log in again.

**Automatic login** is offered only on an encrypted machine, where the disk passphrase has already
asked who you are. **Start the session locked**, ticked by default, still puts the lock screen in
front. System Settings' Login Screen page changes it later. With automatic login, KWallet asks for its
own password the first time a program stores a secret.

Every other installed machine shows the login screen. Neither the live medium's root password nor its
automatic root login on the serial console reaches the installed system.

### 7. System

**Accent** is the system's set of colours. There are eight, and the installer repaints itself in the
one you select. See [Theming](theming.md).

**Desk** is the layout of the panels: *KDOS* has one bottom panel, *Dock* a top bar and a floating
dock, and *Tiling* a top bar with windows tiled as they open. Each account can change it later. See
[The desks](desktop.md#the-desks).

#### The alien app library

**Install the alien app library** copies the boxed applications you installed in the live session, if
there are any. They are copied only when your account keeps the name `kdos`, because Podman refuses a
container store that has moved to another home. Under another name, or on an OEM install, install them
again after the first login, from Discover or with `kdos app install`.

#### Services

| Service | Name | Default |
|---|---|---|
| NetworkManager (wired, Wi-Fi and VPN) | `networkmanager` | On |
| Bluetooth | `bluetooth` | On |
| ALSA state (mixer levels restored at boot) | `alsa` | On |
| CUPS (printing) | `cups` | On |
| OpenSSH server | `sshd` | Off |

Turning OpenSSH on does not open its port in the [firewall](administration.md#the-firewall).
Turning CUPS off also stops `ipp-usb`, which USB printers and some scanners need. You can change a
service later with `sudo service enable <name>` or `sudo service disable <name>`; see
[Administration](administration.md#services).

### 8. Applications

This page lists the native groups, marked `native`, and then the boxed ones. What each group holds is
in [Groups](applications.md#groups).

**Native groups** start unticked, with one exception. A Chinese, Japanese, Korean or Indian keyboard or
time zone ticks its language group, `lang-zh`, `lang-ja`, `lang-ko` or `lang-in`, for input methods and
fonts. Untick it if you do not want it.

The ticked groups are downloaded and installed during the install. When that cannot be done, because
there is no network, a package server does not answer or the disk has too little room, the install goes
on and records them. Install them later with:

```sh
sudo kdos update install --pending
```

An account that is not an administrator runs `su -c 'kdos update install --pending'`.

**Boxed groups** all start unticked. The installer builds none of them: each is built on the installed
machine from the network, which takes minutes per application. After your first login a notification
says they are waiting. Discover lists them under **Selected during install**, or build them from a
terminal:

```sh
kdos app install --pending
```

### 9. Summary

This is the last page before anything is written. It lists your answers and names what will be
destroyed. **Check the disk's model and size here.**

- **BEGIN INSTALL** asks once more, naming the disk, and then starts. **Next** does not start it.
- **Save answer file** writes your answers, without the passwords, to `/tmp/kinstall.conf` and
  installs nothing. Copy the file to another disk, because it is lost when the live session restarts.
  See [Installing unattended](#installing-unattended).

### 10. Install

The page shows each step, the progress of the copy and the last lines of the log. The steps themselves
are in [The install steps](../04-programs/kinstall.md#the-install-steps).

The first step, Prepare, checks everything again and writes nothing. From the next step on the disk is
being written, and stopping leaves it half done.

When a step fails you can use **Retry step**, **View log**, **Shell** and **Abort**. The shell is root's:
fix the cause, type `exit`, and retry from the same step.

A warning names something the installed system will lack, while the install goes on. Warnings are shown
here and again on Done. The common ones are:

- groups that were not installed: run `sudo kdos update install --pending` later;
- firmware that was not installed: run `sudo kdos firmware sync` after the first boot;
- a disk that will start on UEFI only, or not on 32-bit UEFI;
- a swap file that could not be made.

The log is `/var/log/kinstall.log`. It holds no password. You can follow it from another console with
`sudo tail -f /var/log/kinstall.log`. **It is lost when the live session restarts.** To report a failed
install, run this before you restart, and copy the file it writes to another disk:

```sh
sudo kdos report
```

### 11. Done

Choose **Reboot now**, then take the medium out when the screen goes dark. With the medium already out,
the live system cannot run its own programs and the restart may fail. Put it back and try again.

## Preparing a machine for someone else

To hand the machine to another person, choose *Let the first person to start it set it up (OEM)* on
the Accounts page, or put `oem = yes` in an answer file. The installer makes no account, and root stays
locked unless you give it a password.

At the first start a wizard asks that person for the keyboard, their name and password, the computer's
name, the time zone and the network. Their account is an administrator. Until the wizard is finished it
returns at every start. It writes `/etc/plasma-setup-done` when it ends.

## The root filesystem

| Filesystem | Suited to |
|---|---|
| `ext4` | The default. Journalled and well understood |
| `btrfs` | Snapshots, and compression (zstd) |
| `xfs` | Large files and parallel work. It cannot be shrunk |
| `f2fs` | Flash storage: a stick, an SD card, low-cost eMMC |

The home volume of the two-slot layout takes the same filesystem. Only ext4 is checked at boot. The
mount options and the swap file each one gets are in
[The filesystem table](../04-programs/kinstall.md#the-filesystem-table).

## Encrypting the root

Encryption (LUKS2) keeps the system unreadable until a passphrase is typed at every start.

- **There is no recovery key.** Without the passphrase the data is gone.
- It cannot be added or removed without installing again.

What has been booted encrypted so far is in
[Known gaps](../06-reference/known-gaps.md#an-encrypted-root-has-been-booted-only-on-the-two-slot-layout-in-a-virtual-machine).

### How the disk is encrypted

The installer gives `cryptsetup` no cipher or key option, so the container has its built-in defaults:
`aes-xts-plain64` with a 512-bit key, a `sha256` header hash, and `argon2id` to turn the passphrase into
a key. `argon2id` is tuned to take 2 seconds on this machine with at most 1 GiB of memory, or half the
machine's memory where that is less.

Unlocking needs that memory again, so a disk moved to a machine with less memory may not open there. To
see what a container got:

```sh
sudo cryptsetup luksDump <partition>
```

### Typing the passphrase at boot

The prompt appears on the boot splash and on `tty1`. Nothing is shown as you type. After three wrong
passphrases the boot stops at a rescue shell, and `Ctrl+Alt+Del` restarts to try again.

The prompt types with the console keymap, not with the desktop's layout, and a few characters can be on
other keys there. On many layouts these are `^`, `` ` `` and `~`. When your passphrase holds one, the
window names it, and you must change the passphrase or tick *I can type this passphrase at the boot
prompt*. On a layout that is not Latin, such as Greek or Russian, every passphrase needs the tick. Latin
letters and digits are the safe choice.

`kdos keymap <map>` changes the keymap later, for the boot prompt too.

## A/B root slots

An installed KDOS keeps two copies of the system, *slot A* and *slot B*. An update is written into the
slot you are not running. If the new version does not start, the machine returns to the one that
worked.

After the install both slots hold the same system. Which one starts is recorded in `EFI/kdos/bootstate`
on the ESP, and each slot has its own kernel there.

### What the slots share

`/home` is shared, so your files are the same whichever slot runs. The data of boxes and packs lives
there too.

`/etc`, `/var` and the installed programs belong to each slot. An update brings this machine's state
into the new one:

- Accounts, passwords, network connections, Bluetooth pairings and crontabs follow.
- A configuration file you edited is kept. The new version's default is put beside it as
  `<file>.kdos-new`, and as the hidden `.<file>.kdos-new` inside a directory whose name ends in `.d`.
  `kdos update notes` lists them. A file you did not edit takes the new default.
- A shipped file you deleted comes back. A service you switched on stays on.

`/opt`, `/srv` and the data of servers, virtual machines and root's containers are shared like `/home`, and
what you put in `/usr/local` is copied. [What an update keeps](administration.md#what-an-update-keeps) has
the whole list.

**Anything else under `/var` stays in its slot, and a later update erases it there.** To bring a path
along, add a `carry =` line to
[`/etc/kdos/update.conf`](../06-reference/configuration.md#etckdosupdateconf). A separate filesystem
mounted there is in neither slot and is never erased.

### How an update is tried

Install updates with Discover or `kdos update`; see
[Keeping it current](administration.md#keeping-it-current). The new slot starts on trial. It is kept
only after the boot has finished and the desktop has run for a minute. On a machine that does not log in
by itself, a login screen that stays up for a minute is enough, so a desktop that breaks after the login
is not rolled back for you.

[Boot and init](../03-architecture/boot-and-init.md#ab-slot-selection) has the whole mechanism.

### Going back to the other slot

- **From the desktop**: System Settings > System Versions, **Start This Version Next Time**.
- **From a console** (`Ctrl+Alt+F2`): `sudo kdos-bootctl try <slot>`, with `a` or `b`.
- **From the boot menu**: the `KDOS <version> (slot <X>)` entry starts the other slot once.

Going back starts the other slot as it was left:

- **Your files are not rolled back.** `/home` and the shared data keep what the newer version wrote, and
  an older program may refuse it. Firefox and LibreWolf refuse a newer profile; starting them once with
  `--allow-downgrade` opens it anyway.
- **Accounts, passwords and system settings are that slot's own.** A password, account, network or
  printer you changed on the newer version is as it was before.
- **The next update is written over the slot you left.** Copy out anything only that slot holds first.

### Disk room, and a machine with one slot

Two slots need about 30.5 GiB with the default swap and 26.5 GiB with none. A disk sold as 32 GB holds
29.8 GiB, so choose a swap of 2 GiB or none there.

A disk that is too small, the reuse plan and an install with the slots unticked all give one slot. Such
a machine updates over its running system, with no way back:

```sh
sudo kdos update fetch
sudo kdos update apply
```

To add a second slot by hand, make a filesystem for it, copy the system into it, and record it:

```sh
sudo kdos-bootctl set-slot b <filesystem-uuid> [<luks-uuid>]
```

The second UUID names the encrypted container, if the slot is in one. `blkid` prints both.

## Installing unattended

An answer file holds the installer's answers as `key = value` lines. Save one, edit it, check it and run
it:

```sh
kinstall --save answers.conf                        # the defaults; installs nothing
kinstall --config answers.conf --dump plan          # what they would do
sudo kinstall --config answers.conf --unattended    # install, with no questions
```

**The last command erases the disk the file names and asks nothing.** An unattended install reboots when
it has worked. A failed one exits 1 and leaves the live session up, with the reason in the log.

### The keys

A working file needs at least these:

```ini
disk     = /dev/sda
hostname = workshop
username = ann
fullname = Ann Example
password = the password
```

Everything else has a default: the whole disk is erased, with two slots, no encryption, a 4096 MiB swap,
an administrator's account and a locked root. To set root's password, write `root_locked = 0` and
`root_password`.

The installer never saves a password. Adding one yourself puts it in plain text on whatever holds the
file.

Every key, its values and its default are in [Answer files](../04-programs/kinstall.md#answer-files).

## Looking without installing

```sh
kinstall --dump probe                 # the machine, and why a disk is refused
kinstall --dump plan                  # the steps these answers would run
sudo kinstall --dry-run               # the whole installer, writing to no disk
```

A dump prints no password. `--dry-run` logs every command and runs none, and never reboots. The other
dumps are in
[Checking before installing](../04-programs/kinstall.md#checking-before-installing-the-dumps).

## What the installer writes

This table says which file holds an answer you gave.

| Where | What |
|---|---|
| The ESP, labelled `KDOS_EFI` | The Limine bootloader, `limine.conf`, and under `EFI/kdos/` each slot's kernel, the boot state, the boot keymap and the memory test |
| The disk | Limine's BIOS boot code, except when KDOS is installed beside another system |
| The firmware | A boot entry named `KDOS`, on UEFI |
| `/etc/fstab` | The root, `/boot/efi`, `/home` and the swap, above the shipped lines |
| `/etc/hostname`, `/etc/hosts` | The hostname |
| `/etc/keymap`, `/etc/kdos/xkb.conf`, `/etc/xdg/kxkbrc` | The console keymap and the graphical layout |
| `/etc/localtime`, `/etc/profile.d/20-timezone.sh` | The time zone |
| `/etc/xdg/plasma-localerc` | The formats |
| `/etc/modprobe.d/kdos-regdom.conf` | The Wi-Fi country |
| `/etc/sddm.conf.d/kde_settings.conf` | Automatic login |
| `/etc/kdos/autologin-xdg/kscreenlockerrc` | *Start the session locked* |
| `/etc/plasma-setup-done` | Keeps the first-start wizard away. Absent on an OEM install |
| `/etc/xdg/kdeglobals`, `/etc/xdg/kdosrc` | The accent and the desk a new account starts with |
| `/etc/kdos/accent`, `/etc/vtrgb` | The accent of the boot splash and the text consoles |
| `/etc/passwd`, `/etc/group`, `/etc/shadow`, `/etc/subuid`, `/etc/subgid` | The account |
| `/etc/service.disabled/` | One empty file for each service you turned off |
| `/etc/resolv.conf` | The live system's, so that names resolve on the first boot |
| `/swapfile` | The swap file, on one slot |
| `/var/lib/kdos/apps-pending` | The boxed applications your first login offers to build |
| `/var/lib/kdos/groups-pending` | Native groups that could not be installed |

### What is not copied

The live session stays on the medium: its home, its logs and caches, the **Install KDOS** entry, and the
rule that lets it install without a password. The machine ID and the SSH host keys are not copied
either. Each installed machine makes its own, so no two share an identity.

### The ESP and the bootloader

The kernel and initramfs are on the ESP, because the bootloader reads only FAT and ISO 9660. A root on
xfs, f2fs or an encrypted disk therefore starts like any other.

A reused ESP that is small, such as Windows' 100 MiB one, may not hold a second slot's kernel. The
installer warns about it, and two-slot updates are then refused.

On the reuse plan, `EFI/BOOT/BOOTX64.EFI` and `BOOTIA32.EFI` on the chosen ESP are replaced with
Limine's. The boot menu gets an entry for each other system found. See
[What the bootloader step writes](../04-programs/kinstall.md#what-the-bootloader-step-writes).

### The boot menu

The menu waits ten seconds and then starts the first entry. Up or Down stops the countdown.

| Entry | Starts |
|---|---|
| `KDOS <version>` | The normal system |
| `KDOS <version> (verbose)` | The same, with every boot message on the screen and no splash |
| `KDOS <version> (single user)` | A root shell with no desktop, for root's password. With root locked it gives no shell and goes on to the normal system |
| `KDOS <version> (slot B)` | The other slot, once |
| `Memory Test (memtest86+)` | The memory test, on UEFI only |

See [Single-user and emergency mode](../03-architecture/boot-and-init.md#single-user-and-emergency-mode).

## Repairing an installed KDOS

When KDOS does not start, or a password is forgotten, start the live medium, open the installer and
choose **Repair…** (**Repair** in `kinstall`). It installs nothing, and your files, applications and
settings stay.

**If the machine was hibernated and can still start, start it and shut it down first.** A repair drops
the saved session, and anything not saved to a file with it.

1. Choose the system. For an encrypted disk, type its passphrase.
2. Choose what to do:
   - **Make it start again** puts back the bootloader, its menu and the kernels. Use it when the
     firmware does not find KDOS, as after another system's installer or a firmware reset.
   - **Check and repair its file systems** mends what can be mended without losing a file. Damage that
     needs a decision stops the repair and names the command; copy your files off first. A btrfs root
     is only checked.
   - **Set a new password** is for one account. KWallet still opens with the old password. The
     passphrase of an encrypted disk cannot be recovered.
3. Press **Repair**, and restart without the medium when it ends.

A system that starts but whose last update is bad needs no repair:
[go back to the other slot](#going-back-to-the-other-slot). The details, and a repair from an answer
file, are in [kinstall](../04-programs/kinstall.md#repairing-an-installed-system).

## See also

- [Getting started](getting-started.md): making and starting the medium
- [kinstall](../04-programs/kinstall.md): the installer's reference
- [Administration](administration.md): services, users, storage and updates after the install
- [Applications](applications.md): installing applications after the install
- [Boot and init](../03-architecture/boot-and-init.md): slots, encryption and the boot path
- [Known gaps](../06-reference/known-gaps.md): what is not supported or not proved

<!-- book-nav -->
---

*Part II — Using KDOS, chapter 6.* Previous: [5. Getting started](getting-started.md) · [Contents](../README.md) · Next: [7. The desktop](desktop.md)
