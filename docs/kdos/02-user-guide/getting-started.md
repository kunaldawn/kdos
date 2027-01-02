# Getting started

This chapter takes you from a download to a running KDOS desktop. You need to be able to type
commands in a terminal. To read what KDOS is first, see [Why KDOS](../01-philosophy/why-kdos.md).

The steps, in order:

1. Download the ISO and check it.
2. Boot it in a virtual machine, or write it to a USB stick and boot that.
3. Try the desktop. Keep your changes on the stick if you like.
4. Install to a disk.

## What the ISO carries

The ISO starts a complete KDOS desktop from a USB stick or a DVD without installing anything. You
install KDOS from that same desktop. It carries the *base*, the software every KDOS machine has:

- KDE Plasma 6.8 and Discover, the software centre;
- Konsole, Dolphin, Kate, Okular, Gwenview, Ark, Spectacle, KCalc, Elisa, KDE Connect, Partition
  Manager and ISO Image Writer, with smaller KDE tools beside them;
- Firefox ESR, Calligra (Words, Sheets and Stage), GIMP, Kdenlive, Kwave, Kamoso, KTorrent and the
  Haruna video player;
- eight KDE games, Luanti, and the emulators RetroArch, Stella and DOSBox Staging, which come with
  no games;
- the Orca screen reader, and BRLTTY for braille displays;
- networking, printing, scanning, Python, Perl, every KDOS tool and this book;
- the tools that run boxed applications and Flatpaks.

Four things people look for are not on it. Each is a *group*, a named set of programs you install
with one command:

| Group | Holds |
|---|---|
| `build-tools` | A C and C++ compiler and its tools. The ISO has no compiler |
| `everyday` | LibreOffice and Thunderbird |
| `games` | The larger free games |
| `lang-zh`, `lang-ja`, `lang-ko` | Typing Chinese, Japanese and Korean, and the full fonts for them |

