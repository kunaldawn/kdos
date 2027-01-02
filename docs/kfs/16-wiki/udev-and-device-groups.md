# udev and device groups

Your account can open a serial adapter, a scanner or a radio stick when two things hold: a
[udev]{.idx} rule gives the device to a group, and you are in that group. KDOS ships the rules for
most such hardware, so joining the group is usually all there is to do.

## Installation

Everything is on the image. [eudev](#port-eudev) provides [`udevd`]{.idx} and `udevadm`, and the
service `udev` starts them first in every boot, then replays the devices already present so that their
drivers load.

KDOS's rules are in `/etc/udev/rules.d`. The ones packages bring are in
[`/lib/udev/rules.d`]{.idx}.

## Configuration

### The groups

The first account is in all of these. The list is in [`/etc/group`]{.idx}:

| Group | For |
|---|---|
| `dialout` | Serial adapters, debug probes, radios, instruments, security keys, cameras, scanners and phones |
| `audio`, `video`, `render` | Sound, webcams and a monitor's brightness, GPU computing |
| `input` | Game controllers' raw access |
| `lpadmin` | Printers, label printers included |
| `cdrom`, `kvm`, `tty` | Optical drives, virtual machines' display buffers, other people's terminals |

[Users and groups](../../kdos/02-user-guide/administration.md#users-and-groups) has more on them.

### /etc/udev/rules.d

KDOS has one file, `70-kdos-*.rules`, for each family of device, and yours go here too. A file here
replaces one of the same name in `/lib/udev/rules.d`.

Most rules look like these, from `70-kdos-serial.rules`:

<!-- kfs:include fs/etc/udev/rules.d/70-kdos-serial.rules -->

A rule can also add `TAG+="uaccess"`, as the one for a monitor's brightness does. That opens the
device to whoever is at the machine, with no group, and follows a switch of user.

Three files hide or correct a device instead. `70-kdos-live-medium.rules` keeps the medium you started
from out of the desktop, so nobody formats it. `70-kdos-floppy.rules` hides the floppy controller, and
`99-qemu-tablet.rules` marks QEMU's tablet as a pointer.

### Modules

Some drivers never load by themselves, and some must be kept away from a device. Both are set in
`/etc/modules-load.d` and `/etc/modprobe.d`; see [Modules and sysctl](modules-and-sysctl.md).

## Usage

### Checking why a device cannot be opened

```bash
kdos doctor                  # names the devices you cannot open, and their groups
ls -l /dev/ttyUSB0           # the device's group and mode
id                           # your groups in this session
udevadm info /dev/ttyUSB0    # what udev knows about it
```

`kdos doctor` looks at serial ports, video capture and USB instruments, the first eight of each.

### Adding an account to a group

```bash
sudo usermod -aG dialout alice
```

Log out and in again. A running session keeps the groups it started with.

### Watching devices arrive

Run this and plug the device in. `Ctrl+C` stops it:

```bash
udevadm monitor --udev --property
```

### Writing a rule

1. Find what the device says about itself, such as its `idVendor` and `idProduct`:

   ```bash
   udevadm info -a /dev/ttyUSB0
   ```

2. As root, write a file such as [`/etc/udev/rules.d/71-local.rules`]{.idx}:

   ```text
   SUBSYSTEM=="usb", ATTR{idVendor}=="1234", ATTR{idProduct}=="5678", GROUP="dialout", MODE="0660"
   ```

3. Load the rules. Then plug the device in again, or replay it:

   ```bash
   sudo udevadm control --reload
   sudo udevadm trigger --action=add --subsystem-match=usb
   ```

4. Check the device with `ls -l`.

**Name only a group that exists.** udev gives a device with an unknown group to root, and says so only
in `/var/log/messages`. KDOS has no `plugdev`, which many rules from elsewhere use; write `dialout`
instead.

### Adding to the hardware database

Put a `.hwdb` file in [`/etc/udev/hwdb.d`]{.idx}, under a name no package uses, such as
`70-local.hwdb`. Then:

```bash
sudo udevadm hwdb --update
sudo udevadm trigger --action=add
```

## Tips

- If a rule matches on `ACTION`, match `add`. That is what the boot replays, never `change`.
- `getfacl /dev/<node>` shows whom `uaccess` has let in.
- `sudo udevadm control --log-priority=debug` logs every rule that is applied, until `udevd` restarts
  or you set another level.
- After you write a disk image with `dd`, its new partitions appear by themselves.
- A device with no file in `/dev`, such as a [backlight]{.idx}, takes no `GROUP` or `MODE`. udev skips
  the whole line for it, and says nothing.
- On the live medium a rule or a group you add is lost at power-off without
  [persistence](live-persistence.md).

## Troubleshooting

**`Permission denied`, and the device has the right group.** You joined the group after this session
started. Log out and in.

**The device belongs to `root:root` despite a rule.** The group does not exist, or the rule did not
match. Compare it with `udevadm info -a`, reload, and trigger again.

**A device present at boot has no driver.** Read what udev said, then try the module by hand:

```bash
cat /run/kdos-init.udev.log
sudo grep udevd /var/log/messages
sudo modprobe -v <module>
```

**`lsusb` lists an RTL2832U stick and no radio program can open it.** The TV driver has it. Run
`sudo modprobe -r dvb_usb_rtl28xxu`. `/etc/modprobe.d/kdos-sdr.conf` normally keeps it away.

**`/dev/i2c-*` does not exist.** Run `sudo modprobe i2c-dev`, and read `/run/kdos-init.modules.log`
for why it did not load at boot.

**A Bluetooth keyboard or mouse gives no input.** `ls -l /dev/uhid /dev/uinput` must show both. See
[Bluetooth](bluetooth.md#troubleshooting).

## Known gaps

- [LVM volume groups are activated only at boot](../../kdos/06-reference/known-gaps.md#lvm-volume-groups-are-activated-only-at-boot)
- [A SPICE viewer redirects only the USB devices you can already open](../../kdos/06-reference/known-gaps.md#a-spice-viewer-redirects-only-the-usb-devices-you-can-already-open)
- [Smart cards, drawing tablets and software radios have not met hardware](../../kdos/06-reference/known-gaps.md#smart-cards-drawing-tablets-and-software-radios-have-not-met-hardware)
- [A phone has not been reached over MTP](../../kdos/06-reference/known-gaps.md#a-phone-has-not-been-reached-over-mtp)
- [`kdos doctor` cannot check hardware a machine does not have](../../kdos/06-reference/known-gaps.md#kdos-doctor-cannot-check-hardware-a-machine-does-not-have)

## See also

- [The device groups and the udev rules](../../kdos/02-user-guide/administration.md#the-device-groups-and-the-udev-rules): radios, GPS, tablets and 3D mice
- [Network interface names](../../kdos/02-user-guide/administration.md#network-interface-names): how udev names a network card
- [The udev hardware database](../15-image/060-udev-hwdb.md): how the image's own is made
- [Users and groups](users-and-groups.md), [Printing and scanning](printing-and-scanning.md), [Audio](audio.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 427.* Previous: [426. Avahi and mDNS](avahi-and-mdns.md) · [Contents](../README.md) · Next: [428. Bluetooth](bluetooth.md)
