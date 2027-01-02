# Decisions

This chapter records the choices in KDOS where a reasonable engineer could have gone the other way.
Most entries give the choice, the alternative, why it lost and what the choice costs. Read it before
you propose a different approach. [Principles](principles.md) holds the rules these entries assume.

## Index

| Subject | Choice |
|---|---|
| [The desktop](#kde-plasma-and-all-of-gear-as-the-desktop) | KDE Plasma and all of KDE Gear that can run here |
| [The compositor](#kwin-is-the-compositor) | KWin, configured and patched, never forked |
| [The login](#sddm-with-a-wayland-greeter) | SDDM with a Wayland greeter |
| [The look](#kdos-modern-with-phosphor-mode-on-request) | Eight accents from one palette; Phosphor mode off |
| [Windows](#floating-windows-with-smart-snap-tiling-on-request) | Floating with snap; a tiler included, off |
| [What the ISO carries](#a-base-on-the-medium-every-port-prebuilt-beside-it) | A base; every other port prebuilt in the binhost |
| [Finding software](#discover-with-kdos-backends-as-the-one-software-centre) | Discover, with KDOS backends; Flatpak with no source configured |
| [Application packaging](#one-pack-per-application-not-one-image) | One pack per application |
| [The system in a box](#debian-inside-boxes-not-alpine) | Debian |
| [The C library](#musl-as-the-host-c-library) | musl |
| [The core commands](#gnu-at-every-name-no-multi-call-userland) | GNU, in full |
| [PID 1](#sysvinit-as-pid-1) | sysvinit, with elogind and turnstile |
| [Where sources are kept](#upstream-archives-are-hash-checked-release-assets) | GitHub release assets, checked by hash |
| [The builder](#one-sdk-image-as-the-builder) | A previous release's own build tools |
| [CPU optimisation](#-march-measured-per-machine-not-chosen-for-a-population) | Measured on each machine |
| [Compiler flags](#one-release-flag-set-raised-per-port) | `-O2` with hardening; more only per port |
| [Vulnerability data](#alpines-security-database-not-nvd-or-osv) | A copy of Alpine's database |
| [Recipe format](#the-build-shell-lives-beside-the-recipe) | Two files: parsed metadata and ordinary bash |
| [The ports tree](#ports-are-shelved-by-subject-identity-is-the-bare-name) | Subject shelves; a port is its bare name |
| [KDOS's own code](#kdoss-own-code-is-divided-by-what-each-program-is) | Six areas under `src/` |
| [Build phases](#build-phases-are-named-banded-and-closed) | Thirteen, split by what depends on what |
| [Signing](#signing-the-index-not-every-package) | One signature over the index |
| [Updates](#updates-are-signed-slot-images-with-a-binhost-on-the-way) | Signed images into the other root slot |
| [The installer](#one-installer-backend-two-front-ends) | One backend, two front ends |
| [The demo](#freezing-a-demo-rather-than-writing-one) | A frozen fork of `bb` |
| [Narrowings](#narrowings) | Small choices that look like gaps |

## KDE Plasma and all of Gear as the desktop

KDOS runs KDE Plasma on Wayland, with every KDE Gear module that can work here. What KDOS has of its
own, such as boxes and the root slots, appears in Plasma's settings, panel and software centre.

The alternative was a desktop written for KDOS, small enough to read whole. It lost because most of
what a desktop does has nothing to do with KDOS: a lock screen that survives a crash, input methods,
a screen reader, monitors at different scales. Plasma has had years of real use at all of it.

Plasma was chosen among the complete desktops for three reasons:

1. Its 6.8 series runs on Wayland alone.
2. It runs without systemd. Alpine, Chimera Linux, Gentoo and Void ship it on elogind.
3. Its configuration is layered files, so KDOS's defaults need no patches to the programs that read
   them.

All of Gear is included because the applications share the look, the dialogs and the shortcuts with
no extra work.

Five Gear modules are left out:

- kjournald needs libsystemd.
- kmag reads the screen in a way Wayland does not allow.
- kmousetool needs X11.
- plasma-settings is for phones.
- colord-kde cannot see a display under Wayland.

Twelve of Plasma's own modules are left out:

- the GRUB theme, the Plymouth theme and the Plymouth settings page, because KDOS uses Limine and
  its own splash;
- DrKonqi, whose build requires libsystemd;
- Plasma Login Manager, which needs systemd;
- plasma-firewall, which drives firewalld or ufw through systemd;
- the KDE Frameworks 5 integration, because those frameworks are not built;
- the Bigscreen and Mobile shells, with the dialer, the messaging client and the nano shell they
  share.

**One version per family.** All of Plasma is at one version, all of KDE Frameworks at one and all of
Gear at one, because their modules require each other. A family moves in one change, and preflight
fails a module moved alone. Plasma takes a new minor release only once KDOS's own plugins are
rebuilt and pass their tests.

The cost is hundreds of recipes, hours more in a first build, and KDOS's plugins tested again at
every Plasma minor release. KDE's translations are not built, so the system is in English only.

## KWin is the compositor

KDOS builds KWin from its release source with a few patches. Its behaviour is set through
configuration in `/usr/share/kdos/xdg`, through scripts and effects, and through the window rules
that `kdos-appbox` writes for boxes. Only what none of those can do is a patch.

A fork would let KDOS change anything. It lost because a fork stops receiving upstream's fixes. A
patch either applies at the next release or fails loudly.

Two needs show where the line falls:

- **Phosphor mode's CRT effect** must be inside KWin. KWin refuses an effect built for any other
  version, bugfix releases included, so a separate package would stop loading without a word.
- **What a boxed application may use.** KWin already denies a tagged application some interfaces.
  The patch extends the list and lets a box's profile grant one back.

The cost is adjusting every patch at every Plasma release. Each patch says whether it has been
offered upstream.

## SDDM with a Wayland greeter

`init` starts SDDM on the first virtual terminal. Its greeter runs on `kwin_wayland` with no
Xwayland, and offers one session, Plasma on Wayland. The second virtual terminal keeps a text login.
If SDDM cannot start, `init` falls back to a password prompt, never to an automatic login.

A text login that starts the desktop from the shell profile would be one program fewer. It lost
because Plasma expects a display manager: Switch User asks it for a second login screen. Plasma's
own login manager needs systemd.

The cost is that SDDM's upstream calls its Wayland greeter experimental. Few distributions ship it,
so KDOS has to test every login, logout, user switch and suspend itself. An X11 greeter would put an
X server on the login path.

## KDOS Modern, with Phosphor mode on request

The look is Breeze, set square and painted in one of eight
[accents](../06-reference/glossary.md#accent), `bone` by default. Every colour file is generated
from one palette, so the machine wears one accent from the boot menu to the desktop.

Forking Breeze, the lock screen or the login theme would give more control. But forked
themes break at Plasma releases, often as a lock screen that draws nothing. Where KDOS must differ,
a package starts from the installed Breeze files at build time and applies a patch, so a mismatch
fails the build.

[Phosphor mode](../06-reference/glossary.md#phosphor-mode) adds a CRT effect to the whole screen. It
is off until you turn it on, with `kdos phosphor on`, the Welcome tour or System Settings' Desktop
Effects page:

- Its Retro preset's scanlines cost contrast.
- It cannot run on software rendering, so a virtual machine would look different from real hardware.
- While it runs, the screen gives up the hardware cursor, and direct scanout everywhere but in a
  fullscreen window.

See [The design language](../03-architecture/design-language.md#phosphor-mode).

## Floating windows with smart snap, tiling on request

Windows float where KWin places them. Dragged to an edge, a window takes half the screen; dragged to
a corner, a quarter. The Krohnkite tiler is included and off. The tiling desk, or `kdos tiling`,
turns it on.

Tiling by default suits a person who lives in terminals. But it surprises everybody who
expects a new window to open where it can be seen whole. One tiler is included, not two, so there is
one behaviour to test.

The cost is a third-party script that has to be tested again at every Plasma minor release.

## A base on the medium, every port prebuilt beside it

The ISO carries the *base*: what [`ports/base`](../../../ports/base) names and what those ports
need. It holds Plasma, the everyday KDE applications, Firefox ESR, some applications to work and
play with, networking, printing and KDOS's own programs. It holds no compiler.

Every other native port is prebuilt in the release's [binhost](../06-reference/glossary.md#binhost).
Install one with Discover or `kdos update install`, or build it on the machine with
`kdos update install --source`. An update keeps each package the way it came.

What KDOS does not port is in the catalogue, where an application is one line naming Debian
packages. podman builds it on the machine that asks.

Three alternatives lost:

- **Every port on the ISO.** It would be about eleven times larger, and mostly software you never
  start. `make build KDOS_IMAGE=full` still writes one, for a machine that installs offline.
- **Every port built on your machine.** A browser takes hours to compile.
- **Every catalogue application prebuilt on the ISO.** It would put them all on every medium, and
  adding one would mean a new ISO.

What this costs:

- Anything outside the base needs a network, or the binhost on a disk.
- A release is not whole without its binhost, because a machine takes packages only from the release
  its recipes belong to.
- A catalogue application is not signed by KDOS. It comes from a public registry and Debian's
  archive.
- On a live session, a catalogue application is held in memory, and lost at power-off without a
  [persistent store](../02-user-guide/getting-started.md#keep-what-you-change).

To move applications to a machine with no network, write them to a file with `kdos-appbox export`
and read it there with `kdos-appbox import`. The packs' index is signed when `KDOS_PACK_KEY` names a
key. See [Packs and boxes](../03-architecture/packs-and-boxes.md#where-a-pack-comes-from).

## Discover, with KDOS backends, as the one software centre

Discover finds, installs, removes and updates everything. It is built with four backends:

- KDOS's own, for native ports, packs and boxes;
- `sysupdate1`, which `kdos-sysupdated` answers, for the system;
- fwupd, for firmware;
- Flatpak.

The Snap, PackageKit and KNewStuff backends are not built.

**Flatpak comes with no source configured.** You add Flathub, or another, yourself. Until then
Flatpak uses no network, and everything Discover offers is described in this repository. Flatpaks
install for one person, in `~/.local/share/flatpak`. There is no root helper, so nothing asks
for a password. When an application is both in KDOS and on Flathub, Discover shows one entry,
KDOS's, and offers the Flatpak in its list of sources.

A software centre of KDOS's own would understand boxes better. It lost because it would be a second
place to look, beside the one Plasma users know and update notices open.

What this costs:

- The KDOS backend uses Discover's internal interface, so it is tested again at every Plasma minor
  release.
- Discover shows only what has AppStream metadata. The image build generates it for ports, packs and
  the catalogue. Anything without it installs from the command line only.

## One pack per application, not one image

Each catalogue application is its own container image over a shared
[runtime](../06-reference/glossary.md#runtime), which is stored once. Exported, it is one
[pack](../06-reference/glossary.md#pack) that holds all it needs.

One image with every application lost because it puts them all on every machine, and because the
kernel's overlayfs cannot add a layer while it is mounted. Installing an application would restart
every other one.

The cost is one small monitor process, `conmon`, for each application that is open.

## Debian inside boxes, not Alpine

The catalogue is built on Debian trixie, from the snapshot archive of one date. KDOS uses musl, so
Alpine would match it and be far smaller.

Debian won because it packages nearly all the applications the catalogue wants, and Alpine lacks a
number of them. Software that Debian lacks, such as VSCodium or Google Chrome, is usually published
as a Debian package. An empty Alpine base is included too, for trying something in a box.

The cost is size. A Debian box is much larger than the same program on Alpine.

## musl as the host C library

The host is compiled against [musl](../06-reference/glossary.md#musl). The alternative was glibc,
which the boxes use. musl won because it is small, readable and close to the standards, in a system
meant to be understood in full.

What this costs:

- The loader cannot choose between builds of a library for different processors, so
  [`kdos march`](../04-programs/kdos-command.md#kdos-march) measures on each machine instead.
- Some source assumes glibc and needs a flag or a patch.
- A program built for glibc runs in a box, not on the host.

## GNU at every name, no multi-call userland

The everyday commands are GNU coreutils in full, with grep, sed, gawk, findutils, diffutils, patch
and tar, each a separate program. The alternatives were toybox, BusyBox, uutils, chimerautils and
sbase.

What decided it is how a tool fails. A compact tool that differs from GNU tends to differ silently:
an `install -m644` that writes 0600, or a `grep` that matches nothing and reports no error. On a
system that compiles every package, each difference is a build that goes wrong without failing.
uutils also needs Rust, which the build has only later.

The cost is a longer first stage and a few megabytes.

## sysvinit as PID 1

PID 1 is sysvinit, running numbered shell scripts. Supervising services is the job of
[`ksvc`](../06-reference/glossary.md#ksvc), so the choice of init changes nothing about how a daemon
is run. systemd is ruled out by [principle](principles.md#no-systemd-init-units-or-service-manager).

sysvinit won for three reasons:

1. Its [runlevels](../06-reference/glossary.md#runlevel) make single-user mode, power-off and reboot
   entries in `/etc/inittab`.
2. It builds on musl with no patch.
3. Its shutdown order is a list anyone can read.

`telinit` is the only way to ask it for a runlevel. It ignores `SIGTERM`, and `SIGUSR2` closes its
control pipe for the rest of the boot. To turn the machine off from a program, run `telinit 0`.
Never signal PID 1.

Plasma needs to know about logins, so two programs run beside it. **elogind** is systemd's login
manager built on its own, and its power-off goes through sysvinit. **turnstile** starts each user's
services, such as the session bus and PipeWire, under `ksvc`.

systemd itself would provide all of this. Beyond the principle, its upstream calls its musl support
incomplete, and from version 260 it runs no SysV scripts. dinit, which Chimera Linux uses, would add
dependencies between services and nothing Plasma needs.

The cost is a large piece of systemd's C on the host. elogind moves to a new release only after a
full boot, login, logout, user switch, lock and suspend have passed.

## Upstream archives are hash-checked release assets

Every source file a recipe names is kept as an asset of a GitHub release, in numbered volumes tagged
`sources-1`, `sources-2` and on. A few small files, such as bash's patches, are in git instead.

Each [shelf](../06-reference/glossary.md#shelf) has a volume, written in `ports/shelves`. A file is
stored as `<shelf>--<file>`, and `ports/sources.idx` records where each hash is:

```
https://github.com/kunaldawn/kdos/releases/download/sources-1/archiver--zstd-1.5.7.tar.gz
```

- **The hash is the identity.** A file that verifies is the right file, whether it came from the
  archive, upstream or a mirror.
- **Nothing is replaced.** An old checkout finds the bytes it names after upstream has moved. Only
  `ports/publish --rehome` and `--orphans --prune=yes-delete` remove an asset, and the second spares
  every file a release tag names.
- **Large files are split.** A file over 1,900 MiB is stored in parts, because GitHub allows 2 GiB
  per asset.
- **A full volume spills over.** GitHub allows 1,000 assets per release, so a file whose volume is
  full goes to the lowest-numbered volume with room.

To fetch from somewhere else, set `KDOS_SOURCES_REPO` to another repository or `KDOS_SOURCES_BASE`
to another address. Set empty, `KDOS_SOURCES_BASE` skips the archive and goes straight to upstream.

Git LFS would make a clone complete. But a free account has 10 GiB of storage and 10 GiB
of traffic a month, and the sources are about 40 GiB. Plain git cannot hold them: GitHub refuses a
push with a file over 100 MiB.

What this costs:

- A clone does not build until `make fetch` has run.
- A new source must be uploaded with `ports/publish` before the commit that names it is pushed. The
  pre-push hook refuses the push otherwise. See
  [Writing ports](../05-developer/writing-ports.md#publishing-sources).

Do not turn on GitHub's immutable releases for the repository. An archive release would be frozen
the moment it is published.

## One SDK image as the builder

A build runs in one container image, the KDOS SDK: the compilers and tools of an earlier KDOS
release. So the first compilers of a build are KDOS's own. The same image generates vendor bundles
and is the base of the development image.

`ports/sdk.idx` pins it by size and SHA-256. `make sdk-pull` downloads it and deletes it if either
differs. That line is all a clone has to trust. An image cannot carry the hash of the commit that
pins it, so a tree always pins the SDK of an earlier release.

An Alpine image was the alternative. It lost as the default because its compilers are whatever its
branch carries that week, and some are older or newer than the recipes expect.

Alpine is still the way to start with no KDOS binary, and the cross-check: build the same tree in
both, and the packages should come out the same.

```sh
make build KDOS_BUILDER=alpine
```

The cost is a download of about 620 MiB before a clone's first build, and a binary to trust.
Trusting a build means trusting the previous release's compilers, back to the Alpine ones that built
the first SDK. See
[Developing](../05-developer/developing.md#container-engines-and-the-builder-image).

## `-march` measured per machine, not chosen for a population

`-march` lets a compiler use instructions that only newer processors have. KDOS ships every package
for the x86-64 baseline. [`kdos march`](../04-programs/kdos-command.md#kdos-march) then measures, on
your machine, whether a port gets faster with more. It keeps the flags only where the gain is over 3
per cent plus the measured noise, and records the result in `/var/lib/kdos/march.ledger`.

The alternative was to ship everything for a higher level such as `x86-64-v3`. It lost because
published benchmarks show some programs slower at that level, and a distribution that ships it
everywhere never finds out which. Choosing at load time is not possible on musl.

The cost is time: two builds and ten runs for each port. A port with no `bench =` line cannot be
measured.

## One release flag set, raised per port

Every port from `20_selfhost` on gets the same flags from `script/env/chroot.env`: `-O2` with
hardening. [Writing ports](../05-developer/writing-ports.md#the-release-flags) lists them all.

`-O3` everywhere lost because it makes larger code, exposes more undefined behaviour, and gains
little on baseline processors. So `-O3`, LTO and PGO are chosen per port, where upstream or Alpine
does, or for the [listed hot libraries](../05-developer/writing-ports.md#every-port).

`-fno-semantic-interposition` lets the compiler inline a library's own functions. Its cost is that
`LD_PRELOAD` cannot replace a call between two functions of the same source file.

### What is ruled out

- **A feature level above x86-64 v1**, in any language. That is `kdos march`'s question.
- **`-Ofast` or `-ffast-math` from the tree.** They break numerical code. Where upstream chose one
  for its own code, the recipe keeps it.
- **A global `-DNDEBUG`.** It changes some structures, so a library and its user could disagree.
- **A global `RUSTFLAGS`**, which replaces a project's own flags, and a global `panic=abort`.
- **A global `-Werror`.** It gains nothing and fails ports hours into a build.
- **Trading hardening for speed.** PIE, the stack protector, stack-clash probes, a read-only GOT and
  fortified headers stay on every C and C++ port. The exceptions are in
  [Writing ports](../05-developer/writing-ports.md#the-release-flags).
- **Control-flow protection** (`-fcf-protection`). musl does not support shadow stacks. Look again
  when it does.
- **These flags in `00_cross` and `10_bootstrap`.** A flag the cross toolchain mishandled would
  break every later phase. Only `kpkg` and `kinstall` are hardened there.

## Alpine's security database, not NVD or OSV

[`kdos cve`](../04-programs/kdos-command.md#kdos-cve) compares installed versions with a copy of
Alpine's security database, kept in git at `src/system/kdos-tools/secdb/secdb.txt`. It works
offline. Alpine is the closest distribution that publishes such data: it uses musl and much the same
versions. Alpine does not track the kernel's fixes, so those rows come from the Linux project's own CVE
records.

NVD lost because it is moving to an online API, and OSV because it holds the same facts in a far
larger download.

What this costs:

- A port with a different name in Alpine needs a `secdb = <alpine-name>` line.
- A fix in a version Alpine never shipped is invisible.
- A package with no entry is reported as unknown.
- The data ages. `kdos cve` warns after 180 days, and `ports/update --cve` checks online.

## The build shell lives beside the recipe

A [port](../06-reference/glossary.md#port) is two files. `kpkgbuild` is metadata, parsed and never
run. `build.sh` is ordinary bash, so syntax checkers and `git diff` work on it.

Three other formats lost:

- **A list of commands with no shell.** Many builds need loops, redirects and blocks of text.
- **A shell inside `kpkg`.** No embeddable one exists, and bash is present anyway.
- **One file with section headers.** The `rust` port writes a configuration file containing the line
  `[build]`, which such a format would read as its own header.

## Ports are shelved by subject; identity is the bare name

The upstream ports are filed on 102 [shelves](../06-reference/glossary.md#shelf), such as
`ports/core/kde/kwin/` and `ports/core/games-board/kpat/`. The list is closed: `ports/shelves` names
every one. One flat directory of 2,500 names lost because it tells you nothing about what belongs
together.

A port is known by its bare name everywhere: in `depends =`, in package lists and in commands. The
shelf is only where it is filed.

- **No key in the recipe names the shelf.** The path does. A key would change every recipe's hash,
  and could disagree with the path.
- **Moving a port** is a `git mv` and a move of its name between package lists. Nothing is rebuilt.
- **A name is unique across the whole tree.** `kpkg` stops when it finds two.
- **A shelf is never named** `libs`, `core` or after a port.
- **An application is filed by what a person does with it**, never by its toolkit. There is no
  `kde-apps` shelf, because you look for a card game, not for the library it links.

Some ports fit two shelves, and somebody has to choose.
[Writing ports](../05-developer/writing-ports.md#choosing-a-shelf) gives the rules.

## KDOS's own code is divided by what each program is

KDOS's own software is in six areas under `src/`. A new program goes to the first that fits:

| Area | Holds |
|---|---|
| `src/libs` | The `libk*` libraries |
| `src/devtools` | Programs that run on the build machine and are never installed |
| `src/desktop` | Code that is part of the Plasma desktop, or that only the graphical session runs |
| `src/daemons` | Root daemons that serve the desktop |
| `src/art` | Pictures, themes, sounds and what generates them |
| `src/system` | Everything else, boxes included |

Only `src/desktop` may link a toolkit, and preflight refuses any other port under `src/` that does.

Every port sits exactly two levels down, at `src/<area>/<name>/`. Recipes find the libraries at
`../../libs`, and a third level would break them. Only `50_desktop` searches `src/desktop` and
`src/daemons`, so no earlier port can come to depend on them.

One flat `src/` lost because nothing would then enforce that split. Filing these ports under
`ports/core` lost because their path to the libraries would break.

## Build phases are named, banded and closed

The build has thirteen [phases](../06-reference/glossary.md#phase), from `00_cross` to `70_image`.
They are numbered in tens, so one can be added without renaming the rest.

**The userland is split by what depends on what, not by subject.** `41_system` holds the ports that
need neither graphics nor a toolkit, `42_graphics` those that need graphics, `43_toolkits` those
that need a toolkit, and `44_apps` the applications nothing depends on. A split by subject fails,
because a library filed under hardware may be needed by `openssh`. So `41_system` stays one large
phase.

**A list names exactly what its phase installs.** A list that leaned on `depends =` would let a port
move to an earlier phase unnoticed. `testing/phaseclosure.py` checks it.

**Shared settings are written once**, in `script/env/`. A few keys must stay in each `phase.env`,
because the build program reads that file as text: the title, the description, the snapshot paths,
`CHROOT` and `PORT_REPO`.

The cost is that a new dependency across a phase boundary fails preflight until a port moves. Some
ports build later than you would guess: `podman` and `qemu` are in `43_toolkits`, because `gnupg`'s
password prompt uses Qt. See [The build system](../05-developer/build-system.md#phases).

## Signing the index, not every package

A release signs its package index, `PACKAGES`, and nothing else in the binhost. The index holds
every package's SHA-256, so one signature covers them all. Signing each package as well would
multiply the work and prove nothing more. A package that travels alone, on a USB stick, can have a
`.sig` file of its own.

A signature file may hold several signatures, and one good one is enough. During a change of keys
both keys sign, and a machine that trusts either keeps working. See
[Packaging](../03-architecture/packaging.md#signing).

## Updates are signed slot images, with a binhost on the way

An installed disk has two [root slots](../06-reference/glossary.md#root-slot). An update is written
into the one that is not running, and the machine restarts into it on trial. The new slot is kept
only once it has finished booting and had a Plasma session, or the login screen, running for a
minute. Otherwise the machine goes back.

A release publishes whole images of the base and every package. An update takes the image and then
adds the software you installed. If there is no image, it fills the slot from packages. Nothing is
applied unasked.

Building every update on the machine needs no published binaries, and `kdos update apply --source`
still does it. It lost as the default because compiling a browser takes hours. Images are preferred
to packages because an image cannot be half applied, and the slot it writes is the one that was
tested.

What this costs:

- A release must build, sign and publish its images and its binhost.
- The release key vouches for binaries as well as recipes.
- Every update ends in a restart.
- On a machine without automatic login, a desktop that breaks only after you log in is kept. Start
  the other slot by hand from System Versions.

See [Packaging](../03-architecture/packaging.md#updating-a-machine) and
[Boot and init](../03-architecture/boot-and-init.md#ab-slot-selection).

## One installer backend, two front ends

`kinstall` does the work. A graphical program on the live desktop and a text interface for serial
consoles and unattended installs ask the questions. Both use the same checks.

The graphical one runs as you, and starts `kinstall` as root through polkit with the answers on its
standard input. No Qt code runs as root.

Two separate installers lost because each would have its own idea of an encrypted root or a pair of
slots, and the one nobody tests would drift. The cost is a protocol between the two halves.

## Freezing a demo rather than writing one

`kdos-bb` is a frozen copy of the AA-project's `bb` 1.3rc1, a music demo drawn in text characters.
It does not follow upstream. `src/art/kdos-bb/KDOS-FORK` lists every change: fixes for 64-bit
machines and musl, steady frame timing, a separate thread for the music, and KDOS's mark in place of
the start-up questions. The original credits are kept whole.

Writing one from nothing lost because `bb`'s scenes are timed to the music it ships with, and
matching that would be a project of its own. See [kdos-bb](../04-programs/kdos-bb.md).

## Narrowings

Each of these looks like something missing. It is a smaller answer, chosen on purpose.

### Invitations are read, not answered

`aerc`, the terminal mail client, shows an invitation and never accepts it, because its filter runs
every time a message scrolls past. To file one, save the part with `:save` and run `khal import`, or
open it, which hands it to Thunderbird.

### No disk tools in the catalogue

Partitioners and recovery tools need the whole disk, which a container without root cannot open. Use
the native ones: `parted`, `gptfdisk`, `smartmontools`, `testdisk` and `ddrescue`.

### No other compositor's private protocols

`grim` and `wf-recorder` need protocols KWin does not have. Use Spectacle, or its front end
`kdos-shot`. To share the desktop, use krfb for VNC or krdp for RDP.

### Nothing downloads at run time

No installed program may need a download that an offline machine cannot make.

- Wine gets no Microsoft fonts. A program that wants one gets a substitute.
- `winetricks` is a native port that fetches only what you name.
- KDE's "Get New…" is off for every program. A reviewed add-on set in the base replaces it.

### A library edit rebuilds every in-tree port

Editing a file under `src/libs` rebuilds every port under `src/`, not only those that use the
library. Finding out which ones do would need a shell parser inside the package manager, and its
mistakes would show as missed rebuilds. Each rebuild takes seconds.

### util-linux switch_root in the initramfs

The initramfs must use util-linux's `switch_root`. A version that only calls `chroot()` boots
normally, and then the kernel refuses every rootless container. The build refuses an initramfs that
carries any other. See [Boot and init](../03-architecture/boot-and-init.md#switch_root).

## See also

- [Principles](principles.md): the rules behind these choices
- [How KDOS differs](how-kdos-differs.md): how other distributions answer the same questions
- [Known gaps](../06-reference/known-gaps.md): what these choices leave undone

<!-- book-nav -->
---

*Part I — Introduction, chapter 4.* Previous: [3. Principles](principles.md) · [Contents](../README.md) · Next: [5. Getting started](../02-user-guide/getting-started.md)
