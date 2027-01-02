# Modules and sysctl

This page is for changing the running kernel: loading a driver ([kernel module]{.idx}), giving it an
option, or setting a kernel parameter with [sysctl]{.idx}. To build another kernel, see
[The kernel](../14-kernel/intro.md).

## Installation

Everything is on the image: [kmod](#port-kmod) with [`modprobe`]{.idx}, `lsmod` and
[`modinfo`]{.idx}, [eudev](#port-eudev), which loads the driver for each device it sees, and
[procps-ng](#port-procps-ng) with `sysctl`. The services `udev`, `modules` and `sysctl` apply the
files below at every boot.

On the live medium a file you add is lost at power-off without [persistence](live-persistence.md).

## Configuration

### /etc/modules-load.d/

Every `*.conf` file here names modules to load at each boot, one to a line. Only this directory is
read, not `/usr/lib/modules-load.d`. KDOS ships:

| File | Loads |
|---|---|
| `kdos-containers.conf` | `tun` and `overlay`, for boxes and VPNs |
| `kdos-drm.conf` | The display drivers of virtual machines |
| `kdos-hwmon.conf` | `nct6775`, `it87` and `drivetemp`, which read temperatures and fans |
| `kdos-i2c.conf` | `i2c-dev`, for a monitor's brightness |
| `kdos-ntsync.conf` | `ntsync`, which makes `/dev/ntsync` for Wine and Proton, in boxes too |

### /etc/modprobe.d/

The `*.conf` files here say how a module loads: its `options`, its aliases, and a `blacklist` line to
keep it from loading by itself. `modprobe` also reads `/usr/lib/modprobe.d`, and a file in
[`/etc/modprobe.d`]{.idx} replaces one of the same name there. See `man modprobe.d`.

| File | Does |
|---|---|
| `kdos-sdr.conf` | Keeps the TV driver off an RTL-SDR radio stick |
| `kdos-am53c974.conf` | Keeps out a SCSI driver that can crash the kernel |
| `kdos-regdom.conf` | Holds [the Wi-Fi country](wireless-regulatory-domain.md), written from your time zone |
| `/usr/lib/modprobe.d/dist-blacklist.conf` | Keeps out old framebuffer drivers, the PC speaker and others |

### /etc/sysctl.conf

The boot runs `sysctl --system`. It applies the files in [`/etc/sysctl.d`]{.idx}, `/run/sysctl.d`,
`/usr/local/lib/sysctl.d` and `/usr/lib/sysctl.d`, in the order of their names, and then
[`/etc/sysctl.conf`]{.idx}. The last one to set a key wins.

`/etc/sysctl.conf` holds
[KDOS's security settings](../../kdos/03-architecture/security-model.md#the-kernel), with a reason beside
each. `/usr/lib/sysctl.d/10-kdos.conf` raises three limits that games, editors and builds run into:

| Key | Value |
|---|---|
| `vm.max_map_count` | 1048576 |
| `fs.inotify.max_user_instances` | 1024 |
| `fs.inotify.max_user_watches` | 524288 |

To change one of these, use a file with a later name, such as `/etc/sysctl.d/60-local.conf`. Edit
`/etc/sysctl.conf` itself for a key it holds.

While [zram](zram-and-swap.md) is on, it sets `vm.page-cluster` to 0.

## Usage

### Looking at modules

```bash
lsmod                 # what is loaded
modinfo i2c-dev       # what a module is, and its options
```

### Loading a module

```bash
sudo modprobe -v snd-aloop      # load it now
sudo modprobe -r snd-aloop      # unload it
```

To load it at every boot, write its name in a file such as `/etc/modules-load.d/local.conf`, and try
the file:

```bash
sudo service start modules
```

It prints `loaded:` for each module, or `skip:` with the reason.

### Passing a module options

1. Write a line into a file such as [`/etc/modprobe.d/local.conf`]{.idx}:

   ```text
   options <module> <parameter>=<value>
   ```

2. Reload the module, and read the value it took:

   ```bash
   sudo modprobe -r <module>
   sudo modprobe <module>
   cat /sys/module/<module>/parameters/<parameter>
   ```

A disk or filesystem driver loads from the
[initramfs](../../kdos/06-reference/glossary.md#initramfs), which has no `/etc/modprobe.d`. Put its
option on the [kernel command line]{.idx} as `<module>.<parameter>=<value>`; see
[Boot menu and kernel parameters](boot-menu-and-kernel-parameters.md#adding-a-parameter-to-every-boot-of-an-installed-machine).

### Keeping a module from loading

Write `blacklist <module>` into a file in `/etc/modprobe.d/`. `modprobe <module>` still loads it by
name. For one boot, add `modprobe.blacklist=<module>` in
[the boot menu](boot-menu-and-kernel-parameters.md#adding-a-parameter-for-one-boot).

### Reading and setting a kernel parameter

```bash
sysctl vm.swappiness                  # read it
sudo sysctl -w vm.swappiness=20       # until the next boot
```

To keep it, write `vm.swappiness = 20` into `/etc/sysctl.d/60-local.conf`, then apply every file:

```bash
sudo service start sysctl
```

## Tips

- A key is also a file under `/proc/sys`, with slashes for the dots: `/proc/sys/vm/swappiness`.

## Troubleshooting

**A device is present but has no driver.** See which module it can use, and try it:

```bash
lspci -k
sudo modprobe -v <module>
sudo dmesg | tail -n 30
```

A module that names no device, such as a temperature driver, must be listed in
[`/etc/modules-load.d`]{.idx}.

**No sound card and no network after a boot.** Replay the devices. A plain `udevadm trigger` loads no
driver, so keep the `--action=add`:

```bash
sudo udevadm trigger --action=add --type=subsystems
sudo udevadm trigger --action=add --type=devices
sudo udevadm settle
```

**A module refuses an option.** `sudo dmesg | grep <module>` names it, and `modinfo -p <module>` lists
the ones it takes.

**A sysctl setting is not in effect after boot.** `/run/kdos-init.sysctl.log` names a key this kernel
lacks. Otherwise a later file or program sets the key again.

## Known gaps

- [Root can load an unsigned module](../../kdos/06-reference/known-gaps.md#security)
- [`linux-firmware` leaves out what an x86 kernel cannot load](../../kdos/06-reference/known-gaps.md#linux-firmware-leaves-out-what-an-x86-kernel-cannot-load)
- [Packet radio has no kernel network interface](../../kdos/06-reference/known-gaps.md#packet-radio-has-no-kernel-network-interface)
- [`btop`'s GPU panel is empty on Intel graphics unless btop runs as root](../../kdos/06-reference/known-gaps.md#btops-gpu-panel-is-empty-on-intel-graphics-unless-btop-runs-as-root)

## See also

- [Other machine files](../../kdos/06-reference/configuration.md#other-machine-files): every shipped file of this kind
- [udev and device groups](udev-and-device-groups.md): who may open a device
- [The initramfs](../../kdos/03-architecture/boot-and-init.md#the-initramfs): what loads before the root is mounted
- [Microcode and firmware](microcode-and-firmware.md), [zram and swap](zram-and-swap.md), [Services](services.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 395.* Previous: [394. Logs](logs.md) · [Contents](../README.md) · Next: [396. zram and swap](zram-and-swap.md)
