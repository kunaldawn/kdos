<!-- This file is written by script/site/mksite.py from site/home.md and site/pages/download.md, which kdos.dev is made from as well.
     Edit those and run `make site`; `make sitecheck` fails while the two differ. -->

<p align="center">
  <a href="https://kdos.dev/"><img src="site/assets/art/readme-hero.png" alt="KDOS, Kool Desktop Operating System: musl, GNU, sysvinit, KDE Plasma" width="100%"></a>
</p>

<p align="center">
  An independent Linux distribution built from source. It has the KDE Plasma desktop, a retro look in eight colour schemes and updates you can undo, and two free books explain all of it.
</p>

<p align="center">
  <a href="https://github.com/kunaldawn/kdos/releases/tag/v0.3"><b>Download KDOS 0.3</b></a> · <a href="https://kdos.dev/books/"><b>Read the books</b></a> · <a href="https://kdos.dev/"><b>kdos.dev</b></a>
</p>

<p align="center"><sub>x86-64 · UEFI or BIOS · a live ISO under 2.2 GB</sub></p>

<p align="center">
  <img src="site/assets/art/badge-from-source.png" alt="Built from source" width="88" height="31">
  <img src="site/assets/art/badge-no-systemd.png" alt="No systemd init: sysvinit" width="88" height="31">
  <img src="site/assets/art/badge-musl-inside.png" alt="musl inside" width="88" height="31">
  <img src="site/assets/art/badge-plasma.png" alt="KDE Plasma 6" width="88" height="31">
  <img src="site/assets/art/badge-wayland.png" alt="Wayland session" width="88" height="31">
  <img src="site/assets/art/badge-ab-updates.png" alt="A/B updates" width="88" height="31">
  <img src="site/assets/art/badge-kpkg.png" alt="Powered by kpkg" width="88" height="31">
  <img src="site/assets/art/badge-phosphor.png" alt="Best viewed in Phosphor" width="88" height="31">
</p>

## What makes it different

KDOS is not based on Debian, Arch, Fedora or any other distribution. It builds every package it ships from source, the readable code that programmers write and a program is made from. The only exceptions are firmware and a few others, and they are listed.

KDOS also makes choices that most distributions do not, and each choice has a cost. The book goes through them one by one: [How KDOS differs](docs/kdos/01-philosophy/how-kdos-differs.md).

