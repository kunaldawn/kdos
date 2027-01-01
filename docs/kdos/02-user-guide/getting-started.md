# Getting started

This chapter takes you from a download to a running KDOS desktop. You need to be able to type
commands in a terminal. You do not need to know anything about KDOS itself.

It covers getting the live ISO from the releases page and checking it, booting it in a virtual
machine or from a USB stick, the live session, keeping a live session's changes, installing to a
disk and the first commands to try. Its last section is for developers: building the ISO yourself
from the source repository.

If you want to know what KDOS is before you try it, read [Why KDOS](../01-philosophy/why-kdos.md)
and [How KDOS differs](../01-philosophy/how-kdos-differs.md) first. The installer has a chapter of
its own, [Installation](installation.md).

The desktop you arrive at is KDE Plasma 6.8 with the core KDE applications. Like everything else on
the medium, it is compiled from KDOS's own recipes (the build instructions KDOS keeps for each piece
of software), and it wears the KDOS look. [The desktop](desktop.md) describes it as KDOS ships it.

The chapter follows these steps in order:

1. Download the ISO and check it.
2. Boot it in a virtual machine to see that it works.
3. Write it to a USB stick.
4. Boot the stick and arrive at the desktop.
5. Optionally, create a persistence store so that a live session keeps its changes.
6. Install to a disk.
7. Try the first commands on the running desktop.

## What the ISO carries

A release is a live ISO. An ISO is a disc image: one file that holds the contents of a whole disc.
A *live* one starts a complete KDOS desktop from a USB stick or a DVD without installing anything,
so you can try KDOS before it touches your disk. You install KDOS from that same desktop.

The ISO carries the *base*, the set of software every KDOS machine has:

- the Plasma session and Discover, the software centre;
- the core KDE applications: Konsole, Dolphin, Kate, Okular, Gwenview, Ark, Spectacle, KCalc,
  Elisa, KDE Connect, Partition Manager, Yakuake and ISO Image Writer, with the KIO workers and
  thumbnailers they use;
- the everyday programs beside them: Haruna (the video player), KolourPaint, Skanpage, Filelight,
  KFind, KCharSelect, KClock and KWalletManager, and VLC, which Calligra plays sound through;
- Firefox ESR, the web browser;
- applications to work and play with: Calligra (Words, Sheets and Stage), GIMP, Kdenlive, Kwave,
  Kamoso (the webcam), KTorrent, eight KDE games (KPatience, KMines, KSudoku, KMahjongg, KBlocks,
  KBreakout, KNetWalk and Kapman), Luanti, and the emulators RetroArch, with five cores, Stella
  and DOSBox Staging, which come with no games;
- the Orca screen reader and BRLTTY for braille displays;
- networking, printing and scanning;
- the *box stack*, the container tools boxed applications run on;
- Python and Perl, every KDOS tool and the KDOS book.

Some software is not on the ISO and comes as a *group*, a named set of programs you install with
one command:

- **A compiler.** The ISO carries none. The toolchain (the compiler and the tools around it) is the
  `build-tools` group: `sudo kdos update install build-tools` installs a working `cc` with the C
  library's and the kernel's headers. The command needs `sudo` because it changes the system.
- **Chinese, Japanese and Korean input methods.** These are the `lang-zh`, `lang-ja` and `lang-ko`
  groups.
- **LibreOffice and Thunderbird.** These are the `everyday` group.
- **The larger free games.** These are the `games` group.

