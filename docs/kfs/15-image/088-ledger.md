# The image ledger

The image ledger is the account the build keeps of what the image spends its bytes on. Read this
page when the ISO is too large, or when you want to know why a particular package is on the medium.

A release ISO is one release asset of at most 2,040 MiB. [110_iso.sh](110-iso.md#the-size-gate)
fails a base image larger than that. A build that stops there has to say what the image spends its
bytes on, and why each of those packages is on it at all.

`script/phases/70_image/088_ledger.sh` writes that account, the [image ledger]{.idx}. It lists:

- every package the finished tree holds;
- the size of each package;
- the dependency path that put the package there. The path starts at a seed, which is a name that
  `ports/base` lists, and follows the chain of packages that each need the next.

This page shows the step, the format of the ledger, and how to ask the same question of one port by
hand.

**Runs in:** the stage, `build/image-root`, under `KDOS_IMAGE=base`; `build/fs` under
`KDOS_IMAGE=full`\
**Reads:** `ports/base`, `ports/buildonly` and the recipes, from `/kdos`; the root's package
database and every file its manifests name\
**Writes:** `build/image-ledger`, outside the root

## The step

The step calls `script/lib/imageset.py` to write the ledger, then prints part of it:

<!-- kfs:include script/phases/70_image/088_ledger.sh lines=31-39 pin=247d758288ea -->

The step runs after [087_gates.sh](087-gates.md). It therefore measures the tree that the trim, the
sweeps, the indexes and the gates left. That is the tree `110_iso.sh` squashes, which means
compresses into the image.

The step writes the whole ledger again on every run. It writes to a temporary file first and then
renames that file over the old ledger. What it prints into the step's log is the ledger's first
twenty rows and its total.

## The ledger

The ledger tells you which packages are the largest and what brought each one in.

[`script/lib/imageset.py`]{.idx} `--ledger` reads every package in the root's database. For each
package it also reads every file that the package's [manifest]{.idx} names; a manifest is the list
of files a package installed. It prints one row per package, largest first. The ledger of a base
image begins and ends like this:

```text
# bytes          MiB  package                         why
   284173981     271.0  firefox-esr                     firefox-esr
   249649753     238.1  llvm                            firefox-esr > llvm
   237850183     226.8  qt6-qtwebengine                 skanpage > qt6-qtwebengine
   207178225     197.6  linux                           linux
   ...
total 4571458713 bytes, 4359.7 MiB, in 906 packages
```

### The size columns

The bytes are the sizes of the package's files, with each inode counted once. An inode is the
filesystem's record of one file's contents, and a hard link is a second name for the same inode.
A file that two packages share by hard link is counted for the first of them in name order. The
total is therefore the bytes of package files the image compresses.

Files that no package owns are not in the ledger. These are the `fs/` tree and the caches the steps
generate. [087_gates.sh](087-gates.md) reports those.

### The why column

The last column is the shortest dependency path from a seed to the package. It follows the same
edges the [image stage](017-stage.md#the-removal) closed over, which means the same links from one
package to the packages it depends on. Those links are each recipe's first `depends =` line. The
path is not followed into a port that `ports/buildonly` lists, unless `ports/base` names that port.

Read the column like this:

- A package that is itself a seed has a path of one name.
- A row whose path is `-` is a package outside the base. Only a `KDOS_IMAGE=full` image carries
  such a package.

The path is a reason, and it may not be the only one. A port that two seeds reach is listed under
the shorter path. To take a port off the medium, every path to it has to go. After an edit, `--why`
shows the next path.

## One port by hand

`--why` answers the question for one port. It needs no package database, so it runs on your
machine. This command asks why `kio-extras` is in the base:

```bash
python3 script/lib/imageset.py --why kio-extras
```

```text
plasma-workspace > kio-extras
```

For a port that no path reaches, it exits 1 and prints `<port>: not in the base`.

`--ledger --root build/fs` prints a ledger of the whole build tree, where every package outside the
base has `-`. `build/fs` belongs to root, so a file whose mode keeps you out is skipped. Run the
command as root for an exact total.

## See also

- [The image stage](017-stage.md): the closure the paths are taken from
- [The ISO](110-iso.md#the-size-gate): the release size gate that prints the ledger
- [The base image](../../kdos/03-architecture/packaging.md#the-base-image): the three files the set is made from
- [The image ledger and the size gate](../../kdos/05-developer/build-system.md#the-image-ledger-and-the-size-gate): the step in the build system

<!-- book-nav -->
---

*Part XV. The image, chapter 377.* Previous: [376. The image gates](087-gates.md) · [Contents](../README.md) · Next: [378. The initramfs](090-initramfs.md)
