# Modules and sysctl

This page is for you if the machine does not load a driver you need, if you want to pass a driver
an option, or if you want to change a kernel setting. The kernel is the core of the operating
system: the program that talks to the hardware on behalf of every other program. You can change
the running kernel in two ways without rebuilding it:

- Load [kernel modules]{.idx term="kernel module"} and pass them options. A module is a driver or
  another part of the kernel that is kept in a separate file, so that it can be loaded when it is
  needed.
- Set kernel parameters through [sysctl]{.idx}. A kernel parameter is a named setting inside the
  running kernel, and `sysctl` is the command that reads and sets them.

The page says which files KDOS reads for each at boot, how to make a change for this boot only or
for every boot, and how to find out why a driver did not load. Building a different kernel is in
[The kernel](../14-kernel/intro.md). Every command on this page runs on a running KDOS machine.

## Installation

These ports and files supply what this page uses:

- [linux](#port-linux) installs the kernel and its modules under `/lib/modules/<version>`. The
  port's `kdos.config` sets which drivers are modules and which are built into the kernel itself.
- [kmod](#port-kmod) installs `kmod`, the program that loads and unloads modules. The commands
  [`modprobe`]{.idx}, `insmod`, `rmmod`, `lsmod`, [`modinfo`]{.idx} and `depmod` are links to it.
  The port also installs the manual pages `modprobe(8)` and `modprobe.d(5)`.
- [eudev](#port-eudev) supplies udev, the device manager. It loads the driver for each device it
  sees, through libkmod, the library form of `kmod`.
- [procps-ng](#port-procps-ng) installs `sysctl` and the manual pages `sysctl(8)` and
  `sysctl.conf(5)`.
- The base filesystem supplies the boot scripts that apply both at boot, `01_udev.sh`,
  `02_modules.sh` and `10_sysctl.sh`, and the files they read.
- Some ports add module configuration of their own:
  - [hwdata](#port-hwdata) installs `/usr/lib/modprobe.d/dist-blacklist.conf`.
  - [stlink](#port-stlink) installs [`/etc/modprobe.d/stlink_v1.conf`]{.idx}.
  - [ndctl](#port-ndctl) installs upstream's `/etc/modprobe.d/nvdimm-security.conf`, which loads
    the NVDIMM keys before `libnvdimm`.
- The installer writes `/etc/modprobe.d/kdos-regdom.conf`, which holds the Wi-Fi country. On a
  running system kdos-settingsd writes the same file when the time zone changes.

Every service involved is enabled on every image. On the live medium a file you add under `/etc`
is kept only when a persistence store exists (`kdos persist`; see
[Live persistence](live-persistence.md)).

## Configuration

### /etc/modules-load.d/

This directory is where you name the modules to load at every boot. The boot script
`02_modules.sh` loads every module named in `/etc/modules-load.d/*.conf`. Each file holds one
module name per line, and `#` starts a comment.

The script reads no other directory. A file under `/usr/lib/modules-load.d` or
`/run/modules-load.d` is not read. The script:

<!-- kfs:include fs/etc/init.d/02_modules.sh -->

The image ships four files. Each one gives its reason in its comments:

<!-- kfs:include fs/etc/modules-load.d/kdos-containers.conf -->

<!-- kfs:include fs/etc/modules-load.d/kdos-drm.conf -->

<!-- kfs:include fs/etc/modules-load.d/kdos-hwmon.conf -->

<!-- kfs:include fs/etc/modules-load.d/kdos-i2c.conf -->

### /etc/modprobe.d/

This is where you set how a module loads: the options it is given, other names it answers to
(aliases), and whether it may load on its own for a device (a blacklist stops that).

`modprobe` reads these settings from every `*.conf` file in the directories below, in this order.
When two files have the same name, the first one wins.

1. [`/etc/modprobe.d`]{.idx}
2. `/run/modprobe.d`
3. `/usr/local/lib/modprobe.d`
4. [`/usr/lib/modprobe.d`]{.idx}
5. `/lib/modprobe.d`, which is the same directory as `/usr/lib/modprobe.d` on KDOS

The manual page `modprobe.d(5)` describes the format. The base filesystem ships one file:

<!-- kfs:include fs/etc/modprobe.d/kdos-sdr.conf -->

The [hwdata](#port-hwdata) port installs upstream's blacklist of drivers that are not to load on
their own:

<!-- kfs:include ports/core/hardware/hwdata/build.sh lines=12-15 pin=cc44ca8f7308 -->

The installer writes its file from the time zone's country:

<!-- kfs:include src/system/kinstall-core/install.c lines=3060-3068 pin=3184ffec99de -->

kdos-settingsd writes the same `options cfg80211` line when the zone changes. For a zone with no
country, such as `UTC`, it removes the file. What the country changes is on
[Wireless regulatory domain](wireless-regulatory-domain.md).

### Udev and coldplug

You rarely load a hardware driver by hand, because udev does it. The boot script `01_udev.sh`
starts `udevd`, the udev daemon (a daemon is a program that runs in the background), and then
replays every device that is already present. Handling the devices that were there before udev
started is called coldplug. That replay is what loads the drivers for the hardware the machine
boots with:

<!-- kfs:include fs/etc/init.d/01_udev.sh lines=33-43 pin=bcc339581ee6 -->

### /etc/sysctl.conf

This file holds the kernel parameters that KDOS sets at every boot, and it is one of the places
where you can add your own.

The boot script `10_sysctl.sh` runs `sysctl --system`. That command works in two steps:

1. It applies every drop-in file under [`/etc/sysctl.d`]{.idx}, `/run/sysctl.d`,
   `/usr/local/lib/sysctl.d` and `/usr/lib/sysctl.d`, in file-name order. A drop-in is a small
   file of settings placed in such a directory.
2. It applies [`/etc/sysctl.conf`]{.idx} last.

Because `/etc/sysctl.conf` is read last, a key set there wins over the same key in a drop-in.

A program that raises a limit for good writes a drop-in. System Settings' inotify page, for one,
writes `/etc/sysctl.d/50-kde-inotify-survey-max_user_{watches,instances}.conf`. The image ships no
drop-in.

This is `/etc/sysctl.conf`, with the reason for each setting:

<!-- kfs:include fs/etc/sysctl.conf -->

What each setting changes is also listed in
[Services](../../kdos/02-user-guide/administration.md#services), under `10_sysctl`.

One more parameter is set at boot outside this file. The boot script `12_zram.sh` sets
`vm.page-cluster` to 0 while the compressed swap device is active, and sets it back to the
kernel's default when the device stops. See
[/etc/kdos/zram.conf](../../kdos/06-reference/configuration.md#etckdoszramconf).

## Usage

In this section, the commands that change the kernel are run with `sudo`, because only root may
load a module or set a kernel parameter. The commands that only read, such as `lsmod`, are shown
without it.

### Looking at modules

1. List the loaded modules:

   ```bash
   lsmod
   ```

2. Show what a module is, its options and its firmware:

   ```bash
   modinfo i2c-dev
   ```

### Loading a module

The example is `snd-aloop`, the ALSA loopback card. ALSA is the kernel's sound system. `snd-aloop`
is a module that KDOS builds and does not load.

1. Load it now, together with the modules it depends on. The `-v` option makes `modprobe` print
   what it does:

   ```bash
   sudo modprobe -v snd-aloop
   ```

2. Unload it:

   ```bash
   sudo modprobe -r snd-aloop
   ```

3. Load it at every boot. Write its name on a line of a new file, such as
   `/etc/modules-load.d/local.conf`. Then check the file by running the script that reads it:

   ```bash
   sudo /etc/init.d/02_modules.sh start
   ```

   The script prints a line for every name in every file. A module that loaded gets a line such
   as `[KDOS]   loaded: snd-aloop`. A module that did not load gets a `skip:` line that carries
   the first line of `modprobe`'s own error, such as
   `[KDOS]   skip:   nct6775 (modprobe: ERROR: could not insert 'nct6775': No such device)`.
   Running the script again is harmless: a module that is already loaded is reported `loaded:`
   once more.

### Passing a module options

1. Write an `options` line into a file under `/etc/modprobe.d/`, such as
   [`/etc/modprobe.d/local.conf`]{.idx}:

   ```text
   options <module> <parameter>=<value>
   ```

2. The options apply the next time the module loads. If the module is loaded and not in use,
   reload it by unloading it and loading it again:

   ```bash
   sudo modprobe -r <module>
   sudo modprobe <module>
   ```

3. Check the value the module took, where it exports one:

   ```bash
   cat /sys/module/<module>/parameters/<parameter>
   ```

Some modules cannot take their options this way. The
[initramfs](../../kdos/06-reference/glossary.md#initramfs) is the small archive the kernel unpacks
into memory and runs first, and its job is to get the real system mounted. A module the initramfs
loads, such as a filesystem or a disk controller driver, loads before the root filesystem is
mounted, and the initramfs carries no `/etc/modprobe.d`.

Such a module takes its options from the [kernel command line]{.idx} instead, which is the line
of words handed to the kernel when it starts. Write the option there as
`<module>.<parameter>=<value>`. `modprobe` reads options in that form from `/proc/cmdline` too.
How to add a word to the command line, for one boot or for every boot, is on
[Boot menu and kernel parameters](boot-menu-and-kernel-parameters.md#adding-a-parameter-for-one-boot).

### Keeping a module from loading

1. Write a `blacklist` line, as `kdos-sdr.conf` does, into a file under `/etc/modprobe.d/`:

   ```text
   blacklist <module>
   ```

   This stops the module loading for a device. `modprobe <module>` by name still loads it.

2. For one boot, add `modprobe.blacklist=<module>` to the kernel command line in the boot menu's
   entry editor (`E` on an entry; see
   [Adding a parameter for one boot](boot-menu-and-kernel-parameters.md#adding-a-parameter-for-one-boot)).

### Reading and setting a kernel parameter

1. Read one parameter, or all of them with `-a`:

   ```bash
   sysctl kernel.kptr_restrict
   sysctl -a
   ```

2. Set one for this boot. The `-w` option writes a value:

   ```bash
   sudo sysctl -w vm.swappiness=20
   ```

3. Set it at every boot. Add the line `vm.swappiness = 20` to `/etc/sysctl.conf`, or put it in
   a file of its own such as `/etc/sysctl.d/60-local.conf`. Then apply the file you wrote. The
   `-p` option reads settings from the file it is given. Run either

   ```bash
   sudo sysctl -p /etc/sysctl.conf
   ```

   or

   ```bash
   sudo sysctl -p /etc/sysctl.d/60-local.conf
   ```

   A key set in `/etc/sysctl.conf` overrides the same key in a drop-in, because the boot reads
   `/etc/sysctl.conf` last.

   `sudo service start sysctl` applies every file the boot applies, with `sysctl --system`.

## Tips

- `kdos why /etc/sysctl.conf` reports that no package owns the file. It comes from the base
  filesystem, so no package upgrade replaces an edit to it.
- `kdos explain coldplug` prints why `01_udev.sh` replays devices with `--action=add`.
- `02_modules.sh` prints `skip: <name> (<reason>)` for every module that fails to load. The
  reason is the first line of `modprobe`'s own error, or `modprobe failed` when it printed none.
  Absent hardware, a misspelt name, a module this kernel does not carry and a refused option all
  fail alike, and only the reason tells them apart. `sudo modprobe -v <name>` shows the rest of
  the message.
- The kernel's modules are compressed with zstd. `modinfo` and `modprobe` read them as they are.
- Every key is a file under `/proc/sys`, with the dots as slashes: `sysctl -w vm.swappiness=20` is
  the same as writing `20` to `/proc/sys/vm/swappiness`.

## Troubleshooting

**A device is present but has no driver.** Check whether the kernel has a module for it:

```bash
lspci -k
sudo dmesg | tail -n 30
```

`lspci -k` names the module each PCI device can use and the one in use. The second command prints
the last 30 lines of the kernel log. It needs `sudo` because the KDOS kernel lets only root read
that log. If a module is named but not loaded, `sudo modprobe -v <module>` shows why.

Some modules are never loaded for a device. A modalias is a string that identifies a device. A
module declares the modaliases of the devices it drives, and udev uses them to pick the driver. A
module that declares no modalias, such as the sensor drivers in `kdos-hwmon.conf`, has to be
listed in [`/etc/modules-load.d`]{.idx}.

**Coldplug loaded nothing at boot: no sound card, no network.** Replay the devices as `01_udev.sh`
does:

```bash
sudo udevadm trigger --action=add --type=subsystems
sudo udevadm trigger --action=add --type=devices
sudo udevadm settle
```

The `--action=add` matters. A plain `udevadm trigger` replays the devices as `change`, and the
rule that loads drivers acts only on `add`.

**A module refuses an option.** The kernel log says which parameter it did not know:
`sudo dmesg | grep <module>`. `modinfo -p <module>` lists the parameters it takes.

**A setting in `/etc/sysctl.conf` is not in effect after boot.** Read what `sysctl --system`
printed:

```bash
cat /run/kdos-init.sysctl.log
```

A key the running kernel lacks is reported there. A setting that a later script or program
changes, as `12_zram.sh` does for `vm.page-cluster`, wins over the file.

## Known gaps

- Root can load an unsigned module; see [Security](../../kdos/06-reference/known-gaps.md#security)
- [linux-firmware leaves out what an x86 kernel cannot load](../../kdos/06-reference/known-gaps.md#linux-firmware-leaves-out-what-an-x86-kernel-cannot-load)
- [Packet radio has no kernel network interface](../../kdos/06-reference/known-gaps.md#packet-radio-has-no-kernel-network-interface)
- [btop's GPU panel is empty on Intel graphics unless btop runs as root](../../kdos/06-reference/known-gaps.md#btops-gpu-panel-is-empty-on-intel-graphics-unless-btop-runs-as-root):
  `kernel.perf_event_paranoid` stays at the kernel's default

## See also

- [Services](../../kdos/02-user-guide/administration.md#services): where `01_udev`, `02_modules` and `10_sysctl` come in the boot order
- [The device groups and the udev rules](../../kdos/02-user-guide/administration.md#the-device-groups-and-the-udev-rules): who may open which device
- [Other machine files](../../kdos/06-reference/configuration.md#other-machine-files): `/etc/sysctl.conf`, `/etc/modules-load.d` and `/etc/modprobe.d`
- [The initramfs](../../kdos/03-architecture/boot-and-init.md#the-initramfs): which modules load before the root is mounted
- [Firmware](../../kdos/02-user-guide/administration.md#firmware): the firmware files drivers load
- [Services](services.md), [Init and runlevels](init-and-runlevels.md), [Logs](logs.md),
  [Boot menu and kernel parameters](boot-menu-and-kernel-parameters.md),
  [Microcode and firmware](microcode-and-firmware.md), [zram and swap](zram-and-swap.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 389.* Previous: [388. Logs](logs.md) · [Contents](../README.md) · Next: [390. zram and swap](zram-and-swap.md)
