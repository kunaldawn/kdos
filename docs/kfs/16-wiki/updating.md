# Updating

This page shows how to bring a KDOS machine to the newest release, and how to add software to it.

An installed disk with enough room holds two copies of the system, called
[slots](../../kdos/06-reference/glossary.md#root-slot). An update is written into the slot you are
not running, and the next restart tries it. If the new version does not come up, the machine goes
back to the old one; see [A/B slots and rollback](ab-slots-and-rollback.md).

## Installation

Everything is on the image already:

| Part | Port |
|---|---|
| `kdos update`, `kdos cve`, `kdos restarts` | [kdos-tools](#port-kdos-tools) |
| [`kpkg`]{.idx}, the package manager `kdos update` drives | [kdos-kpkg](#port-kdos-kpkg); see [kpkg](kpkg.md) |
| The daemon behind the desktop's updates | [kdos-sysupdated](#port-kdos-sysupdated) |
| Updates and applications in a window | [discover](#port-discover), [kdos-discover](#port-kdos-discover) |
| The **System Versions** page of System Settings | [kcm-kdos-system](#port-kcm-kdos-system) |

The recipes of every [port](../17-appendices/glossary.md#port) are in `/ports`. The ISO carries only
the base, and every other port is in the release's [binhost](../17-appendices/glossary.md#binhost),
its store of prebuilt packages.

## Configuration

### /etc/kdos/update.conf

Updates need no configuration. Create this file to change where they come from or how software is
installed:

```text
tree = /media/stick
binhost = /media/stick/binhost
image = /media/stick
install = source
```

| Key | Sets | Without it |
|---|---|---|
| `tree` | Where `kdos-ports.tar.xz` and its `.sig` are | The latest KDOS release on GitHub |
| `binhost` | Where the prebuilt packages are | The release that `/ports/TREE` names, from a mounted stick that holds it or from GitHub |
| `image` | Where the system image is | The latest KDOS release |
| `carry` | One more path outside `/etc` to copy into the new version at each update. Repeat the line for more | Only what an update always keeps |
| `install` | `prebuilt` or `source`, for `kdos update install` | `prebuilt` |
| `build-deps` | `prebuilt` or `source`, for what a source install lacks | `prebuilt` |

A place is an `https://` address or a directory. A `binhost` or `image` place must hold
`kdos-update.idx` and its `.sig`. System Settings → **System Versions** writes `tree`, `install` and
`build-deps` for you.

`$KDOS_UPDATE_TREE`, `$KDOS_UPDATE_BINHOST` and `$KDOS_UPDATE_IMAGE` name the same places for one
run. `sudo` drops variables, so set them behind it, with `sudo env`. Which wins over which is in
[the configuration reference](../../kdos/06-reference/configuration.md#etckdosupdateconf).

### The keys

A fetched tree must verify against a key in `/etc/kdos/keys/tree/`. The system image and the
prebuilt packages must verify against one in `/etc/kdos/keys/`. The image ships the keys of the build
that made it. See [Signing keys and trust](signing-keys-and-trust.md).

### The nightly check

Every night [`/etc/kdos/timers.d/10-update-check.timer`]{.idx} runs `kdos update check` and writes
the result to `/var/lib/kdos/update.json`, which Discover reads. It downloads nothing. See
[Timers](timers.md).

### State files

| File | Holds |
|---|---|
| [`/var/lib/kdos/update.state`]{.idx} | How the last fetch and the last update ended, with a sentence for each |
| [`/var/lib/kdos/world`]{.idx} | The ports you installed, one name to a line. Every update keeps them |
| [`/var/lib/kdos/origin`]{.idx} | Whether each package you added came `prebuilt` or from `source` |
| [`/var/lib/kdos/groups-pending`]{.idx} | Groups chosen in the installer and not installed yet |
| `/var/lib/kdos/binhost/` | The package index and the downloaded packages |
| `/var/log/kdos-update-check.log` | Every fault the last check of a written slot found |

## Usage

### From the desktop

1. Open Discover's **Updates** page and press **Refresh**.
2. Press **Update**, and type an administrator's password.
3. Press **Restart** when it is offered.

The new version is kept once the desktop has stayed up for a minute
([the exact rule](ab-slots-and-rollback.md#when-a-start-is-confirmed)). System Settings → **System
Versions** shows both slots, and why the last update stopped. On a machine with one slot Discover
offers no system update; use a terminal.

### Checking what is behind

```bash
kdos update check
```

It lists each package older than its recipe in `/ports`, the release on offer, and the last problem
recorded. It asks no server, so it knows only what the last fetch brought.
`sudo kdos update check --fetch` fetches first.

A `dropped:` line names a port you installed that the tree does not have. Nothing updates it, and the
next system image is written without it.

The exit status is 0 when nothing is behind, 1 when something is, and 2 when there is no ports tree
or no package database. `--json` prints the answer for a script, and `--out FILE` writes that to a
file.

### Fetching a newer tree

```bash
sudo kdos update fetch
```

This replaces `/ports` with the newest signed tree, then takes the package index and the image
manifest that belong to it. It downloads no packages. Nothing is unpacked before its signature
verifies, and a tree older than yours is refused.

It exits 0 when the tree is new or already current, 1 when something was refused or failed, and 2
when it did not try: you are not root, another update is running, or `/ports` is in a git checkout.

`/ports` is replaced whole, so keep a recipe you changed somewhere else, as
[Local rebuilds and kdos march](local-rebuilds-and-march.md) shows.

### Fetching from a stick

The directory must hold a release's `kdos-ports.tar.xz` and `kdos-ports.tar.xz.sig`:

```bash
sudo kdos update fetch --from /media/stick
```

The prebuilt packages and the image can come from a stick too: copy `build/binhost`, or what
`script/release-image.sh` wrote, and point `binhost =` and `image =` at it.

An update built with `--source` still takes its sources from the network. For a local copy of the
KDOS source archive, laid out as `<tag>/<asset>`, set `KDOS_SOURCES_BASE` to its absolute path, behind
`sudo env`.

### Applying an update

1. See the plan. This changes nothing and needs no root:

   ```bash
   kdos update apply --dry-run --mount
   ```

2. Write the update into the other slot:

   ```bash
   sudo kdos update apply --mount
   ```

   `--mount` mounts that slot at `/run/kdos/slot-<x>` for the run. Without it the slot must be
   mounted already.

3. Restart. The new version runs on trial, and is kept when it has proved itself.

**What was in the other slot is overwritten.** Leave it alone while you want to keep that version.

`apply` uses the first of these that can do the whole update. Name one to choose it yourself:

| Option | What it does |
|---|---|
| `--image` | Writes the release's signed system image, downloading only what the machine lacks, then installs the ports you added |
| `--binhost` | Installs the prebuilt packages that are newer |
| `--source` | Builds each package that is behind on this machine, which can take hours. It is never chosen for you |

A package you built here is built here again in every case. `apply` then checks the slot's files,
copies your configuration into it, puts its kernel on the ESP and arms the trial. A failure at any
step leaves the slot untried.

You can stop a run with Ctrl-C. The slot is marked incomplete and is never started; run the same
command to finish it. A download that was cut off goes on from where it stopped.

`--acquire` only downloads, writes and checks. `--arm` does the rest.

**On a machine with one slot**, `apply` updates the running system package by package, and there is no
way back. `--in-place` does the same on a machine with two slots. Packages that are new to the
release's base are not added.

**`--root DIR`** writes `DIR` and arms no trial, even when `DIR` is the other slot. **A system image erases
everything in `DIR` that is not part of it.** Name `--binhost` or `--source` to keep the rest.

### Files only the other slot holds

A system image erases what it does not contain. When the other slot alone holds files under a shared
directory, such as `/opt`, `/srv` or `/var/lib/postgres`, `apply` refuses with `data-held` and names
the directories. Copy the files to `/home` first:

```bash
sudo kdos-bootctl carry-data --rescue
```

It prints where each went: into the shared directory when that is empty, or else under
`/home/.kdos/data/.kept/`, for you to sort out. Then run `apply` again. To **erase** them instead:

```bash
sudo kdos update apply --mount --drop-data
```

What an update keeps is in
[A/B slots and rollback](ab-slots-and-rollback.md#what-the-new-slot-gets-from-this-machine).

### Installing software

Use Discover, or `kdos update install` with a port or a [group](#groups):

```bash
kdos update install --dry-run krusader        # the plan and the sizes; needs no root
sudo kdos update install krusader
sudo kdos update install --source krusader    # built on this machine
sudo kdos update remove krusader              # with what only it needed
kdos update removable                         # what you can remove
```

Everything is downloaded and checked before anything is installed. Later updates keep the port and its
route. To change the route, install the port again with the other option.

**A source install brings what it needs first**: the compilers, and the headers the image leaves out.
The first KDE application you build costs about 600 MiB of downloads and 1.5 GB of the root. Later
builds reuse them. `--build-deps=source` also builds the missing dependencies.

To compile your own programs, install the same things yourself:

```bash
sudo kdos update install build-tools              # a compiler, and the C library's headers
sudo kdos update install --dev zlib               # one package's headers
sudo kdos update install --dev --deps qt6-qtbase  # and those of all it builds against
```

`sudo kdos update prune` deletes downloaded packages that are installed already.
`--root DIR`, an absolute path, installs prebuilt packages into a system that is not running.

Applications KDOS does not build come as [boxes](boxes.md) or as
[Flatpaks](../../kdos/02-user-guide/applications.md#flatpaks).

### Groups

```bash
kdos update groups                  # each group, and what it would add
sudo kdos update install office
```

| Kind | Groups |
|---|---|
| KDE | `kde-games`, `kde-education`, `kde-pim`, `kde-multimedia`, `kde-graphics`, `kde-utilities`, `kde-devtools`, `kde-network`, `kde-system`, `kde-artwork`, `kde-extras` |
| Applications | `everyday`, `office`, `graphics`, `internet`, `multimedia`, `games`, `science`, `development`, `windows`, `gaming`, `hardware` |
| Building software | `build-tools` |
| Languages | `lang-zh`, `lang-ja`, `lang-ko`, `lang-in` |

[Applications](../../kdos/02-user-guide/applications.md#groups) says what is in each. Each member is a
port of its own, which you can remove alone.

Groups you chose in the installer and it could not install, for want of a network, wait until you run:

```bash
sudo kdos update install --pending
```

### After an update

1. List the programs that still run replaced code, then restart those services
   (`sudo service restart <name>`) or log out. A new kernel needs a restart. After an update through the
   other slot there are none:

   ```bash
   sudo kdos restarts
   ```

   Without root it sees only your own processes. It exits 1 when something needs a restart.

2. Read the release notes:

   ```bash
   kdos update notes
   ```

   They end with the configuration files where your copy and the new default differ. The default is
   beside yours as `<file>.kdos-new`, hidden in a directory ending in `.d`. Merge what you want and
   delete it. `sudo find /etc -name '*.kdos-new'` lists them all.

3. If a program still shows old colours, run `kdos update theme`.

### Checking for known vulnerabilities

```bash
kdos cve              # every installed package
kdos cve openssl      # one
```

It uses no network, and exits 1 when a package is behind a recorded fix. How to read the answer is in
[Diagnostics](diagnostics.md#known-vulnerabilities).

### Updating boxed applications

Box applications do not come with a system update:

```bash
kdos app update --all --dry-run    # what would be built again
kdos app update --all
```

See [Updating an application](boxes.md#updating-an-application). Discover updates Flatpaks.

### On the live medium

What you install goes into memory and is gone at the restart, unless the medium has a
[persistence store](live-persistence.md). `apply` refuses there without `--in-place`.

## Tips

- The commit and the release of the tree you have are in `/ports/TREE`.

## Troubleshooting

`kdos update check` names the last problem by one of the words below. The sentence that explains it
is in `/var/lib/kdos/update.state`. `binhost-` or `image-` in front of a word says which download it
was.

`no-tree`, or `check` exits 2
: There is no ports tree or no package database. Look at `/ports/core`, and at `PORT_REPO` in
  `/etc/kpkg.conf`.

`no-key`
: No key on this machine can check the release. Put the release's `kdos-release.pub` in
  `/etc/kdos/keys/tree/`, and it and `kdos-binhost.pub` in `/etc/kdos/keys/`.

`no-network`
: The machine is offline. Check `nmcli general status`, or fetch from a stick.

`fetch-failed`
: The server did not answer or stalled, the release carries no tree
  (`The requested URL returned error: 404`), or the tree was refused: it is older than yours, or its
  signature does not verify. `/ports` is unchanged. After `apply`, run it again. For a source that
  cannot be had, `sudo kpkg fetch <port>` shows why.

`unverified`
: A file is not the one the release signed. It was deleted. Try once more. If it happens again, the
  server or a proxy serves another file; use `--source`.

`binhost-absent`, or ``no binhost is named``
: Nothing is published at the address, or `/ports/TREE` names no release, as on an image built from an
  untagged commit. Run `sudo kdos update fetch` to take a published tree, or set `binhost =`.

`did not see`, in a message that names a binhost
: You changed the address since the last fetch. Run `sudo kdos update fetch --binhost-only`.

`needs-source`, or `N packages need a source build`
: The binhost lacks a package this machine needs. Nothing was written. Use `--source`, or install the
  package the message names with `kdos update install --source`, so that every update builds it here.

`no-space`
: The release does not fit in the slot. Nothing was written. Remove ports you do not need.

`data-held`
: See [Files only the other slot holds](#files-only-the-other-slot-holds).

`build-failed`
: A package did not build, or the slot's kernel could not be put on the ESP. Repeat the one port to
  see its output: `sudo env KPKG_FETCH=1 kpkg install -f <port>`.

`slot-check-failed`
: The written slot has damaged files. Run `apply` again, which repairs it.

`<pkg> is older than its recipe; apply the system update first`
: The port you are installing was built against a newer system. Update, then install.

`the packages to download take …`, or `the packages take … once installed`
: There is not enough room in `/var/lib/kdos/binhost` or on the root, where 128 MiB must stay free.
  Free some, or install fewer ports at once. On the live medium both are in memory.

`apply` refuses because the slot is not mounted, or because this boot is a trial
: Add `--mount`. During a trial, wait until the running version is confirmed.

`data is still being copied to /home`, or `restart the computer, then update`
: The first start of this version is still bringing over the other slot's data. Wait for the copy to end,
  restart, and run `apply` again.

## Known gaps

- [No published release's update has been applied to an installed machine](../../kdos/06-reference/known-gaps.md#no-published-releases-update-has-been-applied-to-an-installed-machine)
- [An in-place update does not add a release's new base packages](../../kdos/06-reference/known-gaps.md#an-in-place-update-does-not-add-a-releases-new-base-packages)
- [An update with --root compiles against the running system](../../kdos/06-reference/known-gaps.md#an-update-with---root-compiles-against-the-running-system)
- [A package built here is not counted against the root before its build](../../kdos/06-reference/known-gaps.md#a-package-built-here-is-not-counted-against-the-root-before-its-build)

## See also

- [kdos update](../../kdos/04-programs/kdos-command.md#kdos-update): every verb, option and exit status
- [Updating a machine](../../kdos/03-architecture/packaging.md#updating-a-machine): how an update is built, signed and fetched
- [Discover](../../kdos/04-programs/discover.md#system-updates): the same update in a window
- [A/B slots and rollback](ab-slots-and-rollback.md), [kpkg](kpkg.md), [Boxes](boxes.md), [Timers](timers.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 437.* Previous: [436. kpkg](kpkg.md) · [Contents](../README.md) · Next: [438. Local rebuilds and kdos march](local-rebuilds-and-march.md)
