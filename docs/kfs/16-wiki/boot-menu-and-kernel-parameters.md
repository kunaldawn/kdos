# Boot menu and kernel parameters

This page shows how to choose another entry at power-on, add a kernel parameter for one boot or for
every boot, and change the menu's countdown. Every parameter KDOS reads is listed in
[Command-line parameters KDOS reads](../../kdos/03-architecture/boot-and-init.md#command-line-parameters-kdos-reads).

## Installation

KDOS's only [boot loader]{.idx} is [Limine]{.idx}, from the [limine](#port-limine) port. It starts on both
[BIOS]{.idx} and [UEFI]{.idx} machines. The [boot menu]{.idx} is one text file, `limine.conf`, and each
medium has its own:

| File | Written by |
|---|---|
| `boot/limine/limine.conf` on the live medium | The [ISO step](../15-image/110-iso.md) of the image build |
| [`/boot/efi/limine.conf`]{.idx} on an installed machine | The installer, and after that [`kdos-bootctl`]{.idx} |

The live medium is read-only, so its file cannot be edited on a written stick. Change it for one boot
[in the menu's editor](#adding-a-parameter-for-one-boot).

On a UEFI machine the installer also adds a firmware entry named `KDOS`, with
[efibootmgr](#port-efibootmgr). The memory test entry comes from [memtest86plus](#port-memtest86plus).

## Configuration

### The installed machine's menu

The file is at the root of the [ESP](../../kdos/06-reference/glossary.md#esp), and only root can read it. The
first entry looks like this:

```text
timeout: 10
default_entry: 1

/KDOS 0.5
    comment: Start this computer (slot A, KDOS 0.5)
    protocol: linux
    path: boot():/EFI/kdos/a/vmlinuz
    module_path: boot():/EFI/kdos/a/initramfs.cpio.gz
    cmdline: kdos_slot=a bootstate=UUID=<esp> root=UUID=<root> rw console=tty0 quiet loglevel=3 vt.global_cursor_default=0
```

An encrypted install also has `cryptdevice=UUID=<container>:kdosroot` before `root=`. The menu's picture
and font are `EFI/kdos/wallpaper.png` and `EFI/kdos/font.bin`. What each file on the ESP is for is in
[What the bootloader step writes](../../kdos/04-programs/kinstall.md#what-the-bootloader-step-writes).

### What kdos-bootctl rewrites

`kdos-bootctl` writes every entry whose title starts with `/KDOS`, and `default_entry`. It does so at each
change of the [A/B]{.idx term="A/B slots"} boot state and once a boot is confirmed.

It builds all of them from the **first** `/KDOS` entry's command line:

- A word you add to the first entry reaches every `/KDOS` entry. A word you add to another entry is lost.
- `quiet`, `single`, `loglevel=` and `vt.global_cursor_default=` are set for each entry, so your own are
  dropped.
- `kdos.splash=` belongs to `kdos-bootctl splash`; see [Theming](../../kdos/02-user-guide/theming.md).

`timeout`, the memory test and any entry of your own stay as they are. The colour keys are rewritten at
each accent change; see
[Restamping an installed machine](../../kdos/03-architecture/boot-and-init.md#restamping-an-installed-machine).

### Module options

A driver built as a module takes its options from a file in `/etc/modprobe.d/`, without any change to the
menu. See [Modules and sysctl](modules-and-sysctl.md).

## Usage

### Choosing an entry

The menu counts down ten seconds. Press Up or Down to stop the countdown, choose an entry and press
Enter. Enter, Space and Right start the highlighted entry at once.

| Live medium | Installed machine |
|---|---|
| `KDOS Live` | `KDOS <version>` |
| `KDOS Live (screen reader)`: Orca speaks from the start | `KDOS <version> (verbose)`: boot messages, no splash |
| `KDOS Live (clean session)`: ignores a [persistence store](live-persistence.md) | `KDOS <version> (single user)`: a [root shell](recovering-an-unbootable-system.md#single-user-mode) |
| `KDOS Live (verbose)`: boot messages, no splash | `KDOS <version> (slot <X>)`: the [other slot](ab-slots-and-rollback.md), when it can start |
| `Memory Test (memtest86+)`, on UEFI | `Memory Test (memtest86+)`, on UEFI |

On an installed UEFI machine, other systems follow KDOS's entries. After you add or remove one, run
`sudo kdos-bootctl loaders`.

An installed machine prints everything on the screen. On the live medium the boot log goes to the serial
port too, and only `KDOS Live (verbose)` shows all of it on the screen.

### Adding a parameter for one boot

This works on the live medium and on an installed machine, and changes no file.

1. Stop the countdown, highlight the entry and press `E`.
2. Move down to the `cmdline:` line, press `End`, and add the word after a space.
3. Press `F10` or `Ctrl+X` to boot, or `Esc` to discard the edit.

Keep `kdos.medium=` on a live entry. It makes the boot use this stick and not another KDOS stick in the
same machine.

### Adding a parameter to every boot of an installed machine

1. Open the menu file as root:

   ```bash
   sudo nano /boot/efi/limine.conf
   ```

2. Add the word to the `cmdline:` line of the **first** `/KDOS` entry. Leave `kdos_slot=`, `bootstate=`,
   `cryptdevice=` and `root=` as they are: the machine does not start without the right ones.
3. Save, and run `sync`. The ESP is FAT and has no journal.
4. Reboot, and check the result with `cat /proc/cmdline`.

The other entries get the word when the boot is confirmed: after the desktop has answered for a minute, or
the login screen on a machine with no automatic login.

### Changing the countdown

Edit `timeout:` in `/boot/efi/limine.conf` as root. The value is in seconds, and `no` waits for ever. Do
not use `0`: Limine then draws no menu, and you cannot reach the verbose, single-user and memory test
entries.

Limine describes every key in `/usr/share/doc/limine/CONFIG.md`, which `sudo kdos update install --dev limine`
adds to an installed machine.

### Changing the colours

`kdos theme <accent>` changes the [accent]{.idx} of the desktop, the menu and the text consoles. Without a
desktop session, use the first command. The second only prints the lines an accent would write:

```bash
sudo kdos-bootctl theme <accent>
kdos-bootctl theme --print amber
```

## Tips

- `cat /proc/cmdline` also tells you which entry you started.
- `emergency` has no menu entry. Add it in the editor; see
  [Emergency mode](recovering-an-unbootable-system.md#emergency-mode).
- The initramfs ignores `init=` and always starts `/sbin/init`.

## Troubleshooting

**The firmware finds nothing to boot.** On UEFI, turn Secure Boot off, because Limine's loader is not
signed. Then check that `EFI/BOOT/BOOTX64.EFI` is on the ESP and that `efibootmgr` lists `KDOS`. On BIOS, a
GPT disk needs a BIOS boot partition. Both are repaired in
[Putting the boot loader back](recovering-an-unbootable-system.md#putting-the-boot-loader-back).

**The menu says `[config file not found]` or `[config file contains no valid entries]`.** `limine.conf` is
missing or empty. Put the menu back with the
[installer's repair](../../kdos/02-user-guide/installation.md#repairing-an-installed-kdos).

**The menu has Limine's own font and colours, and no picture.** `term_margin` is too large for the screen.
`kdos theme <accent>` writes the right value back; see
[The margin ceiling](../../kdos/03-architecture/boot-and-init.md#the-margin-ceiling).

**No menu appears, and KDOS starts at once.** `timeout:` is `0`. Change it in `/boot/efi/limine.conf`.

**A parameter you added is missing from `/proc/cmdline`.** It was in an entry other than the first
`/KDOS` entry, or it is a word `kdos-bootctl` sets itself.

**`kdos-bootctl theme` says `no bootloader configuration at /boot/efi/limine.conf`.** The ESP is not
mounted, or you are on the live medium. Check with `findmnt /boot/efi`. The consoles were recoloured all the
same.

## Known gaps

- [Secure Boot is not supported](../../kdos/06-reference/known-gaps.md#secure-boot-is-not-supported)
- [32-bit UEFI is built and has never been booted](../../kdos/06-reference/known-gaps.md#32-bit-uefi-is-built-and-has-never-been-booted)
- [Per-slot kernels have been booted on virtual firmware only](../../kdos/06-reference/known-gaps.md#per-slot-kernels-have-been-booted-on-virtual-firmware-only)

## See also

- [Limine and the kernel command line](../../kdos/03-architecture/boot-and-init.md#limine-and-the-kernel-command-line)
- [kdos-bootctl](../../kdos/04-programs/kdos-command.md#kdos-bootctl): every command
- [Recovering an unbootable system](recovering-an-unbootable-system.md)
- [The initramfs and the rescue shell](initramfs-and-rescue.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 401.* Previous: [400. Users and groups](users-and-groups.md) · [Contents](../README.md) · Next: [402. The initramfs and the rescue shell](initramfs-and-rescue.md)
