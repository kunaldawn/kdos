# The initramfs and the rescue shell

The [initramfs]{.idx} is the small system the kernel runs first. Its script, [`init`]{.idx}, finds the
root filesystem, unlocks it if it is encrypted, and hands the boot over to it. When it cannot, it opens
the [rescue shell]{.idx}. Read this page when a boot leaves you at that prompt, or to see what a
machine's initramfs holds.

## Installation

There is nothing to install. The image build makes the initramfs
([the script](../15-image/090-initramfs.md)) and puts it on the medium and in every installed system.

When the [linux](#port-linux) package installs another kernel, it builds
[`/boot/initramfs-kdos.cpio.gz`]{.idx}: the image's initramfs with the new kernel's modules added at the
end.

## Configuration

There is no `mkinitcpio.conf` or `dracut.conf`. Two files on the machine matter:

| File | Sets |
|---|---|
| [`/boot/initramfs.modules`]{.idx} | The modules the next kernel's initramfs carries, one name to a line. Add the driver of a disk the boot cannot find |
| `EFI/kdos/keymap` on the ESP | The keyboard layout of the passphrase prompt. The system settings keep it up to date |

The kernel's command line sets the rest; see
[Command-line parameters KDOS reads](../../kdos/03-architecture/boot-and-init.md#command-line-parameters-kdos-reads).

## Usage

### Finding the initramfs a machine boots

| Machine | File |
|---|---|
| Live medium | `/mnt/iso/boot/initrd.img` |
| Installed, the one it boots | `/boot/efi/EFI/kdos/<slot>/initramfs.cpio.gz`, where `<slot>` is the `kdos_slot=` in `/proc/cmdline` |
| Installed, in the root | `/boot/initramfs-kdos.cpio.gz` after a kernel update, otherwise [`/boot/initramfs.cpio.gz`]{.idx} |

### Looking inside

The file is several `cpio` archives one after the other: the processor's microcode, uncompressed, and then
the system, compressed with gzip. List the first:

```bash
sudo cpio -t -F /boot/efi/EFI/kdos/a/initramfs.cpio.gz
```

It ends with a count such as `35184 blocks`. Skip that many blocks to list the rest:

```bash
sudo dd if=/boot/efi/EFI/kdos/a/initramfs.cpio.gz bs=512 skip=35184 | zcat | cpio -t
```

If the first command fails, there is no microcode in front: use `sudo zcat <file> | cpio -t`. The modules
added for a later kernel are in one more archive at the end, which this does not show.

### A new kernel on an installed machine

`kdos update apply` and `kpkg` both do all of it. The `linux` package builds the initramfs and, in the
running system, copies it with the kernel to the ESP, where the next boot finds them. In the other slot,
the update copies them once every package is in.

To see the kernel each slot boots:

```bash
sudo kdos-bootctl status
```

If the package warns that there is no initramfs, the slot keeps its old kernel. See
[A new kernel](../../kdos/03-architecture/boot-and-init.md#a-new-kernel).

### Using the rescue shell

1. **Read the reason** printed above the prompt, and find it in [Troubleshooting](#troubleshooting). On
   the live medium's quiet entries the full log goes to the serial port, and the `(verbose)` entry of the
   boot menu shows it on the screen.
2. **Look around.** [`blkid`]{.idx} lists every filesystem with its UUID; compare it with `root=` and
   `cryptdevice=` in `cat /proc/cmdline`. `dmesg` has the kernel's messages. There are also
   [`mount`]{.idx}, [`umount`]{.idx}, `modprobe` and the basic file tools, but no editor and no network.
3. **Repair what you can:**

   ```bash
   umount /newroot                         # if the root is mounted there
   e2fsck -f /dev/sdX2                     # an ext root, never while mounted
   cryptsetup open /dev/sdX2 kdosroot      # an encrypted container
   mdadm --assemble --scan                 # a RAID array
   lvm vgchange -aay --sysinit             # LVM volumes
   ```

4. **Restart.** Run `sync` first if you changed a disk, because Ctrl+Alt+Del restarts at once and writes
   nothing out. There is no `reboot` command; `echo b > /proc/sysrq-trigger` also works.

`exit` does not continue the boot. It opens a fresh shell.

With a serial console there are two shells, one on the screen and one on the serial line. On the serial
one Ctrl+C does not stop a program.

## Tips

- On an installed machine, the `KDOS <version> (verbose)` entry prints every kernel message, which shows a
  missing driver.
- A kernel update adds modules only. The programs and the microcode in the initramfs stay those of the
  image the root came from.

## Troubleshooting

| The screen says | Check | Fix |
|---|---|---|
| `Disk boot failed: no root at UUID=… with /sbin/init on it`, after `Root device with UUID=… not found!` | Does `blkid` list that UUID? | The disk is missing: it needs a driver. Add the module's name to `/boot/initramfs.modules` in that root; the next kernel installed there carries it. The UUID changed: see below |
| The same, after `/sbin/init not found on root device!` | `ls /newroot`, where the root is mounted. If it is empty, [`mount`]{.idx} the root there by hand and read the error | The root is damaged or is not KDOS; see [Recovering an unbootable system](recovering-an-unbootable-system.md) |
| `Failed to unlock …` | `blkid -t TYPE=crypto_LUKS` | The container's UUID on the command line or in the boot state is wrong: see below |
| `Wrong passphrase three times. Ctrl+Alt+Del restarts and asks again.` | The keyboard layout of the prompt | Restart for three more tries; see [Encrypted root](encrypted-root.md#troubleshooting) |
| `ROOT FILESYSTEM HAS ERRORS - RUN e2fsck`, and the boot goes on | [`e2fsck`]{.idx} could not repair an ext root by itself | Run `e2fsck -f` on it from the live medium, where it is not mounted |
| `Failed to find the KDOS live medium.` | The list under `Devices tried:`, or on the `No KDOS media; tried:` line of the verbose entry | `not ISO 9660` for your stick: files were copied to it. Write the whole ISO with `dd`, Rufus in DD mode, or Ventoy in normal mode. The stick is not listed: try another port |
| `Failed to set up a loop device for system.sfs`, `Failed to mount system.sfs`, or `/sbin/init not found in new root!` | `dmesg`, for read errors | Write the ISO to the stick again, or use another stick |
| `Attempted to kill init` | The kernel panicked because `init` itself ended | Boot the `(verbose)` entry and read the messages above the panic |

When the UUID of a root or its container has changed, record the new one. From the live medium, with the
machine's ESP mounted at `<esp>`:

```bash
sudo KDOS_BOOTSTATE=<esp>/EFI/kdos/bootstate kdos-bootctl set-slot <a|b> <fs-uuid> [<luks-uuid>]
```

On an encrypted slot, always give the container's UUID: leaving it out clears it. If there is no
`bootstate` file at that path, check the path first: the command would make a new one. On a machine
with no boot state, correct `root=` in the `/KDOS` entries of `limine.conf` instead.

For the stage the splash stopped on, see
[When a boot stops](../../kdos/03-architecture/boot-and-init.md#when-a-boot-stops).

## Known gaps

- [Per-slot kernels have been booted on virtual firmware only](../../kdos/06-reference/known-gaps.md#per-slot-kernels-have-been-booted-on-virtual-firmware-only)
- [A root filesystem on LVM has been booted only in a virtual machine](../../kdos/06-reference/known-gaps.md#a-root-filesystem-on-lvm-has-been-booted-only-in-a-virtual-machine)
- [A disk-encryption key is typed, not sealed in the TPM](../../kdos/06-reference/known-gaps.md#a-disk-encryption-key-is-typed-not-sealed-in-the-tpm)
- [Disks the initramfs has no driver for](../../kdos/06-reference/known-gaps.md#a-disk-behind-a-network-storage-adapter-or-a-firmware-loading-scsi-card-installs-and-never-boots)

## See also

- [The initramfs](../../kdos/03-architecture/boot-and-init.md#the-initramfs): what it carries and why
- [Microcode and firmware](microcode-and-firmware.md): checking that the microcode loaded
- [A/B slots and rollback](ab-slots-and-rollback.md): starting the other slot
- [LVM and RAID](lvm-and-raid.md): volume groups and arrays a root can be on

<!-- book-nav -->
---

*Part XVI. System administration, chapter 402.* Previous: [401. Boot menu and kernel parameters](boot-menu-and-kernel-parameters.md) · [Contents](../README.md) · Next: [403. Microcode and firmware](microcode-and-firmware.md)
