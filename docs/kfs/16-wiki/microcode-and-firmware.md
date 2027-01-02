# Microcode and firmware

Much hardware needs a binary file from its maker before it works. This page is about three kinds: CPU
[microcode]{.idx}, the processor's own corrections; the [firmware]{.idx} that drivers load into Wi-Fi,
sound and graphics hardware; and the table of Wi-Fi channels each country allows. Updating the firmware
stored inside a device is on [Firmware updates](firmware-updates.md).

## Installation

| Port | Provides | On the image |
|:--|:--|:--|
| [intel-ucode](#port-intel-ucode), [firmware-amd](#port-firmware-amd) | Microcode for Intel and AMD processors | Yes |
| [linux-firmware](#port-linux-firmware), as [firmware-intel](#port-firmware-intel), [firmware-amd](#port-firmware-amd), [firmware-mediatek](#port-firmware-mediatek), [firmware-realtek](#port-firmware-realtek), [firmware-qualcomm](#port-firmware-qualcomm) and [firmware-broadcom](#port-firmware-broadcom) | Drivers' firmware, by maker | Yes |
| [firmware-nvidia-live](#port-firmware-nvidia-live) | NVIDIA's, from the GTX 950 to the RTX 40 | Yes |
| [firmware-nvidia](#port-firmware-nvidia), [firmware-misc](#port-firmware-misc) | All of NVIDIA's, and the less common makers' | No |
| [firmware-map](#port-firmware-map) | Which port holds each file | Yes |
| [sof-firmware](#port-sof-firmware) | Firmware for the [audio]{.idx} DSP of Intel laptops | Yes |
| [wireless-regdb](#port-wireless-regdb) | The signed table of Wi-Fi channels | Yes |

Install what this machine's hardware still needs:

```bash
sudo kdos firmware sync
```

## Configuration

### Where the files are

Firmware is in [`/usr/lib/firmware`]{.idx term="/usr/lib/firmware"}, most of it compressed as `.zst`.
The kernel reads it when a driver asks, so nothing has to be started or set.

Microcode is different. The processor takes it from the front of the
[initramfs](../../kdos/06-reference/glossary.md#initramfs), before any disk is read, and never later.
See [Microcode](../../kdos/03-architecture/boot-and-init.md#microcode).

### The regulatory database and the country

The kernel takes the table, `regulatory.db`, only with its signature, `regulatory.db.p7s`, beside it.
Your country is a module option in [`/etc/modprobe.d/kdos-regdom.conf`]{.idx}, which looks like this:

```text
options cfg80211 ieee80211_regdom=DE
```

You do not write that file. The installer and [kdos-settingsd](#port-kdos-settingsd) write it from the
[time zone]{.idx}. A zone with no country, such as `UTC`, removes it, and the radio goes back to the
world domain `00`, which allows the fewest channels. The live medium starts that way.

## Usage

### Checking the microcode

```bash
kdos doctor
cat /sys/devices/system/cpu/cpu0/microcode/version
```

In its Kernel section `kdos doctor` says whether the initramfs carries microcode for this processor. The
second command prints the revision that runs now, and `sudo dmesg | grep -i microcode` shows what the
kernel loaded. A virtual machine has neither.

### Getting newer microcode

Only a new system image brings it: an [update with `--image`](updating.md) on a machine with two slots,
or a newer medium. Installing a newer `intel-ucode` or `firmware-amd` package alone changes nothing at
boot, because the microcode is read from the initramfs.

### A device that needs firmware

1. Ask what is missing, then install it:

   ```bash
   sudo kdos firmware sync --dry-run
   sudo kdos firmware sync
   ```

   With `sudo` it also reads which files the kernel failed to load. This needs a network. If the missing
   device is the only way online, use a cable or
   [a phone's USB tethering](../../kdos/02-user-guide/administration.md#networking).

2. Restart.

3. If the device still does not work, read which file its driver asked for, and which port has it:

   ```bash
   sudo dmesg | grep -i firmware
   ls /usr/lib/firmware/<path>*
   grep ' <path>$' /usr/share/kdos/firmware-map
   ```

   A file that no port has is one KDOS
   [leaves out](../../kdos/06-reference/known-gaps.md#linux-firmware-leaves-out-what-an-x86-kernel-cannot-load),
   or newer than the version KDOS carries.

### Setting the Wi-Fi country

Set the time zone, which sets the country with it, at once and for later boots:

```bash
kdos timezone Europe/Berlin
iw reg get
```

The second command should now show `country DE`. System Settings → **Date & Time** does the same.

To try another country until the next boot:

```bash
sudo iw reg set FR
```

## Tips

- A machine without microcode shows no symptom: the processor keeps the revision its BIOS loaded.
  `kdos doctor` is the check.
- `kdos why /usr/lib/firmware/<path>.zst` names the package a file came from.
- `kdos firmware sync --all` installs every maker's firmware, for a system that moves between machines.

## Troubleshooting

**`kdos doctor`: the initrd carries no Intel (or AMD) microcode.** The image was built without it.
Nothing on the machine repairs that; the next image does. If you built it, read the `Microcode:` lines
in `build/logs/70_image/<N>_initramfs.sh.log`.

**No sound on an Intel laptop.** `kdos doctor` checks the SOF firmware and its topology files. Then
`sudo dmesg | grep -i sof` names the file the driver asked for. If speakers stay silent and headphones
work, run `sudo kdos firmware sync`, which may bring `firmware-misc`.

**Wi-Fi finds no 5 GHz networks, or only some channels.** `iw reg get` shows `country 00`. Set the
[Wi-Fi country](#setting-the-wi-fi-country). `kdos doctor` shows the country read at boot, so it warns
until you restart. If it says that the signature is missing, reinstall `wireless-regdb`.

**A graphics card comes up without its firmware.** See
[Graphics drivers](graphics-drivers.md#troubleshooting).

## Known gaps

- [`linux-firmware` leaves out what an x86 kernel cannot load](../../kdos/06-reference/known-gaps.md#linux-firmware-leaves-out-what-an-x86-kernel-cannot-load)
- [The installation medium leaves RTX 50 and the less common firmware out](../../kdos/06-reference/known-gaps.md#the-installation-medium-leaves-rtx-50-and-the-less-common-firmware-out)
- [Broadcom's older PCI Wi-Fi cards have no firmware](../../kdos/06-reference/known-gaps.md#broadcoms-older-pci-wi-fi-cards-have-no-firmware)

## See also

- [Hardware](../../kdos/02-user-guide/administration.md#hardware)
- [kdos doctor](../../kdos/04-programs/kdos-command.md#kdos-doctor) and
  [kdos firmware](../../kdos/04-programs/kdos-command.md#kdos-firmware)
- [Wireless regulatory domain](wireless-regulatory-domain.md),
  [The initramfs and the rescue shell](initramfs-and-rescue.md#looking-inside)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 403.* Previous: [402. The initramfs and the rescue shell](initramfs-and-rescue.md) · [Contents](../README.md) · Next: [404. A/B slots and rollback](ab-slots-and-rollback.md)
