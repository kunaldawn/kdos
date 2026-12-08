# The udev hardware database

This page explains how the image gets the hardware database that makes laptop keys, touchpads and
device names work. Read it if a machine's special keys do nothing or its devices show no vendor
names.

[udev]{.idx} is the device manager: the program that notices each piece of hardware and sets it up.
It names devices and applies per-model quirks, and it takes both from the
[hardware database]{.idx} (hwdb). The database is a set of text files under `hwdb.d`. Each entry
matches a device by its identifiers and gives it properties, such as:

- a laptop's key mapping;
- a touchpad's real axis ranges;
- a vendor and model name.

udev does not read the text files at run time. It reads `hwdb.bin`, a single binary file that holds
the same entries compiled into a trie, which is a tree that stores strings by their shared prefixes
so that a lookup is fast. eudev, the udev that KDOS uses, ships the text files and no trie.
`script/phases/70_image/060_udev_hwdb.sh` is the build step that compiles the trie over the
finished tree and checks the result.

## Why the trie matters

Many of eudev's rules begin with `IMPORT{builtin}="hwdb ..."`, which asks the database for a
device's properties. With no `hwdb.bin` that import returns nothing and logs nothing above debug
level. Nothing fails, so no error points at the missing file. The machine behaves as hardware with
no quirks and no names:

- `60-keyboard.hwdb`'s laptop key mappings for brightness, wifi and volume never apply;
- `60-evdev.hwdb`'s `EVDEV_ABS_*` values never reach libinput, the library that reads input
  devices, which then sizes those touchpads from the wrong ranges;
- `ID_VENDOR_FROM_DATABASE` and `ID_MODEL_FROM_DATABASE` are missing from every PCI and USB device.

kpkg, the KDOS package manager, has an hwdb trigger: it recompiles the trie whenever a package it
installs or removes touches an `hwdb.d` directory. During the build, kpkg's hwdb trigger keeps the
trie current as packages are installed and removed. This step does not rely on that copy. It
rebuilds the trie from nothing over the finished tree, so the image never carries a trie that an
interrupted build left half-written.

## The step

The step has three parts: it looks for `udevadm`, counts the source files, then compiles the trie
and measures it.

<!-- kfs:include script/phases/70_image/060_udev_hwdb.sh lines=42-50 pin=2cbbfe4f507b -->

`DIRS` names the two directories udevadm reads source files from, in its own order. The step does
not pass the list to udevadm; it uses the list only to count and report what is there. Without
eudev's `udevadm`, the step says so and exits 0, the status that means success, so the build carries
on.

<!-- kfs:include script/phases/70_image/060_udev_hwdb.sh lines=52-62 pin=ee0c49f10be2 -->

The source count is the check. Given no `*.hwdb` file at all, `udevadm hwdb --update` still writes
an 80-byte header for an empty trie and exits 0. Neither its status nor the file's existence would
show that nothing was compiled, so the step counts the source files itself and stops when there are
none.

<!-- kfs:include script/phases/70_image/060_udev_hwdb.sh lines=64-76 pin=1723716fd49d -->

The old trie is removed first, so the file measured afterwards is the one this run wrote. A trie
that was not written stops the phase. The log ends with its size.

## Why /etc/udev and not /usr/lib/udev

The trie can live in one of two places, and the choice decides whether it is loaded into memory at
every boot.

`udevadm hwdb --update` without `--usr` writes [`/etc/udev/hwdb.bin`]{.idx}. libudev, the library
that programs use to read udev's data, reads that path first and its library directory's `hwdb.bin`
second. The [eudev](#port-eudev) port's `--with-rootlibdir=/lib` makes that second path
`/lib/udev/hwdb.bin`. That is `/usr/lib/udev/hwdb.bin` through the merged-`/usr` link: `/lib` is a
symbolic link to `usr/lib`.

The [initramfs](../../kdos/06-reference/glossary.md#initramfs) is the small archive the kernel
unpacks into memory and runs first. The initramfs build copies `/usr/lib/udev` whole. A trie
there, about 10 MB, would be loaded into memory at every boot for an early stage that uses no hwdb
property. In [`/etc/udev`]{.idx} it stays in the root filesystem.

## Why it runs here

The steps of a phase run in the order of their numbers, and this one sits between two limits:

- It runs after [040_orphans.sh](040-orphans.md), so a removed package's `hwdb.d` files are not
  compiled in.
- It runs before `090_initramfs.sh` and `110_iso.sh`, which carry the tree into the image.

## What it leaves

`/etc/udev/hwdb.bin` on the image.

## See also

- [Databases stamped into the image](../../kdos/05-developer/build-system.md#databases-stamped-into-the-image): the three indexes this phase writes
- [The device groups and the udev rules](../../kdos/02-user-guide/administration.md#the-device-groups-and-the-udev-rules): udev on the running system
- [Shared indexes](../../kdos/05-developer/writing-ports.md#shared-indexes): kpkg's triggers

<!-- book-nav -->
---

*Part XV. The image, chapter 371.* Previous: [370. Seeding the theme](050-theme.md) · [Contents](../README.md) · Next: [372. Creating the homes](070-user.md)
