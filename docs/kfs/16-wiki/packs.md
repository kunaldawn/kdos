# Packs

A [pack]{.idx} is one `.kpack` file that holds a boxed application, a runtime, a base or a set of data.
Packs are how box applications travel between machines without a network: one machine exports what it
built, and another imports it. Running the applications is in [Boxes](boxes.md). The format, and how
packs become a box, is in [Packs and boxes](../../kdos/03-architecture/packs-and-boxes.md).

## Installation

Everything is on the image:

| Part | Port |
|---|---|
| `kdos-pack`, which builds, signs and inspects packs | [kdos-pack](#port-kdos-pack) |
| `kdos-packd`, the daemon that installs and mounts them | [kdos-packd](#port-kdos-packd) |
| `kdos-appbox export` and `import`, `kdos-box freeze` and `import` | [kdos-appbox](#port-kdos-appbox) |

The service is `packd`, and it starts at every boot. It answers only root and members of `wheel`. The
image carries no packs.

## Configuration

### /etc/kdos/packd.conf

```ini
retain = 1
```

`retain` is how many earlier versions of each pack to keep for a rollback, 8 at most. With 0 there is
nothing to go back to. Restart the service after a change: `sudo service restart packd`.

### /etc/kdos/keys/packs/

The keys whose packs this machine accepts. Copy a `.pub` file in to trust it, and delete it to stop.
Nothing KDOS builds is signed with the shipped `kdos-packs.pub`, so you can delete that one. See
[Signing keys and trust](signing-keys-and-trust.md#signing-packs-with-your-own-key).

### The pack store

| Path | Holds |
|---|---|
| `/var/lib/kdos/packs/<id>.kpack` | The installed packs |
| `/var/lib/kdos/packs/<id>-<version>.kpack` | The earlier versions `retain` keeps |
| `/var/lib/kdos/packs/staging/` | Files waiting to be installed. Anyone may write here |
| `/var/lib/kdos/packs/mnt/<id>/` | Where a pack is mounted, read-only |
| [`/var/lib/kdos/packs/pack-manifest`]{.idx} | The links that data packs put in the system, called [grafts]{.idx term="graft"} |
| `/mnt/iso/packs/` | Packs on the boot medium |

Both [A/B slots](ab-slots-and-rollback.md) use the same store, so an update keeps your packs.

## Usage

### Seeing the daemon and its packs

```bash
kdos-appbox status               # the store, the packs and every box
kdos-pack info app.scribus.kpack # one file: its metadata, size and signature
kdos doctor                      # the same checks, in its Boxes section
```

To list the installed packs, ask the daemon itself:

```bash
echo list | socat - UNIX-CONNECT:/run/kdos-packd.sock
```

### Exporting a set of applications

```bash
kdos app export apps.ktar app.scribus app.entangle
```

`apps.ktar` is the file to write. Give ids or [group](../../kdos/02-user-guide/applications.md#groups)
names. Only applications installed on this machine can be exported, and others are skipped with a
message. Each pack is whole, with its base and its runtime in it.

To sign the set, name a [key you made](signing-keys-and-trust.md#signing-packs-with-your-own-key):

```bash
KDOS_PACK_KEY=~/keys/mine.key kdos app export apps.ktar app.scribus
```

### Importing a set

```bash
tar -xOf apps.ktar SELECTION               # what it holds
kdos app import apps.ktar                  # all of it
kdos app import apps.ktar app.scribus      # or the ids you name
```

You can also open the file in Discover. An import needs no network, and an account in `wheel`. It
checks each pack, makes its box and puts the applications in the menu. A pack that is refused is named,
and the rest go on. The last line counts both, and the exit status is 1 if any failed.

An application you already have is left alone. To move its box to the pack in the set, run
`kdos-box remove <id>` and import again.

### Carrying one box as a pack

When you changed a box that was made on a pack, you can take the changes to another machine:

```bash
kdos-box freeze work                      # writes work.kpack
```

On the other machine, which must have the pack the box was made on:

```bash
kdos-box import work.kpack as work
```

A box made from a container image cannot be frozen.

### Signing packs

```bash
kdos-pack sign app.scribus.kpack ~/keys/mine.key
kdos-pack verify app.scribus.kpack
```

`verify` prints `signed by <key id>` or `unsigned` and exits 0, or says what is wrong and exits 2. The
daemon makes the same check at an install. **It accepts a pack that has no signature**, unless you tell
it to [refuse unsigned packs](signing-keys-and-trust.md#refusing-unsigned-packs).

### Deltas

A [delta]{.idx} holds only the difference between two versions of a pack:

```bash
kdos-pack delta old.kpack new.kpack
kdos-pack apply old.kpack new--from--old.kdelta rebuilt.kpack
sha256sum rebuilt.kpack
```

`apply` does not check its result. Compare the last line with the pack's `C:` line in a signed index
before you install it. No KDOS program applies a delta by itself.

### The KDOS base pack

A medium built with `KDOS_PACK_KDOS=1` carries KDOS's own root filesystem as the pack `kdos`. Make a
box of it to build ports in, apart from your system:

```bash
kdos-box create ports base=pack:kdos
kdos-box enter ports
```

### Rolling back or removing a pack

No command does this for you. Write the request to the daemon, as root or a member of `wheel`:

```bash
echo 'rollback app.scribus' | socat - UNIX-CONNECT:/run/kdos-packd.sock
echo 'remove app.scribus' | socat - UNIX-CONNECT:/run/kdos-packd.sock
```

`rollback` puts back the newest earlier version that was kept. Both refuse while a box uses the pack:
stop and remove the box first. The other requests are in
[kdos-packd](../../kdos/04-programs/daemons.md#kdos-packd).

### On the live medium

An imported pack is gone at the restart, unless the medium has a
[persistence store](live-persistence.md). What a box on a pack writes outside your home directory is in
memory even then, and is lost when you log out.

## Tips

- `kdos-pack imagehash <pack>` hashes the files alone. Two builds of the same content give the same
  hash, whatever their versions.
- When a pack is both installed and on the medium, the installed one is used.
- An install needs room for a second copy of the pack while it runs.

## Troubleshooting

`packd : not answering`
: The daemon is not running. Run `service status packd` and `sudo service start packd`. Its output is in
  `/run/kdos-init.packd.log` and `/run/kdos-svc.kdos-packd.log`. `erofs unavailable` means that the
  kernel cannot read packs.

`packd : not permitted`, or every import is refused
: You are not in `wheel`; `id` lists your groups. A daemon set to refuse unsigned packs also refuses
  every set that was exported without a key.

`bad payload hash`
: The file is damaged or altered. Copy it again.

`bad signature`
: The signer's key is not trusted here, or the file was altered. Check it with the signer's key in a
  directory: `kdos-pack verify <pack> --keys <dir>`. If that says `signed by`, copy the key to
  `/etc/kdos/keys/packs/`. If not, do not use the pack.

An install is refused because a box is composed over the older version
: Run `kdos-box stop <name>` and `kdos-box remove <name>`, which keep the box's settings and work. Then
  install, and start the application again.

A frozen box is imported and its box is not created
: The pack it was made on is missing. `kdos-pack info <pack>` names it under `requires`. Import that
  one first.

## Known gaps

- [A live session cannot create a persistent box](../../kdos/06-reference/known-gaps.md#a-live-session-cannot-create-a-persistent-box)
- [A box's snapshot does not keep the directories it replaced](../../kdos/06-reference/known-gaps.md#a-boxs-snapshot-does-not-keep-the-directories-it-replaced)
- [A data row installed with `kdos app install` without its pack reaches no program](../../kdos/06-reference/known-gaps.md#a-data-row-installed-with-kdos-app-install-without-its-pack-reaches-no-program)

## See also

- [Packs and boxes](../../kdos/03-architecture/packs-and-boxes.md): the format, the checks and composition
- [export and import](../../kdos/04-programs/kdos-appbox.md#export-and-import): the commands
- [Boxes](boxes.md), [Containers](containers.md), [Signing keys and trust](signing-keys-and-trust.md)

<!-- book-nav -->
---

*Part XVI. System administration, chapter 439.* Previous: [438. Local rebuilds and kdos march](local-rebuilds-and-march.md) · [Contents](../README.md) · Next: [440. Boxes](boxes.md)
