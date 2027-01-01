# Microcode and firmware

Much hardware will not work properly until the operating system hands it a binary file supplied by
its maker. This page is for you if your Wi-Fi, sound or graphics card comes up without one, or if
you want to check that your processor is running current microcode.

The page covers five kinds of file:

- CPU [microcode]{.idx}: the processor's own correction patches, loaded at every boot.
- The [firmware]{.idx} files that drivers load into devices.
- The Intel [audio]{.idx} DSP (digital signal processor) firmware.
- The wireless regulatory database, which lists the radio channels each country allows.
- Firmware updates for the devices themselves, through [`fwupd`]{.idx}.

For each one it says which port provides it, where it lands, how to check that the machine is using
it, and what to do when a device comes up without it. A
[port](../17-appendices/glossary.md#port) is one piece of software as the KDOS tree describes it.

Two pages of the other book give the reasons. Why microcode is carried the way it is, and what the
early loader requires, is explained in [Microcode](../../kdos/03-architecture/boot-and-init.md#microcode);
the firmware choices are in [Hardware](../../kdos/02-user-guide/administration.md#hardware).

## Installation

This table lists the ports, what each provides and where its files go.

| Port | Provides | Where it lands |
|---|---|---|
| [intel-ucode](#port-intel-ucode) | Intel CPU microcode, as one bundle | `/usr/lib/firmware/intel-ucode.bin` |
| [linux-firmware](#port-linux-firmware) | Upstream's firmware tree, zstd-compressed, less the families no x86 kernel loads, as eight vendor ports: [firmware-intel](#port-firmware-intel), [firmware-amd](#port-firmware-amd) (AMD CPU microcode is part of it), [firmware-mediatek](#port-firmware-mediatek), [firmware-realtek](#port-firmware-realtek), [firmware-qualcomm](#port-firmware-qualcomm) and [firmware-broadcom](#port-firmware-broadcom) on the image, with [firmware-nvidia-live](#port-firmware-nvidia-live), a second copy of part of NVIDIA's; [firmware-nvidia](#port-firmware-nvidia) and [firmware-misc](#port-firmware-misc) one `sudo kdos firmware sync` away | [`/usr/lib/firmware/`]{.idx term="/usr/lib/firmware"}, with AMD's microcode under `amd-ucode/` |
| [firmware-map](#port-firmware-map) | Which vendor port ships each firmware file, for `kdos firmware sync` | `/usr/share/kdos/firmware-map` |
| [sof-firmware](#port-sof-firmware) | Intel Sound Open Firmware: the audio DSP firmware and its topology files | `/usr/lib/firmware/intel/` |
| [wireless-regdb](#port-wireless-regdb) | The signed table of radio channels and power levels per country | `/usr/lib/firmware/regulatory.db` and `regulatory.db.p7s` |
| [fwupd](#port-fwupd) | `fwupdmgr` and the daemon that updates device firmware from the LVFS | `/usr/bin/fwupdmgr`, [`/etc/fwupd/`]{.idx term="/etc/fwupd"} |
| [fwupd-efi](#port-fwupd-efi) | The EFI program that hands a UEFI capsule to the firmware at the next boot | Placed on the ESP by `fwupd` when it stages an update |

Some terms in the table:

- A daemon is a program that runs in the background.
- The LVFS is the Linux Vendor Firmware Service, the public service where hardware vendors publish
  firmware updates.
- A UEFI capsule is a firmware update packaged in the form a PC's UEFI firmware accepts.
- The [ESP](../../kdos/06-reference/glossary.md#esp) is the EFI system partition, the partition
  UEFI firmware loads its boot program from.

`/lib` is a link to `/usr/lib` on KDOS, so the two spellings name the same files.

All of these but the four firmware ports left off the image are installed on it. None of them has
a service script (a script that starts a program at boot):

- The kernel reads firmware files when a driver asks.
- The microcode is read before any filesystem exists.
- `fwupd` is started by the system bus on first use. The system bus is the message channel
  programs use to reach system services.

The microcode does not reach the processor from `/usr/lib/firmware`. The image build copies it
into the front of the [initramfs](../../kdos/06-reference/glossary.md#initramfs), uncompressed.
The initramfs is the small archive the kernel unpacks into memory and runs first. Its front is the
only place the kernel's early loader looks, and late loading (applying microcode after the system
is up) is off in the kernel.

## Configuration

This section shows how each piece is built and set up, so that you can see where a file or a
setting comes from.

### Microcode

The Intel bundle is the concatenation of upstream's `intel-ucode/` directory, that is, every file
in it joined end to end. The [recipe](../17-appendices/glossary.md#recipe), the files that tell
the build how to make a port, then walks the bundle record by record. It stops the build when a
record's header is not microcode or a record runs past the end of the file:

<!-- kfs:include ports/core/boot/intel-ucode/build.sh -->

The image build turns both vendors' files into the uncompressed archive the early loader scans
(`script/phases/70_image/090_initramfs.sh`):

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=1720-1784 pin=b6eaf412d8f2 -->

### Device firmware

[`linux-firmware`]{.idx} is installed with upstream's own script, so the alias links drivers ask for
exist. The firmware for hardware an x86 kernel cannot drive is then removed.

Every port of the split runs the same `build.sh`, and each port keeps its own share:

- The script gives each file and link to one port by its path. A link goes by the file it resolves
  to.
- The first matching pattern wins, and anything no pattern matches goes to firmware-misc.
- `fw_live` picks the part of NVIDIA's firmware that [firmware-nvidia-live](#port-firmware-nvidia-live)
  installs a second time, under `updates/`.
- Upstream's script compresses at `zstd`'s fastest level, and each port then compresses its own
  share again at level 19.

[firmware-map](#port-firmware-map) runs the same script too. Instead of keeping a share of the
files, it records the whole split:

<!-- kfs:include ports/core/boot/firmware-map/build.sh lines=12-65 pin=eefcf4714494 -->

The next recipe installs the SOF firmware and topologies, without which an Intel DSP loads and
makes no sound:

<!-- kfs:include ports/core/boot/sof-firmware/build.sh lines=12-16 pin=4ab5a2719e2a -->

### The regulatory database and the country

The database is rebuilt from upstream's `db.txt` and checked against upstream's signature. The
check matters because the kernel loads `regulatory.db` only when a valid `regulatory.db.p7s` sits
beside it:

<!-- kfs:include ports/core/boot/wireless-regdb/build.sh lines=12-30 pin=8370dda29bc2 -->

The country is a module option, a setting handed to a kernel module when it loads. It lives in
[`/etc/modprobe.d/kdos-regdom.conf`]{.idx}. No file in `fs/` ships it. Two programs write it, both
from the [time zone]{.idx}:

- The installer writes it from the time zone you choose.
- [kdos-settingsd](#port-kdos-settingsd), which serves `org.freedesktop.timedate1`, writes it
  whenever the time zone is set, from System Settings' Date & Time page or `timedatectl`-style
  clients.

The value is a two-letter code taken from `zone.tab`, from `src/daemons/kdos-settingsd/store.c`:

<!-- kfs:include src/daemons/kdos-settingsd/store.c lines=1003-1015 pin=6f7d102e34f9 -->

A zone with no country, such as `UTC`, removes the file and returns the running radio to the world
domain, `00`. On a machine installed with the zone `Europe/Berlin`, the file reads:

```text
# Written by the KDOS installer from the timezone (Europe/Berlin):
# the country the Wi-Fi radio's channels and transmit
# power are set for.
options cfg80211 ieee80211_regdom=DE
```

After boot, `iw reg get` begins `global` / `country DE: DFS-ETSI`. On a machine with a wireless
device, `kdos doctor` reports `[ ok ] regulatory.db signed and loaded (regdom DE)`.

### fwupd

The recipe writes `fwupd`'s configuration, which tells it where the ESP is mounted:

<!-- kfs:include ports/core/boot/fwupd/build.sh lines=49-54 pin=6d571d1f5469 -->

On the image this is `/etc/fwupd/fwupd.conf` (readable by root only), whose one setting is
`EspLocation=/boot/efi`.

Nothing refreshes the LVFS metadata on a schedule: fwupd lists firmware from the snapshot the
release carries. The configuration and the snapshot are both covered on
[Firmware updates](firmware-updates.md).

## Usage

### Checking the microcode

Use these steps to see whether the processor received microcode at boot, and which revision it
runs.

1. Run `kdos doctor`. Its Kernel section reports whether the initramfs carries microcode for
   this processor's vendor, as `[ ok ] AMD microcode in the initrd` or
   `[ ok ] Intel microcode in the initrd`, followed by `(revision …)` when the kernel exposes the
   running revision.
2. For the revision alone: `cat /sys/devices/system/cpu/cpu0/microcode/version`. A virtual
   machine has no such file, and the doctor line then carries no revision.
3. For what the kernel did with it at boot: `dmesg | grep -i microcode`. `dmesg` prints the
   kernel's log and `grep -i microcode` keeps the lines that mention microcode. On real hardware
   the early loader prints the revision it applied. A virtual machine prints no loader line at all,
   only the CPU-bug lines that mention microcode, such as
   `Transient Scheduler Attacks: Vulnerable: No microcode`.

`kdos doctor` searches `/boot/initramfs.cpio.gz`, the image's copy in the root. The copy an
installed machine boots is the one in its slot's directory on the ESP. To list the microcode
archive of that copy, see [Looking inside](initramfs-and-rescue.md#looking-inside).

### Getting newer microcode

The microcode the machine loads is the copy in the initramfs, and only the image build writes the
base initramfs. That has two consequences:

- Installing a newer `intel-ucode` or `firmware-amd` package updates `/usr/lib/firmware` and
  changes nothing the early loader reads.
- A kernel update appends modules to the same base.

Newer microcode reaches the processor only through an image built from a tree that carries it: the
live medium of that image loads it, and so does a machine installed from it.

### A device that needs firmware

Use these steps when a device does not work and you suspect a missing firmware file.

1. Ask for the plan: `sudo kdos firmware sync --dry-run`. It prints one line per vendor port the
   devices' drivers or the kernel's failed loads need, such as
   `firmware-broadcom the kernel could not load bnx2x/bnx2x-e2-7.13.21.0.fw`. Then
   `sudo kdos firmware sync` installs them, prebuilt. Without `sudo` the kernel log is not
   readable and only the drivers decide. The notice the desktop session raises about missing
   firmware names the same plan.
2. Look for the driver's request: `dmesg | grep -i firmware`. A missing file is named there.
3. Check that the file is installed: `ls /usr/lib/firmware/<path>*`. Most files carry a `.zst`
   suffix; the kernel reads compressed firmware itself. When the file is not installed,
   `grep ' <path>$' /usr/share/kdos/firmware-map` names the port that ships it.
4. Find the package that owns it: `kdos why /usr/lib/firmware/<path>.zst`. It prints the package
   and version, and the recipe path, for example `package  wireless-regdb 2026.09.03-1` and
   `recipe   /ports/core/boot/wireless-regdb/kpkgbuild` for `regulatory.db`.
5. Run `kdos doctor` for the checks it makes of SOF audio firmware and of NVIDIA GSP firmware.

### Setting the Wi-Fi country

The country decides which channels and transmit power the Wi-Fi radio may use. On KDOS it follows
the time zone.

1. Set the time zone, which sets the country with it: System Settings → **Date & Time**, or from
   a terminal

   ```bash
   dbus-send --system --print-reply --dest=org.freedesktop.timedate1 \
       /org/freedesktop/timedate1 org.freedesktop.timedate1.SetTimezone \
       string:Europe/Berlin boolean:true
   ```

   This command asks kdos-settingsd, over the system bus, to set the time zone to
   `Europe/Berlin`. kdos-settingsd asks polkit, the service that decides whether a user may carry
   out a privileged action, and polkit lets the person at the machine do it. kdos-settingsd then
   writes `/etc/modprobe.d/kdos-regdom.conf`, headed
   `# Written by kdos-settingsd from the timezone (Europe/Berlin)`, and runs `iw reg set` for this
   boot, so `iw reg get` reads `country DE: DFS-ETSI` straight away.
2. To set a country for this boot only: `sudo iw reg set FR`.
3. Check: `iw reg get` shows the country in force now. `kdos doctor` reads the country the
   kernel's `cfg80211` module was loaded with, which comes from the file, so it reports
   `[ ok ] regulatory.db signed and loaded (regdom DE)` from the next boot. Until then, and after an
   `iw reg set` alone, it warns that the domain is `00` on a machine with a wireless device and
   reports `[skip]` on one with none.

On the live medium no time zone has been chosen, so the file is absent and the radio is on the
world domain until you set one: `iw reg get` begins `global` / `country 00: DFS-UNSET`.

### Updating device firmware

`fwupdmgr` is the command that talks to the `fwupd` daemon.

1. See what the LVFS offers for this machine: `sudo fwupdmgr get-updates`.
2. Apply it: `sudo fwupdmgr update`.
3. Firmware for the system itself, shipped as a UEFI capsule, is staged on the ESP, which the
   recipe's configuration names as [`/boot/efi`]{.idx}, and is applied at the next boot.

The live medium mounts nothing at `/boot/efi`, so a capsule cannot be staged from it. No capsule
update has been staged and booted
([Known gaps](../../kdos/06-reference/known-gaps.md#a-uefi-firmware-capsule-update-has-not-been-applied)).

## Tips

- An initramfs without microcode has no symptom: the processor keeps the revision the firmware
  loaded. `kdos doctor` is the check.
- The image build treats the two ways microcode can be missing differently. It stops when a
  vendor's microcode is installed and yields nothing. It prints `Microcode: no …` and carries on
  when a vendor's source is absent altogether. When a doctor warning appears, read those lines in
  the initramfs step's log on the build machine, `build/logs/70_image/<N>_initramfs.sh.log`. A
  build that carried both prints `Microcode: Intel bundle carried` and
  `Microcode: AMD containers carried`.
- On a machine without the hardware, as in a virtual machine, `kdos doctor` still checks that the
  files are installed. It reports `[ ok ] SOF firmware installed (no SOF audio device here)` and
  the same for NVIDIA GSP firmware. It reports `[skip]` for the regulatory database when there is
  no wireless device and the kernel's `cfg80211` module has not been loaded with a country.
- `regulatory.db.p7s` must sit beside `regulatory.db`. Without the signature the kernel ignores
  the database.

## Troubleshooting

**`kdos doctor`: the initrd carries no Intel (or AMD) microcode.** The image was built without that
vendor's files. Check the image phase's log for the `Microcode:` lines from `090_initramfs.sh`. On
the machine there is nothing to repair; the next image carries it once the port is installed in
the build.

**No sound on an Intel laptop.** `kdos doctor` names the case. It is one of two: an SOF device
bound with `/usr/lib/firmware/intel/sof` absent, or the firmware present without `sof-tplg`. Check
that the package is installed (`ls /var/lib/kpkg/db/sof-firmware`), then run `dmesg | grep -i sof`
for the file the driver asked for.

**Wi-Fi finds no 5 GHz networks, or only some channels.** The regulatory domain is `00`. Run `iw
reg get`; set the country as in [Setting the Wi-Fi country](#setting-the-wi-fi-country). If
`kdos doctor` says the signature is missing, the `wireless-regdb` package is damaged; reinstall it.

**`fwupdmgr` finds no UEFI device.** `fwupdmgr get-devices` then begins
`WARNING: UEFI ESP partition not detected or configured`, and `get-updates` ends in
`No updatable devices`. On the live medium that is expected. On an installed machine, check two
mounts:

- that `/boot/efi` is mounted (`findmnt /boot/efi`);
- that [`rcS`](../../kdos/06-reference/glossary.md#rcs), the script that brings the system up at
  boot, mounted `efivarfs` (`findmnt /sys/firmware/efi/efivars`). `efivarfs` is the
  filesystem through which the kernel shows the firmware's variables, and without it no firmware
  variable is visible.

**A GPU, Wi-Fi or Bluetooth adapter comes up without its firmware.** Run
`sudo kdos firmware sync`, then read the file name from `dmesg` and check it as in
[A device that needs firmware](#a-device-that-needs-firmware). The command needs a network, so where the adapter is the machine's only one, use Ethernet or
[a phone's USB tethering](../../kdos/02-user-guide/administration.md#networking).

A file can be absent although its vendor port is installed, and `kdos firmware sync --dry-run` can
report it as one no port ships. Such a file is either one of the families the recipe
[leaves out](../../kdos/06-reference/known-gaps.md#linux-firmware-leaves-out-what-an-x86-kernel-cannot-load),
or newer than the upstream release the recipe pins.

## Known gaps

- [`linux-firmware` leaves out what an x86 kernel cannot load](../../kdos/06-reference/known-gaps.md#linux-firmware-leaves-out-what-an-x86-kernel-cannot-load)
- [The installation medium leaves RTX 50 and the less common firmware out](../../kdos/06-reference/known-gaps.md#the-installation-medium-leaves-rtx-50-and-the-less-common-firmware-out)
- [A UEFI firmware (capsule) update has not been applied](../../kdos/06-reference/known-gaps.md#a-uefi-firmware-capsule-update-has-not-been-applied)
- [`kdos doctor` cannot check hardware a machine does not have](../../kdos/06-reference/known-gaps.md#kdos-doctor-cannot-check-hardware-a-machine-does-not-have)
- [Broad hardware support is not a goal](../../kdos/06-reference/known-gaps.md#broad-hardware-support-is-not-a-goal)
- [Secure Boot is not supported](../../kdos/06-reference/known-gaps.md#secure-boot-is-not-supported),
  which also leaves `fwupdx64.efi` unsigned

## See also

- [Microcode](../../kdos/03-architecture/boot-and-init.md#microcode): the early loader and what
  it requires of the archive
- [Firmware](../../kdos/02-user-guide/administration.md#firmware),
  [Microcode](../../kdos/02-user-guide/administration.md#microcode) and
  [Thunderbolt, phones, smart cards and firmware updates](../../kdos/02-user-guide/administration.md#thunderbolt-phones-smart-cards-and-firmware-updates)
- [kdos doctor](../../kdos/04-programs/kdos-command.md#kdos-doctor) and
  [kdos firmware](../../kdos/04-programs/kdos-command.md#kdos-firmware)
- [The initramfs and the rescue shell](initramfs-and-rescue.md): looking inside an initramfs with
  the microcode archive in front
- [Boot menu and kernel parameters](boot-menu-and-kernel-parameters.md): adding a kernel parameter
  for one boot or for every boot
- [Updating](updating.md): checking, fetching and applying an update, which installs newer
  firmware packages under `/usr/lib/firmware`

<!-- book-nav -->
---

*Part XVI. System administration, chapter 401.* Previous: [400. The initramfs and the rescue shell](initramfs-and-rescue.md) · [Contents](../README.md) · Next: [402. A/B slots and rollback](ab-slots-and-rollback.md)