- **[Built from source](https://kdos.dev/features/#built-from-source)**: Every package in a release is compiled from a recipe, which says where a program's source comes from and how to build it. All the recipes are in one public repository. The exceptions are firmware and a few others, which are listed. Every source a recipe uses is checked by its hash, a fingerprint that shows the file is the right one, and archived.
- **[No systemd init](https://kdos.dev/features/#no-systemd-init)**: Most distributions start with systemd, a large program that brings the system up and runs its background services. KDOS starts with sysvinit, a much smaller one, and shell scripts you can read. A separate program, elogind, gives Plasma the logins and sessions it needs.
- **[Plasma, the KDOS way](https://kdos.dev/features/#plasma-the-kdos-way)**: The desktop is KDE Plasma 6.8.4 on Wayland, the display system that puts windows on the screen, with KDE's applications (KDE Gear 26.12.0). KDOS adds its own settings pages, widgets, effects and look.
- **[Updates you can undo](https://kdos.dev/features/#updates-you-can-undo)**: On a whole-disk install of 31 GiB or more, KDOS keeps a second copy of the system. An update is written whole into that second copy. If the updated copy does not start, the computer goes back to the version that worked.
- **[Software three ways](https://kdos.dev/features/#software-three-ways)**: You can get software in three ways. Install any of 2,486 packages prebuilt. Build one on your own machine from its recipe. Or run a Debian application in a container of its own, kept apart from the rest of the system, which KDOS calls a box.
- **[Signed end to end](https://kdos.dev/features/#signed-end-to-end)**: The recipes, the package list, every package and every update are signed. A signature shows who made a file and that nobody has changed it since. Your machine checks the signature before it installs anything.

## See it

Every picture is KDOS 0.3, photographed in a virtual machine, which is a computer simulated inside a program. The [tour](https://kdos.dev/tour/) has all of them, with captions.

<table>
<tr>
<td align="center" valign="top" width="33%"><a href="https://kdos.dev/tour/"><img src="site/assets/shots/splash-640.webp" alt="The boot splash: the penguin and a large pixel KDOS logo, the words Kool Desktop Operating System 0.2, a progress bar and lines naming services with OK beside them." width="100%"></a><br><sub>The boot splash</sub></td>
<td align="center" valign="top" width="33%"><a href="https://kdos.dev/tour/"><img src="site/assets/shots/greeter-640.webp" alt="The SDDM login screen in green Phosphor colours: a large clock and date, the account KDOS Test with a password field, and a row of power buttons over the blurred penguin wallpaper." width="100%"></a><br><sub>The login screen</sub></td>
<td align="center" valign="top" width="33%"><a href="https://kdos.dev/tour/"><img src="site/assets/shots/phosphor-mode-640.webp" alt="The desktop drawn as a green-tinted CRT with scanlines and curved edges, showing Dolphin and a Konsole window running fastfetch." width="100%"></a><br><sub>Phosphor mode</sub></td>
</tr>
<tr>
<td align="center" valign="top" width="33%"><a href="https://kdos.dev/tour/"><img src="site/assets/shots/desk-tiling-640.webp" alt="Three windows tiled to fill the screen under a thin bar along the top: Konsole running htop on the left, Dolphin and Kate on the right." width="100%"></a><br><sub>The Tiling desk</sub></td>
<td align="center" valign="top" width="33%"><a href="https://kdos.dev/tour/"><img src="site/assets/shots/discover-640.webp" alt="The Discover window with categories down the left and seven Editor's Choice applications on its home page, among them KStars, Xournal++ and Meld." width="100%"></a><br><sub>Discover</sub></td>
<td align="center" valign="top" width="33%"><a href="https://kdos.dev/tour/"><img src="site/assets/shots/accent-amber-640.webp" alt="The desktop in the Amber accent, amber on warm black, with the Start menu open on the left and a Konsole window top right showing kdos theme amber and the list of accents." width="100%"></a><br><sub>The Amber accent</sub></td>
</tr>
</table>

## Everything written down

Two books describe how KDOS works and how it is built. Both are free to read online, where they are updated as KDOS changes. Every KDOS machine also carries the KDOS book for its own release.

### [The KDOS book](docs/kdos/README.md)

Start here. It says what KDOS is and why it is built this way, how to install and use it, and how every part works. It is on every KDOS machine and opens offline with `kdos-doc`.

*6 parts · 45 chapters · on every KDOS machine*

[Read the KDOS book](docs/kdos/README.md)

### [KDOS from Scratch](https://kdos.dev/kfs/)

For readers who want to see how KDOS is built. It goes step by step, in the manner of *Linux From Scratch*, with an entry for every package, and it has the commands for looking after a running machine.

*17 parts · 454 chapters · an entry for each of the 2,486 packages · HTML and PDF*

[Read KDOS from Scratch](https://kdos.dev/kfs/) · [KDOS from Scratch as PDF](https://kdos.dev/kfs/kfs.pdf)

## Try KDOS

KDOS 0.3 is an early release made by one person and tested in virtual machines. [Status and limits](https://kdos.dev/specs/#status-and-limits) says what works and what does not work yet.

**[Download KDOS 0.3](https://github.com/kunaldawn/kdos/releases/tag/v0.3)** · **[Install guide](#install)** · **[Verify the download](#check-it)**

## Latest release

**[KDOS 0.3, the Winter edition](https://kdos.dev/news/v0.3/)**, 31 December 2026. Every port at its newest release, applications on the live ISO, one-click groups, a labelled set of proprietary box apps, the full offline ISO, and opt-in winter extras.

Every release has a page of its own under [News](https://kdos.dev/news/).

## Get KDOS

KDOS 0.3 comes as one file, a *live ISO* of under 2.2 GB. An ISO is a disc image: a single file that holds a whole disc's contents. A live one starts the whole KDOS desktop from a USB stick or in a virtual machine, without touching your disks. If you like it, the same image installs KDOS onto a disk.

This page takes you from the download to an installed, up-to-date system. The steps here are the short version, and [Getting started](docs/kdos/02-user-guide/getting-started.md) in the KDOS book is the long one.

KDOS 0.3 is an early release by one person, tested in virtual machines rather than on a range of real computers. Try it in a virtual machine or from a USB stick before you install it anywhere that matters. [Status and limits](https://kdos.dev/specs/#status-and-limits) says what works and what does not yet.

### What it needs

Check this list before you download, so you know your computer can run KDOS:

- A 64-bit x86 PC (Intel or AMD) with UEFI or BIOS firmware. Here the firmware is the program built into the computer that starts it. **Secure Boot must be turned off** in the firmware settings. Secure Boot is a firmware feature that starts only boot loaders signed with a key it trusts. A boot loader is the program that loads and starts the operating system, and KDOS's is not signed for Secure Boot. If Windows is on the same computer and uses BitLocker, find its recovery key before you change this setting: Windows asks for the key at its next start after Secure Boot is turned off. It is usually saved in the Microsoft account, at `account.microsoft.com/devices/recoverykey`.
- 4 GB of memory or more. The live session runs from memory, and what you install there takes memory too.
- A USB stick of 2.2 GB or more, or a virtual machine.
- To install, a disk of 31 GiB (33 GB) or more, or 27 GiB (29 GB) without swap. Swap is disk space the system uses when memory runs short.
- A network for software beyond the ISO, and for firmware the ISO does not carry.

**Why the disk is that large.** A disk of that size holds two copies of the system, called *system slots*. An update goes into the copy you are not running, so a bad one can be undone. A smaller disk, down to about 8 GiB without swap, gets one slot and no undo.

**Firmware for your devices.** *Firmware* is also the name for the small program a device loads from the system before it works. The ISO has:

- Intel's, AMD's, MediaTek's and Realtek's
- the Qualcomm Atheros and Broadcom Wi-Fi and Bluetooth of most laptops

An NVIDIA graphics card from the GeForce GTX 950 on, the Cirrus and TI amplifiers of some laptops' speakers and less common devices need `sudo kdos firmware sync` first. That command needs a network: Ethernet, a USB-tethered phone or a Wi-Fi card that already works. The installer adds the firmware to the new system when it has a network.

### Download and install

#### Download

The [release page](https://github.com/kunaldawn/kdos/releases/tag/v0.3) on GitHub has the ISO and the files that prove it is KDOS's. Download all four into one folder:

- [`kdos-v0.3.iso`](https://github.com/kunaldawn/kdos/releases/download/v0.3/kdos-v0.3.iso), the live ISO
- [`SHA256SUMS`](https://github.com/kunaldawn/kdos/releases/download/v0.3/SHA256SUMS), the list of the release files' checksums
- [`SHA256SUMS.sig`](https://github.com/kunaldawn/kdos/releases/download/v0.3/SHA256SUMS.sig), KDOS's signature over that list
- [`kdos-release.pub`](https://github.com/kunaldawn/kdos/releases/download/v0.3/kdos-release.pub), the public release key that checks the signature, id `ccb53bac7fdba3cd`

#### Check it

A checksum is a short string of letters and digits computed from a file's contents. If the file changes at all, the checksum changes too, so a matching checksum shows the ISO arrived whole and unchanged.

On Linux, open a terminal in the folder you downloaded to and run this command. It takes the ISO's and the key's lines from the list, computes the checksum of those two files and compares them with it. It works with every Linux's `sha256sum`, BusyBox's among them:

```sh
grep -e ' kdos-v0.3.iso$' -e ' kdos-release.pub$' SHA256SUMS | sha256sum -c
```

It must print `kdos-v0.3.iso: OK`, and `kdos-release.pub: OK` for the key.

On Windows, run `Get-FileHash kdos-v0.3.iso` in PowerShell. On macOS, run `shasum -a 256 kdos-v0.3.iso`. Either one must print the hash on the `kdos-v0.3.iso` line of `SHA256SUMS` (PowerShell prints it in capitals).

That catches a broken or altered download. But a list downloaded beside the file proves only that the two agree, not who made them. The signature proves the list itself came from KDOS's release key. That check is optional. On Linux, with OpenSSL 3 and `xxd`:

```sh
cut -d' ' -f2 kdos-release.pub | xxd -r -p | sha256sum | cut -c1-16     # must print ccb53bac7fdba3cd
{ printf 302a300506032b6570032100; cut -d' ' -f2 kdos-release.pub; } | xxd -r -p > kdos-release.der
awk '$2=="ccb53bac7fdba3cd"{print $3}' SHA256SUMS.sig | xxd -r -p > SHA256SUMS.sig.bin
openssl pkeyutl -verify -pubin -keyform DER -inkey kdos-release.der -rawin \
    -in SHA256SUMS -sigfile SHA256SUMS.sig.bin
```

Here is what those lines do:

- The first line prints the id of the key in `kdos-release.pub`, which must be `ccb53bac7fdba3cd`.
- The second wraps the raw Ed25519 key in the header OpenSSL reads. Ed25519 is the kind of signature the release key makes.
- The third takes that key's signature out of `SHA256SUMS.sig`.
- The last prints `Signature Verified Successfully` when the signature matches.

On a machine already running KDOS, `kdos verify kdos-v0.3.iso` does both checks.

#### Boot it in a virtual machine…

A virtual machine is a pretend computer that runs as a program inside your current system. It is the safest way to try KDOS, because it cannot touch your disks.

KDOS is developed and tested in QEMU with KVM, Linux's own virtual machines, which virt-manager and GNOME Boxes give a window to. Whichever you use:

- give the machine 4 GB of memory
- give it UEFI or BIOS firmware
- turn on 3D acceleration if you want *Phosphor mode*, KDOS's optional CRT-monitor look

You can also start QEMU from a terminal. The commands below need QEMU and OVMF (the UEFI firmware for virtual machines), with OVMF at the path Debian and Ubuntu install it to. The first command creates the file `kdos.qcow2`, which the virtual machine uses as its disk. The second starts the virtual machine with 4 GB of memory, the ISO in its disc drive and that file as its disk:

```sh
# sparse: it takes only what is written to it, not the 192 GiB it may grow to
qemu-img create -f qcow2 kdos.qcow2 192G
qemu-system-x86_64 -enable-kvm -cpu host -smp 4 -m 4G \
    -bios /usr/share/ovmf/OVMF.fd -cdrom kdos-v0.3.iso \
    -drive file=kdos.qcow2,format=qcow2 \
    -device virtio-vga -device virtio-net-pci,netdev=n \
    -netdev user,id=n -usb -device usb-tablet
```

The QEMU command above gives the guest (the system inside the virtual machine) no 3D acceleration, so the desktop draws in software, as in any virtual machine without it. The desktop works that way, except that Phosphor mode cannot be turned on.

In VirtualBox 7, set the machine up like this:

- Set the type by hand to **Linux**, version **Other Linux (64-bit)**. A name containing `DOS` makes VirtualBox pick a DOS machine that cannot start KDOS.
- Give it 4096 MB of memory.
- Keep the **VMSVGA** graphics controller. VBoxVGA and VBoxSVGA leave the desktop frozen or black.

The guest additions are already in KDOS, so there is no CD to insert. The screen follows the window, and the clipboard is shared once Devices › Shared Clipboard is set to Bidirectional.

[Getting started](docs/kdos/02-user-guide/getting-started.md#try-it-in-a-virtual-machine-first) has the firmware paths of other distributions and the rest of VirtualBox's settings.

#### …or from a USB stick

Writing the ISO erases everything on the stick, so use one that holds nothing you want to keep.

On Linux, find the stick with `lsblk`, which lists the disks and sticks the computer can see. Match the stick by its size, and make sure it is not one of your disks. Then use its name in place of `/dev/sdX` in this command, which copies the ISO onto the stick. It needs `sudo`, which runs a command as the administrator, because it writes straight to a device:

```sh
sudo dd if=kdos-v0.3.iso of=/dev/sdX \
    bs=4M status=progress conv=fsync
```

On Windows or macOS, use a tool that writes a raw disk image, such as Rufus in DD mode or balenaEtcher. Rufus's ISO mode makes a stick that does not boot. Ventoy works too: copy the ISO onto the Ventoy stick and choose **Boot in normal mode**.

Then start the computer from the stick. The firmware's boot menu lists it, and that menu is often on F12, F11, F8 or Esc at power-on.

#### Use the live session

The live session is KDOS running from the stick or the virtual machine, before anything is installed. The boot menu starts it after ten seconds and logs you in by itself as `kdos`. That account's password, which `sudo` and the lock screen ask for, is `kdos`, and so is `root`'s.

Nothing you do there touches your disks. What you change or install is held in memory and is gone when you restart, unless you keep a [persistence store](docs/kdos/02-user-guide/getting-started.md#keep-what-you-change). That is a partition (a section of a disk or stick) that holds the live session's changes. It can be on a stick written with `dd` or a raw-image tool, or on a second stick. A Ventoy stick cannot hold one.

The SSH server, which lets another computer log in over the network, is off. Leave it off on the live system, because everyone knows its passwords.

#### Install

Back up anything you care about on the target disk first. Then open **Install KDOS** on the desktop, or run `sudo kinstall` for the text-mode installer. It asks for:

- the time zone and keyboard
- the disk: all of it, partitions it already has, or a layout of your own, optionally encrypted
- your account
- the accent (the colour scheme) and the desk (the panel layout)
- the applications

Nothing is written until you confirm its summary, with one exception: a partition table you edit yourself in Partition Manager (or `cfdisk` in `kinstall`) is written the moment you apply it.

Only one choice sets up the slots that let an update be undone: erasing a whole disk of the size under [What it needs](#what-it-needs), with the two system slots left ticked as they are by default.

The installer does not shrink another system's partition for you. To keep Windows or another Linux, [make the room first](docs/kdos/02-user-guide/installation.md#beside-another-system), and that install gets one slot. How the other system starts afterwards depends on the firmware:

- On UEFI, KDOS's boot menu gets an entry for the other system's loader.
- On legacy BIOS, KDOS's boot loader takes the disk's boot code, so the other system does not start from that disk.

[Installation](docs/kdos/02-user-guide/installation.md) goes through every page.

### What is on the ISO

The ISO carries applications to work and play with, beside the Plasma desktop, the KDE applications every desk pins and Firefox ESR. They run in the live session with no network, and the installer copies them to the new system:

| For | On the ISO |
|---|---|
| Documents, spreadsheets, presentations | Calligra Words, Sheets and Stage; Okular for PDFs |
| Images | GIMP, KolourPaint, Gwenview |
| Video | Kdenlive to edit, Haruna to watch. Kdenlive has no Motion Tracker effect: KDOS builds its engine without the OpenCV library it needs |
| Audio | Kwave to edit, Elisa to listen |
| Webcam, torrents | Kamoso, KTorrent |
| Games | KPatience, KMines, KSudoku, KMahjongg, KBlocks, KBreakout, KNetWalk, Kapman and Luanti |
| Retro games | RetroArch with NES, SNES, Mega Drive, Game Boy and Game Boy Advance cores, Stella for the Atari 2600, and DOSBox Staging. They come with no games |

Two groups add the rest in one step:

- `everyday` is LibreOffice and Thunderbird.
- `games` is SuperTux, SuperTuxKart, Neverball, Wesnoth, Xonotic, OpenTTD and other free games.

You can add a group from the installer's application page, from the Welcome tour's Make It Yours page, or with `sudo kdos update install <group>`.

### Adding software

Everything the ISO does not carry is a download away. KDOS packages software as *ports*: a port is a program KDOS compiles from a recipe in its own repository.

Software comes three ways. Discover, the software centre, shows all three side by side once it has fetched the release's package index, which it does when it opens with a network:

| Way | What it is | From a terminal |
|---|---|---|
| **Native, prebuilt** | Any of the 2,486 ports, such as LibreOffice, GIMP, Krita, Blender, Thunderbird or Wine, compiled for this release and downloaded from its signed package server. Discover labels it *Prebuilt* | `sudo kdos update install <name>` |
| **Native, built here** | The same port, compiled on your machine from its recipe. Discover labels it *Built from source* | `sudo kdos update install --source <name>` |
| **Boxed** | A Debian application, built on demand into a *box*, a container of its own: Discover offers the desktop applications in Debian's catalogue, less a short list that cannot work in a box, and `kdos app` the 98 applications of KDOS's own catalogue. A box keeps the application's libraries apart from the system, not your files from the application: it [shares your home folder](docs/kdos/06-reference/known-gaps.md#a-box-is-not-a-security-boundary-against-you). Discover labels it *Box app* | `kdos app install <id>` |

Each native application with a menu entry has been started on KDOS, but they have [not been used in earnest](docs/kdos/06-reference/known-gaps.md#the-native-applications-have-been-opened-not-used), so expect rough edges.

Ports also come in 26 groups, so a set installs in one step. Some examples, each with a note of what it does:

```sh
kdos update groups                     # every group, whether it is installed, and its download size
sudo kdos update install everyday      # a group: LibreOffice and Thunderbird
sudo kdos update install krita         # one program, prebuilt
kdos app search scribus                # the boxed catalogue
kdos app install app.scribus           # a boxed application
```

[Applications](docs/kdos/02-user-guide/applications.md) covers every way in full.

### The full offline ISO

The release also has a *full offline ISO*, `kdos-full-v0.3.iso`, for a computer with no network, or a slow one. It is the same live system, with every native prebuilt package of the release and the source of every port on the medium.

Started from it, the live session, Discover, the installer's groups and `sudo kdos update install` take native software from the stick with no network. An installed system does too once the stick is mounted at `/mnt/iso` ([The full offline ISO](docs/kdos/03-architecture/packaging.md#the-full-offline-iso)). Boxed applications still come from Debian over the network.

It is many times the size of the live ISO, so it is stored in parts of under 2 GB each, `kdos-full-v0.3.iso.part01` onwards. The [release page](https://github.com/kunaldawn/kdos/releases/tag/v0.3) gives the exact size and the number of parts, and the full ISO needs a USB stick at least that large. `SHA256SUMS` lists every part and the whole image.

The script [`kdos-get-full.sh`](https://github.com/kunaldawn/kdos/releases/download/v0.3/kdos-get-full.sh) does it all on Linux. It:

- checks `SHA256SUMS` against the release key `ccb53bac7fdba3cd` as [Check it](#check-it) does by hand
- downloads each part from GitHub, and once more when one arrives corrupt
- picks up where a stopped download left off
- checks every part, joins them and checks the image

It needs curl or wget, OpenSSL 3 and `xxd`:

```sh
sh kdos-get-full.sh v0.3
```

To do the same by hand, download every part, `SHA256SUMS`, `SHA256SUMS.sig` and `kdos-release.pub` into one folder, and check the signature as in [Check it](#check-it). Then join the parts into one file and check it against the list:

```sh
cat kdos-full-v0.3.iso.part* > kdos-full-v0.3.iso
grep ' kdos-full-v0.3.iso$' SHA256SUMS | sha256sum -c
```

It must print `kdos-full-v0.3.iso: OK`.

### Staying up to date

A KDOS update is the next release as a whole, not a stream of single packages. Nothing downloads by itself: KDOS looks for a new release only when you open Discover or run `sudo kdos update fetch`.

How the update goes in depends on how many system slots the computer has.

**With two system slots.** Discover's **Updates** page offers the new release:

- **Update** writes it into the slot you are not running while you keep working.
- **Restart** starts it on trial.

Once the new version has started and stayed up for a minute it is kept. A version that does not get that far is undone by itself: at the next start on UEFI, within three starts on legacy BIOS. From a terminal:

```sh
sudo kdos update fetch             # the newest signed release information
kdos update check                  # what an update would change
sudo kdos update apply --mount     # mount the other slot and write the next release into it
```

Then restart, and the new version starts on trial in the same way.

**Going back.** System Settings › System Versions lists the slots and starts the other one at the next boot, which is also the way back by hand. On a computer that does not log in by itself, a desktop that breaks only after you log in [is not undone on its own](docs/kdos/06-reference/known-gaps.md#without-automatic-login-a-desktop-that-breaks-only-after-a-login-is-not-rolled-back), so go back this way. Where the desktop is too broken to open System Settings, `sudo kdos-bootctl try <slot>` on the text console (`Ctrl+Alt+F2`) does the same.

**With one slot.** Discover does not offer the update. Run `sudo kdos update fetch` and then `sudo kdos update apply`, which installs the release's signed packages over the running system, with no undo.

Going back to the other slot has been tested on virtual machines only, and moving an installed machine from one published release to the next has not been tested yet.

### The book on board

Every KDOS machine carries the [KDOS book](docs/kdos/README.md), the full manual, readable offline. Open it from the **Library** category of the application menu, or run `kdos-doc`.

The second book, [KDOS from Scratch](https://kdos.dev/kfs/), builds the system phase by phase and package by package. `sudo kdos update install kdos-kfs` puts it on the machine too. [The books](https://kdos.dev/books/) says what is in each.

### Building, help and the licence

[Build it yourself](https://kdos.dev/build/) says how to build the ISO from this repository, how to contribute a port and which licences KDOS is under. The [FAQ](https://kdos.dev/faq/) answers the common questions, and the [spec sheet](https://kdos.dev/specs/) has every fact about the release and what it cannot do yet. Questions and bugs go to [GitHub issues](https://github.com/kunaldawn/kdos/issues).
