# Configuring the kernel

KDOS keeps its kernel configuration in [`kdos.config`]{.idx}, beside the
[recipe](../17-appendices/glossary.md#recipe) in `ports/core/boot/linux/`. This chapter shows how the
[linux](#port-linux) port's [`build.sh`]{.idx} applies it, and lists the options KDOS depends on.

## The file

The file holds the options that differ from the kernel's defaults, as `make savedefconfig` writes
them, and a few that equal a default and must not change with it. Every other option takes its
default.

To change it, follow
[The kernel configuration](../../kdos/05-developer/how-kdos-is-built.md#the-kernel-configuration). Do
it inside the [chroot](../17-appendices/glossary.md#chroot): without `rustc`, `clang` and `pahole`, the
kernel drops options from the file and prints nothing.

## How the build applies it

<!-- kfs:include ports/core/boot/linux/build.sh lines=17-31 pin=9ae90b985e29 -->

`make mrproper` cleans the tree, and `make olddefconfig` gives every option not in the file its
default. Three checks follow, because `olddefconfig` alone would change a value in silence:

`KCONFIG_WERROR=1`, `KCONFIG_WARN_UNKNOWN_SYMBOLS=1`
: Stop on an option this kernel does not have, and on a value an option cannot take.

The `grep` pair
: Prints each line of `kdos.config` that did not survive unchanged, such as an `=y` that a dependency
  turned into `=m`, and stops.

The `for` loop
: Requires six options to be `=y`. The Rust and [BTF]{.idx} ones disappear when
  [a tool is missing](building.md#what-rust-and-btf-need).

After the checks the script sets one more option, `CONFIG_MODULE_SIG_KEY`, to the
[signing key](building.md#the-module-signing-key).

### Checking a configuration yourself

In an unpacked kernel tree inside the chroot, run the same checks:

```bash
cp /ports/core/boot/linux/kdos.config .config
KCONFIG_WERROR=1 KCONFIG_WARN_UNKNOWN_SYMBOLS=1 make olddefconfig
grep -E '^(CONFIG_[A-Za-z0-9_]+=|# CONFIG_[A-Za-z0-9_]+ is not set$)' \
    /ports/core/boot/linux/kdos.config | grep -vxFf .config
```

No output from the last command means every line survived. To read the configuration of the
running kernel:

```bash
zcat /proc/config.gz | grep -E 'CONFIG_DEBUG_INFO_BTF\b|CONFIG_RUST='
```

## The options KDOS depends on

To find an option in `make menuconfig`, press `/` and type its
name. **Prompt** is the text the menu shows. Under **Value**, `y` is built in, `m`
is a module and `n` is off. `testing/kfscheck.py` fails when a value here differs from `kdos.config`.

### Booting, modules and firmware

| Option | Prompt | Value | Use |
|:-----------------|:-------------|:---|:-----------------|
| `CONFIG_KERNEL_ZSTD` | ZSTD | `y` | The kernel image's own compression |
| `CONFIG_EFI` | EFI runtime service support | `y` | `/sys/firmware/efi` and the EFI variables |
| `CONFIG_EFI_STUB` | EFI stub support | `y` | Makes the kernel an EFI program; the next row needs it |
| `CONFIG_EFI_MIXED` | EFI mixed-mode support | `y` | Starting on 32-bit UEFI firmware, through the medium's `BOOTIA32.EFI` |
| `CONFIG_EFIVAR_FS` | EFI Variable filesystem | `y` | `kdos-bootctl` sets `BootNext` for an update trial through it |
| `CONFIG_DEVTMPFS` | Maintain a devtmpfs filesystem to mount at /dev | `y` | `/dev`, filled by the kernel |
| `CONFIG_DEVTMPFS_MOUNT` | Automount devtmpfs at /dev, after the kernel mounted the rootfs | `y` | The same mount for a boot without an initramfs |
| `CONFIG_MODULES` | Enable loadable module support | `y` | Drivers as separate files |
| `CONFIG_MODULE_COMPRESS_ZSTD` | ZSTD | `y` | Modules are `.ko.zst` |
| `CONFIG_FW_LOADER_COMPRESS_ZSTD` | Enable ZSTD-compressed firmware support | `y` | Without it no graphics, Wi-Fi or Bluetooth chip gets its [firmware](#port-linux-firmware), which is installed compressed |
| `CONFIG_IKCONFIG` | Kernel .config support | `y` | Keeps the configuration in the kernel |
| `CONFIG_IKCONFIG_PROC` | Enable access to .config through /proc/config.gz | `y` | Shows it as [`/proc/config.gz`]{.idx} |
| `CONFIG_DEFAULT_HOSTNAME` | Default hostname | `"kdos"` | The host name until `05_hostname.sh` runs |

### The display, the splash and the panic screen

| Option | Prompt | Value | Use |
|:-----------------|:-------------|:---|:-----------------|
| `CONFIG_DRM` | Direct Rendering Manager (XFree86 4.1.0 and higher DRI support) | `y` | Every graphics driver. Built in, because the panic screen shows the logo only then |
| `CONFIG_DRM_SIMPLEDRM` | Simple framebuffer driver | `y` | A display from the firmware's framebuffer, before a graphics driver loads |
| `CONFIG_SYSFB_SIMPLEFB` | Mark VGA/VBE/EFI FB as generic system framebuffer (deprecated) | `y` | Gives that framebuffer to the driver above |
| `CONFIG_FRAMEBUFFER_CONSOLE_DEFERRED_TAKEOVER` | Framebuffer Console Deferred Takeover | `y` | Leaves the screen to [the splash](../../kdos/03-architecture/boot-and-init.md#the-splash) |
| `CONFIG_DRM_I915` | Intel 8xx/9xx/G3x/G4x/HD Graphics | `m` | Intel graphics |
| `CONFIG_DRM_XE` | Intel Xe2 Graphics | `m` | Newer Intel graphics |
| `CONFIG_DRM_AMDGPU` | AMD GPU | `m` | AMD graphics |
| `CONFIG_DRM_NOUVEAU` | Nouveau (NVIDIA) cards | `m` | NVIDIA graphics |
| `CONFIG_DRM_VIRTIO_GPU` | Virtio GPU driver | `y` | QEMU's virtio display |
| `CONFIG_DRM_BOCHS` | DRM Support for bochs dispi vga interface (qemu stdvga) | `y` | QEMU's standard VGA |
| `CONFIG_DRM_PANIC` | Display a user-friendly message when a kernel panic occurs | `y` | A message on the screen when the kernel panics |
| `CONFIG_DRM_PANIC_SCREEN` | Panic screen formatter | `"qr_code"` | Shows it as a QR code |
| `CONFIG_DRM_PANIC_SCREEN_QR_CODE` | Add a panic screen with a QR code | `y` | The QR code. No base URL is set, so a phone reads the kernel log as plain text |
| `CONFIG_RUST` | Rust support | `y` | The QR code is written in Rust |
| `CONFIG_LOGO` | Bootup logo | `y` | The logo on the panic screen |
| `CONFIG_LOGO_LINUX_MONO` | Standard black and white Linux logo | `y` | The one-bit logo, the only kind that screen draws |
| `CONFIG_LOGO_LINUX_MONO_FILE` | Monochrome logo .pbm file | `"drivers/video/logo/kdos-logo-mono.pbm"` | The KDOS logo, which [`build.sh` copies in](building.md#the-logo) |
| `CONFIG_LOGO_LINUX_CLUT224` | Standard 224-color Linux logo | `n` | Keeps the colour Tux away |

### Disks, root file systems and the slots

The initramfs must carry every `m` here, or a root that needs it is never found. If you turn a `y`
into `m`, add it to `MODULES` in `script/phases/70_image/090_initramfs.sh`.

| Option | Prompt | Value | Use |
|:-----------------|:-------------|:---|:-----------------|
| `CONFIG_BLK_DEV_NVME` | NVM Express block device | `y` | NVMe disks |
| `CONFIG_VMD` | Intel Volume Management Device Driver | `m` | NVMe disks behind Intel VMD or RST |
| `CONFIG_ATA` | Serial ATA and Parallel ATA drivers (libata) | `y` | SATA disks and optical drives |
| `CONFIG_SATA_AHCI` | AHCI SATA support | `m` | The SATA controller of most PCs |
| `CONFIG_BLK_DEV_SD` | SCSI disk support | `y` | SATA and USB disks |
| `CONFIG_VIRTIO_BLK` | Virtio block driver | `y` | A [virtual machine]{.idx}'s disks |
| `CONFIG_USB_XHCI_HCD` | xHCI HCD (USB 3.0) support | `y` | USB 3, and the stick KDOS boots from |
| `CONFIG_USB_STORAGE` | USB Mass Storage support | `y` | USB sticks and disks |
| `CONFIG_USB_UAS` | USB Attached SCSI | `m` | Faster USB disks |
| `CONFIG_BLK_DEV_SR` | SCSI CDROM support | `y` | The medium on a disc, or as a virtual machine's CD |
| `CONFIG_EXT4_FS` | The Extended 4 (ext4) filesystem | `y` | The installer's default root file system |
| `CONFIG_BTRFS_FS` | Btrfs filesystem support | `y` | A btrfs root |
| `CONFIG_XFS_FS` | XFS filesystem support | `y` | An xfs root |
| `CONFIG_F2FS_FS` | F2FS filesystem support | `m` | An f2fs root |
| `CONFIG_MD` | Multiple devices driver support (RAID and LVM) | `y` | The menu that holds [RAID]{.idx} and [LVM]{.idx} |
| `CONFIG_BLK_DEV_DM` | Device mapper support | `m` | LVM and LUKS |
| `CONFIG_DM_CRYPT` | Crypt target support | `m` | An encrypted root |
| `CONFIG_VFAT_FS` | VFAT (Windows-95) fs support | `y` | The ESP, with the kernels and the [A/B boot state](../../kdos/03-architecture/boot-and-init.md#ab-slot-selection) |
| `CONFIG_NLS_CODEPAGE_437` | Codepage 437 (United States, Canada) | `y` | Without it the ESP does not mount |
| `CONFIG_EXFAT_FS` | exFAT filesystem support | `y` | exFAT drives |

### The live medium and packs

| Option | Prompt | Value | Use |
|:-----------------|:-------------|:---|:-----------------|
| `CONFIG_ISO9660_FS` | ISO 9660 CDROM file system support | `y` | The medium itself |
| `CONFIG_SQUASHFS` | SquashFS 4.0 - Squashed file system support | `y` | `system.sfs`, the live root |
| `CONFIG_SQUASHFS_ZSTD` | Include support for ZSTD compressed file systems | `y` | Its default compression |
| `CONFIG_SQUASHFS_XZ` | Include support for XZ compressed file systems | `y` | Its compression with `KDOS_ISO_COMP=xz` |
| `CONFIG_BLK_DEV_LOOP` | Loopback device support | `y` | Mounts `system.sfs`, and packs the kernel cannot mount from a file |
| `CONFIG_OVERLAY_FS` | Overlay filesystem support | `y` | The live system's writable root, and every box made from packs |
| `CONFIG_EROFS_FS` | EROFS filesystem support | `m` | Every [pack](../../kdos/03-architecture/packs-and-boxes.md#mounting) is an EROFS image |
| `CONFIG_EROFS_FS_ZIP_ZSTD` | EROFS Zstandard compressed data support | `y` | Packs are compressed with zstd; without this their files cannot be read |

### Memory

| Option | Prompt | Value | Use |
|:-----------------|:-------------|:---|:-----------------|
| `CONFIG_ZRAM` | Compressed RAM block device support | `m` | The compressed [swap]{.idx} in memory that `12_zram.sh` sets up |
| `CONFIG_ZRAM_BACKEND_ZSTD` | zstd compression support | `y` | The compressor `12_zram.sh` asks for |
| `CONFIG_ZRAM_DEF_COMP_ZSTD` | zstd | `y` | The compressor used when `/etc/kdos/zram.conf` names one the kernel lacks |
| `CONFIG_ZSWAP` | Compressed cache for swap pages | `y` | A compressed cache before disk swap. `12_zram.sh` turns it off while zram is in use |
| `CONFIG_PSI` | Pressure stall information tracking | `y` | `/proc/pressure/`. `kdos-oomd` does not start without it |

### Boxes, containers and the sandbox

| Option | Prompt | Value | Use |
|:-----------------|:-------------|:---|:-----------------|
| `CONFIG_USER_NS` | User namespace | `y` | Rootless [boxes]{.idx term="box"}, and Chromium's sandbox |
| `CONFIG_MEMCG` | Memory controller | `y` | A box profile's `memory` key |
| `CONFIG_CGROUP_PIDS` | PIDs controller | `y` | A box profile's `pids` key |
| `CONFIG_CFS_BANDWIDTH` | CPU bandwidth provisioning for FAIR_GROUP_SCHED | `y` | A box profile's `cpus` key |
| `CONFIG_VETH` | Virtual ethernet pair device | `y` | A container's link to its bridge |
| `CONFIG_BRIDGE` | 802.1d Ethernet Bridging | `y` | The bridges of podman and libvirt |
| `CONFIG_TUN` | Universal TUN/TAP device driver support | `m` | The network of rootless boxes. `/etc/modules-load.d/kdos-containers.conf` loads it |
| `CONFIG_NTSYNC` | NT synchronization primitive emulation | `m` | `/dev/ntsync`, which Wine and Proton use. `/etc/modules-load.d/kdos-ntsync.conf` loads it |
| `CONFIG_SECURITY` | Enable different security models | `y` | The framework of the next three rows |
| `CONFIG_SECURITY_LANDLOCK` | Landlock support | `y` | [`kdos sandbox`](../../kdos/04-programs/kdos-command.md#kdos-sandbox) |
| `CONFIG_SECURITY_YAMA` | Yama support | `y` | Limits `ptrace`: a process may trace only its own descendants, so `gdb -p` needs root |
| `CONFIG_LSM` | Ordered list of enabled LSMs | `"landlock,lockdown,yama,integrity"` | The [security modules](../../kdos/03-architecture/security-model.md#security-modules) turned on at boot. Without `landlock` in this list, `kdos sandbox` refuses to run |

### BPF and tracing

| Option | Prompt | Value | Use |
|:-----------------|:-------------|:---|:-----------------|
| `CONFIG_BPF_JIT` | Enable BPF Just In Time compiler | `y` | Compiles BPF programs; sched_ext needs it |
| `CONFIG_BPF_JIT_ALWAYS_ON` | Permanently enable BPF JIT and remove BPF interpreter | `y` | Removes the BPF interpreter |
| `CONFIG_CGROUP_BPF` | Support for eBPF programs attached to cgroups | `y` | Controls which devices a container may open |
| `CONFIG_DEBUG_INFO_DWARF5` | Generate DWARF Version 5 debuginfo | `y` | The debug information BTF is made from |
| `CONFIG_DEBUG_INFO_BTF` | Generate BTF type information | `y` | `/sys/kernel/btf/vmlinux`, which [bpftrace](#port-bpftrace), [bcc](#port-bcc) and [libbpf](#port-libbpf) programs read |
| `CONFIG_SCHED_CLASS_EXT` | Extensible Scheduling Class | `y` | sched_ext: CPU schedulers loaded as BPF programs. It goes when BTF goes |
| `CONFIG_KPROBES` | Kprobes | `y` | Probes on kernel functions, such as bpftrace's `kprobe:` |
| `CONFIG_IKHEADERS` | Enable kernel headers through /sys/kernel/kheaders.tar.xz | `m` | The kernel headers that bcc compiles against |

### Input, USB and virtual machines

| Option | Prompt | Value | Use |
|:-----------------|:-------------|:---|:-----------------|
| `CONFIG_INPUT_EVDEV` | Event interface | `y` | Every keyboard, mouse and touchpad |
| `CONFIG_HID_MULTITOUCH` | HID Multitouch panels | `y` | Precision touchpads and touchscreens |
| `CONFIG_I2C_HID_ACPI` | HID over I2C transport layer ACPI driver | `m` | The touchpads of most laptops |
| `CONFIG_INPUT_UINPUT` | User level driver support | `m` | `/dev/uinput`, for input devices that programs make |
| `CONFIG_UHID` | User-space I/O driver support for HID subsystem | `m` | `/dev/uhid`, for Bluetooth LE keyboards and mice |
| `CONFIG_USB4` | Unified support for USB4 and Thunderbolt | `m` | USB4 and [Thunderbolt]{.idx}, which `boltd` authorises |
| `CONFIG_KVM` | Kernel-based Virtual Machine (KVM) support | `m` | `/dev/kvm`, for [QEMU](#port-qemu) and [libvirt](#port-libvirt) |
| `CONFIG_KVM_INTEL` | KVM for Intel (and compatible) processors support | `m` | KVM on Intel processors |
| `CONFIG_KVM_AMD` | KVM for AMD processors support | `m` | KVM on AMD processors |
| `CONFIG_VHOST_NET` | Host kernel accelerator for virtio net | `m` | Faster networking for virtual machines |

### The firewall and the network

| Option | Prompt | Value | Use |
|:-----------------|:-------------|:---|:-----------------|
| `CONFIG_NETFILTER` | Network packet filtering framework (Netfilter) | `y` | The framework under nftables |
| `CONFIG_NF_TABLES` | Netfilter nf_tables support | `m` | [The firewall](../../kdos/03-architecture/security-model.md#the-firewall) |
| `CONFIG_NF_TABLES_INET` | Netfilter nf_tables mixed IPv4/IPv6 tables support | `y` | One ruleset for IPv4 and IPv6 |
| `CONFIG_NFT_CT` | Netfilter nf_tables conntrack module | `m` | Lets replies in. Without it the ruleset does not load |
| `CONFIG_NFT_NAT` | Netfilter nf_tables nat module | `m` | The published ports of rootful podman |
| `CONFIG_NFT_MASQ` | Netfilter nf_tables masquerade support | `m` | Network access for containers on a podman bridge |
| `CONFIG_CFG80211` | cfg80211 - wireless configuration API | `m` | Wi-Fi settings and the [regulatory database](#port-wireless-regdb) |
| `CONFIG_MAC80211` | Generic IEEE 802.11 Networking Stack (mac80211) | `m` | The base of most Wi-Fi drivers |
| `CONFIG_IWLWIFI` | Intel Wireless WiFi Next Gen AGN - Wireless-N/Advanced-N/Ultimate-N (iwlwifi) | `m` | Intel Wi-Fi |

### Bluetooth and sound

| Option | Prompt | Value | Use |
|:-----------------|:-------------|:---|:-----------------|
| `CONFIG_BT` | Bluetooth subsystem support | `m` | [Bluetooth](../../kdos/02-user-guide/administration.md#bluetooth) |
| `CONFIG_BT_RFCOMM` | RFCOMM protocol support | `m` | Serial links over Bluetooth |
| `CONFIG_BT_HIDP` | HIDP protocol support | `m` | Classic Bluetooth keyboards and mice |
| `CONFIG_BT_HCIBTUSB` | HCI USB driver | `m` | Bluetooth adapters on USB, as in most laptops |
| `CONFIG_BT_HCIBTUSB_QCOM` | Qualcomm protocol support | `y` | Qualcomm and Atheros USB adapters, which the driver above refuses without it |
| `CONFIG_BT_HCIUART` | HCI UART driver | `m` | Bluetooth adapters on a serial line |
| `CONFIG_SND` | Advanced Linux Sound Architecture | `y` | [ALSA]{.idx}, which PipeWire plays through |
| `CONFIG_SND_HDA_INTEL` | HD Audio PCI | `m` | The sound chip of most desktops and older laptops |
| `CONFIG_SND_SOC_SOF_TOPLEVEL` | Sound Open Firmware (SOF) platforms | `y` | The sound of recent Intel laptops. It needs [sof-firmware](#port-sof-firmware) and is silent without it |
| `CONFIG_SND_USB_AUDIO` | USB Audio/MIDI driver | `m` | USB headsets, interfaces and MIDI devices |
| `CONFIG_SND_ALOOP` | Generic loopback driver (PCM) | `m` | A loopback card, which the test rig records from |

### Hardening and module signing

[The kernel](../../kdos/03-architecture/security-model.md#the-kernel) explains the last six options.

| Option | Prompt | Value | Use |
|:-----------------|:-------------|:---|:-----------------|
| `CONFIG_SECURITY_LOCKDOWN_LSM` | Basic module for enforcing kernel lockdown | `y` | Turns on module signing |
| `CONFIG_MODULE_SIG_KEY_TYPE_ECDSA` | ECDSA | `y` | The kind of key a build outside the KDOS tree makes |
| `CONFIG_X86_X32_ABI` | x32 ABI for 64-bit mode | `n` | Removes a system-call path no KDOS program uses |
| `CONFIG_UEVENT_HELPER` | Support for uevent helper | `n` | Runs no program as root for each device event |
| `CONFIG_PM_AUTOSLEEP` | Opportunistic sleep | `n` | Suspends only when asked |
| `CONFIG_LDISC_AUTOLOAD` | Automatically load TTY Line Disciplines | `n` | Loads no terminal line discipline for an unprivileged user |
| `CONFIG_PROC_MEM_FORCE_PTRACE` | Require active ptrace() use for access override | `y` | Only an attached debugger may write another process's read-only memory |
| `CONFIG_BUG_ON_DATA_CORRUPTION` | Trigger a BUG when data corruption is detected | `y` | Stops the task that meets a corrupted kernel list |

## Options the file does not set

Some settings KDOS relies on are defaults, or follow from an option in the file. `build.sh`
does not check them, so a new kernel can change one with no error. At every kernel bump, run
this in the chroot on two unpacked, unbuilt kernel trees:

```bash
python3 testing/kconfigdiff.py OLD-TREE NEW-TREE
```

It resolves `kdos.config` in both and prints what went off, what is new and off, and what has another
value. It exits 0 when only new drivers are off, 1 when there is more to read, 2 on an error.

Watch these:

- **Module signing.** `CONFIG_MODULE_SIG=y`, `CONFIG_MODULE_SIG_ALL=y` and
  `CONFIG_MODULE_SIG_SHA512=y`. `CONFIG_MODULE_SIG_FORCE` is off, so an unsigned module still loads
  and taints the kernel.
- **BTF for modules.** `CONFIG_DEBUG_INFO_BTF_MODULES=y`. The `for` loop in `build.sh` does check
  this one.
- **Packs.** `CONFIG_EROFS_FS_BACKED_BY_FILE=y` mounts a pack without a loop device.
- **Wi-Fi.** `CONFIG_CFG80211_REQUIRE_SIGNED_REGDB=y` loads only a signed regulatory database.
- **Sound.** `CONFIG_SND_SOC_SOF=m`.
- **Microcode.** `CONFIG_MICROCODE=y`, with `CONFIG_MICROCODE_LATE_LOADING` off. Microcode loads only
  [from the start of the initramfs](../../kdos/03-architecture/boot-and-init.md#microcode).
- **Panics.** `CONFIG_PANIC_TIMEOUT=0`: a panicked machine waits for a reset, unless `panic=` is on
  the command line, as it is for an update trial.
- **The initramfs.** `CONFIG_RD_GZIP=y`, and `CONFIG_BLK_DEV_INITRD=y`, which is on only because
  `CONFIG_BOOTTIME_TRACING=y` selects it. If you turn that off, set `CONFIG_BLK_DEV_INITRD=y` in the
  file, or no KDOS machine boots.

## See also

- [Building the kernel](building.md): the next step
- [The kernel configuration](../../kdos/05-developer/how-kdos-is-built.md#the-kernel-configuration): how to change `kdos.config`

<!-- book-nav -->
---

*Part XIV. The kernel, chapter 361.* Previous: [Part XIV. The kernel](intro.md) · [Contents](../README.md) · Next: [362. Building the kernel](building.md)