Everything else is one download away. [Where applications come from](applications.md#where-applications-come-from)
says how to choose between a native [port](../06-reference/glossary.md#port), a
[box](../06-reference/glossary.md#box) and a Flatpak.

## Download

The current release is on the [releases page](https://github.com/kunaldawn/kdos/releases/latest),
marked **Latest**. You need the ISO and `SHA256SUMS`, the list you check it against.

| File | What it is |
|---|---|
| `kdos-<tag>.iso`, or `kdos-<tag>.iso.part01`, `.part02`, … | The ISO, for example `kdos-v0.5.iso`. GitHub holds no file of 2 GiB or more, so a larger ISO is cut into parts |
| `SHA256SUMS`, `SHA256SUMS.sig` | The checksums of the ISO and its parts, `sources.sha256`, the recipe tree and the update index, and that list's signature |
| `kdos-release.pub` | The public half of the release key, key id `ccb53bac7fdba3cd` |
| `kdos-ports.tar.xz`, `kdos-ports.tar.xz.sig` | The release's recipe tree, which `kdos update fetch` installs as `/ports` |
| `kdos-update.idx`, `kdos-update.idx.sig` | The signed index of the release's prebuilt packages and update image |
| `sources.sha256` | The hash of every upstream source file the recipes name |
| `kfs.pdf`, `kfs-html.tar.zst` | *KDOS from Scratch*, the book of how every part is built. It is attached a few minutes after the release, and `SHA256SUMS` does not list it |

The pre-releases named `binhost-<tag>-NN`, `image-<tag>` and `sources-<N>` beside it are not for you
to download. KDOS machines and the build read them.

### Joining an ISO that comes in parts

Only when the release has `.part01` files and no whole ISO, download every part and join them:

```sh
cat kdos-<tag>.iso.part?? > kdos-<tag>.iso
```

Do not run this when you downloaded a whole ISO. The shell empties `kdos-<tag>.iso` first, so the
command destroys your download.

### Checking the ISO

```sh
grep ' kdos-<tag>.iso$' SHA256SUMS | sha256sum -c
```

It must print `kdos-<tag>.iso: OK`. That proves the file matches the list, and not who made the
list. The signature proves that. On a machine that does not run KDOS, download `SHA256SUMS.sig` and
`kdos-release.pub` as well, and check it with OpenSSL 3 and `xxd`:

```sh
cut -d' ' -f2 kdos-release.pub | xxd -r -p | sha256sum | cut -c1-16     # must print ccb53bac7fdba3cd
{ printf 302a300506032b6570032100; cut -d' ' -f2 kdos-release.pub; } | xxd -r -p > kdos-release.der
awk '$2=="ccb53bac7fdba3cd"{print $3}' SHA256SUMS.sig | xxd -r -p > SHA256SUMS.sig.bin
openssl pkeyutl -verify -pubin -keyform DER -inkey kdos-release.der -rawin \
    -in SHA256SUMS -sigfile SHA256SUMS.sig.bin
```

The last command must print `Signature Verified Successfully`. On a machine that runs KDOS, one
command checks both, with the release key the system already trusts:

```sh
kdos verify kdos-<tag>.iso
```

### What you need to run it

| Need | Notes |
|---|---|
| A 64-bit Intel or AMD computer, UEFI or BIOS | Secure Boot must be off: KDOS's boot loader is unsigned (see [Known gaps](../06-reference/known-gaps.md#secure-boot-is-not-supported)) |
| 4 GB of memory | A live session also keeps what you install in memory |
| A USB stick at least as large as the ISO | Writing the ISO erases the whole stick |
| A network, for anything outside the base | |
| A disk, to install | See [Before you start](installation.md#before-you-start) for the size |

## Try it in a virtual machine first

Give the machine 4 GB of memory and UEFI or BIOS firmware. KDOS is developed and tested in QEMU with
KVM, which virt-manager and GNOME Boxes also use. With QEMU itself and OVMF, the UEFI firmware for
virtual machines:

```sh
qemu-img create -f qcow2 kdos.qcow2 192G     # it uses only what is written
qemu-system-x86_64 -enable-kvm -cpu host -smp 4 -m 4G \
    -bios /usr/share/ovmf/OVMF.fd -cdrom kdos-<tag>.iso \
    -drive file=kdos.qcow2,format=qcow2 -device virtio-vga -device virtio-net-pci,netdev=n \
    -netdev user,id=n -usb -device usb-tablet
```

The disk is needed only to try the installer. `-cpu host` gives the guest your own processor; see
[Known gaps](../06-reference/known-gaps.md#-cpu-host-has-been-soaked-on-one-amd-processor-only).

The firmware path is Debian's and Ubuntu's. Arch has `/usr/share/edk2/x64/OVMF.4m.fd`, and Fedora
keeps it under `/usr/share/edk2/ovmf/`. Where only the split file is installed, replace
`-bios <file>` with `-drive if=pflash,format=raw,readonly=on,file=<path>/OVMF_CODE.fd`.

In a virtual machine:

- The screen does not dim, turn off or lock by itself, and the guest does not go to sleep.
- With a plain `virtio-vga` adapter the desktop is drawn by the processor. It works, but
  [Phosphor mode](theming.md#phosphor-mode) cannot be turned on without hardware OpenGL (virgl).
- On `virtio-vga` there is no Sleep button, because a resume can leave the guest hanging.

### VirtualBox and other virtual machines

On VirtualBox 7:

- **Choose the type by hand**: **Linux**, version **Other Linux (64-bit)**. VirtualBox guesses from
  the name, and a name containing `DOS` gives you a 32 MB machine with no 64-bit mode.
- **Give it 4096 MB** of memory.
- **Keep the VMSVGA graphics controller.** With VBoxVGA or VBoxSVGA the desktop freezes or stays
  black.
- **Give a SATA controller no more ports than it has devices.** Each empty one slows the boot.
- Turn on 3D acceleration for Phosphor mode. EFI is optional.

VirtualBox's guest tools are on the medium, so there is no Guest Additions CD to insert. The screen
follows the window, and a shared folder marked *Auto-mount* appears under `/media`. The clipboard is
shared once *Devices → Shared Clipboard* is *Bidirectional*. The guest tools for QEMU with a SPICE
display and for VMware start by themselves too. More is in
[Virtual machines](../../kfs/16-wiki/virtual-machines.md#running-kdos-on-virtualbox).

### When the machine has too little memory

With far too little, the boot loader stops with `PANIC: High memory allocator: Out of memory` or
`PANIC: linux: Failed to allocate memory for kernel`. Give the machine 4 GB.

With less than 4 GB but enough to start, the splash marks a `MEMORY` stage as failed and the boot
carries on. See
[Known gaps](../06-reference/known-gaps.md#a-machine-under-the-memory-minimum-has-been-measured-only-in-a-virtual-machine).

## Write the medium

Write the ISO to the whole stick. Replace `/dev/sdX` with your stick's device name, and check it
twice: **everything on that device is lost**.

```sh
sudo dd if=kdos-<tag>.iso of=/dev/sdX bs=4M status=progress conv=fsync
```

Other ways to write it:

- **On Windows or macOS**, use a tool that writes a raw disk image: balenaEtcher, or Rufus in DD
  mode.
- **On a Ventoy stick**, copy the ISO to it and choose **Boot in normal mode** in Ventoy's menu.
- **On KDOS**, use ISO Image Writer. It says it "Could not find the key to verify the ISO image" for
  a KDOS image; check it with `kdos verify` instead. It does not list the stick KDOS is running from.
- **On a DVD**, burn it as a disc image: `growisofs -dvd-compat -Z /dev/sr0=kdos-<tag>.iso`, or
  **Burn disc image** in Windows.

Do not copy the ISO's files onto a stick, as Rufus does in ISO mode. Such a stick stops with "Failed
to find the KDOS live medium."

### For a machine with no network

A release can also carry every prebuilt package, in two forms:

- **Application volumes**, `kdos-apps-<tag>-01-of-NN.tar` and on. Put them on a *second* stick, at
  its top or in a folder named `kdos-apps`. Any format works, FAT32 included. On KDOS, open the
  stick in the file manager, then press Refresh in Discover or run
  `sudo kdos update install <name>`. For the installer, open the stick before you start it.
- **The full offline ISO**, which is the live ISO with the packages on it. Join its parts with the
  commands in the release notes and write it like the other.

Both install only on the release they were made for. `LICENCES.txt` on them says where the sources
are and which packages you may not sell.

### Copying a working stick

A running KDOS can copy its own boot medium to another stick:

```sh
sudo kdos clone            # list the devices it may write to
sudo kdos clone /dev/sdb   # copy this boot medium onto /dev/sdb
```

This erases the target. [Copying and rebuilding the medium](administration.md#copying-and-rebuilding-the-medium)
has the options.

## Boot

Turn Secure Boot off in the firmware, then select the stick in its boot menu. The KDOS menu appears
and starts the first entry after ten seconds. Up or Down stops the countdown; Enter starts the
highlighted entry.

| Entry | Boots |
|---|---|
| KDOS Live | The normal live session |
| KDOS Live (screen reader) | The same, with the Orca screen reader speaking. Press Down once, then Enter |
| KDOS Live (clean session) | The same, ignoring a [persistence store](#keep-what-you-change) for one boot |
| KDOS Live (verbose) | The same, with no splash: every boot message scrolls by |
| Memory Test (memtest86+) | A memory test. UEFI only |

Kernel messages also go to the serial line `ttyS0` at 115200 baud, for when the screen shows
nothing.

### Reading the splash

The splash shows the KDOS penguin, the release, and a progress bar naming each stage.

![The boot splash during the service scripts, with the progress bar and the current stage](../../screenshots/boot-splash.png)

If a boot stops, the last stage named says where:

| Stage | If it stops here |
|---|---|
| `DEVICE MANAGER` | The device manager, udev, did not start |
| `VOLUME GROUPS` | An LVM volume group did not activate. Not fatal by itself |
| `UNLOCKING` | The encrypted root's passphrase was refused three times |
| `ROOT DEVICE` | The installed system's root partition did not appear within ten seconds |
| `BOOT MEDIA` | No device with the KDOS image appeared within ten seconds |
| `SYSTEM IMAGE` | The system image on the medium would not mount |
| `MOUNTING ROOT`, `OVERLAY ROOT` | The installed root, or the live session's writable layer, would not mount |
| `SWITCHING ROOT` | The handover to the real system failed |
| `MEMORY` | Less than 2.75 GiB of memory. The boot carries on |
| `MOUNTING FILESYSTEMS` and later | A service failed. Its stage is marked `FAIL`, with its last lines under `WHY:`, and the boot carries on |

An early failure leaves you at a shell on the screen, with the reason printed above it. If you
changed a disk there, run `sync` before `Ctrl+Alt+Del`, which restarts at once.
[Boot and init](../03-architecture/boot-and-init.md#when-a-boot-stops) describes every stage.

## Log in

The live medium logs in by itself. An installed machine asks for a password, unless you chose
automatic login in the installer.

| | On the live medium |
|---|---|
| User name | `kdos` |
| Password | `kdos` |
| Root's password | `kdos` |

The account is in `wheel`, the administrators' group, so `sudo` works. The
[installer](installation.md) asks for your own name and password, and locks the root account unless
you choose otherwise. It does not carry these passwords over.

Linux has several text consoles beside the desktop:

| Console | Key from the desktop | What is there |
|---|---|---|
| `tty1` | `Ctrl+Alt+F1` | The login screen, or the desktop of an automatic login |
| `tty2` | `Ctrl+Alt+F2` | A text login: the recovery console |
| `tty3` | `Ctrl+Alt+F3` | Normally, a desktop started from the login screen |

From a text console, `Alt+F1` to `Alt+F3` do the same. On the live medium the serial line `ttyS0`
has root logged in with no password; an installed system asks for a login there.

If the login screen cannot start, or stops three times within a minute, `tty1` shows a text login
instead, so you can still repair the machine. Log out there to try the login screen again.

A text login prints the KDOS banner. Any key skips its animation, and `KDOS_NO_ANIM` in the
environment turns it off.

![The KDOS banner at a text-console login](../../screenshots/tty-banner.png)

### The first session

The first login opens Welcome Center with the KDOS tour: accessibility, the look, the
[desk](desktop.md#the-desks), the system and its updates, the keys, privacy and the network, help, a
first-run checklist, and the programs you can add. Every choice takes effect at once and can be
changed later.

**Make It Yours** lists the [groups](applications.md#groups) with the size of each download. Tick
some and press **Install**. It needs a network to fetch the release's package list: connect, then
press **Look Again**. When it finds no prebuilt packages for this release, it offers only Discover,
which can build programs on this computer.

On the live medium the tour opens at every login, with three more pages: a large **Install KDOS**
button, **This Computer**, which says whether each part of the machine works with KDOS, and a page
that keeps your changes on the stick.

**Release Notes** in the application menu, or `kdos update notes`, shows what is new in the version
you run. It opens by itself once after an update, about a minute after the login.

## Adding software to the live session

Install software as on an installed machine, from Discover or a prompt:

```sh
kdos update groups                       # every group, and its download size
sudo kdos update install krita           # one program, prebuilt
sudo kdos update install office          # a group
```

What you install takes memory, and is gone at the restart unless you have a persistence store. An
install that does not fit is refused before anything is downloaded.

A box made from an [imported pack](applications.md#carrying-a-set-to-another-machine) keeps its own
writable layer in memory on the live medium, even with a store.

## Keep what you change

A live session forgets everything at power-off. To keep it, create a *persistence store*, a
partition the live system writes its changes to:

```sh
sudo kdos persist create            # on the stick you booted from
sudo kdos persist create /dev/sdb   # on another device
kdos persist                        # is there a store, and is this session using it?
```

The command adds one partition in the free space after the last one. It moves nothing already on the
device, gives a blank device a partition table first, and asks you to type `yes`. It refuses to make
a second store. The store is used from the **next** boot.

A DVD and a Ventoy stick cannot hold a store. Put it on another stick or disk instead. KDOS finds
the store by its label, `KDOS_PERSIST`, so it may be on any device. A store you make by hand must
use a Linux filesystem: NTFS is refused, and a FAT or exFAT one is never found.

### When a change breaks the desktop

Boot **KDOS Live (clean session)**, which ignores the store once, and remove the bad change:

```sh
sudo kdos persist reset --home     # forget the changes to home directories
sudo kdos persist reset --system   # forget everything else, keeping home directories
sudo kdos persist reset            # forget everything the store holds
```

`reset` refuses while the running session is writing to the store.

## Install to disk

Start the installer from the **Install KDOS** icon on the desktop, or from a text console:

```sh
sudo kinstall
```

It asks for the time zone, the keyboard, the disk, encryption, your account, the look and the
applications. It shows what it will do before it does it. [Installation](installation.md) goes
through every page.

An installed system keeps what a live session loses. By default it holds two copies of the system. An
update is written to the one that is not running, and a boot that fails goes back to the one that
worked (see [A/B root slots](installation.md#ab-root-slots)).

If you chose applications with no network, install them later:

```sh
sudo kdos update install --pending   # native groups
kdos app install --pending           # boxed applications
```

From an account that is not an administrator, use `su -c 'kdos update install --pending'` with root's
password for the first.

## First things to try

Open a terminal with `Meta+Return` (`Meta` is the key with the Windows or Command logo):

```sh
kdos help                # the system's commands
kdos doctor              # checks for the things that commonly break
kdos status              # packages, boxes and the session
kdos theme amber         # recolour the whole machine; `kdos theme bone` is the default
kdos desk dock           # lay the panels out as a dock; `kdos desk undo` puts them back
```

- `Meta+Space` opens KRunner, which also runs KDOS commands: type `accent amber` or `doctor`.
- `Meta+F1` opens the key card, which lists every shortcut with its current key.
- **Move from Windows**, in the menu, copies your files, browser bookmarks and Firefox profile from a
  Windows disk, and changes nothing on it. A disk locked with BitLocker needs its 48-digit recovery
  key, which Microsoft keeps at `account.microsoft.com/devices/recoverykey`. See
  [Move from Windows](../04-programs/plasma-shell.md#move-from-windows).

## Building the ISO yourself

You do not need this to use KDOS. The release ISO is built by the same commands:

```sh
git clone https://github.com/kunaldawn/kdos.git kdos
cd kdos
make fetch      # download every source
make build      # compile everything, then write the ISO
```

The result is `build/iso-build/kdos.iso`. `make run` boots it in QEMU, and
`make rundisk` the disk you installed to there.

### What you need

- **Docker or Podman**, `git`, `curl`, `sha256sum` and `xz`. Every compiler runs in the container.
- **A day or more** for the first build: it compiles every port, whatever the ISO carries.
  `make build KDOS_JOBS=N` limits how many processors it uses.
- **A large disk.** [What a development machine needs](../05-developer/developing.md#what-a-development-machine-needs)
  has the figures.
- **A network** for the clone, `make fetch` and the first `make build`, which downloads its build
  container. The compile itself runs with no network.

In a terminal, `make build` first asks what to build: choose *start fresh* and press `Enter`.
`make build BUILD_ARGS=--fresh` skips the question. It refuses to start while a virtual machine has
the ISO open.

[Developing](../05-developer/developing.md) has every target, the variables that change the image,
and the short rebuilds. When a build fails, read the step's log under `build/logs/`, then
[Build troubleshooting](../05-developer/build-troubleshooting.md).

## See also

- [Installation](installation.md): the installer, page by page
- [The desktop](desktop.md): the desks, the panel, KRunner, windows and keys
- [Applications](applications.md): native applications, boxes and Flatpaks
- [Administration](administration.md): services, networking, hardware and updates
- [Known gaps](../06-reference/known-gaps.md): what does not exist

<!-- book-nav -->
---

*Part II — Using KDOS, chapter 5.* Previous: [4. Decisions](../01-philosophy/decisions.md) · [Contents](../README.md) · Next: [6. Installation](installation.md)
