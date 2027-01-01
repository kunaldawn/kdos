# Updating

This page is for anyone who keeps a KDOS machine up to date or adds software to it. Most readers
need only two sections, [From the desktop](#from-the-desktop) and
[Installing software](#installing-software). The rest of the page covers running an update from a
terminal and finding out why one stopped.

Every KDOS package is built from a [recipe](../17-appendices/glossary.md#recipe), the build files
of one piece of software, and a recipe pins the version it builds. A newer KDOS therefore arrives
as a newer tree of recipes. That tree is the *ports tree*, and on a machine it lives at `/ports`.

Several of the files below are *signed*. A signature is a small file made with a private key, and
a machine that holds the matching public key can check that the signed file is unchanged and came
from the holder of that key.

Three commands do the work:

- `kdos update fetch` replaces `/ports` with the newest signed tree. Beside the tree it fetches
  the release's signed [release index]{.idx}, `kdos-update.idx`. Two more signed files are
  fetched only through that index: the index of the *binhost* (the release's store of prebuilt
  packages) and the manifest of the *slot image* (the release's whole root filesystem). A root
  filesystem is the tree of files a system runs from.
- `kdos update check` lists every installed package that is older than its recipe in `/ports`,
  and says what version an update would make this system.
- `kdos update apply` writes the newer release into the inactive A/B slot. That slot is the
  second root filesystem, which the machine boots only when told to (see
  [A/B slots and rollback](ab-slots-and-rollback.md)). The update arrives by one of three
  *lanes*:
    - the release's **slot image**, taken whole and checked file by file;
    - the **binhost**'s prebuilt packages;
    - with `--source`, a **build** on this machine.

You do not have to use a terminal. Discover, the desktop's software centre, shows the same system
update beside the applications' updates and installs it through the service `kdos-sysupdated`.

The ISO carries only a base set of software, so the same command also adds software.
`kdos update install` puts a [port](../17-appendices/glossary.md#port) (one piece of software as
the tree describes it), or a named group of ports, into the running root. The port comes prebuilt
from the release's binhost or is built here.

Boxed applications, which run in containers, are updated differently; see
[Updating boxed applications](#updating-boxed-applications).

## Installation

This section says which port or build step supplies each piece that updating uses.

The commands:

- [kdos-tools](#port-kdos-tools) installs the `kdos` command. Its `update`, `image`, `cve` and
  `restarts` subcommands are on this page.
- `kdos update` drives [kpkg](kpkg.md), the package manager, which the build's bootstrap phase
  installs. On a
  machine with two root slots it also drives `kdos-bootctl`, which comes from the same port as
  `kdos`.
- `kdos update` downloads with [`curl`]{.idx}, over HTTPS or from a local directory only. It
  unpacks with `tar`, `xz` and `zstd`. The [curl](#port-curl), [tar](#port-tar), [xz](#port-xz)
  and [zstd](#port-zstd) ports install these.

The desktop side:

- [kdos-sysupdated](#port-kdos-sysupdated) is the background service behind the graphical update.
  It serves `org.freedesktop.sysupdate1` and `io.kdos.Slots1` on the system bus, the channel
  programs use to call system services.
- [Discover](#port-discover), with [kdos-discover](#port-kdos-discover)'s tray notifier, shows
  and installs the system update through that service.
- The **System Versions** page of System Settings, from [kcm-kdos-system](#port-kcm-kdos-system),
  shows both slots and the update source.

Files the base filesystem supplies:

- The nightly check, [`/etc/kdos/timers.d/10-update-check.timer`]{.idx}, which the service
  `timers` runs (see [Timers](timers.md)).
- [`/etc/kdos/keys/tree/`]{.idx term="/etc/kdos/keys/tree"}, the ring of keys a fetched tree is
  checked against. A key ring here is a directory of public keys.
- `/etc/kdos/keys/`, the ring the release index, the binhost index and the slot image manifest
  are checked against.

Steps of the image build:

- [105_ports](../15-image/105-ports.md) stages the recipe tree that every image carries at
  `/ports`, with the [groups]{.idx} file `/ports/groups`. It stamps the tree with the commit it
  was made from, and puts the release key's public half into the ring.
- [017_stage](../15-image/017-stage.md) decides what the medium carries: the base of
  `ports/base`. Every other port is in the release's binhost, which
  [010_binhost](../15-image/010-binhost.md) writes.

The timer is enabled on the live medium (the system started from the ISO) and on an installed
system alike.

## Configuration

### /etc/kdos/update.conf

This file says where updates come from and how software is installed. It is not shipped: a
machine without it uses the defaults in the last column below, and you create it only to change
one of them.

The first four keys name places. Each place is a URL or a directory, such as a mounted USB stick
or an NFS share. The last two keys name how `kdos update install` installs. The `binhost` and
`image` places hold a `kdos-update.idx` with its `.sig`, and every file is fetched from where that
index says, never by its name:

| Key | Where `kdos update fetch` takes it from | With no key |
|---|---|---|
| `tree` | `kdos-ports.tar.xz` and its `.sig` | the latest KDOS release on GitHub |
| `binhost` | the release index through which the binhost index, `PACKAGES` and `PACKAGES.sig`, and the packages it names are found | the release `<tag>` of a tree whose stamp names its release, whose index points into the releases `binhost-<tag>-01`, `-02`, … |
| `image` | the release index through which the slot image manifest, `kdos-image.manifest` and its `.sig`, and its bundles are found | the latest KDOS release, whose index points into the release `image-<tag>` |
| `carry` | a path, under `/etc` or `/var`, carried into a slot when an update arms it (see [A/B slots and rollback](ab-slots-and-rollback.md#updating-through-the-inactive-slot)); one line per path | nothing beyond the built-in list |
| `install` | `prebuilt` or `source`: the route `kdos update install` takes when no flag names one | `prebuilt` |
| `build-deps` | `prebuilt` or `source`: for a source install, whether each dependency the machine lacks is downloaded or built too | `prebuilt` |

Any other value of `install` or `build-deps` makes `kdos update install` exit 2. An exit status
is the number a command returns when it ends, and 0 means success.

You can set three of these keys from the desktop. The System Versions page's update-source
setting writes `tree`, and its **Installing software** section writes `install` and `build-deps`.
Both write through kdos-sysupdated.

A file pointing every download at a stick:

```text
tree = /media/stick
binhost = /media/stick/binhost
image = /media/stick
```

Environment variables can stand in for keys:

- `$KDOS_UPDATE_BINHOST` and `$KDOS_UPDATE_IMAGE` stand in for a missing `binhost` or `image` key.
- `$KDOS_UPDATE_TREE` is different: it overrides a `tree =` line.
- `kdos update fetch --from` overrides both the variable and the `tree =` line.

`sudo` clears the environment, so a variable reaches the command only when it is set behind `sudo`:
`sudo env KDOS_UPDATE_TREE=/media/stick kdos update fetch`. See
[/etc/kdos/update.conf](../../kdos/06-reference/configuration.md#etckdosupdateconf).

### /etc/kdos/keys/tree/

This directory holds the public keys that decide which ports trees the machine trusts. A fetched
tree is unpacked only when its signature verifies against a `*.pub` in this directory. Its
description, from `fs/etc/kdos/keys/tree/README`:

<!-- kfs:include fs/etc/kdos/keys/tree/README -->

The image step below fills the directory. An image built without the release key ships the ring
empty, and then refuses every fetched tree:

<!-- kfs:include script/phases/70_image/105_ports.sh lines=206-215 pin=68e72034c604 -->

### /etc/kdos/keys/

This directory holds the public keys for everything a fetch brings besides the tree. The release
index, the binhost index and the slot image manifest are kept only when their signature verifies
against a `*.pub` directly in this directory. A release's index is signed with both the release
key and the binhost key.

The image ships the two keys of the build that made it, `kdos-binhost.pub` and
`kdos-release.pub`, when that build had them. An image built without them ships the directory
with no key, and then the release index, the binhost index and the manifest are all recorded as
`no-key`. On such an image:

- `kdos update apply` refuses the image and binhost lanes;
- Discover offers no system update;
- `kdos update apply --source` is the one way to update, by building here.

The directory's description, from `fs/etc/kdos/keys/README`:

<!-- kfs:include fs/etc/kdos/keys/README -->

### /ports/TREE

This file is the tree's stamp. It names the commit `/ports` was made from and when, and the
release it is. `kdos update fetch` compares it with a fetched tree's own stamp and refuses an
older tree. A `/ports` with no stamp, from an image built without a commit, accepts any signed
tree. The same image step writes the stamp:

<!-- kfs:include script/phases/70_image/105_ports.sh lines=188-205 pin=bd0c2a400e65 -->

On a booted image it reads, with the image's own commit, time and release:

```text
kdos-tree 1
commit <short commit>
time <seconds since 1970>
version <release>
```

The `version` line names the release whose `kdos-update.idx` the binhost is found through. An
image has the line when it was built from a clean checkout of a tagged commit, and every tree a
release published has it. An image without it finds no binhost until `/etc/kdos/update.conf` names
one or a fetch installs the published tree (see [Fetching a newer tree](#fetching-a-newer-tree)).

### /etc/kpkg.conf

`kdos update` finds `/ports` through `PORT_REPO` in [`/etc/kpkg.conf`]{.idx}, kpkg's own
configuration file. The tree's root is the directory above the first repository that key names.
See [kpkg](kpkg.md#etckpkgconf).

### The nightly check

This timer file runs `kdos update check` each night and writes the result to
`/var/lib/kdos/update.json`. The check downloads nothing:

<!-- kfs:include fs/etc/kdos/timers.d/10-update-check.timer -->

### State files

`kdos update` records what it did in the files below. They are where to look when an update did
not do what you expected.

| File | Written by | Holds |
|---|---|---|
| [`/var/lib/kdos/update.state`]{.idx} | `fetch`, `apply` | The outcome of the last fetch of the tree, the release index with the binhost index, and the release index with the image manifest, and of the last apply: `ok`, `absent`, `unverified`, `no-key`, `no-network`, `fetch-failed`, `no-space`, `build-failed`, `slot-check-failed`, `acquired` or `cancelled`, with a time and a sentence |
| [`/var/lib/kdos/update.state.lock`]{.idx} | `fetch`, `apply` | The lock both hold, so a tree is never replaced under a build |
| [`/var/lib/kdos/update.state.sig`]{.idx} | `fetch` | The signature of the tree last installed |
| [`/var/lib/kdos/update.json`]{.idx} | The nightly check, `fetch`, `apply`, kdos-sysupdated at start | What `check --json` found: what is behind, what is offered and by which lane; kdos-sysupdated serves Discover from it |
| `/var/lib/kdos/binhost/` | `fetch`, `apply` | The verified binhost index, the release index it was fetched by (`INDEX`, `INDEX.sig`, `ORIGIN`), and the packages it names, kept until a newer index names others |
| `/var/lib/kdos/image/offer/` | `fetch` | The verified manifest of the newest slot image and the release index that names its bundles |
| `/var/lib/kdos/image/MANIFEST` | `apply` by the image lane | The manifest of the image the root was written from, which the next image lane reads to pick its delta |
| [`/var/lib/kdos/world`]{.idx} | `install` | The world set: each port installed on purpose, one name per line, which every update keeps installed |
| [`/var/lib/kdos/origin`]{.idx} | `install`, `apply` | One `<package> prebuilt\|source` line for each package an install or an update added; a package with no line came prebuilt, as everything the image brought did. Carried into a slot beside the world set |
| [`/var/lib/kdos/groups-pending`]{.idx} | the installer | The groups and single ports chosen at install time and not installed yet (recorded without an attempt when the medium names no binary host), one id per line, for `install --pending` |

A freshly booted image has none of them. They appear as follows:

- The first `fetch` or `apply` writes `update.state` and its lock.
- `update.json` appears at the nightly check's first run, or sooner when a `fetch` or an `apply`
  is run as root.
- `update.state.sig` appears only once a fetch has installed a tree, or has found the published
  tree to be the one already installed.

The full list is in [Filesystem and IPC](../../kdos/06-reference/filesystem-and-ipc.md).

## Usage

Before the procedures, a note on how far updating has been proven:

- A release's tree, binhost and slot image are published together, with the release index that
  finds them, by `ports/publish --release` on the machine that built the release.
- Against a published release, the tree's fetch, the binhost index and prebuilt installs work
  over the network.
- An image update has been applied only from a signed local image. Applying a published
  release's update to an installed machine is unproven; see [Known gaps](#known-gaps).
- The update lanes are exercised against fixtures by `testing/selftest.sh`.

### From the desktop

You can update without a terminal. Discover's tray icon shows when an update is offered.

1. Open Discover's **Updates** page. The KDOS system update is listed with its version beside any
   application updates. Its text names the lane it comes by and the size still to download, or
   to copy when the binhost or image is a local directory.
2. Choose **Update All**. It writes the inactive slot.
3. Choose **Restart to update**. The machine reboots into the updated slot.

The update is kept when a session on that boot runs for a minute, or, on a machine SDDM does not
log in automatically, when the login screen does. (SDDM is the program that shows the login
screen.) A version that does not get that far is rolled back by itself (see
[A/B slots and rollback](ab-slots-and-rollback.md)).

System Settings → **System Versions** shows what each slot holds and why the last update
stopped, if it did.

### Checking what is behind

A package is *behind* when the installed copy is older than its recipe in `/ports`. This check
tells you which packages are, and what an update would bring.

1. Ask:

   ```bash
   kdos update check
   ```

   `kdos update` with no verb does the same. The report:

   - lists each installed package whose version, or release, is older than its recipe in
     `/ports`, and which of them the verified binhost index covers;
   - counts the installed packages that have no recipe there, and names the tree's commit;
   - names, on a `dropped:` line, the packages of the world set the tree has no port for: nothing
     updates them, and a slot image is written without them (the world set is the list of ports
     installed on purpose; see [State files](#state-files));
   - says whether a verified slot image of a newer release is cached (a machine with one slot is
     never offered one);
   - reports the last problem a fetch or an apply recorded.

   It asks no server. On a machine with no fetch recorded it says `no fetch is recorded yet`
   before the counts. To learn whether a newer release is published, run `sudo kdos update fetch`
   (or `sudo kdos update check --fetch`).

   The `binhost:` line says how much of what is behind is covered by the verified index. With no
   index,
   it names the step that takes one. When the keys in `/etc/kdos/keys/` are why there is none,
   that step is putting the release's public keys there, because a fetch would be refused again
   by the same keys.

   A second `binhost:` line appears when the index in place came from another binhost than the
   one named now, as after a `binhost =` change whose fetch found nothing. It names both, gives
   the result of the last fetch of the named one, and says that installs still read the index in
   place.

   One problem ranks below every other: a tree fetch refused because the published tree is older
   than this machine's. On a tree ahead of the release, a binhost problem is therefore still the
   one reported.

2. Read the exit status:

   - 0 nothing is behind;
   - 1 something is behind;
   - 2 there is no tree or no package database.

   A recorded problem does not change it: the check above exits 0.

3. For a script, ask for JSON, or write it to a file:

   ```bash
   kdos update check --json
   kdos update check --out ~/update.json
   ```

   The fields of the document:

   - `binhost_base` is the binhost named now, which a `binhost-` problem is about, and an apply
     problem whose `detail` begins with `binhost/`.
   - `binhost` is where the index in place came from.
   - `offer` is the version an update would make this system.
   - `lane` is where the update comes from: `image`, or `binhost` when every package behind is
     covered by a verified index or was built here. With neither lane, nothing is offered to
     Discover, and `apply --source` is the way.
   - `builds` counts the packages behind that the update builds here, because their origin is
     `source`; they count as covered.
   - `dropped` lists the world packages the tree has no port for, which Discover's Updates page
     names when no problem is reported.

### Fetching a newer tree

A fetch is how the machine learns that a newer release exists. It needs root, the administrator
account, and so `sudo`, because it replaces `/ports`.

1. Fetch the newest published tree:

   ```bash
   sudo kdos update fetch
   ```

   The command works in this order:

   - The tree is downloaded with its signature, and the signature is checked against
     `/etc/kdos/keys/tree/`. Only then is the tree unpacked and exchanged with `/ports`.
   - The release index follows, checked against `/etc/kdos/keys/`.
   - Through the release index come the binhost index and the slot image manifest. Each is kept
     only with the size and hash the index gives and when its own signature verifies.

   A release that publishes no image is recorded as `absent`, which is not a failure. An index
   for another release than the tree is `unverified`.

2. Read the result:

   - exit 0 installed or already current;
   - 1 refused or failed;
   - 2 not attempted (not root, another update running, or `/ports` inside a git checkout).

   Run as an ordinary user it prints `kdos update fetch replaces the ports tree and needs root`
   and exits 2.

3. Check against the new tree, or do both in one command:

   ```bash
   kdos update check
   sudo kdos update check --fetch
   ```

How a fetched tree is compared with the installed one:

- A tree whose stamp is older than the installed one is refused.
- A tree with the same commit is reported as current (`the ports tree is current (<commit>)`).
- There is one exception to the second rule: the installed stamp names no release and the
  published one does. Then the published tree replaces `/ports`
  (`/ports now holds tree <commit> (signed by key <id>)`). This is how an image built from an
  untagged checkout of a release's commit learns the release, and its binhost, at its first
  fetch.

### Fetching from a stick

A USB stick can stand in for the network. Any directory works the same way.

- For the tree, the directory holds `kdos-ports.tar.xz` and `kdos-ports.tar.xz.sig` from a
  release.
- For the binhost or the slot image, it is a binhost or slot image directory as a build wrote it
  (`build/binhost`, or what `script/release-image.sh` wrote), each with its own
  `kdos-update.idx` (see [/etc/kdos/update.conf](#etckdosupdateconf)).

The steps:

1. Mount it, for example at `/media/stick`.
2. Fetch from it:

   ```bash
   sudo kdos update fetch --from /media/stick
   ```

   An image with no tree key stops at `no-key` before reading the stick. On one with a key, the
   signature is fetched first. A directory without the two files therefore fails with curl's
   `(37) Could not open file /media/stick/kdos-ports.tar.xz.sig`, then
   `kdos update: file:///media/stick/kdos-ports.tar.xz could not be downloaded`, exit 1, and
   `fetch-failed` in `/var/lib/kdos/update.state`.

3. To make the stick the usual source, write `tree = /media/stick` into `/etc/kdos/update.conf`.

The sources a `--source` update builds from still come from the network, from the KDOS source
archive and then upstream. To use a local copy in the archive's place, set `KDOS_SOURCES_BASE` to
an absolute path. It names a directory laid out as the archive is, `<tag>/<asset>`. Like any
variable it has to be set behind `sudo`:
`sudo env KDOS_SOURCES_BASE=/media/archive kdos update apply`. See
[Fetching sources on a machine](../../kdos/03-architecture/packaging.md#fetching-sources-on-a-machine).

### Applying an update

Applying is the step that installs the update. On a machine with two root slots it writes the
slot you are not running, and you try the result by rebooting.

1. See what would be done. This needs no root. On an A/B machine the inactive slot is not
   mounted, that is, not attached to a directory where its files can be read, and a plain
   `--dry-run` refuses it. Pass `--mount`, which a dry run only names:

   ```bash
   kdos update apply --dry-run --mount
   ```

   What it prints depends on the slot:

   - On a mounted slot with nothing behind, it prints `nothing to take: everything installed
     matches the ports tree`, or the candidate it would take.
   - A mounted slot an update stopped while writing prints `slot <x> holds every package of
     <version> but was left incomplete; finishing it` and stops there. `<version>` is the version
     the slot records, the name System Versions and `kdos-bootctl status` show.
   - On an unmounted slot it prints `dry run: slot <x> (<uuid>) is not mounted; without
     --dry-run, --mount mounts it at /run/kdos/slot-<x> and installs the candidate there`.
   - On an unmounted slot that an update stopped while writing, it prints `dry run: slot <x>
     (<uuid>) is not mounted, and an update stopped while writing it; without --dry-run, --mount
     mounts it at /run/kdos/slot-<x> and finishes it`. The apply below does that, and a slot that
     then holds the version running is made complete again without a trial.

2. Apply. This needs root:

   ```bash
   sudo kdos update apply --mount
   ```

   On a machine with two root slots `apply` writes the inactive one, which `--mount` mounts at
   `/run/kdos/slot-<x>` for the run. Without `--mount` the slot has to be mounted already,
   wherever it is, and `apply` finds it by its UUID in the boot state.

   `apply` takes the first lane that can deliver the update. The three lanes are described, in
   that order, under [The three lanes in detail](#the-three-lanes-in-detail) below. `--image`,
   `--binhost` and `--source` name a lane instead.

3. On a machine with two slots, `apply` then finishes the slot. It:

   - runs `kpkg check --all` on the slot;
   - carries this machine's configuration into it;
   - copies `/ports` into it unless an image brought its own;
   - records its version;
   - puts its kernel on the EFI system partition, the partition the firmware loads its boot
     program from, with `kdos-bootctl deploy`;
   - marks it to be tried with `kdos-bootctl try`.

   A failure at any step leaves the slot untried. Reboot to try it.

4. On a machine with one root, `apply` prints `no A/B slots — updating the running root in place`
   and updates the running root. A slot image has nowhere to go there, so the image lane is never
   taken: `check` offers no image, and `apply` prints `a slot image is on offer, but this machine
   has one slot; installing from the binhost` and takes the binhost lane. `--image` is refused.

   The boot scripts and the defaults under `/etc` come in the `kdos-base-files` package. A file of
   `/etc` you edited keeps your copy, with the new default beside it as `<file>.kdos-new`, and
   `kdos update notes` lists it.

   On a machine with two slots, `--in-place` updates the running root instead of the slot. It
   passes an image over the same way, and gives up the rollback.

#### The three lanes in detail

**The slot image** is taken when a verified manifest of a newer release is cached.

- The slot is synchronised, not formatted. Files the slot or the running root already hold are
  copied and checked. The [delta](../../kdos/06-reference/glossary.md#delta) from the version
  this root was written from is streamed; a delta is a file holding only the difference between
  two versions. The full image fills only what is still missing.
- Every file is checked against the signed manifest, so a damaged delta falls back to the full
  image.
- A bundle download that is cut off or stalls (less than 1024 bytes a second for 60 seconds) is
  continued from the byte it reached with a Range request, as often as each try brings more.
  Three tries in a row that bring nothing end the run. The next run reads the bundle from its
  start, keeping every file already written.
- A slot image is the base alone, so `apply` then installs the world set, and whatever it lacks,
  into the slot: prebuilt from the same release's binhost, or built here for a package whose
  origin is `source`. With no world set there is no such step.
- `apply` decides how each world package will arrive before writing anything. It decides under
  the build configuration the release was built with (the `B:` of its signed binhost index,
  which the slot's own `/etc/kdos/chroot.env` holds once the image is written), not this root's.
  When a prebuilt package of the world set, or a dependency of one, is not in that binhost, the
  lane refuses with `needs-source` and writes nothing.
- A world package the new tree has no port for is printed as `left out` and the slot is written
  without it. Its name stays in the world file, and the slot lists it in
  `/var/lib/kdos/dropped`.

**The binhost** is taken when the verified index covers every package behind that came prebuilt.

- kpkg installs each prebuilt package after its three equality tests (architecture, build
  configuration, recipe). One package that fails them refuses the whole lane before the slot is
  written, with `N packages need a source build`.
- A package whose line in `/var/lib/kdos/origin` says `source` was built here and is built here
  again, in a chroot of the slot, so it needs no index. A
  [chroot](../../kdos/06-reference/glossary.md#chroot) runs a program with one directory as its
  root.

**`--source`** is a build on this machine.

- Every source of every package behind is downloaded before anything compiles.
- Then each package is built and installed with `kpkg install -f`, dependencies first, in a
  chroot of the inactive slot against that slot's libraries.

#### Splitting an apply, and other roots

`apply --acquire` does only the long half: the download, the write and the check. It records the
slot as `acquired`. `apply --arm` does the rest. Discover runs the two as its download and its
install step.

While the running boot is itself a trial, `apply` refuses. The other slot is the confirmed way
back until this one is confirmed or rolled back.

`--root DIR` installs into `DIR` instead of choosing a root. It does nothing about slots, even when
`DIR` is the inactive slot: no `kpkg check`, no carry, no copy of `/ports`, no
`kdos-bootctl deploy` and no `try`. A slot updated this way is therefore never booted as a
candidate.

### Installing software

Use `kdos update install`, or Discover, to add software the ISO did not bring. The base the ISO
carries is:

- Plasma;
- the core KDE applications;
- Firefox ESR;
- a set of everyday applications (Calligra, GIMP, Kdenlive, games and emulators);
- the system's own tools, with no compiler.

Everything else the release built is in its binhost. A port reaches this machine by one of three
routes:

| Route | How | What it takes |
|---|---|---|
| Prebuilt | `kdos update install --prebuilt <port>`, or Discover's **Prebuilt** label | The port and every dependency it lacks from the release's binhost, each checked against the signed index |
| Built here | `kdos update install --source <port>`, or Discover's **Built from source** label | Every source downloaded, then the port built and installed on this machine |
| Boxed | `kdos app install <id>`, or Discover's **Box app** label | A container image built on this machine from the catalogue; see [Boxes](boxes.md) |

Two keys of `/etc/kdos/update.conf` set the defaults (see
[/etc/kdos/update.conf](#etckdosupdateconf)):

- `install =` names the route `kdos update install` takes with no flag.
- `build-deps =` says whether a source install downloads or builds what the port lacks.

System Settings → **System Versions** → **Installing software** writes both. Discover does not
read `install =`. It lists one application with both origins in its source picker, and asks for
the administrator password every time it builds.

1. Have the release's binhost index. A machine that has fetched an update has it, and the first
   install takes it on one that has not. A dry run needs it in place first, and it has to be the
   index of the tree in place and not a newer tree's:

   ```bash
   sudo kdos update fetch --binhost-only
   ```

   It fetches the index of the release `/ports/TREE` names, or of the `binhost =` in
   `/etc/kdos/update.conf`. Three messages say that it could not:

   - With neither, it exits 1 and says so: ``kdos update: no binhost is
     named: /ports/TREE names no release and /etc/kdos/update.conf has no `binhost =` line; `sudo
     kdos update fetch` takes a published tree that names its release``.
   - When the last full fetch refused the published tree as older than this machine's, as it
     does on an image built after the release, the fetch is left out and only `binhost =` is
     named: ``kdos update: no binhost is
     named: /ports/TREE names no release, and the published tree is older than this machine's; name
     one with `binhost =` in /etc/kdos/update.conf``.
   - A named release with nothing published at its address gives `kdos update: no binhost is
     published at <base>`.

2. See what an install would do. This needs no root:

   ```bash
   kdos update install --dry-run <port>
   ```

   The plan has one line per package, `<pkg> prebuilt <file> <bytes>` or
   `<pkg> source <version>-<release>`. Then come `total <prebuilt-count> <bytes> <source-count>`
   and `installed <bytes>`, which is what the packages take once installed.

   The dry run exits 1 when the install would not fit:

   - When the download does not fit in the free space where the cache is, the plan ends with
     `kdos update: the packages to download take <size> and <cache> has <size> free`.
   - When the installed packages would not fit on the root, it ends with `kdos update: the
     packages take <size> once installed and / has <size> free`.

3. Install. The first command takes the default route, the second builds the port here, and the
   third builds its missing dependencies here too:

   ```bash
   sudo kdos update install <port>
   sudo kdos update install --source <port>
   sudo kdos update install --source --build-deps=source <port>
   ```

   Each download prints `==> downloading <file> (<size>)` as it starts, and each package
   `==> installing <pkg> (prebuilt)` or `==> installing <pkg> (built here)`. A download cut off
   part way is continued by running the same command again.

   A source install runs `kpkg fetch` for every source first. It then builds under
   `/etc/kdos/chroot.env`, so what it builds has the build configuration the binhost's packages
   have. Under `build-deps = prebuilt` a dependency the binhost does not hold is built too.

   The port joins `/var/lib/kdos/world`, and each package it added gets its route in
   `/var/lib/kdos/origin`. Later updates keep that route: a package built here is built here
   again.

An install never rebuilds a package that is installed. Asking for an installed port by the other
route installs that port again, alone, by the route asked for.

A source install readies the machine first. It has to, because the image carries each package
without its headers and static libraries ([Development files](kpkg.md#development-files)) and
carries no build tools. In order, it:

1. installs, prebuilt, each member of the `build-tools` group the machine lacks
   (`fortify-headers` among them, the `/usr/include/fortify` that `chroot.env`'s flags include),
   printing `==> installing <pkg> (prebuilt, for building)` for each;
2. installs the same way each build-only header port (`/ports/buildheaders`: `xorgproto`,
   `wayland-protocols` and the rest) that the build needs and the machine lacks;
3. installs again whole, from the binhost, every installed package the build compiles against
   that lacks its development files, printing `==> restoring the development files of <pkg>
   (prebuilt)`.

Each package installed in steps 1 and 2 records `prebuilt` in `/var/lib/kdos/origin`. The build
tools and header ports join `/var/lib/kdos/world`, so `kdos update removable` lists them and
`kdos update remove` takes them away again. The dry run lists all of this first, as
`<pkg> prebuilt …` and `<pkg> dev <file> <bytes>` lines.

Plan for the first source install to be large, whatever the size of the application. Building a
KDE application on a fresh install restores the development files of most of Qt, KDE Frameworks
and the libraries under them, about 170 to 260 packages. With the build tools, expect roughly
600 MiB of downloads and about 1.5 GB of the root slot, most of it the restored development
files. A later build against the same libraries restores nothing.

You can also bring development files back without building anything. Of the commands below:

- the first restores one package's development files;
- the second restores those of everything a build against that package compiles against;
- the third installs a working `cc`, the C compiler, with the C library's and the kernel's
  headers.

```bash
sudo kdos update install --dev zlib
sudo kdos update install --dev --deps qt6-qtbase
sudo kdos update install build-tools
```

#### Groups

A group is a set of ports that a machine installs by one name, so you can add a whole kind of
software with one command. `/ports/groups` names the groups:

| Kind | Groups |
|---|---|
| KDE Gear | `kde-games`, `kde-education`, `kde-pim`, `kde-multimedia`, `kde-graphics`, `kde-utilities`, `kde-devtools`, `kde-network`, `kde-system`, `kde-artwork` |
| KDE applications outside Gear | `kde-extras`: Krusader, Kid3 and KPhotoAlbum |
| Applications | `office`, `graphics`, `internet`, `multimedia`, `games`, `science`, `development`, `windows`, `gaming`, `hardware` |
| Building software | `build-tools` |
| Languages | `lang-zh`, `lang-ja`, `lang-ko`: input methods and fonts for Chinese, Japanese and Korean; `lang-in`: Indic and Sinhala input |

List them, with what each would add:

```bash
kdos update groups
kdos update groups --json
```

Each line names the group and its title. It then says either `installed`, or how many of the
group's members are missing, how many packages that is, and the download size from the cached
index. In place of the size it says `not all prebuilt` when the binhost does not hold every one,
and it gives no size at all without an index.

The JSON rows carry the same facts, with two special values:

- `size` is `null` where no size can be given.
- `binhost` is `false` where no index is in place, nothing names a binhost for the tree and no
  refresh can name one. That last condition holds when the last binhost step found none named,
  when the last fetch refused the published tree as older, or when there is no second slot,
  whose refresh fetches no tree. Welcome Center's Make It Yours page reads `false` to say this
  release installs no group ready-made rather than to ask for a refresh.

Install one as you would a port:

```bash
sudo kdos update install office
```

Each member is installed as the port it is and joins the world set by its own name, so a member a
later tree drops from the group stays installed.

#### At install time and on the live medium

You can choose groups while installing KDOS. The installer's **Applications** page lists the
groups as **KDOS applications**, none chosen by default, above the boxed applications. An answer
file, which gives the installer its answers in advance, names them with `groups =`, separately
from the boxed groups of `apps =` (see
[kinstall](../../kdos/04-programs/kinstall.md#the-applications-step)).

The installer's **Packs** step runs `kdos update fetch --binhost-only` with the cache on the
target and then `kdos update install --prebuilt --keep <MiB> --root <target> <name>` for each
group and each port picked alone, keeping the target's 128 MiB floor and the swap file free. When
the fetch or a group or port fails, for instance with no network, the ids go to
`/var/lib/kdos/groups-pending` on the target with a warning, and the install still succeeds.
Install them once the machine is online:

```bash
sudo kdos update install --pending
```

Each group that installs leaves the file. With nothing recorded the command prints
`nothing is pending`. The first login's notice names the groups still waiting and this command,
and goes once they are installed.

On the live medium, `kdos update install` works the same way, into the overlay in RAM. What it
installs is gone at the next restart, unless the medium has a persistence store (see
[Live persistence](live-persistence.md)). Each package file and its `.sig` leave the cache once
the package is installed, since the cache is in the same RAM as the root it went into.

`--root DIR` installs into a root that is not running, `DIR` absolute, by the prebuilt route
only. A build compiles against the root it runs in, so `--source` with `--root` exits 2.

### After an update

An update replaces files on disk, but a program that is already running keeps the old code until
it restarts. These steps finish the job.

1. List the running processes that still use code the update replaced. Run the command as root
   to include the services. An ordinary user cannot read another account's processes, and
   `kdos restarts` skips them, so without root its answer covers only your own:

   ```bash
   sudo kdos restarts
   ```

   With nothing replaced it prints `Nothing is running deleted code.` and exits 0. It exits 1
   when something needs restarting.

2. Restart those services (`sudo service restart <name>`; see [Services](services.md)), or log out
   and back in for the desktop's own programs. A new kernel runs from the next boot.

3. After a slot switch, list the configuration files where the new version's default and this
   machine's copy differ, and merge what you want from each. `kdos update notes` lists them after
   the release notes, and so does:

   ```bash
   find /etc -name '*.kdos-new'
   ```

   The new default sits beside this machine's copy as `<file>.kdos-new`. Inside a `*.d`
   directory it is the hidden `.<file>.kdos-new`, because a program that reads such a directory
   whole would read a visible copy too. A file you resolve by hand, by removing its
   `.kdos-new`, leaves the list at the next boot. See
   [A/B slots and rollback](ab-slots-and-rollback.md#updating-through-the-inactive-slot).

4. Read what the running version changed: `kdos update notes`.

5. If the update changed the artwork, re-apply your accent to your home:

   ```bash
   kdos update theme
   ```

### Checking for known vulnerabilities

A CVE is a publicly numbered security flaw. These commands tell you whether an installed package
is older than the version that fixed one. The first checks everything, the second one package,
and the third prints the same report as the first:

```bash
kdos cve
kdos cve openssl
kdos doctor --cve
```

`kdos cve` compares the installed versions against a copy of Alpine's security database shipped at
`/usr/share/kdos/secdb.txt`, with no network. It exits 1 when any package is behind a recorded fix.
A package the database does not carry is counted as unknown, not as clean. The report gives the
database's date and warns when it is more than 180 days old.

The report, in order:

1. the database's date and age (`Alpine secdb of <date> (<n> days old)`);
2. each package behind a fix, with the version that fixed it and its CVE numbers;
3. the programs that bundle their own copy of a library (most of them Rust programs);
4. the counts: `<n> checked, <n> not in the
   database, <n> behind a recorded fix`, and a count of the bundled copies.

`kdos doctor --cve` prints the same report. The database arrives with
[kdos-tools](#port-kdos-tools), so a newer one comes with an update of that port. See
[Vulnerability tracking](../../kdos/03-architecture/packaging.md#vulnerability-tracking).

### Updating boxed applications

A boxed application is not part of `kdos update`. It is a stack of container images this machine
built. Each image is labelled with the digest of the catalogue rows that built it; a digest is a
short fingerprint computed from the content. `kdos app update` builds again the images the
catalogue now describes differently:

```bash
kdos app update --all --dry-run    # which rows would be built again
kdos app update --all
```

Only the rows whose digest moved are built, from the first such row up. A changed runtime
therefore builds the runtime and the application and leaves the base alone.

An application its publisher ships follows the publisher's newest release, which no digest
shows, so its own row is built again each time it is named.

The box is made again over the new image with its profile kept; see
[Updating an application](boxes.md#updating-an-application) and
[Updating](../../kdos/02-user-guide/applications.md#updating) in the user guide.

### On the live medium

The live medium is the system started from the ISO. Updating works there with three differences:

- `/ports` on the live medium lies in the overlay's read-only lower layer, which cannot be
  renamed, so `fetch` removes the old entries and moves the new ones in one at a time.
- Everything `fetch` and `apply` write goes into the overlay in RAM and is gone at power-off
  unless the medium has a persistence store
  ([kdos persist](../../kdos/04-programs/kdos-command.md#kdos-persist)).
- The live medium has no slot state, so `apply` updates the running root.

The software the base leaves out is installed there as on an installed machine, into the same
overlay; see [Installing software](#installing-software).

## Tips

- `kdos update check` answers against whatever tree, index and manifest are cached, so it works
  offline. Only `--fetch` reaches the network.
- An image update downloads only the delta from the release this root was written from. A
  `--source` update compiles on the machine, and a large set takes hours.
- A machine that will never take a published update can keep `--source`, which needs no key in
  `/etc/kdos/keys/`.
- `/ports` is replaced whole by every fetch, so a recipe you changed inside it would be lost.
  Keep it outside `/ports`, as [Local rebuilds and kdos march](local-rebuilds-and-march.md) shows.

## Troubleshooting

Each entry below starts with the message or symptom you see.

Discover offers no system update, or `kdos update check` reports a problem
: `check` names one problem, the first that applies in this order:

  1. `no-tree`;
  2. the last fetch's `no-key`, `no-network` or `fetch-failed`;
  3. the binhost's `binhost-no-key`, `binhost-no-network`, `binhost-fetch-failed`,
     `binhost-unverified`, or `binhost-absent` when the base that `update.conf` or
     `$KDOS_UPDATE_BINHOST` names publishes none (a result recorded for another base than the one
     named now is passed over);
  4. the image's `image-<code>` other than `image-absent`;
  5. the last apply's `needs-source`, `no-space`, `unverified`, `no-network`, `fetch-failed`,
     `build-failed` or `slot-check-failed`.

  The sentence beside it is in `/var/lib/kdos/update.state`, which also has the `binhost` and
  `image` lines. Print the file:

  ```bash
  cat /var/lib/kdos/update.state
  ```

`kdos update check` exits 2
: There is no tree at the root `PORT_REPO` names, or no package database. Check `/ports/core` and
  `/etc/kpkg.conf`.

`no-key` on every fetch
: The image's ring, `/etc/kdos/keys/tree/`, holds no key. The image was built without the
  release key, so it can verify no published tree, and `fetch` stops before downloading it,
  exit 1. With no key in `/etc/kdos/keys/` either, the `binhost` and `image` lines say `no-key`
  too, and nothing at all is downloaded.

  `ls /etc/kdos/keys/tree/` shows whether a `kdos-release.pub` is there; on such an image the
  directory holds only its `README`. `kdos update apply` still builds whatever the recipes in
  `/ports` are ahead of. See [Known gaps](#known-gaps).

`no signed binhost index is on this machine`
: `kdos update install` found no binhost index and could not fetch one. The second line says why:

  - ``no binhost is named`` means `/ports/TREE` names no release and `update.conf` has no
    `binhost =`. Write one (the `binhost` key in
    [Configuration](../../kdos/06-reference/configuration.md)),
    or run `sudo kdos update fetch` to take a published tree that names its release. When the
    line says the published tree is older than this machine's, that fetch is refused, and
    `binhost =` is the one way.
  - ``<base> names a
    binhost the last fetch did not see`` means one has been named since, or the base named now is
    another than the last fetch's. Run `sudo kdos update fetch --binhost-only`.

`the packages to download take <size> and <cache> has <size> free`
: The install would not fit where its packages are cached, and nothing was downloaded. Free space
  there, or install fewer ports at once. On the live medium the cache is in RAM.

`the packages take <size> once installed and / has <size> free`
: The packages would not fit on the root once unpacked, with 128 MiB left over, and nothing was
  downloaded. When the cache shares the root its downloads are counted too. Free space on the
  root, or install fewer ports at once. A group is measured whole and refused before its first
  member.

`fetch-failed` on every fetch
: The place the tree is fetched from holds no `kdos-ports.tar.xz`. With no `update.conf` that
  place is the latest KDOS release on GitHub, and a release published without a tree makes
  `sudo kdos update fetch` print `curl: (22) The requested URL returned error: 404` and exit 1.
  Point `tree =` at a place that holds one, or fetch from a stick with `--from`. See
  [Known gaps](#known-gaps).

`fetch-failed` after the tree downloaded
: The sentence in `/var/lib/kdos/update.state` names the cause, such as a signature that does not
  verify against `/etc/kdos/keys/tree/`, a published tree older than the one installed, or an
  archive that is not a ports tree. In each of these `/ports` keeps the tree it had.

`fetch-failed` or `no-network` after `apply`
: `apply` downloads every source and every package file before it builds or installs anything,
  and stopped there. The sentence in `update.state` says which download failed:

  - Sources. It ends `nothing was built` or `nothing was installed`, and lists the packages whose
    sources neither the archive nor upstream had, or says the network could not be reached. Fetch
    one by hand to see why: `sudo kpkg fetch <port>`.
  - A package file from the binhost, taken by the binhost lane or as the development files a
    build here compiles against. It names the file by the URL it tried, `<base>/<file> could not
    be downloaded`, or a file cut off or stalled part way. The part that arrived is kept, and the
    next `apply` continues it.

`unverified` on the `binhost` or `image` line
: Nothing was kept, and Discover offers nothing. One of these is true:

  - no key in `/etc/kdos/keys/` verifies the release index, the binhost index or the manifest;
  - a file is not the one the release index names;
  - the index is for another release.

  Add the key that signed the release, or update with `--source`.

`unverified` after `apply`
: A package file `apply` downloaded is not the one the signed indexes name: the sentence reads
  `<file> does not match the signed release index` (or `the signed index`). The file was deleted
  before anything was built or installed from the downloads, and no slot is marked to be tried. A
  second run downloads it again. When it is refused again, the binhost or a proxy between serves another file than the
  one the release signed, and `--source` builds the update here instead.

`N packages need a source build`
: The binhost does not cover every package behind (another architecture, another build
  configuration, or a recipe the index predates). The binhost lane refuses whole; use `--source`.
  From `kdos update install`, the same line ends with `` `kdos update install --source <port>`
  builds it here ``: the prebuilt route refuses the whole install when the index does not hold
  every package it needs.

`<pkg> is older than its recipe; apply the system update first`
: `kdos update install` refuses when a dependency the port needs is installed and behind its
  recipe in `/ports`, because the new port was built against the newer one. Apply the update, then
  install.

`needs-source` from the image lane
: The message reads `N package(s) of what was installed on purpose is not in release X's binhost
  (...)`. A port in the world set, or a dependency of one, came prebuilt and the new release's
  binhost does not hold it, so the slot image would boot without it. Nothing was written. Install
  each package the message names with `kdos update install --source`, so its origin is `source`
  and every update builds it here, or update with `--source`.

`fetch` exits 2
: One of three things stopped it before it started:

  - it needs root (`kdos update fetch replaces the ports tree and needs root`);
  - another `fetch` or `apply` holds the lock;
  - `/ports` is inside a git checkout, which belongs to git and is never replaced.

`no-network`
: The server's name did not resolve, or the machine has no default route. Check the connection
  with `nmcli general status`, or fetch from a stick with `--from`.

  Two other cases look similar and are `fetch-failed`. A server that refused the connection or
  did not answer while a route exists gives "the server at `<host:port>` did not answer": the
  network is up and the server is not. One that answered and then stalled, less than 1024 bytes a
  second for 60 seconds, gives "the download from `<host:port>` stalled"; a package that stalls
  part way is kept and continued by the next run.

`no-space`
: The slot has no room for the image and the packages that follow it. The sentence in
  `update.state` gives the sizes, and nothing was written. See
  [kdos update apply](../../kdos/04-programs/kdos-command.md#kdos-update).

`build-failed`
: A package did not build, or, on a machine with two slots, the copy of `/ports`, the kernel
  deploy or the `try` failed. The sentence in `update.state` says which. A slot that failed any of
  these is not marked to be tried. A package's output is in the terminal `apply` ran in. To see it
  again, rebuild that port alone with `sudo env KPKG_FETCH=1 kpkg install -f <port>` (see
  [kpkg](kpkg.md)).

`slot-check-failed`
: On a machine with two slots, the filled slot failed its `kpkg check`. The sentence names the slot
  and each package with a missing file, or a changed one outside `/etc`; the whole list is in
  `/var/log/kdos-update-check.log`. The slot is marked `incomplete` and not tried. Run `apply`
  again: in the binhost and source lanes it checks the slot first and installs those packages
  again, and the image lane writes the whole slot again.

`apply` refuses: the inactive slot is not mounted
: Pass `--mount`, mount it and run `apply` again, or pass `--in-place`. See
  [A/B slots and rollback](ab-slots-and-rollback.md).

## Known gaps

- [No published release's update has been applied to an installed machine](../../kdos/06-reference/known-gaps.md#no-published-releases-update-has-been-applied-to-an-installed-machine)
- [An update with --root compiles against the running system](../../kdos/06-reference/known-gaps.md#an-update-with---root-compiles-against-the-running-system)
- [Per-slot kernels have been booted on virtual firmware only](../../kdos/06-reference/known-gaps.md#per-slot-kernels-have-been-booted-on-virtual-firmware-only)
- [A catalogue change reaches an installed application only when it is updated](../../kdos/06-reference/known-gaps.md#a-catalogue-change-reaches-an-installed-application-only-when-it-is-updated)

## See also

- [kdos update](../../kdos/04-programs/kdos-command.md#kdos-update): every verb, option and exit status
- [Install routes and groups](../../kdos/04-programs/kdos-command.md#install-routes-and-groups): `install`, `groups` and the origin file
- [The base image](../../kdos/03-architecture/packaging.md#the-base-image): what the ISO carries and why a base ISO and its binhost are one unit
- [Updating a machine](../../kdos/03-architecture/packaging.md#updating-a-machine): how a tree, `kpkg` and the slots fit together
- [Keeping it current](../../kdos/02-user-guide/administration.md#keeping-it-current): the user guide's own section
- [A/B slot selection](../../kdos/03-architecture/boot-and-init.md#ab-slot-selection): how a tried slot is confirmed or rolled back
- [Discover](../../kdos/04-programs/discover.md): the system update, the KDOS backend and its two origins
- [kinstall](../../kdos/04-programs/kinstall.md#the-applications-step): the groups an install adds
- [kpkg](kpkg.md), [A/B slots and rollback](ab-slots-and-rollback.md), [Timers](timers.md), [Boxes](boxes.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 435.* Previous: [434. kpkg](kpkg.md) · [Contents](../README.md) · Next: [436. Local rebuilds and kdos march](local-rebuilds-and-march.md)
