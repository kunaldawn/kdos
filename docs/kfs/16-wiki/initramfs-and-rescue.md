# The initramfs and the rescue shell

The [initramfs]{.idx} is a small archive the kernel unpacks into memory and runs first, before any
disk is mounted. Inside it is a script called [`init`]{.idx}. That script finds the root
filesystem (the one that holds the installed system), unlocks it if it is encrypted, mounts it and
hands the boot over to it. The glossary has a
[short entry](../../kdos/06-reference/glossary.md#initramfs) for it.

You would open this page when a boot stops early and leaves you at a prompt, or when you want to
know which initramfs a machine boots and what is in it. The page covers four things:

- where a KDOS machine's initramfs comes from;
- how to look inside one;
- what an installed machine does when a new kernel arrives;
- how to use the [rescue shell]{.idx}, the command prompt the initramfs opens when it cannot
  finish.

This page gives the procedures. What `init` does at each stage, and why each program in it must be
the one it is, is explained in
[The initramfs](../../kdos/03-architecture/boot-and-init.md#the-initramfs).

## Installation

There is nothing to install. The initramfs is not a package, and no package owns its file. The
build makes it in the image phase (see [Part XV — The image](../15-image/intro.md)), in two steps:

- `script/phases/70_image/090_initramfs.sh` generates it from programs that other ports installed.
- `110_iso.sh` copies the result to two places: `boot/initrd.img` on the medium (the USB stick or
  disc image KDOS boots from), and [`/boot/initramfs.cpio.gz`]{.idx} in the image. Because the
  image carries it, every installed system carries it too.

The medium's copy is named `initrd.img` because that is a path Ventoy recognises. Ventoy is a tool
that boots ISO files from a USB stick. It never reads `limine.conf`, the boot menu's file, and it
puts its hook only into an initrd at a path it knows.

What the initramfs carries comes from these ports:

| Port | In the initramfs |
|---|---|
| [bash](#port-bash), [coreutils](#port-coreutils), [grep](#port-grep), [sed](#port-sed) | The shell `init` is written in, and the tools it and the rescue shell run |
| [util-linux](#port-util-linux) | [`blkid`]{.idx}, [`mount`]{.idx}, [`umount`]{.idx}, `losetup`, `switch_root`, `dmesg`, `setsid` |
| [eudev](#port-eudev), [kmod](#port-kmod) | `udevd`, `udevadm`, `modprobe` and the udev rules whose programs the initramfs carries |
| [linux](#port-linux) | The modules in the build's list |
| [e2fsprogs](#port-e2fsprogs) | [`e2fsck`]{.idx}, for the check an ext root gets before it is mounted |
| [mdadm](#port-mdadm), [cryptsetup](#port-cryptsetup), [lvm2](#port-lvm2), [thin-provisioning-tools](#port-thin-provisioning-tools) | RAID assembly, the LUKS unlock and volume-group activation, each when installed |
| [kdos-tools](#port-kdos-tools) | `kdos-bootctl`, for [A/B slot]{.idx term="A/B slots"} selection |
| [kdos-splash](#port-kdos-splash) | The boot splash |
| [intel-ucode](#port-intel-ucode), [firmware-amd](#port-firmware-amd) | The [microcode]{.idx}, in a separate archive in front; see [Microcode and firmware](microcode-and-firmware.md) |

An installed machine gets a second file. A kernel module is a part of the kernel, often a driver,
that is loaded from a file, and each kernel needs its own copies. So for every kernel the
[linux](#port-linux) package installs, its postinstall (a script the package runs after it is
installed) builds [`/boot/initramfs-kdos.cpio.gz`]{.idx}. That file is the image's initramfs with
one more archive appended, holding that kernel's copies of the modules.

`kdos-bootctl deploy` and the installer copy a file to the ESP, the
[partition the firmware boots from](../../kdos/06-reference/glossary.md#esp). They copy
`/boot/initramfs-kdos.cpio.gz` when it exists, and the image's own file otherwise.

## Configuration

Nothing about the initramfs is configured on a running machine. It is read-only, and there is no
`mkinitcpio.conf` or `dracut.conf` to edit. Its behaviour is set in the tree, by the image's build
script and the `linux` postinstall, and by one file on the machine. The four listings below show
each part.

The first is the module list in the build script. It decides which disks and filesystems can hold
a root, and which keyboards can type a disk passphrase:

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=468-542 pin=5fdf45641561 -->

The last line writes the same list to the image as [`/boot/initramfs.modules`]{.idx}. That file is
the one setting on the machine. The [`linux`]{.idx} postinstall reads it to decide which modules
to append for a new kernel. A module named there is carried for the next kernel installed into
that root.

The second listing shows the words the generated `init` reads from the kernel command line, the
line of settings the boot menu passes to the kernel. Three notes help when reading it:

- `\$` in the listing is the generator's escaping. The build script writes `init` out from a
  heredoc (a block of text inside a shell script), and the generated script has a plain `$`.
- The live path checks for `nopersist` separately, to skip the persistence store, which keeps a
  live session's changes across restarts.
- The medium scan reads `kdos.medium=` itself, to take only the medium it names.

Every word is explained in
[Command-line parameters KDOS reads](../../kdos/03-architecture/boot-and-init.md#command-line-parameters-kdos-reads):

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=770-800 pin=2d484d0f7c3e -->

The rescue helper, which every failure ends in:

<!-- kfs:include script/phases/70_image/090_initramfs.sh lines=619-705 pin=475060a6513e -->

The new kernel's initramfs and its deploy, in the `linux` postinstall:

<!-- kfs:include ports/core/boot/linux/postinstall.sh lines=183-212 pin=ebd732b12a82 -->

## Usage

### Finding the initramfs a machine boots

The file is in a different place on each kind of machine:

| Machine | File |
|---|---|
| Live medium | `boot/initrd.img` on the medium, which the running live system sees as `/mnt/iso/boot/initrd.img` |
| Installed, booted | `/boot/efi/EFI/kdos/<slot>/initramfs.cpio.gz`, where `<slot>` is the `kdos_slot=` in `/proc/cmdline` |
| Installed, in the root | `/boot/initramfs.cpio.gz` (the image's) and, after a kernel update, `/boot/initramfs-kdos.cpio.gz`; the kernel beside them is `/boot/vmlinuz-kdos` |

`/proc/cmdline` is the command line the running kernel was started with; `cat /proc/cmdline`
prints it. A slot is one of the two root filesystems, A and B, on an installed disk; see
[root slot](../../kdos/06-reference/glossary.md#root-slot).

Until a kernel update, the file in slot A's directory is a byte-for-byte copy of the root's
`/boot/initramfs.cpio.gz`, and the live medium's is the same file again.

### Looking inside

An initramfs file is one or more `cpio` archives placed end to end; `cpio` is an archive format,
like `tar`, and also the name of the tool that reads it. The layout is:

- The image's file is the uncompressed microcode archive followed by one gzip-compressed archive.
- An `initramfs-kdos.cpio.gz` has a second gzip-compressed archive after that.

GNU `cpio` (the [cpio](#port-cpio) port) stops at the end of the first archive, so on a machine
with microcode it lists only that archive. Start with that listing:

```bash
sudo cpio -t -F /boot/efi/EFI/kdos/a/initramfs.cpio.gz
```

`cpio -t` lists an archive's contents without unpacking it. The command needs `sudo` because the
ESP is mounted readable by root alone. For the same reason, let `cpio` open the file itself with
`-F` rather than redirecting it from your own shell: a redirect is opened by your shell, which is
not running as root.

On the shipped image that first listing is the `kernel/x86/microcode/` directory with
`AuthenticAMD.bin` and `GenuineIntel.bin` in it, followed by a count line such as `35184 blocks`;
the number changes with the microcode the release carries.

To list the rest:

1. Note the `N blocks` line `cpio -t` prints on standard error for the first archive.
2. Skip that many 512-byte blocks and decompress what follows:

   ```bash
   sudo dd if=/boot/efi/EFI/kdos/a/initramfs.cpio.gz bs=512 skip=N | zcat | cpio -t
   ```

   Here `dd` copies the file from block `N` onwards, `zcat` decompresses it, and `cpio -t` lists
   the result.

On a file with no microcode archive in front, the first `cpio -t` fails on the gzip header, and
`sudo zcat <file> | cpio -t` lists the archive directly.

Either listing stops at the end of the image's archive. In an `initramfs-kdos.cpio.gz`, the
modules the `linux` postinstall appended follow it as one more archive, which `cpio -t` does not
reach.

### A new kernel on an installed machine

A new kernel needs an initramfs that carries its modules, and both have to reach the ESP before
the machine can boot them. The steps below show what the package does and what is left to you:

1. Install or update the `linux` package, through `kdos update apply` or `kpkg`.
2. Its postinstall builds `/boot/initramfs-kdos.cpio.gz` in the root it installed into. When that
   root is the running system and `/boot/efi` is mounted, it runs `kdos-bootctl deploy /`, and the
   next boot uses the new pair.
3. When it installed into another root, the A/B update deploys after every package is in; see
   [A/B slots and rollback](ab-slots-and-rollback.md).
4. Check what each slot boots: `sudo kdos-bootctl status` prints the kernel version per slot.

### Using the rescue shell

The rescue shell is how you find out why a boot stopped, and sometimes how you repair it. When
`init` cannot finish, the splash (the boot animation) shows the reason and quits. A shell then
opens on `/dev/console`, the kernel's main console, with the reason printed above it.

Where that shell appears depends on the machine:

- On an installed machine `/dev/console` is `tty1`, the screen.
- When `/dev/console` is the serial line (a serial port, which carries text to another machine),
  as on the live entries or on any command line whose last `console=` is `ttyS0`, a second shell
  opens on `tty1` with the same reason. The serial line prints
  `A rescue shell is also open on tty1.` above its own prompt.

The screen tells you more than the reason:

- When no medium was found, `tty1` lists under the reason, after `Devices tried:`, each device the
  scan tried and why it was not the medium, one to a line and at most eight.
- Under a serial console, the banner on `tty1` says that the boot menu's `(verbose)` entry shows
  the boot log on this screen.
- The screen's banner ends with
  `Ctrl+Alt+Del restarts at once; run sync first if you changed a disk.`
- Every line of the banner fits 80 columns, the console's width before the framebuffer console
  takes over.

Then work through these steps:

1. Read the reason. The table in [Troubleshooting](#troubleshooting) says what each one means.
2. Look around. `PATH`, the list of directories the shell looks for programs in, is `/bin`.
   These programs are there:
   - Always: `blkid`, `mount`, `umount`, `dmesg`, `modprobe` and the coreutils `init` uses (`ls`,
     `cat`, `cp`, `dd`, `mkdir` and the like).
   - When the image carried them, as the shipped image does: `cryptsetup`, `e2fsck`, `mdadm` and
     `lvm`.

   There is no editor, no `tty` and no network tool.
3. Repair what you can: run `e2fsck` on an unmounted ext root, open a container with
   `cryptsetup open`, assemble an array with `mdadm --assemble --scan`.
4. Restart the machine: `Ctrl+Alt+Del`, or `sync; echo b > /proc/sysrq-trigger`. The initramfs
   carries no `reboot`, and `Ctrl+Alt+Del` there restarts at once with no `sync` of its own.
   `sync` writes pending changes to the disks, so run `sync` first after changing a disk.

The two shells behave differently at the keyboard. A controlling terminal is the terminal a shell
takes keyboard signals such as `Ctrl+C` from. Job control is the shell's ability to stop a running
program and to move it to the background or back.

- The shell on `tty1` has `tty1` as its controlling terminal, so job control works and `Ctrl+C`
  stops the program it runs.
- The shell on a serial `/dev/console` has no controlling terminal, so it has no job control and
  says so when it starts; `Ctrl+C` does not reach a program it runs.

`exit` opens a fresh shell, on `tty1` and on the serial line alike. The init runs every rescue
shell in a loop, because process 1 leaving it would panic the kernel with `Attempted to kill init`.
Under a serial console the `tty1` loop runs in a process of its own beside process 1's loop on the
serial line, so each screen gets its fresh shell independently.

## Tips

- `blkid` with no arguments lists every filesystem the initramfs can see, with its UUID, the
  identifier a filesystem is found by. Compare it with `root=` and `cryptdevice=` in
  `cat /proc/cmdline`.
- On an installed machine, the `KDOS <version> (verbose)` entry prints every kernel message, which
  shows a missing driver before the splash reaches the stage that needs it.
- The init, the programs and the microcode in the image's initramfs are the medium's. A kernel
  update, through `kdos update` or `kpkg`, runs the `linux` postinstall, which appends modules and
  never rebuilds that base, so the copy in a root is the one it was installed or copied from.
- `kdos doctor` warns when the mount namespace's root is not `/`, the sign of a `switch_root`
  that only chrooted; see [`switch_root`](../../kdos/03-architecture/boot-and-init.md#switch_root).

## Troubleshooting

Find the message the screen shows in the first column. The second column says what to check, and
the third how to fix it. Rows marked (live) apply to the live medium.

| What the screen says | Check | Fix |
|---|---|---|
| `Error: Root device with UUID=… not found!`, then `Disk boot failed: no root at UUID=… with /sbin/init on it` | `blkid` in the rescue shell: is the UUID there, and on which device? | A disk that is absent from `blkid` needs a driver the initramfs does not carry; add its module name to `/boot/initramfs.modules` in that root, and the next kernel the `linux` package installs there carries it. A changed UUID: record it with `kdos-bootctl set-slot <slot> <fs-uuid> [<luks-uuid>]`, where `<slot>` is `a` or `b`, and the menu's `root=` is regenerated from the boot state. On an encrypted slot give the container's UUID too: `set-slot` clears it when it is left out. On a machine with no boot state, correct `root=` in the `/KDOS` entries of `limine.conf` |
| `Error: /sbin/init not found on root device!`, then the same `Disk boot failed` line | `mount` the root by hand in the rescue shell and look at `/sbin/init` | The root is not a KDOS root, or is damaged; see [Recovering an unbootable system](recovering-an-unbootable-system.md) |
| `cryptdevice: no device for …` or `Failed to unlock …` | `blkid -t TYPE=crypto_LUKS` | A wrong container UUID on the command line or in the boot state |
| `Wrong passphrase three times. Ctrl+Alt+Del restarts and asks again.` | The keyboard layout: the prompt reads US key positions | `Ctrl+Alt+Del` gives three more tries; see [Encrypted root](encrypted-root.md#troubleshooting) |
| `ROOT FILESYSTEM HAS ERRORS - RUN e2fsck` on the splash, and the boot goes on | `e2fsck -p` left errors on an ext root | Run `e2fsck -f` on the root while it is not mounted, from the live medium |
| `Failed to find the KDOS live medium.` (live) | Is the stick still in? Did it enumerate within the scan's ten seconds? `Devices tried:` on tty1 under a serial console, or the `No KDOS media; tried:` line on the serial line or on the one screen of a verbose boot, names each device and what it was | Try another port, or the `KDOS Live (verbose)` entry, and read the serial line |
| `Failed to find the KDOS live medium.`, then `Write the whole ISO with dd, Rufus DD mode or Ventoy; copied files cannot boot.`, from a stick written as files (Rufus in ISO mode, or the ISO's files copied onto a FAT stick) (live) | `Devices tried:` on tty1 under a serial console, or the `No KDOS media; tried:` line on the serial line or on the one screen of a verbose boot, names the stick's disk and partitions as `not ISO 9660` | The scan finds the medium only as an ISO 9660 filesystem. Write the whole ISO: `dd`, Rufus in DD mode, ISO Image Writer, or a Ventoy stick in normal mode |
| `Failed to find the KDOS live medium.`, with `Cannot release /mnt/iso after <dev> — stopping the scan` before it on the serial line (live) | The scan's one mount point stayed busy | Reboot; report the device |
| `Failed to set up a loop device for system.sfs`, `Failed to mount system.sfs` or `Error: /sbin/init not found in new root!` (live) | `dmesg` in the rescue shell, for read errors on the medium | The medium was found but its system image cannot be read: write the ISO to the stick again, or use another stick |
| `Attempted to kill init` | The kernel panicked | `init` itself died: boot the `KDOS <version> (verbose)` entry and read the messages above the panic |

The stage the splash stopped on narrows it down; see
[When a boot stops](../../kdos/03-architecture/boot-and-init.md#when-a-boot-stops).

## Known gaps

These limits are recorded in the book's list of known gaps:

- [Per-slot kernels have been booted on virtual firmware only](../../kdos/06-reference/known-gaps.md#per-slot-kernels-have-been-booted-on-virtual-firmware-only),
  which includes the initramfs the `linux` postinstall appends to
- [A root filesystem on LVM has been booted only in a virtual machine](../../kdos/06-reference/known-gaps.md#a-root-filesystem-on-lvm-has-been-booted-only-in-a-virtual-machine)
- [A disk-encryption key is typed, not sealed in the TPM](../../kdos/06-reference/known-gaps.md#a-disk-encryption-key-is-typed-not-sealed-in-the-tpm)

## See also

- [The initramfs](../../kdos/03-architecture/boot-and-init.md#the-initramfs) and
  [The rescue shell](../../kdos/03-architecture/boot-and-init.md#the-rescue-shell): what `init`
  does at each stage, and why
- [A new kernel](../../kdos/03-architecture/boot-and-init.md#a-new-kernel)
- [Unlocking an encrypted root](../../kdos/03-architecture/boot-and-init.md#unlocking-an-encrypted-root),
  [Finding the root](../../kdos/03-architecture/boot-and-init.md#finding-the-root),
  [Checking the root](../../kdos/03-architecture/boot-and-init.md#checking-the-root)
- [Microcode and firmware](microcode-and-firmware.md): the microcode archive in front of the
  initramfs, and checking that it loaded
- [A/B slots and rollback](ab-slots-and-rollback.md): the slot the initramfs selects, and rolling
  an update back
- [Recovering an unbootable system](recovering-an-unbootable-system.md): every way into a broken
  machine, of which the rescue shell is one
- [Encrypted root](encrypted-root.md): unlocking at boot, and opening the root by hand
- [LVM and RAID](lvm-and-raid.md): volume groups and arrays the root can live on

<!-- book-nav -->
---

*Part XVI. System administration, chapter 398.* Previous: [397. Boot menu and kernel parameters](boot-menu-and-kernel-parameters.md) · [Contents](../README.md) · Next: [399. Microcode and firmware](microcode-and-firmware.md)
