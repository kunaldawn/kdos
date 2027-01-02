---
title: FAQ · KDOS
description: Short answers about KDOS: whether it is ready for daily use, why musl and no systemd, whether a program will run, boxes, updates and rollback, dual booting, hardware, NVIDIA, Secure Boot, VirtualBox, privacy, and who makes it.
icon: faq
---

<!--
  The FAQ, /faq/: short answers, each pointing into the books for the
  whole of it. The format is described at the top of script/site/mksite.py.
-->

# FAQ

KDOS is an independent Linux distribution with the KDE Plasma desktop. It is not based on another
distribution. Every package of a release is compiled from the recipes, the build instructions, in
[its own repository]({{REPO}}). The exceptions are firmware and the
[few files listed](book:01-philosophy/why-kdos.md#what-is-not-built-from-source).

Each answer below is short and links to the page of the KDOS book that covers the subject in full.

## About KDOS

### Is it ready for daily use?

Not for most people yet. KDOS {{VERSION}} is an early release made by one person and tested in
virtual machines. It comes with no support commitment and no list of tested hardware, so if
something breaks on your hardware, you may be the first to see it. The desktop and the ported
applications are the least proved parts.

Try it in a virtual machine or from a USB stick first. The book's
[Status](book:06-reference/status.md#overall-maturity) and
[Known gaps](book:06-reference/known-gaps.md) say exactly what has and has not been run.

### Why musl?

The C library is the layer nearly every program on Linux is built on. Most distributions use one
called glibc. KDOS uses musl, a small C library that stays close to the standards. That suits a
system meant to be understood in full.

The choice costs something:

- Some upstream code, the code as a program's own authors publish it, assumes glibc and needs a
  build flag or a patch.
- Programs built for glibc do not run on KDOS itself. At best they run inside a box (see
  [What is a box?](#what-is-a-box)).

The book's [decision](book:01-philosophy/decisions.md#musl-as-the-host-c-library) says what it
closes off.

### Why no systemd?

systemd is a suite of programs that starts a Linux system, keeps its services running and tracks
who is logged in, among other jobs. On KDOS each of those jobs is done by a separate program that
does only that job, and you can read and replace each one on its own:

- **sysvinit** is the first program to start (PID 1). It uses runlevels, the numbered states it
  holds the machine in, and numbered shell scripts you can read.
- **`ksvc`**, KDOS's own supervisor, keeps the services running.
- **elogind** gives Plasma the login sessions it needs.

Plasma, KWin and the KDE applications are upstream's releases, not forks. KDOS patches a KDE module
only where no setting does the job, and each patch is meant to go upstream. The
[principle](book:01-philosophy/principles.md#no-systemd-init-units-or-service-manager) names
each replacement and what the choice costs.

### How big is it?

The live ISO, the disc image you download and start the computer from, is under {{ISO_LIMIT}}. It
holds the base system, the Plasma desktop, the core KDE applications and Firefox.

A whole-disk install with the two system slots needs {{DISK}} with the default {{SWAP}} of swap,
the disk space the kernel uses when memory runs short. The two slots are two copies of the system,
kept so that an update can be undone.

In all there are {{PORTS}} ports, the programs KDOS compiles from its own recipes. The ISO installs
the base. Each port beyond that installs prebuilt, and only when you ask for it. The
[spec sheet](page:specs) has the rest of the numbers.

### Who makes it, and where do I report a bug?

{{AUTHOR}}, in India.

- **Bugs, and reports of how KDOS ran on a machine,** go to [GitHub issues]({{ISSUES}}), through
  the forms there. The forms ask for the release, whether it ran live, installed or in a virtual
  machine, and the file `kdos report` writes.
- **Questions** go to [GitHub Discussions]({{REPO}}/discussions). There is no chat.
- **A security problem** is reported privately, as [the security policy](repo:SECURITY.md) says.

Read [Known gaps](book:06-reference/known-gaps.md) first, because what it lists is already known.

### Does KDOS collect anything about me?

No. KDOS has no telemetry (usage data sent back to the maker), no analytics and no account:

- KUserFeedback, KDE's usage-report library, is not ported, and every KDE program that can use it
  is built without it.
- Firefox ESR, LibreWolf and Thunderbird are built with telemetry and the crash reporter off.
- Chromium is built with metrics reporting off.
- `kdos report` writes a file on your machine and sends it nowhere. You attach it to a bug report
  yourself, after reading it.

Nothing KDOS ships downloads anything on a timer. The network is used when you ask: Discover's
Refresh, `kdos update`, installing a program or a box. There are two exceptions:

- The clock, which chrony sets from `pool.ntp.org`.
- The location a program asks for. GeoClue, the location service, looks it up at beaconDB, an
  online lookup service, from the Wi-Fi networks around you, without asking first
  ([Known gaps](book:06-reference/known-gaps.md#a-boxed-application-is-given-your-location-without-being-asked)).

Three other cases are separate:

- NetworkManager's captive-portal check, the request that detects a network's sign-in page, is off
  until you turn it on in the welcome tour. In the live session it is on.
- Firefox, once started, still fetches its security lists (Safe Browsing, certificate revocations)
  and checks its add-ons for updates, as the tour's Privacy page says.
- A box app from its vendor, such as Chrome, Visual Studio Code or Steam, collects what its
  vendor's terms say.

The [principle](book:01-philosophy/principles.md#offline-by-construction) has the whole list.

This site is served by GitHub Pages, which keeps the logs GitHub's privacy statement describes. Its
pages load nothing from another host and set no cookie. The accent you pick is kept in your own
browser.

## Software

### Will my program run?

It depends on how the program is shipped:

- **One of the {{PORTS}} ports** installs prebuilt. The native applications have been started on
  KDOS but not yet used in earnest.
- **Most of Debian's desktop applications** can be built into a box, which Discover offers to do.
- **An AppImage** opens with a double click, which offers to install it in a box or to run it once.
- **Any other program shipped only as a glibc binary**, as most commercial software is, does not run
  on KDOS itself. It may run inside a box you make, or not at all.
- **Windows programs** have Wine, a program that runs Windows software on Linux.
- **A Flatpak**, an application package made for any Linux distribution, installs once you
  [add Flathub](book:02-user-guide/applications.md#flatpaks), where most of them are published. KDOS
  comes with no source of Flatpaks set up.

There is no Snap. [Applications](book:02-user-guide/applications.md) covers every way.

### What is a box?

A box holds one Debian application and keeps that application's libraries apart from KDOS's own.
It is a container, a walled-off copy of another system's libraries, and it runs the application
without administrator rights. KDOS uses rootless Podman for this.

A boxed application behaves like a native program: it has a row in the menu, opens its file types
and has a command. Only the first start in a session is slower.

A box does not keep your files from the application: it
[shares your home folder](book:06-reference/known-gaps.md#a-box-is-not-a-security-boundary-against-you).

You can also make a box of your own over another distribution's image with `kdos-box create`, and
run a glibc program in it. [Boxes](book:02-user-guide/applications.md#boxes) says how.
[What an alien app is](book:02-user-guide/applications.md#what-an-alien-app-is) has the rest.

### How do updates and rollback work?

An update is the next release as a whole. Nothing updates until you ask. What happens then depends
on how many *system slots*, copies of the system, the install has.

**With two slots.** You have two when you install to a whole disk of {{DISK}} or more and leave the
two system slots ticked, as they are by default. An update is written into the slot you are not
running, and the next restart tries it. A version that does not start is undone by itself: at the
next start on UEFI, within three on legacy BIOS. You can also go back by hand in
System Settings › System Versions.

**With one slot.** The release's signed packages install over the running system, with no undo.

Going back has been tested on virtual machines only, and an update from one published release to
the next has not been tested yet.
[A/B root slots](book:02-user-guide/installation.md#ab-root-slots) explains it, and
[Staying up to date](page:download#staying-up-to-date) has the commands.

## Hardware

### What hardware does it support?

A 64-bit x86 PC with UEFI or BIOS firmware and 4 GB of memory, as far as the Linux kernel's
drivers and the firmware files go. There is no ARM or other architecture.

Many devices need firmware, a file the system loads into the device before it works. The ISO
carries:

- Intel's, AMD's, MediaTek's and Realtek's firmware;
- the Qualcomm Atheros, Broadcom, Marvell and TI Wi-Fi and Bluetooth of most laptops;
- NVIDIA's, for the GeForce GTX 950 to the RTX 40.

The Broadcom BCM4360, BCM4352 and BCM43142, the Wi-Fi of many MacBooks from 2013 on, run on
Broadcom's own closed driver, which the ISO carries. It has not been tried on such a laptop yet.

For other devices, the Cirrus and TI speaker amplifiers of some laptops among them, `sudo kdos
firmware sync` installs what they ask for over a network. That command has not yet been run on real
hardware. The installer adds those files to the new system when it has a network.

Broad hardware support is not a goal, and nothing is tested against a wide range of devices.
[Firmware](book:02-user-guide/administration.md#firmware) has the details.

### Does NVIDIA graphics work?

Through the open drivers only: Mesa's nouveau for OpenGL and NVK for Vulkan. There is no port of
NVIDIA's own driver.

The ISO carries NVIDIA's firmware for the GeForce GTX 950 to the RTX 40. No such card has been
tried with it yet. An RTX 50 draws in software, on the processor instead of the graphics card,
until `sudo kdos firmware sync` has installed the rest of NVIDIA's firmware. That command needs a network first, over
Ethernet, a USB-tethered phone or a supported Wi-Fi card. The installer adds the firmware to the
new system when it has a network; see
[Known gaps](book:06-reference/known-gaps.md#the-installation-medium-leaves-rtx-50-and-the-less-common-firmware-out).

### Does it work with Secure Boot?

No. Secure Boot is a firmware feature that starts only boot loaders signed with a key it trusts.
KDOS's boot loader is not signed and KDOS enrols no keys, so a machine with Secure Boot on refuses
the medium before anything of KDOS appears. If Windows on the same computer uses BitLocker, find
its recovery key first: Windows asks for it at its next start after Secure Boot is turned off. Then
turn Secure Boot off in the firmware setup;
[Known gaps](book:06-reference/known-gaps.md#secure-boot-is-not-supported) has the
messages to expect.

### Can I dual boot it with Windows or another Linux?

Yes, on a computer that starts in UEFI mode. Shrink the other system's partition first, in Windows'
own Disk Management, and choose **Install beside what is there** in the installer: KDOS goes into the
free space, and no other partition is written to. When the space holds two system slots, updates can
be undone there too.

What happens to the other system depends on the firmware:

- **On UEFI,** KDOS's boot menu has an entry for Windows or the other Linux, found on the disk's
  EFI partitions.
- **On legacy BIOS,** KDOS can go only into partitions you make yourself, and the other system does
  not start from that disk after the install.

[Beside another system](book:02-user-guide/installation.md#beside-another-system)
has the steps.

### Does it run in VirtualBox?

Yes, in VirtualBox 7, with the type set by hand to **Linux**, version **Other Linux (64-bit)**,
and the **VMSVGA** graphics controller. The guest additions, VirtualBox's drivers inside the
virtual machine, are part of KDOS. With them the screen follows the window, shared folders are
mounted and the clipboard is shared. Drag and drop and seamless mode do not work.

QEMU with KVM is what KDOS is developed and tested in.
[Boot it in a virtual machine](page:download#boot-it-in-a-virtual-machine) has both.

### What is the live session's password?

`kdos`, for the `kdos` account and for `root`. An installed system has the accounts and passwords
you choose in the installer, and its root account is locked by default.