Everything else is one download away, in three ways.
[Applications](applications.md#where-applications-come-from) describes them in full:

| Way | What it is |
|---|---|
| Native, prebuilt | Any other of the about 2,400 ports, compiled for the release and downloaded from its signed package host, the *binhost*: KDE Gear (all but five modules that cannot run here), LibreOffice, Krita, Blender, Thunderbird, Wine and the rest, one at a time or in groups |
| Native, built on this computer | The same port compiled on the machine from its recipe |
| Boxed | A Debian application from KDOS's catalogue, built on demand into a rootless container of its own (a *box*) |

A *port* is KDOS's recipe for one piece of software. A *container* is a fenced-off area in which a
program runs with its own set of files, and a *rootless* one needs no administrator rights to run.

Every program on the ISO and in the binhost was compiled from KDOS's recipes. The exceptions are a
short, named list: firmware, bootstrap seeds, compiled font files, data with no other source form
and built JavaScript (see
[What is not built from source](../01-philosophy/why-kdos.md#what-is-not-built-from-source)).

## Download

The current release is on the [releases page](https://github.com/kunaldawn/kdos/releases/latest)
of `kunaldawn/kdos`, marked **Latest**. To try KDOS you need the ISO and `SHA256SUMS`, the file you
check it against. The page carries these files:

| File | What it is |
|---|---|
| `kdos-<tag>.iso` (for example `kdos-v0.3.iso`), or `kdos-<tag>.iso.part01`, `.part02`, … | The live ISO, named by the release's tag. GitHub holds no file of 2 GiB or more, so a larger ISO is cut into parts |
| `SHA256SUMS`, `SHA256SUMS.sig` | `SHA256SUMS` lists the checksums of the whole ISO and each of its parts, `sources.sha256`, the recipe tree, the update index, their two signatures and the release key. `SHA256SUMS.sig` is that list's signature by the release key. The list does not cover its own signature, or the book files below, which are attached after it is made |
| `kdos-release.pub` | The public half of the release key, key id `ccb53bac7fdba3cd` |
| `kdos-ports.tar.xz`, `kdos-ports.tar.xz.sig` | The release's recipe tree and its signature: what `kdos update fetch` installs as `/ports` |
| `kdos-update.idx`, `kdos-update.idx.sig` | The signed index of where the release's prebuilt packages and update image are |
| `sources.sha256` | Every upstream source file the release's recipes name, by hash |
| `kfs.pdf`, `kfs-html.tar.zst` | *KDOS from Scratch*, the book of how every part is built, attached by the books workflow a few minutes after the release is published |

Beside the release you will see pre-releases named `binhost-<tag>-NN` and `image-<tag>`. They hold
the release's prebuilt packages and its update image. You do not download them by hand: a KDOS
machine finds them through the release's signed index. The `sources-<N>` pre-releases are the
archive of upstream sources the build uses.

### Joining an ISO that comes in parts

Some releases carry the ISO in parts (`.part01`, `.part02` and on, and no whole `kdos-<tag>.iso`).
For such a release, download every part and join them in order:

```sh
cat kdos-<tag>.iso.part?? > kdos-<tag>.iso
```

Run this only for a release in parts. The shell empties `kdos-<tag>.iso` before `cat` reads
anything, so on a release with one whole ISO it destroys the file you downloaded.

### Checking the ISO

A *checksum* is a short fingerprint worked out from a file's contents. If the download was damaged
or altered, its fingerprint differs from the one in the list. Check the ISO with the command below,
which takes the ISO's line from the list and checks the file against it. It works with every
Linux's `sha256sum`, BusyBox's among them:

```sh
grep ' kdos-<tag>.iso$' SHA256SUMS | sha256sum -c
```

It must print `kdos-<tag>.iso: OK`, with the tag, for example `kdos-v0.3.iso: OK`.

A checksum list downloaded beside the file proves only that the two agree, not who made them. Its
signature, `SHA256SUMS.sig`, proves the release key made it. To check that on a machine that does
not run KDOS, download `SHA256SUMS.sig` and `kdos-release.pub` too, and check the signature with
OpenSSL 3 and `xxd`:

```sh
cut -d' ' -f2 kdos-release.pub | xxd -r -p | sha256sum | cut -c1-16     # must print ccb53bac7fdba3cd
{ printf 302a300506032b6570032100; cut -d' ' -f2 kdos-release.pub; } | xxd -r -p > kdos-release.der
awk '$2=="ccb53bac7fdba3cd"{print $3}' SHA256SUMS.sig | xxd -r -p > SHA256SUMS.sig.bin
openssl pkeyutl -verify -pubin -keyform DER -inkey kdos-release.der -rawin \
    -in SHA256SUMS -sigfile SHA256SUMS.sig.bin
```

What each line does:

- The first line prints the id of the key in `kdos-release.pub`. It must be the one in the table
  above.
- The second line wraps the raw Ed25519 key in the header OpenSSL reads.
- The third line takes that key's signature out of `SHA256SUMS.sig`.
- The last command prints `Signature Verified Successfully` when the signature matches.

On a machine already running KDOS there is a shorter way.
[`kdos verify`](../04-programs/kdos-command.md#kdos-verify) `kdos-<tag>.iso` checks the list and
its signature against the release key the system trusts.

### What you need to run it

To use the ISO you need:

| Need | Notes |
|---|---|
| An x86-64 machine with UEFI or BIOS firmware | Secure Boot must be off: KDOS's boot loader is unsigned and KDOS enrols no keys (see [Known gaps](../06-reference/known-gaps.md#secure-boot-is-not-supported)) |
| 4 GB of memory | The live system runs from memory, so what you install on it takes memory too |
| A USB stick at least as large as the ISO | Writing it erases the whole stick. The release page gives the ISO's size |
| A network, for anything outside the base | Native ports and boxed applications are downloaded when you install them |
| A target disk for an installed system | It holds two copies of the system and your home; the installer's Welcome page reports the *install size*, and the Disk page offers only disks large enough (see [Installation](installation.md#before-you-start)) |

An x86-64 machine is an ordinary 64-bit Intel or AMD computer. The *firmware* is the small program
built into the computer that starts it; UEFI is the modern kind and BIOS the older one. Secure Boot
is a firmware setting that refuses to start software not signed with a key the firmware trusts.

## Try it in a virtual machine first

A virtual machine is a pretend computer that runs in a window on the one you already use. Booting
the ISO in one lets you see KDOS work before you write a stick or change a disk.

KDOS is developed and tested in QEMU with KVM, which virt-manager and GNOME Boxes drive as well.
Whichever you use, give the machine 4 GB of memory and UEFI or BIOS firmware.

With QEMU itself, you also need OVMF, the UEFI firmware for virtual machines. The commands below
use the path Debian and Ubuntu install it to. The first makes an empty virtual disk, and the second
starts a machine with the ISO in its virtual DVD drive:

```sh
qemu-img create -f qcow2 kdos.qcow2 192G     # sparse: it uses only what is written
qemu-system-x86_64 -enable-kvm -cpu host -smp 4 -m 4G \
    -bios /usr/share/ovmf/OVMF.fd -cdrom kdos-<tag>.iso \
    -drive file=kdos.qcow2,format=qcow2 -device virtio-vga -device virtio-net-pci,netdev=n \
    -netdev user,id=n -usb -device usb-tablet
```

QEMU opens a window, and the KDOS boot menu appears in it.

`-cpu host` gives the guest your own processor. That has been soaked on one AMD processor and on
no Intel one; see
[Known gaps](../06-reference/known-gaps.md#-cpu-host-has-been-soaked-on-one-amd-processor-only).

Other distributions keep OVMF elsewhere: Arch at `/usr/share/edk2/x64/OVMF.4m.fd`, Fedora under
`/usr/share/edk2/ovmf/`. Where only the split code file is installed, replace `-bios <file>` with
`-drive if=pflash,format=raw,readonly=on,file=<path>/OVMF_CODE.fd`.

The disk is only needed to try the installer. If you have a clone of the repository, `make run`
boots the ISO the build wrote in the same way, and `make rundisk` boots the disk once you have
installed to it (see [Running the result](../05-developer/developing.md#running-the-result)).

### Graphics and Phosphor mode

A plain `virtio-vga` adapter gives the guest no hardware graphics acceleration. KWin, the
compositor (the program that draws the windows on the screen), then runs on Mesa's software
renderer, which draws with the processor alone. The desktop works.

*Phosphor mode*, KDOS's optional CRT look, cannot be turned on there. Its full-screen effect
refuses software rendering, because a pass over every pixel of every frame would take the whole
processor. A guest with hardware OpenGL through virgl runs it; `make run-hw` boots the ISO that way
from a clone. See [Phosphor mode](theming.md#phosphor-mode).

### Screen locking and sleep

In a virtual machine the screen does not dim, blank or lock by itself, and the guest does not go to
sleep. When the session finds it is a guest, KDOS puts a set of virtual-machine defaults in front
of its usual ones (see [Locking, idle and power](desktop.md#locking-idle-and-power)).

On QEMU's `virtio-vga` the Sleep action is not offered at all. A virtio-gpu driver without suspend
hooks left the console and a restart hanging after a resume, and no resume has yet been measured on
the kernel's current driver, which has them.

### VirtualBox and other virtual machines

On VirtualBox 7, a few settings matter:

- **Choose the type by hand** in the New VM wizard: **Linux**, version **Other Linux (64-bit)**.
  VirtualBox cannot identify the ISO and guesses from the machine's name. A name containing `DOS`,
  such as `KDOS`, picks its DOS type, a 32 MB machine with no 64-bit mode.
- **Give it 4096 MB** of memory.
- **Keep the VMSVGA graphics controller.** VBoxVGA and VBoxSVGA leave the desktop frozen on the
  session splash or black.
- **Give a SATA controller no more ports than it has devices.** One made with
  `VBoxManage storagectl --add sata` has 30, and probing the empty ones adds about 25 seconds to
  the boot.
- EFI is optional.
- Turn on 3D acceleration for Phosphor mode.

The medium carries VirtualBox's guest tools, so there is no Guest Additions CD to insert. With
them:

- the screen follows the window;
- a shared folder marked *Auto-mount* appears under `/media`;
- the clipboard is shared once *Devices → Shared Clipboard* is set to *Bidirectional*.

Under QEMU with a SPICE display and under VMware, the medium's guest tools start on their own too.
More is in
[Virtual machines](../../kfs/16-wiki/virtual-machines.md#running-kdos-on-virtualbox).

### When the machine has too little memory

A machine with too little memory stops right after the boot menu. The boot loader prints
`PANIC: High memory allocator: Out of memory` or `PANIC: linux: Failed to allocate memory for
kernel` and a stack trace. QEMU's default of 128 MiB does this, which is why the command above
passes `-m 4G`.

A machine with enough memory to boot, but clearly less than the 4 GB the table asks for, shows a
failed `MEMORY` stage on the boot splash, naming how much it has, and boots on. The installer's
Welcome page says the same. In a virtual machine with 2 GB, the live session and an installed
system both reached the desktop and ran a browser with four applications beside it. With 1.5 GB
the desktop came up, and the memory guard closed the browser to keep it answering. Less than that,
and physical hardware under 4 GB, have not been measured; see
[Known gaps](../06-reference/known-gaps.md#a-machine-under-the-memory-minimum-has-been-measured-only-in-a-virtual-machine).

## Write the medium

To boot a real computer you write the ISO to a USB stick. The ISO is a hybrid image, which means
the one file works on a stick and on a disc alike. Write it to the stick as a raw byte stream,
replacing `/dev/sdX` with the device name of your stick. Everything on that device is lost, so
check the name before you press Enter. The command needs `sudo` because it writes to a whole
device:

```sh
sudo dd if=kdos-<tag>.iso of=/dev/sdX bs=4M status=progress conv=fsync
```

`dd` shows its progress as it copies and returns to the prompt when the stick is written. Turn
Secure Boot off in the firmware before booting the stick.

Other ways to write it:

- **On Windows or macOS**, any tool that writes a raw disk image does the same (Rufus in DD mode,
  balenaEtcher).
- **A Ventoy stick** boots the ISO copied onto its data partition: choose **Boot in normal mode**
  in Ventoy's menu.

**For a machine with no network**, a release can also carry every prebuilt package. Use either form:

- **Application volumes**, `kdos-apps-<tag>-01-of-NN.tar` onwards, go on a second stick as they
  are, in a folder named `kdos-apps` or at its top. Any format works, the FAT32 most sticks come in
  included. The stick you wrote the live ISO to takes no files. On KDOS, plug the stick in and open
  it in the file manager. Then Refresh in Discover, or run `sudo kdos update install <name>`. For
  the installer, open the stick before you start it.
- **The full offline ISO** is the live ISO with the packages on it, and is written to a stick the
  same way. It comes in parts that you join first, with the commands in the release notes.

Both hold the packages of one release and install only on that release. `LICENCES.txt` on them says
where the sources are and which packages you may not sell.

A stick that holds copies of the ISO's files does not boot. Rufus's ISO mode makes such a stick,
and so does a copy onto a FAT stick. Limine and the kernel start, and the boot stops at "Failed to
find the KDOS live medium." with a line saying to write the whole ISO.

The stick must be at least as large as the ISO. The same image boots four ways: with BIOS or UEFI
firmware, from an optical drive or from a stick. It carries two El Torito boot records for optical
drives, one for each firmware (El Torito is the standard for bootable discs). For a stick it
carries a partition table with an EFI System Partition (the small partition UEFI firmware starts
from) plus BIOS boot code in its first sector. The `dd` above is therefore the whole job: there is
no separate step to make the stick bootable.

On a machine already running KDOS, ISO Image Writer does the same from a window. Two things to
know about it:

- It does not list the stick a live session is running from. A Ventoy stick is listed, but
  writing to it is refused because it is in use.
- It says "Could not find the key to verify the ISO image" for a KDOS image. Check the image with
  `kdos verify kdos-<tag>.iso` instead, which checks it against the release's signed `SHA256SUMS`.

The ISO fits a DVD too. Burn it as a disc image, not as a file on a data disc: on Linux,
`growisofs -dvd-compat -Z /dev/sr0=kdos-<tag>.iso`; on Windows, the ISO's **Burn disc image**
menu entry.

### Copying a working stick

Once you have one working stick, a running KDOS system can copy itself to another without a second
computer:

```sh
sudo kdos clone            # list the devices it may write to
sudo kdos clone /dev/sdb   # copy this boot medium onto /dev/sdb
```

`kdos clone` takes several precautions for you:

- It takes the image's length from the image itself rather than from the device, so a small image
  on a large stick copies only the image.
- It refuses the medium it booted from and any device that is mounted or named in `/etc/fstab`.
- When `f3probe` is installed, it tests the target for a counterfeit capacity first.
- After the copy it verifies the target by reading it back with the page cache dropped, so the
  check reads the stick itself and not a copy held in memory.

Its options are `--yes`, which skips the confirmation, `--no-probe` and `--no-verify`, which skip
the two checks, and `--source <path>`, which clones an image file or another device instead of the
boot medium. See
[Copying and rebuilding the medium](administration.md#copying-and-rebuilding-the-medium).

## Boot

Select the stick in your firmware's boot menu and the KDOS menu appears. KDOS boots on BIOS and
UEFI alike through the [Limine](https://limine-bootloader.org/) bootloader, so the menu looks the
same either way.

The menu counts down for ten seconds and then boots the first entry, so an ordinary boot needs no
keystroke. Press Up or Down during the countdown to stop it; the menu then waits for you to
choose. Enter, Space and Right boot the highlighted entry at once, even during the countdown.

| Entry | Boots |
|---|---|
| KDOS Live | The normal live session |
| KDOS Live (screen reader) | The same, with the Orca screen reader speaking from the start of the session (the kernel argument `kdos.screenreader`). It is the second entry: press Down once, then Enter, before the countdown ends |
| KDOS Live (clean session) | The same, ignoring the persistence store for one boot (the kernel argument `nopersist`) |
| KDOS Live (verbose) | The same, with no splash: every kernel message and every line of the boot scrolls by on the screen (`loglevel=7` in place of `quiet loglevel=3`, and the screen named last of the consoles) |
| Memory Test (memtest86+) | memtest86+ instead of the kernel. UEFI only: the entry is hidden on a BIOS boot, and absent from an image built without the memtest86+ port |

A *kernel argument* is a word the boot menu passes to the Linux kernel to change how it starts.

Every KDOS Live entry names both `console=tty0` and `console=ttyS0,115200n8`, so kernel messages
also reach a serial line, at 115200 baud, 8 data bits, no parity and one stop bit. A serial line is
a plain text connection to another computer, useful when the screen shows nothing.

### Reading the splash

What you see during boot is the KDOS splash, drawn directly to the screen. It shows:

- the KDOS mark, a penguin, fading in;
- under it, the release it boots (`Kool Desktop Operating System 0.3`, in the form `kdos version`
  gives);
- a progress bar with the name of each stage as it starts.

With Phosphor mode on it plays a CRT power-on instead (see
[Phosphor mode](theming.md#phosphor-mode)).

The boot has two parts. The initramfs, the small early filesystem the kernel starts from, runs the
first stages. The service scripts of the real system run the rest. The bar does not move backwards:
the first 15% is the initramfs's and the rest the service scripts'.

If a boot stops, the last stage named tells you where:

| Stage | If it stops here |
|---|---|
| `DEVICE MANAGER` | udev did not come up |
| `RAID` | Software RAID assembly. Shown only when `mdadm` is in the initramfs; finding no array is normal |
| `FILESYSTEM MODULES` | Loads the loop, ISO 9660, squashfs and overlay modules. This stage never stops the boot itself: a module it could not load shows up as a failure at `SYSTEM IMAGE` or `OVERLAY ROOT` |
| `BOOT SLOT` | An installed system reads its boot state from the EFI System Partition. It waits up to ten seconds for that partition, and when it cannot read the state it keeps the root named on the kernel command line, so this stage does not stop the boot |
| `VOLUME GROUPS` | An LVM volume group would not activate. Not fatal by itself; the root lookup says whether the root was in it |
| `UNLOCKING` | The encrypted root's passphrase was refused three times |
| `ROOT DEVICE` | An installed system's root partition did not appear within ten seconds |
| `BOOT MEDIA` | No device carrying the KDOS image appeared within ten seconds |
| `SYSTEM IMAGE` | The system image on the medium would not mount |
| `MOUNTING ROOT`, `OVERLAY ROOT` | The installed root filesystem, or the live overlay, would not mount |
| `SWITCHING ROOT` | The handover to the real root failed |
| `MEMORY` | Shown only on a machine with less than 2.75 GiB of memory, marked `FAIL` with the size in the stage's name, such as `MEMORY 442 MIB, NEEDS 4 GB`. A 4 GB machine reports 2.9 to 3.8 GiB, depending on what its firmware and graphics keep back, and passes. The boot carries on; see [When the machine has too little memory](#when-the-machine-has-too-little-memory) |
| `MOUNTING FILESYSTEMS` onward | The boot is in the service scripts, and the failing service names itself: its stage is marked `FAIL`, and the last lines of its output appear under `WHY:`. Both stay on the splash for the rest of the boot, so you can photograph them |

![The boot splash during the service scripts, with the progress bar and the current stage](../../screenshots/boot-splash.png)

When the initramfs cannot continue, it does not reboot. It shows the reason on the splash, then
leaves you at a shell on the first console (`tty1`) with the reason printed above it, so you can
look around. The screen also says that `Ctrl+Alt+Del` restarts the computer at once, and to run
`sync` first if you changed a disk, so that the change is written before the restart. The serial
line gets a shell too, beside the full boot log.

The progress bar stops one segment short of full, so a boot does not show 100% before it has
finished. It fills only on a boot that ends at a text console. A boot that ends at the login
screen hands over at that hold. [Boot and init](../03-architecture/boot-and-init.md) describes
what happens at each stage.

## Log in

The live medium logs in by itself, so you arrive at the desktop without typing anything. An
installed machine shows the login screen and asks for a password, unless it was installed with
automatic login (see [6. Accounts](installation.md#6-accounts)).

The boot, the login and the desktop read as one continuous start:

- When the service scripts have finished, the splash holds its last picture until it hands the
  screen to the login screen, SDDM, in the KDOS look.
- After the login, Plasma's own splash, KSplash, shows the same penguin in the same place while
  Plasma starts.
- KSplash's bar picks up where the boot splash's stopped, at 99%, one segment short of full,
  rather than starting again.

The image ships one human account:

| | |
|---|---|
| User name | `kdos` |
| Password | `kdos` |
| Groups | `wheel` (which grants `sudo` and the administrator's actions in System Settings), plus `tty`, `dialout`, `audio`, `video`, `cdrom`, `render`, `input`, `kvm`, `users`, `lpadmin` and `brlapi` (which lets Orca and other programs write to a braille display through BRLTTY) |

On the live image the root password is also `kdos`. Root is the administrator account. The
[installer](installation.md) asks for your own user name and password, locks the root account by
default, and does not carry the live image's root password over to the installed system.

Linux has several *consoles*, separate screens you switch between with the keyboard. They are named
`tty1`, `tty2` and so on; `ttyS0` is the serial line. They are laid out like this:

| Console | What it gives you |
|---|---|
| `tty1` | The login screen, and the desktop of an automatic login |
| `tty2` | An ordinary text login prompt: the recovery console |
| `tty3` and on | A desktop started from the login screen takes the next free console, normally `tty3` |
| `ttyS0` | On the live medium, root logged in on the serial line, with no password. An installed system asks for a login there |

To switch between them from the desktop:

- `Ctrl+Alt+F2` reaches the recovery console;
- `Ctrl+Alt+F1` returns to the login screen, or to the desktop when it was an automatic login;
- `Ctrl+Alt+F3` returns to a desktop the login screen started.

At a text console, `Alt+F1` to `Alt+F3` do the same.

### How the desktop starts

This section is for readers who want to know what runs between the boot and the desktop. You can
skip it and still use KDOS.

`/etc/inittab` gives `tty1` to `kdos-dm`, which starts SDDM once the boot scripts have finished.
SDDM's login screen (its *greeter*) runs on KWin, with no X server anywhere on the path. When you
log in, SDDM runs the KDOS session wrapper as you. The wrapper reads your login shell's profile,
checks that your session bus answers, and starts Plasma. The session bus is the channel the
programs of one login use to talk to each other.

If SDDM cannot start, or exits three times within a minute, `kdos-dm` puts a text password prompt
on `tty1` instead, so the machine can still be repaired. That prompt does not log anyone in
automatically. SDDM is tried again when you log out of the prompt, unless it exited three times
in the last minute, in which case the prompt comes back until that minute has passed.
`tty2` is a plain text login whatever `tty1` does.
[Boot and init](../03-architecture/boot-and-init.md#the-console) describes the console and the
handover, and [The session](../03-architecture/session.md) everything that starts after the login.

A text-console login opens with the KDOS banner, drawn one line of pixels at a time. Only the
first shell of a terminal prints it (`SHLVL` 1): a nested shell, or a shell inside a container,
does not repeat it. Any keypress skips the rest of the animation, and setting `KDOS_NO_ANIM` prints
it without one.

![The KDOS banner at a text-console login](../../screenshots/tty-banner.png)

The text console uses the KDOS console font, `ter-kdos32n`, at 16x32 pixels, in the colours of the
machine's accent (see [The boot menu, the splash and the text consoles](theming.md#the-boot-menu-the-splash-and-the-text-consoles)).

### The first session

The first login of an account opens Welcome Center on the KDOS tour. The tour introduces the
system and lets you set it up to your taste. Its nine pages cover:

- accessibility;
- the look: the accent colour, light or dark, Phosphor mode, Night Light and reduced motion;
- the *desk*, how the panels are laid out (see [The desks](desktop.md#the-desks));
- your system: the versions in its system slots, and how an update reaches it;
- Keys: the keyboard shortcuts;
- privacy and the network;
- help and the offline library;
- a first-run checklist;
- **Make It Yours**, the groups of programs KDOS offers, and Discover and boxes for the rest.

In December a tenth page, **Holiday Look**, offers the winter wallpaper, sounds and snow; see
[kdos season](../04-programs/kdos-command.md#kdos-season).

Every choice on the tour takes effect at once and can be changed later.

#### Make It Yours

Make It Yours lists the groups (everyday apps, games, office, graphics, the KDE collections,
Chinese, Japanese and Korean input, and more), each with what it downloads. Tick some and press
**Install**. After you give your password, each is downloaded ready-made, one at a time.

Under the groups, the page points to Discover for everything else. It also says what ports, packs
and boxes are and what a box may touch, and opens the Boxes settings page.

The page needs the release's package list before it can show sizes or offer anything to install,
so it fetches the list as it opens. Two things can stop it:

- **No network.** The fetch finds nothing and the page says so. Connect with **Connect to a
  Network…**, then press **Look Again**.
- **No package host can be found for this release.** This happens when the last refresh found
  none, when the recipe tree published online is older than this computer's, or when the computer
  has one system slot (one copy of the system on its disk, not the default two), whose refresh
  takes no newer tree. The page then says that no group can be installed ready-made and offers
  only Discover, which can build programs on this computer.

Make It Yours is the last KDOS page; Plasma's own **Enjoy It!** page follows it and ends the tour.

#### The tour on the live medium

On the live medium the tour opens at every login, on a page with a large **Install KDOS** button,
and two more pages are added. **This Computer** lists the parts of the machine, its Wi-Fi, sound,
camera and the rest, and says whether each works with KDOS, so you know before you install.
Another page offers to keep the session's changes on the stick. Starting Welcome Center again from
the application launcher opens the same live tour, with all three pages. Its Privacy page says the
live session keeps no wallet.

#### What's New and the release notes

**What's New** is not part of the tour. It shows the release notes of the version now running. It
opens by itself at most once per version, when the version running differs from the one this
account was last shown:

- **After an update**, it shows the new notes and says which version KDOS was updated from.
- **After you go back by hand** from a newer version this account had used, it says `KDOS went
  back to <version>; <newer>, in the other slot, did not start or was not kept.`

It waits until the login is confirmed, about a minute in, once the desktop has stayed up. A boot
that is not confirmed may be rolled back at the next start, so it shows nothing. It does not open:

- at an account's first login, a fresh install's included, which records the version running,
  since nothing was updated;
- on the live medium;
- after an update that did not start. This account was never shown the newer version, so the
  version running is the one it already recorded. `kdos update notes` then begins `KDOS
  <version>, went back from <newer>`, and the page shows the same sentence when you open it.

To read the notes at any other time, open **Release Notes** in the application menu (type `release
notes` there or in KRunner), or run `kdos update notes`. Release Notes opens the same page, as
`plasma-welcome --pages 90-WhatsNew.qml`. What it shows depends on where you are:

- **On a fresh install** it names the version running and points at System Settings → System
  Versions, which shows the versions on this computer.
- **On the live medium** it names only the version running and says it is running from the live
  medium, with no System Versions button, since the live medium has no system slots.
- **While the tour is open**, Release Notes brings the tour's window forward with the notes over
  it, and **Back** returns to the tour.

## Adding software to the live session

You can install software in a live session the same way as on an installed machine. It goes into
the session's writable layer, the place where the live system keeps everything that changes. That
layer is memory unless the session has a persistence store (see
[Keep what you change](#keep-what-you-change)).

A native port comes from the release's binhost. The first install takes the binhost's signed
index, the list of what it holds:

```sh
kdos update groups                       # every group, whether it is installed, and its download
sudo kdos update install krita           # one port, prebuilt
sudo kdos update install office          # a group: LibreOffice, Calibre, TeXstudio and Xournal++
```

The first command only reads, so it needs no `sudo`. The other two change the system, so they do.

Discover does the same from a window. It lists the catalogue's boxed applications beside the
native ports, each labelled by how it installs: *Prebuilt*, *Built from source*, *Box app* or
*Pack*.

Memory is the limit in a live session:

- What a live session installs takes memory, and without a persistence store it is gone at the
  restart.
- The downloaded package files take memory only while they install: on the live medium each one is
  deleted once it is installed.
- An install whose downloads do not fit in the room left is refused before anything is downloaded,
  naming what it needs and what is free.

[Applications](applications.md) describes the three ways to get software.

## Keep what you change

A live session's changes are held in RAM and are gone when the machine powers off. To keep them,
create a *persistence store*. This is an ext4 filesystem labelled `KDOS_PERSIST`, which the
initramfs uses as the writable layer of the live system instead of RAM. (ext4 is the usual Linux
filesystem, the format a partition is given so that it can hold files.)

```sh
sudo kdos persist create            # on the stick you booted from
sudo kdos persist create /dev/sdb   # on another device
kdos persist                        # does a store exist, and is this session using it?
```

The live Welcome tour's persistence page runs the same command, and lets you pick another USB stick
when one is plugged in.

What `kdos persist create` does:

- It adds one partition in the free space after the last partition on the device, by default the
  stick you booted from.
- Nothing already on the device is moved or rewritten; a blank stick is given a partition table
  first.
- It asks you to type `yes` before it writes; `--yes` skips the question.
- It refuses to make a second store when one already exists.

A new store is used from the *next* boot, not the one that created it. `kdos persist` reports
whether the running session is writing to it.

### Where a store can live

A DVD cannot hold changes, and neither can a Ventoy stick, whose KDOS is a file inside Ventoy's own
partition. Started from a DVD, or from a Ventoy stick under UEFI or BIOS, `kdos persist` says so,
and `kdos persist create` refuses the boot medium. Either way, `kdos persist create` and the
Welcome page need another USB stick or a disk to put the store on, named as
`sudo kdos persist create /dev/sdX`.

The store is found by its label rather than by a device name. It can therefore equally live on a
second stick or an internal disk, and it keeps working when USB devices come up in a different
order.

`kdos persist create` makes the store ext4. A store made by hand may use another Linux filesystem,
with these limits:

- **Not NTFS.** overlayfs, the kernel feature that stacks the writable layer over the read-only
  system, cannot use NTFS as its writable layer. The initramfs refuses such a store by name, which
  `kdos persist` reports as `refused`.
- **Not FAT or exFAT.** Neither can carry the 12-character label at all, so a store on either is
  never found.

### When a change breaks the desktop

If a change ever stops the desktop coming up, the **KDOS Live (clean session)** menu entry ignores
the store for one boot without deleting it. From that session, remove the bad change:

```sh
sudo kdos persist reset --home     # forget the changes to home directories
sudo kdos persist reset --system   # forget everything else, keeping home directories
sudo kdos persist reset            # forget everything the store holds
```

`reset` refuses while the running session is writing to the store, which is why you run it from
the clean session.

## Install to disk

A live session is enough to try the desktop, and boxed applications from the catalogue install
there too. It keeps less of what they write than an installed system does:

- **A catalogue install** works on a live session: the container engine's storage uses
  `fuse-overlayfs`, which can stack its layers on the live system's own overlay. What it builds is
  written under your home directory, which is held in memory and lost at power-off unless the
  session has a persistence store.
- **A box composed from an imported pack** is worse off. (A *box* is the rootless container an
  application runs in; see [Packs and boxes](../03-architecture/packs-and-boxes.md).) The kernel
  will not stack the box's writable layer on the live overlay, so that layer is always in memory,
  persistence store or not (see
  [A live session cannot create a persistent box](../06-reference/known-gaps.md#a-live-session-cannot-create-a-persistent-box)).

An installed system keeps both. It also boots faster. By default it is laid out for A/B updates:
the disk holds two copies of the system, called root slots. An update is written to the slot that
is not running, and a boot that fails returns to the one known to work (see
[A/B root slots](installation.md#ab-root-slots)).

### Starting the installer

Start the installer from the **Install KDOS** icon on the live desktop, the Welcome tour's live
page or the application launcher (Kickoff). It is a window that asks for the time zone, the
keyboard, the disk, encryption, your account, the look and the applications. It then shows what it
will do, and does it.

The same installer runs full-screen on a text console, a serial line or unattended from an answer
file:

```sh
sudo kinstall
```

The installer partitions a disk, copies the system, writes the bootloader and creates your
account. It also offers groups of applications of two kinds (see
[Installation, 8. Applications](installation.md#8-applications)):

- **KDOS applications**, the native groups, are downloaded prebuilt from the release's binhost into
  the new system while it installs. That needs a network. Without one, or when a download fails,
  the choice is recorded on the new disk and the install goes on; once the machine is online,
  `sudo kdos update install --pending` installs it, or `su -c 'kdos update install --pending'`
  with root's password from an account that is not an administrator.
- **Boxed applications**, the catalogue's groups, are recorded on the new disk, and your first login
  there offers to build them, or you install them from Discover.

The installer is described in full in [Installation](installation.md), and the program itself in
[kinstall](../04-programs/kinstall.md).

## First things to try

Open a terminal with `Meta+Return` or `Ctrl+Alt+T` (Konsole; `Meta` is the key with the Windows or
Command logo) and run these one at a time:

```sh
kdos help                # the system's commands, and where each kind of software lives
kdos doctor              # checks for the things that commonly break on this system
kdos status              # packages, boxes, exported applications and the session
kdos theme amber         # retint the entire machine, live
kdos desk dock           # lay the panels out as the Dock desk; `kdos desk undo` puts them back
```

None of them needs `sudo`.

### Changing the accent colour

`kdos theme amber` shows the colour system at work. The parts of the machine take the amber accent
at different moments:

- Plasma, every KDE application, the open Konsole windows, the wallpaper and the lock screen take
  it at once.
- The login screen and the text consoles take it the next time each is shown (a console at its next
  login prompt).
- The splash and the boot menu take it at the next boot. The live medium's boot menu is on the
  read-only medium and keeps its colours.

`kdos theme bone` restores the default. The same choice is a swatch on System Settings' KDOS Look
page, and picking a KDOS global theme on the Global Theme page carries it to the rest of the
machine as well. [Theming](theming.md) lists all eight accents.

### Bringing your files from Windows

If this computer has Windows on it, or you connect the disk of one that does, open **Move from
Windows** from the menu. Choose the volume, tick what to bring, and press Copy. It brings your
documents, pictures, music, videos and desktop, the bookmarks of Chrome, Edge and Brave, and a
Firefox profile with its passwords. The Windows volume is opened so that nothing on it can change.

A volume locked with BitLocker asks for its recovery key: 48 digits, which Microsoft keeps for you
at `account.microsoft.com/devices/recoverykey`. What cannot be brought, and why, is in
[Move from Windows](../04-programs/plasma-shell.md#move-from-windows).

### KRunner and the key card

`Meta+Space` (or `Alt+Space`) opens KRunner, a search box that is also KDOS's command palette:
type `accent amber`, `desk tiling`, `doctor`, `previous version` or `keys tile` and press `Enter`.

`Meta+F1` opens the key card. It lists every global shortcut the session holds, read from the live
bindings each time, so it matches what you have rebound. [The desktop](desktop.md) describes both.

### Applications you chose in the installer

When you chose boxed applications in the installer, which records them on the new disk, your
first session shows a notification saying they are ready to install rather than starting a long
build unannounced. Run `kdos app install --pending` when you are ready, or open Discover (see
[Applications](applications.md#discover)).

Native groups chosen in the installer and not installed yet wait for
`sudo kdos update install --pending` (`su -c 'kdos update install --pending'` from an account that
is not an administrator), and the first login says so; `kdos update groups` shows what is
installed.

Everything else is installed from Discover or `kdos update install`, prebuilt or built on the
machine. Discover labels each application by how it installs, and its **Groups** pages hold each
group's ports and boxed applications together.
[Applications](applications.md#where-applications-come-from) says which to choose.

## Building the ISO yourself

This section is for developers and the curious. You do not need it to use KDOS: the release ISO
is the same thing, already built.

The release ISO is built by the same `make build` anyone can run from a clone (a copy of the source
repository on your machine), and a developer works from an image of their own. The build compiles
every port, writes the base ISO, and can also write the binhost a release publishes. Three chapters
go further:

- [How KDOS is built](../05-developer/how-kdos-is-built.md) follows the build from `git clone` to
  the finished ISO.
- [The build system](../05-developer/build-system.md) describes its orchestrator in depth.
- [Developing](../05-developer/developing.md) lists every target and the narrow rebuilds that avoid
  a full one.

Plan for the cost before you start:

| | |
|---|---|
| Wall time, first build | Many hours; budget a day or more. Every port is compiled, whatever the ISO carries, including GCC several times over, the kernel, Qt, KDE Frameworks, Plasma and every Gear application. The build container uses every thread the host leaves idle; `make build KDOS_JOBS=N` caps it |
| Disk | Tens of gigabytes of upstream source archives, fetched by `make fetch`; `make fetch-check` reports what is still missing. The build tree under `build/` needs room of its own, and a complete set of phase snapshots more again, the tree compressed once plus a layer per phase. Snapshots are optional |
| Network | Needed to clone, to run `make fetch`, and for the first `make build` on a machine, which downloads its container image, the KDOS SDK. The compile itself runs with networking switched off |
| Software on your machine | Docker or Podman, plus a few small tools listed in the next section. Every compiler runs inside a container |

Later builds are much shorter. The build runs in *phases*, stages that each run in order (see
[The build system](../05-developer/build-system.md#phases)). After each one it can save a
*snapshot* of the tree, when asked to, so a later build can resume from that point. Most changes
need only a narrow rebuild of one port or one phase. [Developing](../05-developer/developing.md)
describes those targeted loops.

### What you need

| Need | Used by | Notes |
|---|---|---|
| A Linux machine with Docker or Podman | `make build` | `make build` runs the engine directly, in privileged mode; rootless Podman works too. `KDOS_ENGINE=podman` picks one when both are installed. The build image carries the whole toolchain |
| `git`, `curl`, `sha256sum`, `xz` | Cloning, `make fetch`, the first `make build` | Ordinary downloading happens on your machine |
| A C compiler (`$CC`, default `cc`) | `make fetch`, `make fetch-check` | Optional for `make fetch`, which compiles a small recipe reader on the host. Without a compiler, `make fetch` hands the whole fetch to a container of its own, run with the same engine as the build. `make fetch-check` has no container fallback |
| `fuser` (from psmisc) | `make build` | Guards the finished ISO against being rewritten while a virtual machine has it open; without `fuser` the guard is skipped |
| `qemu-system-x86_64`, OVMF firmware at `/usr/share/ovmf/OVMF.fd`, `/dev/kvm` | `make run`, `make rundisk` | Only to boot the result in a virtual machine |
| A USB stick at least as large as the ISO | Booting the image on a machine | `ls -l build/iso-build/kdos.iso` gives the figure for your build. An image built with `KDOS_IMAGE=full` carries every package and is about 20 GB; it does not fit a DVD, so optical boot of it means a BD-R |
| A target disk for an installed system | [Installing](installation.md) | The installer's Welcome page reports the *install size*, the amount it copies. The default layout keeps two copies of the system plus room for each to grow, so the disk needs several times that; the Disk page says what a chosen disk holds and what the install needs |

The full list, with the tools that only development work needs, is in
[What a development machine needs](../05-developer/developing.md#what-a-development-machine-needs).

### Build an image

Four commands take you from nothing to an ISO. The first two copy the repository to your machine
and enter it, the third downloads the source code, and the fourth builds:

```sh
git clone https://github.com/kunaldawn/kdos.git kdos
cd kdos
make fetch
make build
```

`make fetch` is the only step that downloads source code. The first `make build` on a machine also
needs the network, to download its container image, the KDOS SDK. After that, `make build` reads
nothing but what the fetch left in the port directories and runs offline.

#### Fetching the sources

A clone carries the recipes, not the upstream source archives, which are the original source code
each project publishes. A recipe, or *port*, is a directory holding a declarative `kpkgbuild` file
and a `build.sh` (see the [glossary](../06-reference/glossary.md#port)). Where they live:

- About 2,400 live under `ports/core/`, each on one of about a hundred subject shelves as
  `ports/core/<shelf>/<name>/`.
- About forty more live under `src/`.

Each recipe names its source files with a `sha256 =` line, which gives the file's checksum.
`make fetch` downloads every such file that git does not carry. A few named files, such as bash's
upstream patches, are committed beside their recipes instead. Several ports share one archive (the
LLVM tarball alone serves eight), so the distinct files are fewer than the names.
[The ports catalogue](../06-reference/ports-catalogue.md) lists every port by shelf, with the
phase that builds it.

For each file, `make fetch` takes the first copy it finds whose hash matches the recipe. It looks
in this order:

1. the download cache under `ports/.srccache/`;
2. the KDOS source archive (the `sources-<N>` pre-releases);
3. the upstream URL in the recipe.

A verified file is entered in the cache and hard-linked into each port directory that names it. A
hard link is a second name for the same file, so it takes no extra room, and switching branches
fetches nothing twice. The full lookup order, the variables that change it and the container that
regenerates a vendored dependency bundle are described in
[Where sources come from](../05-developer/developing.md#where-sources-come-from).

`make fetch` is safe to re-run: a file already present and verified is not downloaded again.
`make fetch-check` lists, without using the network, every archived source that is missing or
corrupt, and exits 1 if it finds any. A build started without the fetch fails at the first port
whose archive is absent.

#### Building

`make build` runs the build orchestrator, `kdosbuild`, the program that runs every step of the
build in order. It runs with `--network none` inside the KDOS SDK image, with Docker or Podman.
The SDK image holds KDOS's own compilers and build tools from the previous release.

Only the first `make build` on a machine needs the network, to download that image (about
600 MB, checked against the hash `ports/sdk.idx` pins). After that the engine reuses it and the
whole build runs offline. `make build KDOS_BUILDER=alpine` builds in an Alpine Linux image made
from the repository's `Dockerfile` instead, which is also what a tree with no SDK pinned uses.

When `make build` runs in a terminal, the orchestrator opens a *startup picker* before it does
anything. Choose *start fresh* and press `Enter` to run every phase. The picker also asks whether
to write phase snapshots, which is off until `S` turns it on. `make build BUILD_ARGS=--fresh` skips
the picker, and `--snapshot` writes snapshots without it.
[The startup picker](../05-developer/build-system.md#the-startup-picker) describes both questions.

The result is one file, the base ISO. It carries the closure of `ports/base`, which means the
ports that file names and the ports they depend on, apart from those `ports/buildonly` lists as
needed only by a build (see
[The base image](../03-architecture/packaging.md#the-base-image)):

```
build/iso-build/kdos.iso
```

Every package the build made stays in the build tree, `build/fs`, whatever the ISO carries.

`make build` refuses to start while that ISO is open in another program, for example a virtual
machine started by `make run`. The last step rewrites the ISO, and a guest reading the old image
would see I/O errors. Stop the virtual machine first, or set `ALLOW_ISO_IN_USE=1` to override.

A few variables change what the build produces:

| Variable | Effect |
|---|---|
| `BUILD_ARGS="…"` | Flags for the orchestrator, such as `--fresh`, `--snapshot`, `--continue-from <phase>` or `--rebuild <port>`. See [The build system](../05-developer/build-system.md) |
| `KDOS_ISO_SOURCES=1` | Copies the ports tree with its fetched sources, `src/`, `script/`, `fs/`, the `Makefile` and the `Dockerfile` onto the ISO under `sources/`, with the binhost too when `KDOS_MAKE_BINHOST=1` wrote one, together with a `SOURCES` stamp that `kdos rebuild` prints. No rebuild from such a medium has been run through every phase; see [KDOS can build KDOS](../01-philosophy/why-kdos.md#kdos-can-build-kdos) |
| `KDOS_IMAGE=full` | The ISO carries every package the build made rather than the base: a medium for a machine that installs offline, and for the test rig |
| `KDOS_MAKE_BINHOST=1` | Also writes the signed binhost, `build/binhost`, with the release index a release publishes |
| `KDOS_ISO_OFFLINE=1` | Also writes, from the finished ISO and binhost, a second ISO with every prebuilt package on it, and the same packages as volumes for a FAT stick. See [The offline media](../03-architecture/packaging.md#the-offline-media) |
| `KDOS_PACK_KDOS=1` | Also packs the finished system as a base pack named `kdos`, written to `build/kdos-base/kdos.kpack` and carried on the medium under `packs/` |

The graphical applications KDOS ports natively, from Firefox ESR, LibreOffice and every KDE Gear
application to KiCad and GNU Radio, are compiled by the same build like any other port. The base
ones go on the ISO and the rest into the build tree and the binhost.

For software that is not ported, the ISO ships the *catalogue*. It describes each application as a
stack of container image layers built from Debian packages, and the machine that wants one builds
it in a rootless Podman container. See [Applications](applications.md), and
[Packs and boxes](../03-architecture/packs-and-boxes.md) for the container format.

When a build fails, read the failing step's log under `build/logs/` and check
[Build troubleshooting](../05-developer/build-troubleshooting.md), which lists the recurring
failures by symptom.

## See also

- [Installation](installation.md): the installer, page by page
- [The desktop](desktop.md): the desks, the panel, KRunner, windows and keyboard shortcuts
- [Applications](applications.md): native applications, Discover, the catalogue and boxes
- [Administration](administration.md): services, networking, hardware and updates
- [How KDOS is built](../05-developer/how-kdos-is-built.md): what `make build` does, phase by phase
- [Developing](../05-developer/developing.md): build targets and the fast iteration loops
- [Boot and init](../03-architecture/boot-and-init.md): what each boot stage does

<!-- book-nav -->
---

*Part II — Using KDOS, chapter 5.* Previous: [4. Decisions](../01-philosophy/decisions.md) · [Contents](../README.md) · Next: [6. Installation](installation.md)
