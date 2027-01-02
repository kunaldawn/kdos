# The udev hardware database

This step compiles the [hardware database]{.idx} that [udev]{.idx} reads. The database holds what a
device cannot say itself: a laptop's special keys, a touchpad's real size, a vendor's name. Packages
install it as text, and udev reads only the compiled file, `hwdb.bin`.

## Why the trie matters

Without `hwdb.bin` nothing fails and nothing is logged. The brightness, Wi-Fi and volume keys of some
laptops do nothing, some touchpads have the wrong size, and PCI and USB devices have no names.

`kpkg` also keeps the file current as packages come and go. The step makes it again from nothing, so
that the image never ships one that an interrupted build left half-written.

## The step

<!-- kfs:include script/phases/70_image/060_udev_hwdb.sh lines=57-62 pin=a9bbfb8999ee -->

`udevadm` exits 0 and writes an empty database when it finds no text file. So the step counts the files
itself and stops when there are none.

<!-- kfs:include script/phases/70_image/060_udev_hwdb.sh lines=64-76 pin=1723716fd49d -->

It also stops when no database was written. Without `udevadm`, it prints a line and the build goes on.

## Why /etc/udev and not /usr/lib/udev

`udevadm hwdb --update` writes [`/etc/udev/hwdb.bin`]{.idx}, which is read first. Do not add `--usr`. The
initramfs takes all of `/usr/lib/udev`, and a database there, about 10 MB, would be loaded into memory
at every boot for no use.

## Why it runs here

It runs after [040_orphans.sh](040-orphans.md), so a removed package leaves nothing in the database, and
before the initramfs and the ISO are made.

## What it leaves

`/etc/udev/hwdb.bin` on the image. To make it again on a running system, as root:

```bash
udevadm hwdb --update
```

## See also

- [Databases stamped into the image](../../kdos/05-developer/build-system.md#databases-stamped-into-the-image): the three indexes this phase writes
- [Shared indexes](../../kdos/05-developer/writing-ports.md#shared-indexes): what `kpkg` rebuilds
- [The device groups and the udev rules](../../kdos/02-user-guide/administration.md#the-device-groups-and-the-udev-rules): udev on the running system

<!-- book-nav -->
---

*Part XV. The image, chapter 375.* Previous: [374. Seeding the theme](050-theme.md) · [Contents](../README.md) · Next: [376. Creating the homes](070-user.md)
