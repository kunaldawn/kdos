# Packs

Packs are how boxed applications travel between machines without a network. One machine exports
what it built as a set of packs, and another machine imports the set. The pack daemon,
`kdos-packd`, verifies each pack as it installs it. A daemon is a program that runs in the
background and does work for other programs.

A [pack]{.idx} is one file with the extension `.kpack`. Inside is a read-only [EROFS]{.idx}
filesystem image, with the pack's metadata, an icon and its signatures appended. EROFS is a
filesystem in the Linux kernel that can be read but never written, and can hold its data
compressed; see [EROFS](../../kdos/06-reference/glossary.md#erofs) in the glossary. A pack carries an application,
a runtime, a base or a dataset. A [box](../../kdos/06-reference/glossary.md#box) is the container
an application runs in, and a box's root filesystem is composed from packs.

This page covers:

- exporting and importing a set of packs;
- carrying one box as a pack;
- signing and verifying packs;
- [deltas]{.idx term="delta"}, which are files that hold the difference between two versions of a
  pack;
- the pack daemon's service and settings.

Running the applications themselves is covered in [Boxes](boxes.md).

## Installation

Packs are handled by several ports and by a few files in the base filesystem. Each has one job:

- [kdos-pack](#port-kdos-pack) installs `/usr/bin/kdos-pack`, the tool that builds, inspects,
  signs, indexes and diffs packs. It runs `mkfs.erofs` from [erofs-utils](#port-erofs-utils) and
  `zstd` from [zstd](#port-zstd).
- [kdos-packd](#port-kdos-packd) installs the daemon, `/usr/sbin/kdos-packd`, and the pack store's
  `staging` and `mnt` directories. The pack store is the directory where installed packs are kept.
  The daemon is the only program on the system that installs or mounts a pack. Other programs
  reach it through the socket `/run/kdos-packd.sock`. It answers only root and members of `wheel`,
  the administrators' group.
- [kdos-appbox](#port-kdos-appbox) is the client, the program that talks to the daemon for you. It
  provides `kdos-appbox export` and `import`, and `kdos-box freeze` and `import`. The commands
  `kdos app export` and `kdos app import`, from [kdos-tools](#port-kdos-tools), run it.
- [kdos-boxinit](#port-kdos-boxinit) is the init a pack box runs as process 1, the first process
  started inside the box.
- The base filesystem supplies three things:
  - the service script, `/etc/init.d/59_packd.sh`, which starts the daemon as the service `packd`;
  - the daemon's settings, [`/etc/kdos/packd.conf`]{.idx};
  - the ring of trusted pack keys, [`/etc/kdos/keys/packs/`]{.idx term="/etc/kdos/keys/packs"}. A
    ring here is a directory of public keys that the machine trusts.
- The image step [100_packs](../15-image/100-packs.md) creates the pack store's directories.

The service `packd` is enabled on the live medium (the USB stick or disc image KDOS boots from)
and on an installed system. It skips itself when the kernel has no EROFS.

The image carries no application packs. A medium built with `KDOS_PACK_KDOS=1` carries one pack:
KDOS's own root filesystem as the base pack `kdos`, at `/mnt/iso/packs/kdos.kpack`.

## Configuration

This section describes the daemon's one setting, the script that starts it, the directory of keys
it trusts, and the layout of the pack store.

### /etc/kdos/packd.conf

This file holds the daemon's settings. It is shipped from `fs/etc/kdos/packd.conf`:

<!-- kfs:include fs/etc/kdos/packd.conf -->

`retain` is how many superseded versions of one pack the store keeps, at most 8. A superseded
version is one that a newer version of the same pack has replaced.

The daemon reads the file once, the first time it needs the value. An edit therefore takes effect
only after you restart the service with `sudo service restart packd`.

`KDOS_PACK_RETAIN` in the daemon's environment overrides the file. See
[/etc/kdos/packd.conf](../../kdos/06-reference/configuration.md#etckdospackdconf).

### /etc/init.d/59_packd.sh

This script starts, stops and reports on the daemon. The daemon runs under the service supervisor,
which starts it again if it exits. A pack is an EROFS image, so the script loads the kernel's
EROFS module first, and skips the service when the kernel still has no EROFS:

<!-- kfs:include fs/etc/init.d/59_packd.sh lines=8-27 pin=2eb7c7d60ef9 -->

The script sets none of the daemon's environment variables (`KDOS_PACK_STORE`, `KDOS_PACK_RETAIN`,
`KDOS_REQUIRE_SIG` and the rest). They are listed under
[kdos-packd](../../kdos/04-programs/daemons.md#kdos-packd).

### /etc/kdos/keys/packs/

This directory is the ring that a pack's signature is checked against. Each file in it is a public
key, and a pack signed with the matching secret key is accepted as signed.

Pack keys have a directory of their own for two reasons. A ring is read as a flat list of `*.pub`
files. And a key that vouches for packs must not thereby vouch for host packages, whose keys are
the `*.pub` files in the directory above.

To trust a key, copy its `.pub` file into the directory. To stop trusting it, delete the file.

The image ships one key here, `kdos-packs.pub`. Nothing the build makes is signed with it:

- the medium carries no signed pack and no pack index;
- the optional base pack `kdos` is unsigned.

The shipped key therefore verifies nothing on a standard medium. It only means that a pack signed
with its secret half would be accepted. Delete it if you want the ring to hold only keys you
chose. See [Signing and trust](../../kdos/03-architecture/security-model.md#signing-and-trust) and
[Signing keys and trust](signing-keys-and-trust.md).

### The pack store

The pack store is where the daemon keeps installed packs and mounts them. These are its paths:

| Path | What |
|---|---|
| `/var/lib/kdos/packs/<id>.kpack` | The installed version of each pack |
| `/var/lib/kdos/packs/<id>-<version>.kpack` | Superseded versions, up to `retain`; `<version>` is the pack's `version =` without its release |
| `/var/lib/kdos/packs/staging/` | The one place an unprivileged write lands, mode `01777` |
| `/var/lib/kdos/packs/mnt/<id>/` | Where a pack is mounted, read-only, `nosuid` and `nodev`, and `noexec` too for a data pack |
| `/mnt/iso/packs/` | Packs on the boot medium, mounted from there |
| [`/var/lib/kdos/packs/pack-manifest`]{.idx} | Every [graft]{.idx} made, for `ungraft`; in the store, so both A/B slots read it, and kdos-packd makes at start every host graft it names that the root lacks |
| `/var/lib/kdos/packs/pack-manifest.ungrafted` | The paths an `ungraft` dropped; kdos-packd unlinks each in the other slot at that slot's next start |

A graft places a data pack's contents where the programs that use them will look; see
[graft](../../kdos/06-reference/glossary.md#graft) in the glossary. The A/B slots are the two root
filesystems on an installed disk; see
[root slot](../../kdos/06-reference/glossary.md#root-slot).

An ordinary user can write only to the staging directory, so an import begins by putting a pack
there. The daemon does not install the staged file itself. It works in these steps:

1. It copies the staged file into a private file in the store, owned by root with mode `0644`.
2. It verifies that copy.
3. It renames the copy to `<id>.kpack`.
4. It deletes the staged file.

An installed pack is therefore owned by root, whoever staged it.

The daemon sets the staging directory's mode when it starts. The image step also makes the
directory with its mode, so that a first boot accepts an import before the daemon has ever run:

<!-- kfs:include script/phases/70_image/100_packs.sh lines=30-33 pin=a711dc612448 -->

## Usage

The tasks below start with looking at what the daemon holds, then move packs between machines,
then cover signing, deltas and the less common jobs.

### Seeing the daemon and its packs

Use these commands to check that the daemon is running and to see which packs it holds.

1. Ask the daemon for its status:

   ```bash
   kdos-appbox status
   ```

   The answer lists:

   - the store, medium and staging directories;
   - the `retain` count;
   - the mount route, which is `file-backed` or `loop device`, and `not yet used` until a
     pack is mounted or a restart adopts a mounted one;
   - how many packs are installed, available and mounted;
   - each composed box.

   On a freshly booted live medium:

   ```text
   store	/var/lib/kdos/packs
   medium	/mnt/iso/packs
   staging	/var/lib/kdos/packs/staging
   retain	1
   route	not yet used
   packs	0 installed, 0 available, 0 mounted
   boxes	0 composed
   store : none
   ```

   The `store :` lines name every box built from the application store, with its state. Add
   `-b <box>` to ask about one box instead.

   `packd : not answering` means the daemon is not running, or refused you; see
   [Troubleshooting](#troubleshooting).

2. Look inside one pack file. This prints its metadata, sizes and signature state:

   ```bash
   kdos-pack info app.hugin.kpack
   ```

3. Run `kdos doctor`, which checks the same things in its Boxes section:

   - whether the kernel has EROFS;
   - the daemon and its mount route;
   - whether you are uid 1000 (a uid is the number the system knows a user account by);
   - whether your home can hold a box's writable layer;
   - whether every mounted pack still has a file behind it.

   In a live session:

   ```text
   Boxes
     [ ok ] erofs is available to the kernel
     [ ok ] kdos-packd is answering (mount route: not yet used)
     [skip] $HOME is on overlayfs (a live session): a box's writes end with the session, and an installed system keeps them
     [skip] nothing is mounted from the pack store
   ```

### Exporting a set of applications

An export packs applications this machine has built from the catalogue (see [Boxes](boxes.md)) into
one `.ktar` file for another machine. The catalogue is the shipped list of applications KDOS knows
how to build.

1. Export by id, by group, or both. An id whose image is not built here is skipped with a message:

   ```bash
   kdos app export apps.ktar app.hugin app.scribus
   ```

   Here `apps.ktar` is the file to write, and `app.hugin` and `app.scribus` are the ids to export.

2. To sign the set's index, name a key in `KDOS_PACK_KEY` (see
   [Signing packs](#signing-packs) for making one). The index is the list of the packs in the set.
   Without the variable, the export says that the index is unsigned:

   ```bash
   KDOS_PACK_KEY=~/keys/mine.key kdos app export apps.ktar app.hugin
   ```

   Signing the index matters at import time. An import stages a signed set's `PACKAGES` and
   `PACKAGES.sig` beside its packs and names that index in each install it asks for. The daemon
   then installs each pack the index lists as signed by that key, provided its `.pub` is in
   `/etc/kdos/keys/packs`. The packs of an unsigned set are accepted as unsigned.

Each pack is the application's whole image flattened, base and runtime included, so it needs no
other pack. Besides the packs, the archive holds:

- `SELECTION`, the ids that were named and the members of each group that was named;
- `PACKAGES`, the index;
- `PACKAGES.sig`, when the index was signed.

### Importing a set

Import on the machine that should receive the applications. An import needs no network. It works
in three stages:

- It unpacks the set's index and the packs it was asked for, and nothing else, into a directory
  of its own inside the staging directory, on the filesystem the packs are installed to. It moves
  each pack into the staging directory and asks `kdos-packd` to install it by file name. An
  import that exits removes its directory and what it staged. One that is killed, by Ctrl-C or
  by Discover's Cancel, leaves them on disk until the same account's next import or login
  removes them.
- The daemon checks the pack's payload hash and its signature. The payload hash is a checksum
  recorded in the pack over its contents, so it shows whether the file was damaged or altered.
- `kdos-box create` then makes a box on the installed pack.

1. Import the whole set, or name the ids you want from it:

   ```bash
   kdos app import apps.ktar
   kdos app import apps.ktar app.hugin app.scribus
   ```

2. Read the last line. It counts what imported and what failed (`==> 2 imported, 0 failed`), and
   how many were already installed when there were any. The exit status is 1 if any failed.

   A pack the daemon refuses is named and skipped, and the rest still import. An id whose box
   already exists is counted as already installed and left alone. To move that box onto the
   set's pack, run `kdos-box remove <id>` and import again.

3. Look for the applications in the menu and on the command line. The launchers are regenerated
   when at least one application imported.

A bare import, one that names no ids, installs every id line in `SELECTION`. That includes the
members of a group, which are listed under its `group` line. An id whose application was not
installed on the exporting machine is listed but has no pack, and import counts it as a failure.

To see what the set holds before importing, print its `SELECTION` file:

```bash
tar -xOf apps.ktar SELECTION
```

### Carrying one box as a pack

Use this when you have changed a box and want the same box on another machine. A pack box's
writable layer holds everything the box changed over its base. That layer can be packed and taken
elsewhere.

This works for boxes created on a pack (`base=pack:<id>`). A box built from a container image has
no such layer.

1. Freeze the box, which writes its writable layer into a pack. The pack's id is `box.<name>`. The
   pack records the box's base pack, so an import composes it over the same base. The default
   output is `<name>.kpack` in the current directory:

   ```bash
   kdos-box freeze work
   ```

2. Optionally sign it:

   ```bash
   kdos-pack sign work.kpack ~/keys/mine.key
   ```

3. On the other machine, which must hold the same base pack, import the pack and create a box on
   it:

   ```bash
   kdos-box import work.kpack as work
   ```

### Signing packs

A signature lets another machine check that a pack came from someone it trusts. You sign with a
secret key that you keep, and other machines check the signature with the matching public key.

1. Make a key pair once. `keygen` writes both files in the current directory. `<name>.key` is the
   secret half and is written mode `0600`, so only you can read it. `<name>.pub` is the half
   others trust, and `keygen` prints its key id beside it:

   ```bash
   mkdir -p ~/keys && cd ~/keys
   kdos-pack keygen mine
   ```

2. Sign a pack, which appends a signature block to the file:

   ```bash
   kdos-pack sign app.hugin.kpack ~/keys/mine.key
   ```

3. On each machine that should accept the pack, trust the public key by copying it into the ring.
   The copy needs `sudo` because the directory belongs to root:

   ```bash
   sudo cp mine.pub /etc/kdos/keys/packs/
   ```

4. Check a pack against the ring, or against another directory of keys:

   ```bash
   kdos-pack verify app.hugin.kpack
   kdos-pack verify app.hugin.kpack --keys ~/keys
   ```

   When the pack passes, the command prints `<id>: signed by <key id>` or `<id>: unsigned` and
   exits 0. Otherwise it exits 2 with one of these messages:

   - `bad payload hash`: the filesystem image does not match its hash.
   - `bad signature`: no key in the ring verifies the signature.
   - `signed, but this machine has no key to check it with`: the ring is empty.

   The shipped ring holds `kdos-packs.pub`, so a pack signed by a key you have not trusted yet is
   reported as `bad signature`, not as a missing key.

   With `KDOS_REQUIRE_SIG` set, an unsigned pack exits 2 as well:
   `<id>: unsigned, and KDOS_REQUIRE_SIG is set`.

The daemon applies the same checks when it installs a pack. It accepts a pack whose signature is
good. It also accepts a pack with no signature at all, which it logs as unsigned. It refuses the
other three outcomes.

Exported sets are signed differently from single packs:

- The packs `kdos-appbox export` makes carry no signature block of their own.
- A set exported with `KDOS_PACK_KEY` installs as signed through its index, which the import
  stages beside the packs, when that key's `.pub` is in `/etc/kdos/keys/packs`. A pack whose hash
  the signed index contradicts is refused.
- Only the packs of an unsigned set are accepted as unsigned.
- `kdos-pack sign` gives a pack a signature of its own that counts without an index.

See [Signature outcomes](../../kdos/03-architecture/packs-and-boxes.md#signature-outcomes).

### Deltas

A delta carries the difference between two versions of a pack. A machine that already holds the
old version can rebuild the new one from the old pack and the delta:

```bash
kdos-pack delta old.kpack new.kpack
kdos-pack apply old.kpack new--from--old.kdelta rebuilt.kpack
sha256sum rebuilt.kpack
```

The first command makes the delta. `delta` names its output `<new>--from--<old>.kdelta` when given
no name, and says how much smaller than the pack it is.

The second command rebuilds the new pack. `apply` writes the pack and prints
`<out> written — check it against the index's C: before using it`. It does not check what it
rebuilds.

The third command prints the SHA-256 checksum of the rebuilt pack. Compare it with the `C:` line
of the pack in a signed index before you install the pack.

Nothing on the system applies a delta by itself.

### The KDOS base pack

The base pack `kdos` is present on a medium built with `KDOS_PACK_KDOS=1`. It gives you a clean
KDOS root to build ports in, without touching the running system:

```bash
kdos-box create ports base=pack:kdos
kdos-box enter ports
```

The first command creates a box named `ports` on the base pack, and the second opens a shell
inside it, in a new terminal window.

### Rolling back or removing a pack

Rolling back puts an earlier version of a pack, one the store kept, back in place of the installed
one. The daemon has a verb for each job. A verb is a command the daemon accepts on its socket:

- `rollback <id>` swaps the installed pack with the newest kept version, unmounting it first.
- `remove <id>` removes the pack.

Both refuse while a box is composed over the pack. No command on the system wraps either, so you
send them to the daemon's socket yourself. The socket takes one line per connection, so `socat`, a
tool that connects its input and output to a socket, reaches every verb, `list`, `info <id>`,
`mount <id>`, `install <staged file>` among them. You must be root or a member of `wheel`:

```bash
echo list | socat - UNIX-CONNECT:/run/kdos-packd.sock
echo 'rollback app.hugin' | socat - UNIX-CONNECT:/run/kdos-packd.sock
echo 'remove app.hugin' | socat - UNIX-CONNECT:/run/kdos-packd.sock
```

A rollback answers `ok <id> <installed version> -> <restored version>` and a removal
`ok <id> removed`.

The daemon's row for an id is the installed `<id>.kpack`: `list`, `info`, `mount` and `remove` act
on it. A kept `<id>-<version>.kpack` is reached only by `rollback`, which takes the newest kept
version by version comparison. See
[Installing a pack](../../kdos/03-architecture/packs-and-boxes.md#installing-a-pack).

### On the live medium and on an installed system

The daemon works the same on both. What differs is how long your packs and boxes last.

On the live medium the pack store is on the session's overlay, a writable layer over the read-only
system. An imported pack is therefore gone at power-off unless the medium has a
[persistence store](live-persistence.md).

A box's writable layer is lost at the end of every live session, persistence store or not. The
daemon puts it on a tmpfs, a filesystem held in memory, because the kernel will not stack it on
the overlay that holds your home. `kdos-appbox status` marks such a box `ephemeral`.

An installed system keeps both on disk.

## Tips

- `kdos-pack imagehash <pack>` hashes the filesystem image alone. Two builds of the same tree give
  the same hash whatever their versions, so it answers whether a rebuild changed anything. It does
  not cover the metadata.
- `kdos-pack extract-meta <pack>` prints the metadata, and `--icon` writes the icon instead.
- A pack in the store is not hashed again on each mount. A pack on the medium is hashed and
  checked whenever it is mounted, which on a slow stick takes seconds.
- When one id is both installed and on the medium, the installed copy is the one used.

## Troubleshooting

`kdos-appbox status` prints `packd : not answering`
: The daemon is not running, or you cannot reach it. Check the service with
  `service status packd`, and read its boot log, `/run/kdos-init.packd.log`. A
  `[SKIP] kdos-packd: erofs unavailable` line means the kernel has no EROFS; you can confirm that
  with `grep erofs /proc/filesystems`. Start the service with `sudo service start packd`. When the
  service is `[ OK ]` and `kdos-appbox status` still cannot reach it, read the daemon's own
  output in `/run/kdos-svc.kdos-packd.log`.

`kdos-appbox status` prints `packd : not permitted`
: The daemon is running and refuses you: it answers only root and members of `wheel`. Check
  with `id`, which lists the groups you belong to, and ask an administrator to add you to `wheel`.

An import is refused for every pack
: There are two causes to check. The daemon answers root and `wheel` only; check with `id` that
  you are in `wheel`. A daemon started with `KDOS_REQUIRE_SIG` refuses every unsigned pack, which
  includes every pack an export made.

One pack is refused with `bad payload hash`, `bad signature` or `no key to check it with`
: Run `kdos-pack verify <pack>` to see which. A bad payload hash is a damaged or altered file: copy
  it again. A bad signature has two possible causes. Either the pack was signed by a key that is
  not in the ring, or its signature does not verify against any key that is.
  `kdos-pack verify <pack> --keys <dir>` with the signer's `.pub` in `<dir>` tells the two apart.
  It prints `signed by <key id>` for the first, and then adding that `.pub` to
  `/etc/kdos/keys/packs/` lets the daemon install it. A pack that still fails against its own key
  should not be used. `no key to check it with` appears only when the ring is empty.

An install is refused because a box is composed over the older version
: The daemon will not replace a pack while a box is using it. Stop and remove the box that uses it
  (`kdos-box stop <name>`, then `kdos-box remove <name>`; the profile and writable layer are
  kept). Then install, and launch the application again, which creates the box from the kept
  profile.

A frozen box imports and its box is not created
: Its base pack is not on this machine, and the daemon answers that nothing provides what it
  requires. `kdos-pack info <pack>` shows the `requires` line, which names what the pack
  needs. Import that pack first.

`kdos doctor` skips the check of the home directory with `$HOME is on overlayfs (a live session)`
: The home is on the boot overlay (a live session), so a pack box's writes go to memory. See
  [A live session cannot create a persistent box](../../kdos/06-reference/known-gaps.md#a-live-session-cannot-create-a-persistent-box).

## Known gaps

- [A live session cannot create a persistent box](../../kdos/06-reference/known-gaps.md#a-live-session-cannot-create-a-persistent-box)
- [A catalogue change reaches an installed application only when it is updated](../../kdos/06-reference/known-gaps.md#a-catalogue-change-reaches-an-installed-application-only-when-it-is-updated)
- A data set built by `kdos app install` is an image and is grafted nowhere; only an imported data
  pack is grafted. See [Grafts and data packs](../../kdos/03-architecture/packs-and-boxes.md#grafts-and-data-packs).
- No harness exercises the daemon's `rollback`; see the kdos-packd row of
  [Applications and boxes](../../kdos/06-reference/status.md#applications-and-boxes) in the status page.

## See also

- [Packs and boxes](../../kdos/03-architecture/packs-and-boxes.md): the pack format, and how packs are verified, mounted and composed into a box
- [kdos-packd](../../kdos/04-programs/daemons.md#kdos-packd): the daemon's verbs, paths and variables
- [kdos-appbox: export and import](../../kdos/04-programs/kdos-appbox.md#export-and-import): what a set holds and how it is checked
- [Carrying a set to another machine](../../kdos/02-user-guide/applications.md#carrying-a-set-to-another-machine) in the user guide
- [Boxes](boxes.md), [Containers](containers.md), [Services](services.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 435.* Previous: [434. Local rebuilds and kdos march](local-rebuilds-and-march.md) · [Contents](../README.md) · Next: [436. Boxes](boxes.md)
