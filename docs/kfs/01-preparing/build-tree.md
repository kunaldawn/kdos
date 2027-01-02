# The build tree

Everything a build makes goes into `build/`, the one directory the build container can write.

## The layout

```text
build/
├── .devplan.json      the last build plan
├── .kdosbuild         the compiled orchestrator
├── .kdosbuild.sum     the hash of what it was compiled from
├── .snap-lineage/     what the next snapshot is compared against
├── ccache/            the compiler cache
├── cross/             the cross toolchain
├── fs/                the root filesystem being built
├── logs/              one log per step
├── mark/              the early phases' "already done" markers
├── snapshots/         phase snapshots, and the build's timings
└── tmp/               scratch space for the early phases
```

The image phase adds `iso-build/`, with the finished `kdos.iso`, and `image-upper/`, `image-work/` and
`image-root/`, its layers over `fs/`. Settings add `binhost/`, `pkgstore/` and others; see
[Where the build puts things](../../kdos/05-developer/developing.md#where-the-build-puts-things).

### fs: the root being built

`build/fs` is the system being built. `10_bootstrap` creates it, every later phase installs into it,
and every phase from `20_selfhost` on runs inside it as a
[chroot](../17-appendices/glossary.md#chroot). The image phase makes the ISO from it, trimmed to the
[base](../17-appendices/glossary.md#base). Its package database is `build/fs/var/lib/kpkg/db`.

**Do not change its owner.** It belongs to root on your machine, because it is the shipped system:
`chown` clears the setuid bits and gives away `/etc/shadow`. To read or remove it, work as root in
[a container](host-container.md#a-shell-in-the-container), or use `podman unshare` with rootless
Podman.

### cross: the cross toolchain

`build/cross` holds the binutils and GCC of `00_cross`. They build the first root and are not
installed in it.

### mark: what the early phases have done

Each script of `00_cross` and `10_bootstrap`, except the first of `10_bootstrap`, leaves a marker under
`build/mark/` and exits at once when it finds it there. This guard is typical:

<!-- kfs:include script/phases/00_cross/00_binutils.sh lines=17-19 pin=25be1f575482 -->

To run such a step again, name it with `--steps` in a
[build plan](kdosbuild.md#narrowing-a-build): that sets `KDOS_REPLAY=1`, and the marker is ignored. The
marker of `kpkg` holds a hash of its sources, so a change to them rebuilds it by itself.

### logs: one file per step

When a step fails, read its log first. `NNNN` is the step's place in its phase, counted from zero:

```text
build/logs/<phase>/<NNNN>_<name>.log
build/logs/10_bootstrap/0000_file_system.sh.log
build/logs/41_system/0437_pv.install.log
```

A port's number changes when ports are added to the phase or removed, so look for its name. With
`--port-jobs`, the step that installs a level has a log named `<NNNN>_L<level>.commit.log`.

Three logs are directly under `build/logs/`: `snapshots.log` has every notice the build showed, with
the time, `chroot.log` has the chroot's warnings, and `pkgstore-check.log` names the ports that did not
build the same twice under `KDOS_PKG_STORE=check`. If a phase's package list could not be resolved,
`expansion.log` in the phase's directory says why.

### snapshots: restore points and timings

A [snapshot]{.idx} is an archive of the tree at the end of a phase, in
`build/snapshots/<phase>/`. The first holds the whole tree, and each later one holds only what changed.
The build writes them [when you ask](kdosbuild.md#writing-and-listing-snapshots), and can
[start from one](kdosbuild.md#resuming-and-restoring). One that is deleted or replaced while others
still need it is kept in `.held/`.

`timings.json`, beside them, records how long each step took. The book's
[build times](../00-front/conventions.md#build-times-and-the-sbu) come from it.

### Caches and the package store

`build/ccache` is the compiler cache of CMake ports, up to 20 GB. `build/pkgstore` is the
[package store](../17-appendices/glossary.md#package-store), filled under `KDOS_PKG_STORE=1`. Both make
a build faster and do not change what it produces. See
[The compiler cache](../../kdos/05-developer/how-kdos-is-built.md#the-compiler-cache) and
[The package store](../../kdos/05-developer/how-kdos-is-built.md#the-package-store).

### keys: signing keys

`build/keys` holds the kernel's [module-signing key]{.idx}, which the `linux` port makes at its first
build, and a maintainer's release key. `build/binhost-key` holds the key of the binhost.

**Do not lose either.** Without the module-signing key, modules of earlier builds load only as tainted
under the next kernel. A binhost signed with a new key is refused by every machine that trusts the old
one.

## Cleaning

| Command | Removes | Keeps |
|:--|:--|:--|
| `make cleanbuild` | the rest of `build/` | `snapshots`, `ccache`, `pkgstore`, `keys`, `binhost-key` |
| `make clean` | the rest of `build/` | `keys`, `binhost-key` |

**Both delete `build/release`, `build/binhost` and `build/image-ledger`.** Neither can remove `build/fs` or the image
phase's layers when they belong to root. The target fails on them and goes on, and the next build runs
on the old root. Remove those from a container, with `podman` in place of `docker` if that is your
engine:

```bash
docker run --rm --pull=never -v "$PWD/build:/b" "$(script/lib/sdk.sh builder)" rm -rf /b/fs /b/image-upper /b/image-work /b/image-root
```

## Starting from nothing

A build skips what is already done. To build everything again, delete the root and the records of
progress from a container, then run every phase:

```bash
docker run --rm --pull=never -v "$PWD/build:/b" "$(script/lib/sdk.sh builder)" rm -rf /b/fs /b/mark /b/cross /b/tmp /b/logs \
    /b/iso_root /b/iso-build /b/initramfs /b/initramfs.cpio.gz /b/ucode /b/ucode.cpio \
    /b/image-upper /b/image-work /b/image-root /b/image-stage.ok
make build KDOS_MAKE_BINHOST=1 BUILD_ARGS=--fresh
```

This keeps the snapshots, caches, keys, binhost and releases. Allow a day or more.
[Building from scratch](../../kdos/05-developer/developing.md#building-from-scratch) says how to drop
the old snapshots too.

A tree that is only some commits behind needs less. `testing/passplan.sh <its commit>` prints the
commands; see
[Everything since a build](../../kdos/05-developer/developing.md#everything-since-a-build).

## See also

- [Snapshots](../../kdos/05-developer/build-system.md#snapshots): layers, and what a restore does
- [Build troubleshooting](../../kdos/05-developer/build-troubleshooting.md): reading the log of a failed step
- [kdosbuild](kdosbuild.md): the program that writes most of this tree

<!-- book-nav -->
---

*Part I. Preparing, chapter 4.* Previous: [3. The fs/ overlay](fs-overlay.md) · [Contents](../README.md) · Next: [5. kdosbuild](kdosbuild.md)
