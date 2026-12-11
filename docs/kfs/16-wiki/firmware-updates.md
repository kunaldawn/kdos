# Firmware updates

This page shows how to update the [firmware]{.idx} inside a machine's devices with [fwupd]{.idx}.
Firmware is the program stored inside a device that makes the device work. fwupd is a program that
lists the devices whose firmware it can replace, finds newer versions and installs them. It
covers:

- an SSD's controller;
- a dock;
- a USB peripheral;
- the system firmware itself (the BIOS or [UEFI]{.idx}, the embedded controller), where the vendor
  publishes it as a UEFI capsule. A capsule is the update file format that UEFI defines for
  firmware the machine installs into itself during a boot.

The firmware files the kernel loads for its drivers, and CPU microcode, are a different thing. They
come with packages and are covered in
[Microcode and firmware](microcode-and-firmware.md).

A system firmware update passes through the EFI system partition
([ESP](../../kdos/06-reference/glossary.md#esp)). How fwupd finds the EFI
system partition when udisks does not name it, and what it writes there, is explained in
[Thunderbolt, phones, smart cards and firmware updates](../../kdos/02-user-guide/administration.md#thunderbolt-phones-smart-cards-and-firmware-updates)
and [Where the kernel is kept](../../kdos/03-architecture/boot-and-init.md#where-the-kernel-is-kept).

## Installation

Four ports work together. You do not need to install any of them: all four are on the image, live
and installed.

| Port | Provides |
|:--|:--|
| [fwupd](#port-fwupd) | The daemon (a program that runs in the background), `fwupdmgr` (its client, the command you type), `fwupdtool` (the same engine run directly as root), and the LVFS remotes, every download remote switched off |
| [fwupd-snapshot](#port-fwupd-snapshot) | The LVFS metadata as it stood when the release was cut, which the `kdos-snapshot` local remote reads, so firmware is listed with no network |
| [fwupd-efi](#port-fwupd-efi) | `fwupdx64.efi`, the EFI program that hands a staged capsule to the firmware at the next boot |
| [discover](#port-discover) | Discover's firmware backend, which lists the same updates on its Updates page and installs them through the daemon |

The LVFS is the Linux Vendor Firmware Service, the public service where hardware vendors publish
firmware for fwupd. Its metadata is the list of the firmware it holds. A remote is a source fwupd
reads that metadata from; [The remotes](#the-remotes) describes the ones KDOS ships.

fwupd has no service script, and nothing starts it at boot. The [system bus]{.idx}, the D-Bus
channel that programs use to call system services, starts it the first time a client calls it. The
bus does that through the setuid `dbus-daemon-launch-helper`. Setuid is a file permission that
makes a program run with the rights of the file's owner instead of the rights of the user who
started it.

KDOS boots with [Limine]{.idx}, its boot loader. fwupd would install a hook for a different boot
loader, GRUB, so the recipe deletes it:

<!-- kfs:include ports/core/boot/fwupd/build.sh lines=45-47 pin=095c8c5973bf -->

## Configuration

This section explains what KDOS has set for fwupd, so that you can check it when something goes
wrong.

### /etc/fwupd/fwupd.conf

This is fwupd's configuration file. The recipe writes it whole. Its one setting says where the EFI
system partition is mounted:

<!-- kfs:include ports/core/boot/fwupd/build.sh lines=49-54 pin=6d571d1f5469 -->

[`/boot/efi`]{.idx} is where the installer mounts the ESP of an installed system. It does so in the
`fstab` it writes, the file that lists what to mount at boot (`src/system/kinstall-core/install.c`):

<!-- kfs:include src/system/kinstall-core/install.c lines=2945-2950 pin=d44ca257584d -->

fwupd asks udisks, the disk management service, for the ESP. When udisks names none, the recipe's
patch takes over:

- It describes the FAT filesystem mounted at `EspLocation` itself, from sysfs and the udev
  database. These are the kernel's and the device manager's records of the machine's devices.
- It refuses a path that is not a FAT mount point, so a machine with nothing mounted there has no
  ESP rather than a wrong one.

The code is in `ports/core/boot/fwupd/esp-mount-path.patch`, first hunk:

<!-- kfs:include ports/core/boot/fwupd/esp-mount-path.patch lines=21-42 pin=d20d47ec9fdc -->

### The remotes

fwupd learns which firmware exists from metadata, and where metadata comes from is a set of
remotes. The one KDOS enables is `kdos-snapshot`. It is a local remote: it reads the LVFS metadata
the release carries, so it needs no network. It is defined in
`fs/usr/share/fwupd/remotes.d/kdos-snapshot.conf`:

<!-- kfs:include fs/usr/share/fwupd/remotes.d/kdos-snapshot.conf -->

Nothing in the system downloads metadata on its own. There is no refresh timer, and the LVFS's own
download remote, [`/etc/fwupd/remotes.d/lvfs.conf`]{.idx term="/etc/fwupd/remotes.d"}, is
installed switched off:

<!-- kfs:include ports/core/boot/fwupd/build.sh lines=43-43 pin=a473138dd843 -->

The reason is Discover, the software centre. Its firmware backend refreshes every enabled download
remote each time it starts, so an enabled LVFS remote would be a download at every start of the
software centre.

The other remotes are set as follows:

- Upstream's `vendor-directory` remote stays enabled. It is for firmware a vendor package drops
  under `/usr/share/fwupd/remotes.d/vendor/firmware`.
- `lvfs-testing` and `lvfs-embargo` stay off.

Installing an update fetches its cabinet, the archive file that holds the firmware, from
`FirmwareBaseURI`. That is a download somebody started, which is different from one the system
makes on its own.

Passim is a caching service that shares downloaded metadata and firmware between machines on a
local network. The build turns it off, so nothing is fetched from or shared with other machines on
the local network, and the peer-to-peer policy is `none`:

<!-- kfs:include ports/core/boot/fwupd/build.sh lines=27-28 pin=8fa943ab7d97 -->

### The EFI loader

`fwupdx64.efi` hands a staged capsule to the firmware at the next boot. It is an EFI program, one
that the system firmware runs itself, before any operating system has started. This page calls it
the capsule loader. `fwupd-efi` builds the capsule loader with a KDOS SBAT entry. SBAT is a record
inside an EFI program that names the program, who built it and which version it is:

<!-- kfs:include ports/core/boot/fwupd-efi/build.sh lines=12-18 pin=dc9fe0ba556e -->

It is unsigned. KDOS requires [Secure Boot]{.idx} to be off in any case; see
[Known gaps](#known-gaps).

### UEFI variables

UEFI variables are settings the system firmware stores and the operating system can read and
write. fwupd needs them for two things:

- A capsule update is armed through a UEFI variable.
- fwupd reads the firmware's own update table (the ESRT) through [`/sys/firmware/efi`]{.idx}.

Linux shows the variables as files in a filesystem named `efivarfs`. `rcS`, the script that
brings the system up at boot, mounts `efivarfs` on every UEFI boot (`fs/etc/init.d/rcS`):

<!-- kfs:include fs/etc/init.d/rcS lines=131-139 pin=66ff50c97107 -->

## Usage

You can update firmware from the desktop, in Discover, or from a terminal with `fwupdmgr`. Both
talk to the same daemon. Listing needs no network; installing an update fetches its file from the
LVFS.

**Who may do what.** Reading needs no privilege: `fwupdmgr get-devices`, `get-remotes`,
`get-updates`, `get-history` and `security` answer any account. Everything that changes something
is decided by polkit, the service that decides whether an ordinary account may carry out a
privileged action. polkit answers from the caller's
[elogind](../../kdos/06-reference/glossary.md#elogind) session, which tells it whether the caller
is logged in at the machine. It follows fwupd's policy defaults and
`/etc/polkit-1/rules.d/50-kdos.rules`:

- **Unsigned system firmware** (`org.freedesktop.fwupd.update-internal`) needs an administrator's
  password, even at the machine. The KDOS rule sorts before fwupd's own and holds this action
  there.
- **Signed firmware**, the system's (`update-internal-trusted`) or a device's
  (`update-hotplug-trusted`), keeps fwupd's own answer: anybody at the machine installs it with no
  password. That is how Discover installs what the LVFS lists.
- **Downgrading signed firmware** still asks.

Where a password is needed, Plasma's authentication agent asks for it, in Discover and for
`fwupdmgr` in Konsole alike. A command from an SSH login, or from another account with no session
at the machine, has no agent to ask it, so it runs with `sudo`. See
[sudo, PAM and polkit](sudo-pam-polkit.md).

**A warning you can expect.** Every `fwupdmgr` command on a machine with no ESP mounted, the live
medium among them, starts with `WARNING: UEFI ESP partition not detected or configured`. It does
not stop the command.

### Seeing what fwupd can update

Start here to learn which of your devices fwupd knows about.

1. `fwupdmgr get-devices` lists every device fwupd recognises, its current firmware version,
   and whether it can be updated. Devices it can only identify, such as a virtual DVD drive or the
   processor's microcode version, are listed too, with no *Updatable* flag.
2. `fwupdmgr get-remotes` lists the remotes and whether each is enabled.

### Updating

From the desktop, Discover's **Updates** page lists a device's newer firmware beside the other
updates, with the vendor's release notes, and installs it.

From a terminal, steps 1 and 2 are the commands that carry out the update. Steps 3 to 5 describe
what happens then, and step 6 is the command that shows the result.

1. `fwupdmgr get-updates` lists the newer firmware the snapshot names for these devices, with the
   vendor's release notes. With nothing updatable it says `No updatable devices` and exits 2.
2. `fwupdmgr update` downloads and applies it, device by device, and asks for confirmation.
3. While a device is being flashed, fwupd holds an elogind shutdown and sleep inhibitor, so a
   power-off or suspend asked for meanwhile waits for it.
4. A device updated while running, such as a dock, an SSD or a USB device, is done when the
   command returns; some ask to be unplugged or the machine restarted.
5. System firmware is staged, not applied. Staging means fwupd prepares the update for the next
   boot:
   - It writes the capsule to the ESP under `EFI/kdos/fw/` (or `EFI/UpdateCapsule/`).
   - It copies `fwupdx64.efi` to `EFI/kdos/`.
   - It sets a one-time `BootNext`, the UEFI variable that names what the next boot starts.

   `fwupdmgr` offers to restart the machine itself, through elogind; or reboot from the desktop.
   That boot runs `fwupdx64.efi`, which hands the capsule to the firmware. `BootNext` lasts one
   boot, so the boot after it is the ordinary one, through Limine.
6. After the reboot, `fwupdmgr get-history` shows whether the update succeeded; before any update
   it says `No history`.

Step 5 has not been carried out on any machine; see [Known gaps](#known-gaps).

### Reading the host security report

`fwupdmgr security` prints fwupd's Host Security ID report. The report shows which platform
protections the firmware and the processor have turned on. fwupd is built with this report
enabled. In a virtual machine it prints only `HSI unavailable for unprivileged hypervisor` and
exits 1.

### Firmware published since the release

The snapshot is as current as the release. To list firmware the LVFS has published since, turn the
LVFS download remote on.

1. `sudo fwupdmgr enable-remote lvfs`. The LVFS remote then outranks the snapshot, and Discover
   refreshes its metadata each time it starts.
2. `fwupdmgr refresh`, to fetch it now.

`sudo fwupdmgr disable-remote lvfs` goes back to the snapshot alone.

### The live medium and an installed system

What fwupd offers depends on how the machine was started:

- **The live medium** mounts no ESP, so fwupd offers nothing that needs one: only devices updated
  over their own bus, such as USB devices and docks. There `sudo fwupdtool esp-list` says
  `No ESP or BDP found` and exits 3.
- **An installed system booted through UEFI** has the ESP at `/boot/efi`, and capsule updates are
  offered there too.
- **A machine booted through BIOS** has no UEFI variables and no ESRT, so it has no capsule
  updates at all.

## Tips

- `sudo fwupdtool esp-list` prints the ESP fwupd found, which is the quickest way to see that the
  `EspLocation` route works on this machine.
- A device whose vendor does not publish to the LVFS is not listed by `get-updates`, however old
  its firmware is. Firmware published after the release is not listed either while the LVFS remote
  is off.
- `kdos doctor` checks the setuid bit of `dbus-daemon-launch-helper`; without it the system bus
  cannot start fwupd at all.
- fwupd writes nothing into Limine's configuration, and the recipe removes the GRUB hook it would
  otherwise install (see [Installation](#installation)).

## Troubleshooting

**`fwupdmgr` cannot connect to the daemon.** The bus failed to start it.

1. Run `kdos doctor` and look for the `dbus-daemon-launch-helper` line in its Desktop section. A
   missing setuid bit, or the wrong group, stops every bus-started system service.
2. Check the system bus: `service status dbus`.
3. Run the engine without the daemon: `sudo fwupdtool get-devices`. If that works, the problem is
   the activation (the bus starting the daemon), not fwupd.

**`fwupdmgr` says `Failed to obtain auth`.** The command changes something (`refresh`, `update`,
`enable-remote` and the like) and polkit refused it because no administrator's password was
given. There are three ways that happens:

- the prompt was cancelled;
- the password typed was not an administrator's (a member of `wheel`);
- the command ran outside the session at the machine, where no agent can ask.

Run it with `sudo`.

**No UEFI device is listed on an installed machine.** Check each link in the chain in turn.

1. `findmnt /boot/efi`: the ESP must be mounted there.
2. `findmnt /sys/firmware/efi/efivars`: `rcS` mounts it on a UEFI boot. No output on a machine
   that booted through UEFI (`/sys/firmware/efi` exists) means the mount failed; mount it by hand
   with the line from `rcS` above.
3. `ls /sys/firmware/efi/esrt/entries`: no entries means the firmware publishes nothing fwupd can
   update.
4. `sudo fwupdtool esp-list`: no ESP here means the patched lookup did not describe the mount;
   check that [`/etc/fwupd/fwupd.conf`]{.idx} still says `EspLocation=/boot/efi`.

**The capsule was staged but nothing happened at reboot.** Check that Secure Boot is off in
firmware setup; with it on, the firmware refuses to start the unsigned `fwupdx64.efi`. Then
`sudo fwupdmgr get-history` for fwupd's record of the attempt.

**`get-updates` says there is no metadata.** `fwupdmgr get-remotes` shows whether `kdos-snapshot`
is enabled; its files are in `/usr/share/fwupd/remotes.d/kdos-snapshot/`, which the
[fwupd-snapshot](#port-fwupd-snapshot) package installs.

## Known gaps

- [A UEFI firmware (capsule) update has not been applied](../../kdos/06-reference/known-gaps.md#a-uefi-firmware-capsule-update-has-not-been-applied)
- [Secure Boot is not supported](../../kdos/06-reference/known-gaps.md#secure-boot-is-not-supported)
- [Broad hardware support is not a goal](../../kdos/06-reference/known-gaps.md#broad-hardware-support-is-not-a-goal)

## See also

- [Thunderbolt, phones, smart cards and firmware updates](../../kdos/02-user-guide/administration.md#thunderbolt-phones-smart-cards-and-firmware-updates):
  fwupd, the ESP route and the loader
- [Where the kernel is kept](../../kdos/03-architecture/boot-and-init.md#where-the-kernel-is-kept):
  what fwupd writes on the ESP
- [sudo, PAM and polkit](sudo-pam-polkit.md): who is asked for a password, and where
- [Offline by construction](../../kdos/01-philosophy/principles.md#offline-by-construction): why
  nothing refreshes the metadata on its own
- [Microcode and firmware](microcode-and-firmware.md): the firmware files drivers load, and CPU
  microcode
- [Boot menu and kernel parameters](boot-menu-and-kernel-parameters.md): the Limine menu the boot
  after a staged capsule returns to

<!-- book-nav -->
---

*Part XVI. System administration, chapter 430.* Previous: [429. Laptops](laptops.md) · [Contents](../README.md) · Next: [431. kpkg](kpkg.md)
