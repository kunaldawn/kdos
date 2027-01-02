# Firmware updates

[fwupd]{.idx} updates the [firmware]{.idx} inside a machine's devices: an SSD, a dock, a USB device, and
the BIOS or [UEFI]{.idx} where its maker publishes one. The files that the kernel's drivers load are
another subject, in [Microcode and firmware](microcode-and-firmware.md).

## Installation

Everything is on the image, live and installed.

| Port | Provides |
|:--|:--|
| [fwupd](#port-fwupd) | The daemon, `fwupdmgr`, and `fwupdtool`, which works without the daemon |
| [fwupd-snapshot](#port-fwupd-snapshot) | The list of published firmware, as it stood when KDOS was released |
| [fwupd-efi](#port-fwupd-efi) | `fwupdx64.efi`, which hands a system firmware update to the machine at the next boot |
| [discover](#port-discover) | The same updates on Discover's Updates page |

fwupd has no service script. The system bus starts it when a program first asks for it.

## Configuration

### /etc/fwupd/fwupd.conf

[`/etc/fwupd/fwupd.conf`]{.idx} has one setting, where the
[ESP](../../kdos/06-reference/glossary.md#esp) is mounted:

<!-- kfs:include ports/core/boot/fwupd/build.sh lines=49-54 pin=6d571d1f5469 -->

The installer mounts the ESP at [`/boot/efi`]{.idx}. fwupd uses that path when udisks does not name an
ESP, and only if a FAT filesystem is mounted there.

### The remotes

A *remote* is a source of the list of firmware. Firmware comes from the LVFS, the service where hardware
makers publish it.

| Remote | State |
|:--|:--|
| `kdos-snapshot` | On. It reads the list that KDOS carries, so listing needs no network |
| `lvfs`, in [`/etc/fwupd/remotes.d/lvfs.conf`]{.idx term="/etc/fwupd/remotes.d"} | Off. Once on, Discover downloads its list at every start |
| `vendor-directory` | On, for firmware placed in `/usr/share/fwupd/remotes.d/vendor/firmware` |
| `lvfs-testing`, `lvfs-embargo` | Off |

Nothing refreshes a list on a timer, and nothing is shared with other machines on the network.
Installing an update downloads that one file.

### UEFI variables

A system firmware update needs the UEFI variables. `rcS` mounts them on every UEFI boot, at
`/sys/firmware/efi/efivars`.

## Usage

### Who may do what

Anyone may list. For the rest, polkit decides:

| Action | Who |
|:--|:--|
| Install signed firmware | Anyone at the machine, with no password |
| Install unsigned system firmware, or go back to an older version | An administrator's password |
| Any of these over ssh | `sudo` |

### Updating

On the desktop, open Discover's **Updates** page. From a terminal:

1. List the devices fwupd knows, then the newer firmware for them:

   ```bash
   fwupdmgr get-devices
   fwupdmgr get-updates
   ```

   With nothing to do, the second says `No updatable devices` and exits 2.

2. Install. It asks before each device:

   ```bash
   fwupdmgr update
   ```

   Do not cut the power while a device is being written. fwupd holds off a shutdown or suspend until it
   is done. Some devices then ask to be unplugged, or need a restart.

3. System firmware is only prepared here, on the ESP under `EFI/kdos/`. Restart when `fwupdmgr` offers
   it. That one boot runs `fwupdx64.efi`, and the one after it is the ordinary one.

4. Read the result:

   ```bash
   fwupdmgr get-history
   ```

Step 3 has not been carried out on any machine; see [Known gaps](#known-gaps).

### Firmware published since the release

Turn the LVFS's own list on and fetch it:

```bash
sudo fwupdmgr enable-remote lvfs
sudo fwupdmgr refresh
```

`sudo fwupdmgr disable-remote lvfs` goes back to the list KDOS carries.

### The security report

`fwupdmgr security` shows which protections the firmware and the processor have turned on. In a virtual
machine it reports nothing and exits 1.

### What each kind of boot offers

- **The live medium** mounts no ESP, so it offers only devices updated over their own bus, such as USB
  devices and docks.
- **An installed system started through UEFI** offers system firmware too.
- **A machine started through BIOS** never offers system firmware.

## Tips

- `WARNING: UEFI ESP partition not detected or configured` is normal on the live medium, and stops
  nothing.
- `sudo fwupdtool esp-list` prints the ESP fwupd found. With none it exits 3.
- `get-updates` never lists a device whose maker does not publish to the LVFS, however old its firmware
  is.

## Troubleshooting

**`fwupdmgr` cannot connect to the daemon.** Run `kdos doctor` and look for `dbus-daemon-launch-helper`:
without its setuid bit the bus can start no system service. Then try `service status dbus`, and
`sudo fwupdtool get-devices`, which needs no daemon.

**`Failed to obtain auth`.** The password was not an administrator's, the prompt was cancelled, or the
command ran outside the session at the machine. Run it with `sudo`.

**No UEFI device on an installed machine.** Check in turn:

1. `findmnt /boot/efi`: the ESP must be mounted.
2. `findmnt /sys/firmware/efi/efivars`: it must be mounted on a machine that started through UEFI. If it
   is not, mount it:

   ```bash
   sudo mount -t efivarfs -o nosuid,nodev,noexec efivarfs /sys/firmware/efi/efivars
   ```

3. `ls /sys/firmware/efi/esrt/entries`: nothing there means that the firmware offers nothing to update.
4. `sudo fwupdtool esp-list`: if it finds no ESP, check that `/etc/fwupd/fwupd.conf` says
   `EspLocation=/boot/efi`.

**Nothing happened at the restart.** Turn Secure Boot off in the firmware setup: `fwupdx64.efi` is not
signed. Then read `sudo fwupdmgr get-history`.

**`get-updates` finds no metadata.** `fwupdmgr get-remotes` must show `kdos-snapshot` enabled. Its files
come from the package [fwupd-snapshot](#port-fwupd-snapshot).

## Known gaps

- [A UEFI firmware (capsule) update has not been applied](../../kdos/06-reference/known-gaps.md#a-uefi-firmware-capsule-update-has-not-been-applied)
- [Secure Boot is not supported](../../kdos/06-reference/known-gaps.md#secure-boot-is-not-supported)

## See also

- [Firmware updates in the user guide](../../kdos/02-user-guide/administration.md#thunderbolt-phones-smart-cards-and-firmware-updates)
- [Where the kernel is kept](../../kdos/03-architecture/boot-and-init.md#where-the-kernel-is-kept): what
  else is on the ESP
- [sudo, PAM and polkit](sudo-pam-polkit.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 435.* Previous: [434. Laptops](laptops.md) · [Contents](../README.md) · Next: [436. kpkg](kpkg.md)
