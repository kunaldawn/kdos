# udev and device groups

Linux shows most hardware to programs as a file under `/dev`, called a device node. This page is
for when you want to use one of those devices, such as a serial adapter, a scanner or a radio
stick, from your own account without becoming root, the administrator account.

That works only when two things agree:

- a [udev]{.idx} rule gives the device node to a group, and
- your account is a member of that group.

Neither works alone. udev is the device manager: the program that responds as hardware appears and
applies rules that set each node's owner, group and permissions. A group is a named set of
accounts that share access to something.

The page covers:

- the device manager and how it starts;
- the groups the shipped account is in;
- KDOS's own rules;
- kernel modules (parts of the kernel, most of them drivers, that it loads while it runs) that are
  loaded by name, and the blacklists that keep a module from loading on its own;
- the procedures for checking a device, granting one to a group and writing a rule of your own.

## Installation

You do not install anything: all of it is in every image. This table shows which port or file
provides each part.

| Part | Port or file |
|:--|:--|
| The device manager, [`udevd`]{.idx} and `udevadm` | [eudev](#port-eudev) |
| Module loading, for udev and for `02_modules` | [kmod](#port-kmod) |
| Starting `udevd` and replaying the devices present at boot | `fs/etc/init.d/01_udev.sh` |
| Loading the modules no device asks for | `fs/etc/init.d/02_modules.sh` |
| KDOS's rules, modules and blacklist | `fs/etc/udev/rules.d`, `fs/etc/modules-load.d`, `fs/etc/modprobe.d` |
| The groups and the `kdos` account's memberships | `fs/etc/group` |

The files under `fs/` come from the base filesystem (see
[The fs/ overlay](../01-preparing/fs-overlay.md)).

Rules come from two places. KDOS's own are in `/etc/udev/rules.d`. The rules that packages bring
are installed in [`/lib/udev/rules.d`]{.idx}, which is the same directory as
`/usr/lib/udev/rules.d`.

udev also keeps a hardware database, a table of extra properties for particular devices. It is
compiled once over the finished tree, into `/etc/udev/hwdb.bin`, by the image step
[`060_udev_hwdb.sh`](../15-image/060-udev-hwdb.md). After that,
[kpkg](../../kdos/06-reference/glossary.md#kpkg), the package manager, recompiles it whenever a
package that installs a `.hwdb` file is added or removed (see
[Shared indexes](../../kdos/05-developer/writing-ports.md#shared-indexes)).

## Configuration

### 01_udev

The first service script of the boot starts `udevd`, the udev daemon (a program that runs in the
background). The script does three things in order:

1. It creates the nodes of the modules that load only when their node is opened: `/dev/uhid`,
   `/dev/uinput`, `/dev/snd/seq` and the rest.
2. It starts `udevd`.
3. It replays every device already present with the action `add`. That replay is what loads their
   drivers.

The script:

<!-- kfs:include fs/etc/init.d/01_udev.sh -->

The service is named `udev`. It leaves no supervised process: `udevd` runs on its own once the
script has started it (`/usr/sbin/udevd --daemon`). To see whether it is running, use
`service status udev`, which reports `[ OK ] udev is running`. What the script printed at boot is
in `/run/kdos-init.udev.log`: `[KDOS] Starting udev...`, then `[KDOS] udev ready`.

### The groups

The file [`/etc/group`]{.idx} lists every group and its members. In the shipped file, the `kdos`
account is in:

- `wheel`, which administers the machine;
- `users`;
- the hardware groups `tty`, `dialout`, `audio`, `video`, `cdrom`, `render`, `input`, `kvm` and
  `lpadmin`.

The shipped file:

<!-- kfs:include fs/etc/group -->

On the image `id kdos` lists one group more, `brlapi`. The brltty package creates it and adds the
account to it when the package is installed, so that a screen reader can reach the braille display
server.

`clock` (gid 19) has no member. eudev's `50-udev-default.rules` gives it two kinds of device:

- the real-time clocks, `/dev/rtc*`, with mode 0660;
- the PTP clocks, `/dev/ptp*`, with mode 0664.

A mode is the node's permissions written as a number. 0660 lets the owner and the group read and
write and gives other accounts nothing; 0664 also lets other accounts read. So setting either
clock stays root's, and a PTP clock is readable by every account.

A rule may name a group that `/etc/group` lacks. That does not fail the rule: `udevd` logs the
group as unknown and leaves the node to root.

What each hardware group makes usable, and what removing it stops, is in
[Users and groups](../../kdos/02-user-guide/administration.md#users-and-groups).

### /etc/udev/rules.d

This directory holds KDOS's rules, and it is where a rule of your own goes. KDOS's rules are the
`70-kdos-*.rules` files, one per family of device.

Each family's rule grants a device node to a group with mode 0660. Some rules also tag the node
`uaccess`. [elogind](../../kdos/06-reference/glossary.md#elogind) turns that tag into an
access-control entry for the user of the active session on the seat, and moves the entry at every
session switch. A device that the person at the machine uses therefore needs no group.

Three files grant nothing:

- `70-kdos-live-medium.rules` hides the medium the live session runs from, so udisks2 and the
  desktop never list it or offer to unmount or format it.
- `70-kdos-floppy.rules` hides the legacy floppy controller's drives from udisks2, which would
  otherwise offer an empty drive for mounting.
- `99-qemu-tablet.rules` marks QEMU's emulated USB tablet as a pointer.

The GPS receivers' rule, `70-kdos-gpsd.rules`, comes with the gpsd package and is in
`/lib/udev/rules.d`. So is `79-kdos-net-name.rules`, from the eudev package: it leaves a network
interface the kernel's name when it has no onboard, slot or path name, so the virtio card of a
virtual machine stays `eth0`; see
[Network interface names](../../kdos/02-user-guide/administration.md#network-interface-names).

The serial rule is the shape of most of them:

<!-- kfs:include fs/etc/udev/rules.d/70-kdos-serial.rules -->

The complete list, with the group each file grants and the devices it covers, is in
[The device groups and the udev rules](../../kdos/02-user-guide/administration.md#the-device-groups-and-the-udev-rules).

A file here with the same name as one in `/lib/udev/rules.d` replaces the packaged file.

### /etc/modules-load.d and 02_modules

udev loads a driver when a device announces an identifier that the driver's module declares. A
driver that declares nothing udev can match is loaded by name instead. The service script
`02_modules` reads every `.conf` file in [`/etc/modules-load.d`]{.idx}, one module per line, and
only that directory:

<!-- kfs:include fs/etc/init.d/02_modules.sh -->

One of the shipped files, for the I2C character devices that `ddcutil` needs:

<!-- kfs:include fs/etc/modules-load.d/kdos-i2c.conf -->

### /etc/modprobe.d

Files in this directory configure module loading. A `blacklist` line in one of them stops a module
from being loaded automatically for a device. KDOS's one blacklist keeps the kernel's TV-tuner
driver off an RTL2832U radio stick:

<!-- kfs:include fs/etc/modprobe.d/kdos-sdr.conf -->

Packages add files of their own beside it, none of them a blacklist. On the image they are:

- `stlink_v1.conf`, a `usb-storage` quirk for ST-Link programmers;
- `nvdimm-security.conf`, which loads NVDIMM keys before `libnvdimm`.

The other blacklist is the hwdata package's `/usr/lib/modprobe.d/dist-blacklist.conf`. It keeps
the old framebuffer drivers, the PC speaker, an Intel watchdog and a few others from loading on
their own.

## Usage

The examples use `/dev/ttyUSB0`, a USB serial adapter. The commands that change the system are run
with `sudo`, because they need root.

### Checking why a device cannot be opened

1. Look at the node's owner, group and mode:

   ```bash
   ls -l /dev/ttyUSB0
   ```

2. Check your own groups:

   ```bash
   id
   ```

3. Show what udev knows about the device. The second command lists every attribute a rule can
   match on the device and on each parent device:

   ```bash
   udevadm info /dev/ttyUSB0
   udevadm info -a /dev/ttyUSB0
   ```

4. Run `kdos doctor`. It checks the serial, video-capture and USBTMC nodes that are present
   (`/dev/ttyUSB0` to `/dev/ttyUSB7`, and the same eight numbers of `/dev/ttyACM`, `/dev/video` and
   `/dev/usbtmc`), lists the ones you cannot open and names the group that owns each:

   ```bash
   kdos doctor
   ```

### Adding an account to a group

1. Add the group to the account's list. This example adds the account `alice` to `dialout`:

   ```bash
   sudo usermod -aG dialout alice
   ```

2. Log out and in again. Group membership is read at login, so a running session keeps the groups
   it started with.

### Watching devices arrive

This command prints every event udev finishes processing, with its properties, as a device is
plugged in or removed:

```bash
udevadm monitor --udev --property
```

`Ctrl+C` stops it.

### Writing a rule

1. Find the device's identifiers with `udevadm info -a`, for example its USB `idVendor` and
   `idProduct`.
2. Write a file in `/etc/udev/rules.d`, with a number after the files it should follow, for
   example [`/etc/udev/rules.d/71-local.rules`]{.idx}:

   ```text
   SUBSYSTEM=="usb", ATTR{idVendor}=="1234", ATTR{idProduct}=="5678", GROUP="dialout", MODE="0660"
   ```

3. Load the rules and replay the devices of that subsystem:

   ```bash
   sudo udevadm control --reload
   sudo udevadm trigger --action=add --subsystem-match=usb
   ```

   Unplugging the device and plugging it in again does the same for that device.

4. Check the node with `ls -l`, as above.

### Loading a module at boot

1. Write the module's name in a file of `/etc/modules-load.d`, for example
   `/etc/modules-load.d/local.conf`.
2. Load it for this boot, or wait for the next:

   ```bash
   sudo modprobe <module>
   ```

   At boot, `02_modules` logs `loaded:` or `skip:` for each, in `/run/kdos-init.modules.log`.

### Keeping a driver off a device

Write `blacklist <module>` in a file of `/etc/modprobe.d`, then unload the module
(`sudo modprobe -r <module>`) or reboot.

### Adding to the hardware database

Put a `.hwdb` file in [`/etc/udev/hwdb.d`]{.idx}. The packages install their own files in the same
directory, so give yours a name no package uses, such as `70-local.hwdb`. Then compile the
database and replay the devices:

```bash
sudo udevadm hwdb --update
sudo udevadm trigger --action=add
```

## Tips

- Use only the groups that exist in `/etc/group`. udev turns a group it does not know into root.
  It logs `specified group '…' unknown` in `/var/log/messages` when it reads the rules, and the
  node still appears with the rule's mode, owned by `root:root`. A rule copied from elsewhere that
  names `plugdev` therefore gives the device to root. The upstream rules that grant through
  `plugdev` are not installed for that reason.
- A device with no node in `/dev`, such as a [backlight]{.idx}, cannot take `GROUP=` or `MODE=`.
  eudev skips the whole line for it, `RUN+=` included, and reports nothing. The screen's
  brightness is set through elogind's `SetBrightness` for the active session instead, which
  PowerDevil calls.
- `getfacl /dev/<node>` shows the access-control entry `uaccess` gave the active session's user.
- Match `ACTION=="add"` in a rule that should also run for devices present at boot: `01_udev`
  replays them with the action `add`, never `change`. `kdos explain coldplug` prints the reason.
- `kdos why /etc/udev/rules.d/70-kdos-serial.rules` says what provides a file. A rule from the
  base filesystem is reported as owned by no package.
- `sudo udevadm control --log-priority=debug` raises the running `udevd`'s log level, so it logs
  each rule it applies. The level lasts until `udevd` is restarted, or until you set another with
  `--log-priority=`.
- `udevd` watches every disk. When a program closes a disk it opened for writing, `udevd`
  compares the partition table on the disk with the kernel's, by number, start and size.
  - Only a table that differs is re-read, which removes and re-adds every partition node.
  - An unchanged one gets a `change` event for the disk and each of its partitions, which re-runs
    the rules and leaves the nodes in place.

  A tool that writes the whole disk and then formats one of its partitions therefore finds the
  node there. After a raw write that changes the table, such as an image written with `dd`, the
  new partitions appear without a replug or `blockdev --rereadpt`.
- On the live medium, a rule, a group membership or a module file you add is in memory and is lost
  at power-off unless a persistence store exists
  ([`kdos persist`](../../kdos/04-programs/kdos-command.md#kdos-persist)). On an installed system it
  is on the root filesystem.

## Troubleshooting

**`Permission denied` opening a device, and `ls -l` shows the right group.** Your session started
before you were added to the group. `id` lists the groups the current session has; log out and in
again.

**The node belongs to `root:root` despite a rule.** The group the rule names does not exist, or the
rule did not match. `udevadm info -a` shows the attributes the device really has. Compare them with
the rule's keys, reload, and trigger again.

**A device present at boot has no driver loaded.** Read what the coldplug, the replay of devices at
boot, printed:

```bash
cat /run/kdos-init.udev.log
sudo grep udevd /var/log/messages
```

Then check the module by hand with `sudo modprobe <module>` and `dmesg`. The system log holds
`udevd`'s own complaints, such as `failed to execute '…'` for a rule's program, which means the
rule names a program that is not installed.

The [initramfs](../../kdos/06-reference/glossary.md#initramfs) has a `udevd` of its own, which runs
in the first second of the boot before the second `starting eudev` line. It logs no such
complaint: the image build leaves out every rule whose program the initramfs does not carry (see
[The udev check](../15-image/090-initramfs.md#the-udev-check)).

**A serial programmer, a board or an instrument looks like a broken cable.** The cause is the
missing group and the cable is fine. Run `kdos doctor`; it names the group that owns each node you
cannot open.

**An RTL2832U stick is listed by `lsusb` and no SDR program can open it.** The TV-tuner driver has
claimed it. Check `lsmod | grep dvb_usb_rtl28xxu`. The shipped blacklist keeps the driver off, so a
line there means the module was loaded by hand or the blacklist was removed.

**`/dev/i2c-*` does not exist.** `i2c-dev` is loaded only by `02_modules`, from
`/etc/modules-load.d/kdos-i2c.conf`. Check `/run/kdos-init.modules.log`, or load it with
`sudo modprobe i2c-dev`.

**A keyboard or mouse added through Bluetooth or `uinput` gives no input.** The node is made by
`01_udev` before `udevd` starts. Check `ls -l /dev/uhid /dev/uinput`. Both exist, owned by root with
mode 0600, since the programs that open them (`bluetoothd`, an input remapper) run as root; see
[Bluetooth](bluetooth.md#troubleshooting).

## Known gaps

- [LVM volume groups are activated only at boot](../../kdos/06-reference/known-gaps.md#lvm-volume-groups-are-activated-only-at-boot):
  lvm2's hotplug rule is not installed
- [`lsblk` shows a filesystem's type, label and UUID to root only](../../kdos/06-reference/known-gaps.md#lsblk-shows-a-filesystems-type-label-and-uuid-to-root-only)
- [A SPICE viewer redirects only the USB devices you can already open](../../kdos/06-reference/known-gaps.md#a-spice-viewer-redirects-only-the-usb-devices-you-can-already-open)
- [Smart cards, drawing tablets and software radios have not met hardware](../../kdos/06-reference/known-gaps.md#smart-cards-drawing-tablets-and-software-radios-have-not-met-hardware):
  their rules are written and not tried against the devices
- [A phone has not been reached over MTP](../../kdos/06-reference/known-gaps.md#a-phone-has-not-been-reached-over-mtp)
- [`kdos doctor` cannot check hardware a machine does not have](../../kdos/06-reference/known-gaps.md#kdos-doctor-cannot-check-hardware-a-machine-does-not-have)

## See also

- [The device groups and the udev rules](../../kdos/02-user-guide/administration.md#the-device-groups-and-the-udev-rules): every rule file, the narrow ones, and the modules loaded by name
- [Users and groups](../../kdos/02-user-guide/administration.md#users-and-groups): what each group grants, and adding an account
- [rcS and the service scripts](../../kdos/03-architecture/boot-and-init.md#rcs-and-the-service-scripts): where `01_udev` and `02_modules` run
- [Databases stamped into the image](../../kdos/05-developer/build-system.md#databases-stamped-into-the-image): the hardware database
- [The udev hardware database](../15-image/060-udev-hwdb.md): the image step that compiles it
- [Users and groups](users-and-groups.md), [Modules and sysctl](modules-and-sysctl.md),
  [Live persistence](live-persistence.md), [Printing and scanning](printing-and-scanning.md),
  [Bluetooth](bluetooth.md), [Audio](audio.md), [Services](services.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 423.* Previous: [422. Avahi and mDNS](avahi-and-mdns.md) · [Contents](../README.md) · Next: [424. Bluetooth](bluetooth.md)
