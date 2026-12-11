# The package store

This page is for anyone who rebuilds KDOS often and turns on the package store to save compile
time.

The [package store]{.idx} is the directory `build/pkgstore`. When it is on, the build keeps a copy
of every package it makes there. A package is the built form of a
[port](../17-appendices/glossary.md#port), which is one piece of software as the tree describes
it.

Each stored package is filed under a key. The key names the port's
[recipe](../17-appendices/glossary.md#recipe) (its build files), its build environment and the
exact bytes of its dependencies. When a later build needs a port and works out the same key, it
installs the stored package instead of compiling the port again.

The store is off by default.

The script `script/phases/70_image/015_pkgstore.sh` keeps the store under a size limit. When the
store is on, this [step](../17-appendices/glossary.md#step) deletes the entries used least
recently until the store fits under `KDOS_PKG_STORE_MAX`.

## The step

The script does two things. If the store is off, it says so and stops. Otherwise it asks
[kpkg](../17-appendices/glossary.md#kpkg), the KDOS package manager, to clean the store down to
the limit:

<!-- kfs:include script/phases/70_image/015_pkgstore.sh lines=19-27 pin=0059c4b5c36d -->

### Turning the store on

`KDOS_PKG_STORE` on the `make build` command line chooses the mode. The build's steps run inside a
[chroot](../17-appendices/glossary.md#chroot), and `script/chroot/exec.sh` is the script that
enters it. That script turns `KDOS_PKG_STORE` into `KPKG_STORE`, the variable kpkg reads to find
the store directory:

| Value | Effect |
|---|---|
| `0`, unset, or any other value | The store is off. `script/chroot/exec.sh` sets `KPKG_STORE` empty, and this step prints that the store is off and exits. |
| `1` | The store is on. `exec.sh` sets `KPKG_STORE` to `/kdos/build/pkgstore`. |
| `check` | Check mode: the store is on, but a port the store already holds is built anyway and the result is compared with the stored package. |

### What gets deleted

`kpkg store gc` decides what to delete:

- It orders the entries by the modification time of each entry's `META` file. kpkg touches that
  file, which sets its modification time to the current time, whenever it reuses the entry or a
  build makes the same package again.
- It deletes the oldest entries first, until the store's total size is at most the limit.
- An entry directory with no `META` is a store write that never finished. It is deleted whatever
  the size of the store.

### Setting the limit

The limit is `KDOS_PKG_STORE_MAX`. It is `60G` unless the command line says otherwise. You write
it as a whole number of bytes with an optional `K`, `M`, `G` or `T` suffix, each a power of 1024.

This command builds KDOS with the store on and a limit of `30G`:

```bash
make build KDOS_PKG_STORE=1 KDOS_PKG_STORE_MAX=30G
```

## Why it runs here

By this step the build has installed every port it names, either by building it or by reusing it
from the store. That means every entry this build touched is newer than every entry it did not
touch, so the entries the step deletes first are ones this build did not use.

Cleaning the store at this point has two effects:

- It removes what the current tree does not need, such as the packages of recipes that have since
  changed.
- It keeps the whole of what the next build of the same tree would ask for, as long as that fits
  under the limit.

A limit smaller than one build's packages cannot keep them all. The step then deletes some of
this build's own entries, and the next build compiles those ports again.

Skipping the step only lets the store grow: every changed recipe adds an entry and nothing
removes one.

Two `make` targets treat the store differently. `make clean` removes the whole store.
`make cleanbuild` keeps it, with the snapshots and the compiler cache.

## What it leaves

Nothing on the image. The store is under `build/` on your machine, and the build never copies it
into the root of the system it is building.

## See also

- [The package store](../../kdos/03-architecture/packaging.md#the-package-store): how the key is made, check mode and eviction, which is the deleting this step does
- [The package store](../../kdos/05-developer/how-kdos-is-built.md#the-package-store): where the store sits in a build
- [Caches and the package store](../01-preparing/build-tree.md#caches-and-the-package-store): the directory on your machine

<!-- book-nav -->
---

*Part XV. The image, chapter 364.* Previous: [363. The binary host](010-binhost.md) · [Contents](../README.md) · Next: [365. The image stage](017-stage.md)
