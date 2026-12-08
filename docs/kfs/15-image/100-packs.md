# The pack store and the base pack

This step gets the shipped system ready to receive packs. If you ask for it, the step also puts a
copy of KDOS itself on the medium (the ISO you boot from) as a pack. Read this page if you use
`KDOS_PACK_KDOS=1`, or if you want to know why the pack store on a fresh image looks the way it
does.

A few terms first:

- A [pack]{.idx} is a single file. It holds an EROFS image (a compressed, read-only filesystem)
  and its metadata. See [pack](../17-appendices/glossary.md#pack) in the glossary.
- [`kdos-packd`]{.idx} is the root daemon, a background program running as root, that installs
  packs. It puts them in the pack store under [`/var/lib/kdos/packs`]{.idx}.
- A [box](../17-appendices/glossary.md#box) is KDOS's name for a container an application runs
  in. A box can be composed from packs.

The medium carries no application packs. An application is built into container images on the
machine that asks for it, or it is imported as packs that were exported on another machine.

So `script/phases/70_image/100_packs.sh` bakes nothing by default, which means it makes no pack.
It does two things:

- It creates the two directories the pack daemon needs.
- With `KDOS_PACK_KDOS=1`, it packs the root itself as the base pack `kdos`. That pack gives you
  a clean KDOS inside a running one, to build and test
  [ports](../17-appendices/glossary.md#port) in.

Every other step of the phase sources [`phase.env`]{.idx}, the file that sets the phase's
variables. This step does not. It runs with only the variables `script/chroot/exec.sh` passes.
It reads two variables beyond those, and both have defaults in the script. They are noted below.

## The store directories

The step starts by creating the two directories inside the pack store.

<!-- kfs:include script/phases/70_image/100_packs.sh lines=30-33 pin=a711dc612448 -->

Each directory has one job:

- `staging` is where an import is copied before the daemon verifies it.
- `mnt` holds the daemon's mounts, one `mnt/<id>` per pack. Each is mounted read-only, `nosuid`
  and `nodev`. `nosuid` makes the system ignore setuid bits, the file permission that runs a
  program as the file's owner. `nodev` makes it ignore device files.

Staging is mode 01777. That means world-writable with the sticky bit: every user can create
files there, and only a file's owner, the directory's owner or root can delete or rename it. The
mode is this open because staging is the one place an unprivileged write may land. The only
argument `kdos-packd`'s `install` accepts is a file name inside it.

The daemon also sets that mode when it starts, but the image ships it already set. A first boot
whose staging were 0755 would refuse an import until the daemon had run once.

## Removing an old base pack

The step next deletes any base pack that an earlier run left.

<!-- kfs:include script/phases/70_image/100_packs.sh lines=87-87 pin=e38eb30704cb -->

`build/` survives from build to build, and the `KDOS_PACK_KDOS` flag does not. So
`build/kdos-base/` is deleted on every run, before the step decides whether to make a pack. The
only base pack `110_iso.sh` can find is then one this run made.

A pack left by an earlier run with the flag on is removed in both of these cases:

- the flag is off for this run;
- a tool the pack needs is missing.

## The base pack

The base pack is for building and testing ports on a running KDOS without touching the machine
itself. On a machine booted from a medium that carries the pack, `kdos-box create ports
base=pack:kdos` makes a box named `ports` whose root is this image's root.

The pack is opt-in because it costs a second compression of the whole root on every build, for a
base most machines never use. To make one, run this on the machine you build on. It runs the
`70_image` phase with the flag set:

```bash
make build KDOS_PACK_KDOS=1 BUILD_ARGS="--phases 70_image"
```

The base pack is made only when the flag is set and both tools it needs are installed:
[`mkfs.erofs`]{.idx} (from [erofs-utils](#port-erofs-utils)) and [`kdos-pack`]{.idx}.

With the flag set and either tool missing, the step prints a note saying there is no kdos base
pack and carries on. In that case `build/kdos-base/` does not exist, so `110_iso.sh` has no pack
to copy.

### The metadata

The step first writes the pack's metadata to a file named `meta`.

<!-- kfs:include script/phases/70_image/100_packs.sh lines=97-106 pin=791b9692ba67 -->

`version` is `KDOS_VERSION` when the environment has one and the script's fallback otherwise.
`script/chroot/exec.sh` passes no `KDOS_VERSION`, so a build from `make build` always writes the
fallback.

### Testing the excludes

Before it packs the root, the step checks that `mkfs.erofs` leaves out what it is told to leave
out.

<!-- kfs:include script/phases/70_image/100_packs.sh lines=112-132 pin=e96fc5daf610 -->

The check exists because of how `mkfs.erofs --exclude-path` behaves:

- It matches an exact literal path, relative to the tree being packed.
- A path that matches nothing is not an error. `--exclude-path=/kdos`, with its leading slash, is
  accepted and excludes nothing.

Here that would pack the repository, bound at `/kdos` and `/ports`, into the image, and fill the
disk.

So before it packs the root the step packs a small fixture, a made-up tree to test against. The
fixture holds:

- two 2 MB directories excluded by path, one of them nested three levels down;
- a 2 MB file inside a directory excluded by the same kind of pattern the real run uses.

An image that honoured all three is a few kilobytes. An image over 500,000 bytes, or no image at
all, stops the phase.

### Packing the root

This is the command that makes the image. Each of its options is explained below.

<!-- kfs:include script/phases/70_image/100_packs.sh lines=155-163 pin=456e1d17e4bf -->

`-zzstd`
: Compress with zstd.

`-b 4096`
: A block size of 4096 bytes.

`-T "${SOURCE_DATE_EPOCH:-1735689600}" --all-time`
: Give every file the same timestamp instead of its real modification time, so the same tree
  gives the same image. The step does not source `phase.env` and `exec.sh` does not pass
  `SOURCE_DATE_EPOCH`, so the value is the script's fallback. That fallback is the same value
  `script/env/common.env` sets.

`--force-uid=1000 --force-gid=1000`
: Record every file as owned by UID and GID 1000, the numeric user and group ids. A box runs
  under podman, the container tool, with `--userns keep-id`. That option gives the process in a
  container the user id of the user who started it, so the process inside the box is UID 1000,
  not root. Every other pack is made by `kdos-pack build`, which forces the same owner. Packed
  with the real owners, the root would be root's from `/` down, and the box's user could create
  nothing in it. podman fails at the first file it needs to make. A pack is mounted `nosuid`, so
  the owner grants nothing either way.

`-U "$(kdos-pack uuid kdos)"`
: The filesystem UUID, the identifier stored in the image. It is derived from the pack id the
  same way `kdos-pack build` derives it. `mkfs.erofs` picks a random one by default, and an image
  that differs on every run gives a different `kdos-pack imagehash` every time.

`--exclude-regex='^(proc|sys|dev|tmp|run|mnt|media|var/cache|var/log)/'`
: Leave out everything inside these directories, but keep the directories. A container root
  without `/proc`, `/sys`, `/dev`, `/tmp` or `/run` to mount onto cannot start at all. podman
  then reports a missing mount point for a box that was created without complaint. Software in
  the box expects `var/cache` and `var/log` to exist as well.

`--exclude-path=kdos`, `ports`, `build`
: `/kdos` and `/ports` are the repository's bind mounts in the
  [chroot](../17-appendices/glossary.md#chroot): the repository's directories, made visible at
  those paths. They are gigabytes in size, and the output itself is written under `/kdos/build`.
  `/build` is left out as well, as it is from `system.sfs`.

`--exclude-path=var/lib/kdos/packs`
: The root's own pack store is left out of the pack. That covers `staging` and `mnt` with
  whatever they hold.

`--exclude-path=home/kdos/.local/share/containers`
: podman's own store. The base pack is a clean tree to build ports in, and a clean tree must not
  carry it.

`/`
: The source tree, which is the root the step runs in. That is the
  [image stage](017-stage.md), so the base pack carries the base, or `build/fs` under
  `KDOS_IMAGE=full`. The excludes are written without a leading slash because they are matched
  relative to it.

The last lines of the step turn the image into a pack and print its size.

<!-- kfs:include script/phases/70_image/100_packs.sh lines=173-175 pin=f1550f4c3c9e -->

`kdos-pack assemble` takes the image, which was made outside `kdos-pack`, and wraps it with the
metadata into a `.kpack`. The bare image is then deleted. The excludes are this step's own, which
is why the image is made here and not by `kdos-pack build`.

## Where the pack goes

The pack is written to `build/kdos-base/kdos.kpack`, outside the root. The reason is size:

- The pack store is inside the root, so a pack written there would be squashed into `system.sfs`,
  the squashfs image of the root that the medium carries.
- This pack is itself a compressed copy of the root, so the medium would carry the root twice.

With the same flag, `110_iso.sh` copies the pack to `/packs/kdos.kpack` on the medium, beside
`system.sfs`. `kdos-packd` scans `/mnt/iso/packs`, where the booted medium appears, for
`*.kpack`. So `base=pack:kdos` works on the live system with nothing installed.

## What it leaves

On the image, the step leaves two directories, both empty:

- `/var/lib/kdos/packs/staging`, at mode 01777;
- [`/var/lib/kdos/packs/mnt`]{.idx}.

With `KDOS_PACK_KDOS=1` and both tools installed, `build/kdos-base/` holds `meta` and
`kdos.kpack`. Without the flag, or with either tool missing, `build/kdos-base/` does not exist.

## See also

- [Where a pack comes from](../../kdos/03-architecture/packs-and-boxes.md#where-a-pack-comes-from): the routes a pack takes onto a machine
- [Building the root-filesystem pack](../../kdos/03-architecture/packs-and-boxes.md#building-the-root-filesystem-pack): the rules the step keeps
- [Create with a box base](../../kdos/04-programs/kdos-appbox.md#create-with-a-box-base): `kdos-box create` and `base=`

<!-- book-nav -->
---

*Part XV. The image, chapter 380.* Previous: [379. The initramfs init](091-initramfs-init.md) · [Contents](../README.md) · Next: [381. The recipe tree and the source offer](105-ports.md)
