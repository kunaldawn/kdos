# How KDOS differs

This chapter sets KDOS beside other Linux distributions, one topic at a time. Read
[Why KDOS](why-kdos.md) first. The choices that were close are argued in [Decisions](decisions.md).

## At a glance

| | A typical mainstream distribution | KDOS |
|---|---|---|
| C library | glibc | musl |
| Core commands | GNU and util-linux | The same |
| Init | systemd | sysvinit, numbered scripts and `ksvc` |
| Display | Wayland and Xorg | Wayland, with Xwayland for programs that need X |
| Desktop | A choice of several | KDE Plasma only |
| Packages | Prebuilt, from an archive | Prebuilt by the release, or built on your machine from the same recipe |
| Applications | Packages, Flatpak or Snap | Native ports, and Debian applications in containers; Flatpak once you add a source |
| Updates | A package manager changes the running system | A signed image goes into a second root slot, and is kept after a healthy boot |
| Processors | Several | x86-64 only |
| Support | A vendor or a community | None |

KDOS borrows from several families. It compiles everything like Gentoo, uses musl like Alpine, aims
at identical rebuilds like NixOS and Debian, and keeps applications apart from the system like
Fedora Silverblue.

## The C library

Debian, Fedora, Arch and most others build on glibc. Alpine and one flavour of Void use
[musl](../06-reference/glossary.md#musl), and so does KDOS, because musl is small enough for one
person to read.

What this costs:

- Source that assumes glibc needs a flag or a patch.
- musl cannot choose between builds of a library for different processors. Instead,
  [`kdos march`](../04-programs/kdos-command.md#kdos-march) measures whether a port gets faster when
  built for your processor.
- A program built for glibc does not start on the host. A 64-bit one prints an explanation and exits
  127. Run it in a box, which is Debian and has glibc.

See [Decisions](decisions.md#musl-as-the-host-c-library).

## The core userland

Alpine ships BusyBox, one program that acts as many small commands. KDOS ships the full tools, each
its own program: GNU coreutils, grep, sed, gawk, findutils, diffutils, patch and tar, with
util-linux for `mount` and its relatives and procps-ng for `ps` and `top`.

Compact tools differ from GNU's in ways that fail silently, such as an `install` that ignores a
mode. On a system that compiles everything, every port would pay for that. The full tools cost a few
megabytes.

See [Decisions](decisions.md#gnu-at-every-name-no-multi-call-userland) and
[which package owns each name](../03-architecture/packaging.md#the-base-userland).

## Init and service supervision

Most distributions use systemd. Gentoo and Alpine use OpenRC, and Void uses runit. KDOS uses
sysvinit.

`init` runs `/etc/init.d/rcS`, which runs the numbered scripts in that directory in order. A script
that runs a daemon starts it under [`ksvc`](../06-reference/glossary.md#ksvc), which restarts it
when it exits. To turn a service off, create a file with its name in `/etc/service.disabled/`.
`sshd` ships turned off this way.

Elogind tracks logins, as it does for Plasma on Alpine, Chimera Linux, Gentoo and Void. Turnstile
starts each user's own services at the first login and stops them at the last.
[Principles](principles.md#no-systemd-init-units-or-service-manager) lists the replacement for every
other systemd job.

You can read a whole boot from top to bottom as shell scripts. What this costs:

- There are no dependencies between services, only numeric order, and no service starts on demand.
- System Monitor cannot group processes by application.
- A volume group plugged in after boot has to be activated by hand, because lvm2's hotplug runs
  through `systemd-run`.

See [Boot and init](../03-architecture/boot-and-init.md#rcs-and-the-service-scripts).

## The display stack

Many distributions still offer an Xorg session. KDOS has no Xorg server and no X11 session. The
login screen is SDDM on KWin, and the only session is Plasma on Wayland.

KWin starts Xwayland inside a session for applications that need X. What this costs:

- A workflow built on a remote X display has nowhere to run. Share the desktop over RDP or VNC
  instead.
- SDDM's upstream still calls its Wayland greeter experimental.

See [Principles](principles.md#no-xorg-server-and-one-carve-out).

## The desktop

KDOS ships one desktop: KDE Plasma with KDE Gear, all but five modules that cannot run here. Most
distributions run Plasma on systemd. KDOS runs it on elogind and musl, as Alpine and Chimera Linux
do.

On top of Plasma come:

- **One look.** Eight accents colour everything from the boot menu to the desktop.
  [Phosphor mode](../06-reference/glossary.md#phosphor-mode), off by default, adds a CRT effect.
- **KDOS in Plasma's own places.** Discover installs ports, packs and boxes and updates the system.
  System Settings has pages for boxes, the root slots, the firewall and the look. KRunner runs
  KDOS's commands.
- **Windows** that float and snap. An automatic tiler is included, off.

None of KDOS's own code that runs as root or before the login links Qt or any other toolkit, so a
broken Qt cannot take the repair tools with it.

See [Decisions](decisions.md#kde-plasma-and-all-of-gear-as-the-desktop).

## Packages and recipes

Arch's `PKGBUILD` and Gentoo's ebuilds are shell scripts that the package tool runs to read them. A
KDOS recipe, called a [port](../06-reference/glossary.md#port), is two files. `kpkgbuild` holds the
metadata, which is parsed and never run:

```ini
name        = zlib
version     = 1.4
release     = 1
source      = https://zlib.net/$name-$version.tar.gz
sha256      = 02dd159783677a749c04adbdd02b55b8a2bcc7e054f51b76b549199a916ad584  zlib-1.4.tar.gz
description = Compression library implementing the deflate compression method
homepage    = https://zlib.net/
license     = Zlib
```

`build.sh`, beside it, is an ordinary bash script that builds the unpacked source.

There is nothing like Gentoo's USE flags. Each port has one configuration, so a prebuilt package
either matches your recipe exactly or is not used. To change how a package is configured, edit its
recipe.

See [Packaging](../03-architecture/packaging.md) and
[Writing ports](../05-developer/writing-ports.md).

## Sources and reproducible builds

Like Nix and Guix, KDOS identifies every upstream file by its SHA-256. The files are kept in an
archive where nothing is replaced, so an old checkout still finds the exact bytes it names. The
build itself has no network.

Building a package twice gives the same bytes, apart from [four packages](../03-architecture/packaging.md#reproducible-packages). Debian and Arch work towards this
package by package; in KDOS `kpkg` does it for every recipe. Check one with
`kpkg verify --repro <port>`.

The cost falls on whoever adds a port: dependencies must be bundled and sources published first. See
[Principles](principles.md#offline-by-construction).

## Self-hosting

A [self-hosting](../06-reference/glossary.md#self-hosting) system can rebuild itself with its own
tools. Gentoo can, and so can KDOS.

The release is built by the previous release's compilers, in an image called the KDOS SDK. The build
then makes its own compiler twice over, and everything after that is built by it. See
[How KDOS is built](../05-developer/how-kdos-is-built.md).

On your machine, install the build tools and rebuild what you like:

```sh
sudo kdos update install build-tools
sudo kdos update install --source <port>
```

KDOS does not attempt Guix's bootstrap from a tiny seed. Six compilers start from [upstream binaries](why-kdos.md#bootstrap-seeds), and the first SDK was built with Alpine's. A full
[`kdos rebuild`](../04-programs/kdos-command.md#kdos-rebuild) from the medium [has not been run to the end](../06-reference/known-gaps.md#an-offline-kdos-rebuild-from-the-medium-has-not-been-run-to-the-end).

## Configuration

NixOS and Guix generate the system's configuration from one declaration. In KDOS every setting is a
file you edit in place, or that System Settings edits for you. Plasma looks for each of its files in
this order:

1. `~/.config`, which is yours;
2. `/etc/xdg`, the machine owner's;
3. `/usr/share/kdos/xdg`, KDOS's defaults.

An update therefore never overwrites your choice. The cost is that you cannot roll back a
configuration change the way NixOS does. See [Configuration](../06-reference/configuration.md).

## Applications

There are three ways to get an application, and Discover shows them all.

**Native ports.** These work as on any binary distribution: compiled from the ports tree, signed,
and installed prebuilt with Discover or `kdos update install`. You can also build each one on your
machine.

**Boxed applications.** The catalogue lists about 90 applications that KDOS does not port. Each is a
set of Debian packages, or its publisher's own download. Installing one makes podman build it on
your machine and run it in a [box](../06-reference/glossary.md#box). It gets a menu entry, a command
and its file types. You can carry the result to another machine as a
[pack](../06-reference/glossary.md#pack), with no network.

**Flatpak.** The `flatpak` command and Discover's support are in the base, but no source is
configured. Add Flathub in Discover under **Settings > Flatpak**, or type:

```sh
flatpak remote-add --if-not-exists flathub https://dl.flathub.org/repo/flathub.flatpakrepo
```

It installs for your account only, needs no password, and survives updates and rollbacks. There is
no Snap.

A box differs from a Flatpak in what it protects. By default it shares your home directory, so it is
not a jail for a malicious program. It cannot use KWin's window list, fake input, screen capture or
clipboard control unless its profile grants them.

What this costs:

- A catalogue application needs a network and minutes of apt to install.
- On a live session it is held in memory, and lost at power-off unless the medium has a
  [persistent store](../02-user-guide/getting-started.md#keep-what-you-change).

See [Applications](../02-user-guide/applications.md) and
[Packs and boxes](../03-architecture/packs-and-boxes.md).

## Updates

Debian and Fedora update the running system. Silverblue, KDE Linux, ChromeOS and Android write a new
image beside the running one and restart into it, and KDOS does the same.

An installed disk has two root filesystems, called [root slots](../06-reference/glossary.md#root-slot). Discover or `kdos update apply` writes the release's
signed image into the slot that is not running, adds the software you installed yourself, and asks
for a restart. The new slot is kept only after it has started and run for a minute. Otherwise the
machine goes back to the old one.

- KDOS is released, not rolling. A machine changes when it takes a release.
- Nothing installs an update on its own. The nightly check looks only at what is already on the
  machine.
- `kdos update apply --source` compiles the update on your machine, which takes hours for a large
  set.

[Known gaps](../06-reference/known-gaps.md#boot-and-updates) says what has not been tested. See
[Packaging](../03-architecture/packaging.md#updating-a-machine).

## The security model

Fedora confines programs with SELinux, and Debian and Ubuntu with AppArmor. The large distributions
start under Secure Boot and have security teams. KDOS has none of these. It is a workstation for one
person, and protects less:

- Boxed applications cannot drive the desktop, unless their profile lets them.
- Root daemons check who is calling, and never take a path from the caller.
- Every source, package and update is verified by a hash or a signature.
- `kdos cve` compares what is installed with a list of known vulnerabilities, offline.

What it does not do:

- There is no Secure Boot, no verified boot and no TPM unlocking. An encrypted disk asks for a
  passphrase at boot.
- Membership of `wheel` is effectively root.
- A box shares your home directory.
- There are no advisories and no automatic updates.
- The release key is the root of trust for everything on the host.

Read [What is not protected](../03-architecture/security-model.md#what-is-not-protected) before you
rely on any of it.

## What you give up

**Hardware coverage.** KDOS runs on x86-64 only and is not tested on a wide range of machines. The
medium carries the firmware most machines need, and `kdos firmware sync` fetches the rest. Secure
Boot must be turned off, because the boot loader is unsigned.

**Support.** There is no vendor, no certified hardware and no promise about moving between release
lines.

**Commercial software.** Software that needs glibc or systemd on the host runs in a box or not at
all.

**Build time.** If you build KDOS yourself, [the first build](../05-developer/developing.md#the-first-build) takes a day or more.

**Parts of Plasma.** Missing are:

- "Get New…", because nothing downloads at run time unless you ask;
- DrKonqi's crash dialog, because its build requires libsystemd;
- Plasma's own login manager, because it needs systemd;
- KDE's translations: the system is in English only.

## See also

- [Why KDOS](why-kdos.md): who it suits
- [Principles](principles.md): the rules behind these differences
- [Architecture overview](../03-architecture/overview.md): the running system as a whole
- [Known gaps](../06-reference/known-gaps.md): what does not exist

<!-- book-nav -->
---

*Part I — Introduction, chapter 2.* Previous: [1. Why KDOS](why-kdos.md) · [Contents](../README.md) · Next: [3. Principles](principles.md)
