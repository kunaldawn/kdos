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
distribution: every package of a release is compiled from the recipes in
[its own repository]({{REPO}}), apart from firmware and the
[few files listed](book:01-philosophy/why-kdos.md#what-is-not-built-from-source). Each answer
below is short and links to the page of the KDOS book that has the whole of it.

## About KDOS

### Is it ready for daily use?

Not for most people yet. KDOS {{VERSION}} is an early release by one person, tested in virtual
machines, with no support commitment and no list of tested hardware: if something breaks on your
hardware, you may be the first to see it. The desktop and the ported applications are the least
proved parts. Try it in a virtual machine or from a USB stick first. The book's
[Status](book:06-reference/status.md#overall-maturity) and
[Known gaps](book:06-reference/known-gaps.md) say exactly what has and has not been run.

### Why musl?

The C library is the layer nearly every program on Linux is built on; most distributions use
glibc. musl is a small C library that stays close to the standards, which suits a system meant to
be understood in full. It costs something: some upstream code assumes glibc and needs a build flag
or a patch, and programs built for glibc do not run on KDOS itself, at best inside a box (see
[What is a box?](#what-is-a-box)). The book's
[decision](book:01-philosophy/decisions.md#musl-as-the-host-c-library) says what it closes off.

### Why no systemd?

Each job systemd does is done on KDOS by a separate program that does only that job, and each can
be read and replaced on its own. The first program to start (PID 1) is sysvinit, with runlevels
and numbered shell scripts you can read; `ksvc`, KDOS's own supervisor, keeps the services running,
and elogind gives Plasma the login sessions it needs. Plasma, KWin and the KDE applications are
upstream's releases, not forks. KDOS patches a KDE module only where no setting does the job, and
each patch is meant to go upstream. The
[principle](book:01-philosophy/principles.md#no-systemd-init-units-or-service-manager) names
each replacement and what the choice costs.

### How big is it?

The live ISO is under {{ISO_LIMIT}} and holds the base system, the Plasma desktop, the core KDE
applications and Firefox. A whole-disk install with the two system slots (two copies of the
system, so an update can be undone) needs {{DISK}} with the default {{SWAP}} of swap. In all there
are {{PORTS}} ports, the programs KDOS compiles from its own recipes; beyond the base the ISO
installs, each installs prebuilt only when you ask for it. The
[spec sheet](page:specs) has the rest of the numbers.

### Who makes it, and where do I report a bug?

{{AUTHOR}}, in India. Bugs and reports of how KDOS ran on a machine go to
[GitHub issues]({{ISSUES}}), through the forms there, which ask for the release, whether it ran live,
installed or in a virtual machine, and the file `kdos report` writes. Questions go to
[GitHub Discussions]({{REPO}}/discussions); there is no chat. A security problem is reported
privately, as [the security policy](repo:SECURITY.md) says. Read
[Known gaps](book:06-reference/known-gaps.md) first, because what it lists is already known.

### Does KDOS collect anything about me?

No. KDOS has no telemetry, no analytics and no account: KUserFeedback, KDE's usage-report
library, is not ported, and every KDE program that can use it is built without it. Firefox ESR,
LibreWolf and Thunderbird are built with telemetry and the crash reporter off, and Chromium with
metrics reporting off. `kdos report` writes a file on your machine and sends it nowhere; you
attach it to a bug report yourself, after reading it.

Nothing KDOS ships downloads anything on a timer. The network is used when you ask: Discover's
Refresh, `kdos update`, installing a program or a box. The two exceptions are the clock, which
chrony sets from `pool.ntp.org`, and the location a program asks for, which GeoClue looks up from
the Wi-Fi networks around you at beaconDB, without asking first
([Known gaps](book:06-reference/known-gaps.md#a-boxed-application-is-given-your-location-without-being-asked)).
NetworkManager's captive-portal check is off until you turn it on in the welcome tour. Firefox,
once started, still fetches its security lists (Safe Browsing, certificate revocations) and checks
its add-ons for updates, as the tour's Privacy page says. A box app
from its vendor, such as Chrome, Visual Studio Code or Steam, collects what its vendor's terms say.
The [principle](book:01-philosophy/principles.md#offline-by-construction) has the whole list.

This site is served by GitHub Pages, which keeps the logs GitHub's privacy statement describes. Its
pages load nothing from another host and set no cookie; the accent you pick is kept in your own
browser.

## Software

### Will my program run?

Anything among the {{PORTS}} ports installs prebuilt, and Discover offers to build most of
Debian's desktop applications into a box. The native applications have been started on KDOS but
not yet used in earnest. A program shipped only as a glibc binary, as most commercial software and
AppImages are, does not run on KDOS itself; it may run inside a box you make, or not at all. There
is no Flatpak or Snap, and Windows programs have Wine. [Applications](book:02-user-guide/applications.md) covers every way.

### What is a box?

A box is a container, a walled-off copy of another system's libraries, that holds one Debian
application and runs it without administrator rights (KDOS uses rootless Podman for this). It
keeps that application's libraries apart from KDOS's own. It has a row in the menu, opens its file
types and has a command, like a native program; only the first start in a session is slower. It
does not keep your files from the application: it
[shares your home folder](book:06-reference/known-gaps.md#a-box-is-not-a-security-boundary-against-you).
You can also make a box of your own over another distribution's image with `kdos-box create`, and
run a glibc program in it; [Boxes](book:02-user-guide/applications.md#boxes) says how.
[What an alien app is](book:02-user-guide/applications.md#what-an-alien-app-is) has the rest.

### How do updates and rollback work?

An update is the next release as a whole. On a whole-disk install of {{DISK}} or more, with the
two system slots left ticked as they are by default, there are two copies of the system, the *system slots*: an update is written into the one you are not
running, and the next restart tries it. A version that does not start is undone by itself (at the
next start on UEFI, within three on legacy BIOS), and System Settings › System Versions goes back
by hand. With one slot, the release's signed packages install over the running system, with no
undo. Nothing updates until you ask. Going back has been tested on virtual machines only, and an
update from one published release to the next has not been tested yet.
[A/B root slots](book:02-user-guide/installation.md#ab-root-slots) explains it, and
[Staying up to date](page:download#staying-up-to-date) has the commands.

## Hardware

### What hardware does it support?

A 64-bit x86 PC with UEFI or BIOS firmware and 4 GB of memory, as far as the Linux kernel's
drivers and the firmware files go; there is no ARM or other architecture. The ISO carries Intel's,
AMD's, MediaTek's and Realtek's firmware, the Qualcomm Atheros and Broadcom Wi-Fi of most laptops
and the Cirrus and TI speaker amplifiers, and `sudo kdos firmware sync` installs what other devices
ask for over a network, and the installer adds them to the new system when it has one; that command has not yet been run on real hardware. Broad hardware support
is not a goal, and nothing is tested against a wide range of devices.
[Firmware](book:02-user-guide/administration.md#firmware) has the details.

### Does NVIDIA graphics work?

Through the open drivers only: Mesa's nouveau for OpenGL and NVK for Vulkan. There is no port of
NVIDIA's own driver. A GeForce GTX 950 or newer draws in software until
`sudo kdos firmware sync` has installed NVIDIA's firmware, which needs a network first, over
Ethernet, a USB-tethered phone or a supported Wi-Fi card. The installer adds it to the new system
when it has a network; see
[Known gaps](book:06-reference/known-gaps.md#the-installation-medium-leaves-nvidias-and-the-less-common-firmware-out).

### Does it work with Secure Boot?

No. KDOS's boot loader is not signed and KDOS enrols no keys, so a machine with Secure Boot on
refuses the medium before anything of KDOS appears. Turn Secure Boot off in the firmware setup
first; [Known gaps](book:06-reference/known-gaps.md#secure-boot-is-not-supported) has the
messages to expect.

### Can I dual boot it with Windows or another Linux?

Yes, with some work. The installer does not shrink another system's partition, so you shrink it
first in Partition Manager and install KDOS into the space; that install gets one system slot, so
updates cannot be undone. On UEFI KDOS's boot menu has an entry for Windows or the other Linux,
found on the disk's EFI partitions; on legacy BIOS the other system no longer starts from that
disk. [Beside another system](book:02-user-guide/installation.md#beside-another-system)
has the steps.

### Does it run in VirtualBox?

Yes, in VirtualBox 7, with the type set by hand to **Linux**, version **Other Linux (64-bit)**,
and the **VMSVGA** graphics controller. There are no guest additions, so the screen does not
follow the window and there is no shared clipboard. QEMU with KVM is what KDOS is developed and
tested in; [Boot it in a virtual machine](page:download#boot-it-in-a-virtual-machine) has both.

### What is the live session's password?

`kdos`, for the `kdos` account and for `root`. An installed system has the accounts and passwords
you choose in the installer, and its root account is locked by default.
