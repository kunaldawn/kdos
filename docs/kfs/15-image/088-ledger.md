# The image ledger

This step writes the [image ledger]{.idx}: every package on the image, largest first, with the reason
it is there. Read it when the ISO is over the [size gate](110-iso.md#the-size-gate), or when you want
to know what brought a package onto the medium.

**Runs in:** the stage, `build/image-root`, under `KDOS_IMAGE=base`; `build/fs` under
`KDOS_IMAGE=full`\
**Reads:** `ports/base`, `ports/buildonly` and the recipes; the tree's package database and the files
it names\
**Writes:** `build/image-ledger`, outside the root

## The step

<!-- kfs:include script/phases/70_image/088_ledger.sh lines=31-39 pin=247d758288ea -->

It measures the tree the [gates](087-gates.md) passed, which is the tree `110_iso.sh` compresses. The
ledger is written again on every run, and the log gets its first twenty rows and the total.

## The ledger

[`script/lib/imageset.py`]{.idx} `--ledger` prints one row per package:

```text
# bytes          MiB  package                         why
   284173981     271.0  firefox-esr                     firefox-esr
   249649753     238.1  llvm                            firefox-esr > llvm
   237850183     226.8  qt6-qtwebengine                 skanpage > qt6-qtwebengine
   207178225     197.6  linux                           linux
   ...
total 4571458713 bytes, 4359.7 MiB, in 906 packages
```

The bytes are the package's files before compression. A file with several hard links is counted once.
Files no package owns are not listed.

The last column is the shortest chain of `depends` from a name in `ports/base` to the package. It does
not pass through a port `ports/buildonly` lists, unless `ports/base` names that port. A package that
`ports/base` names shows only itself. `-` is a package outside the base, which only a
`KDOS_IMAGE=full` image carries.

The chain shown may not be the only one. To take a port off the medium, every chain to it has to go:
edit, then ask again.

## One port by hand

This needs no build and no package database:

```bash
python3 script/lib/imageset.py --why kio-extras
```

```text
plasma-workspace > kio-extras
```

For a port outside the base it prints `<port>: not in the base` and exits 1.

`--ledger --root build/fs` prints a ledger of the whole build tree. Run it as root, or the files you
may not read are left out of the total.

## See also

- [The image stage](017-stage.md): how the base is worked out
- [The base image](../../kdos/03-architecture/packaging.md#the-base-image): the files that define it
- [The image ledger and the size gate](../../kdos/05-developer/build-system.md#the-image-ledger-and-the-size-gate): what to do when the image is too large

<!-- book-nav -->
---

*Part XV. The image, chapter 381.* Previous: [380. The image gates](087-gates.md) · [Contents](../README.md) · Next: [382. The initramfs](090-initramfs.md)
