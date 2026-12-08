# The font cache

This page explains how the image ships a font cache that every program accepts. Read it if text
is slow to appear the first time a program starts, or if the image phase stops in this step.

fontconfig is the library that programs use to find the installed fonts. It keeps a cache for
each font directory: a file that lists the faces in that directory, where a face is one style of
a font, such as regular or bold. A program that uses fontconfig (a client) and finds no valid
cache for a font directory has to scan every face in it before it can draw text.

That scan is what this step saves you from. Without a valid system cache, the first fontconfig
program of every user scans every font on the system. The live medium starts from the same root
at every boot, so there the scan happens at every boot.

`script/phases/70_image/085_fontcache.sh` does two things:

- It writes the system cache over the finished tree into [`/usr/lib/fontconfig/cache`]{.idx},
  the directory the [fontconfig](#port-fontconfig) port is configured with.
- It checks that fontconfig accepts what it wrote.

## Clamping the directory times

Before it writes the cache, the step checks that it can run, sets the time on every font
directory and removes the old cache files.

<!-- kfs:include script/phases/70_image/085_fontcache.sh lines=32-46 pin=17cbe9a4f430 -->

The three checks at the top end differently:

- Without [`fc-cache`]{.idx}, the fontconfig tool that writes cache files, the step says so and
  exits 0. Exit status 0 means success, so the phase carries on.
- A tree with no [`/usr/share/fonts`]{.idx} has had no font installed, and stops the phase.
- An unset `SOURCE_DATE_EPOCH` stops the phase too.

`SOURCE_DATE_EPOCH` is a standard variable that holds one fixed time, in seconds since the start
of 1970. Build tools that honour it record that time, called the epoch on this page, instead of
the real one, so that two builds produce the same files. Every
[chroot](../17-appendices/glossary.md#chroot) [phase](../17-appendices/glossary.md#phase) sets
it.

The `touch` line is there because of how fontconfig decides whether a cache is still good:

- fontconfig judges a cache by the modification time of the directory it describes. That is
  the time the file system records for the last change to the directory.
- Under `SOURCE_DATE_EPOCH`, `fc-cache` records the epoch as each directory's time instead of
  the real one.
- A directory whose real time differs therefore makes its own cache stale. `fc-cache` deletes
  that cache as an invalid file, and a client scans the directory again.

The `touch -h` gives every directory under `/usr/share/fonts` the epoch as its time, so the
recorded and real times agree.

`mksquashfs` is the tool that packs the tree into `system.sfs`, the compressed SquashFS file that
holds the system on the medium. It reads the same variable and clamps every time in `system.sfs`
to the epoch, so the medium keeps the directories at that time.

The old cache files are removed first, so the files counted afterwards are this run's.

## Writing the cache

This part runs `fc-cache` and counts the cache files it wrote.

<!-- kfs:include script/phases/70_image/085_fontcache.sh lines=48-54 pin=80780c33cafc -->

The two options mean:

- `-s` caches the system directories only, never a user's.
- `-f` rescans every directory even when its cache looks valid.

A run that writes no cache file stops the phase.

## Checking it

The step then runs `fc-cache` a second time, to see whether fontconfig accepts the cache it has
written.

<!-- kfs:include script/phases/70_image/085_fontcache.sh lines=59-63 pin=26ab7ca93a96 -->

The second run, `fc-cache -sv`, does what a client does at start. For each directory it does one
of two things:

- It skips the directory and reports the existing cache as valid.
- It writes the cache again (`caching, new cache contents`) and reports the old file as an
  `invalid cache file`.

The second case prints both of those lines. Either one means a client would rescan, and stops
the phase.

The log ends with the number of cache files and faces.

## Why it runs here

The step has a fixed place in the image phase:

- It runs after [040_orphans.sh](040-orphans.md), so the faces of a removed package are not
  cached.
- It runs before [087_gates.sh](087-gates.md), `090_initramfs.sh` and `110_iso.sh`.

## What it leaves

When the step has finished, the image holds:

- The cache files in `/usr/lib/fontconfig/cache`.
- Every directory under `/usr/share/fonts` with the epoch as its time.

You can check the result on a running system. There, `fc-cache -sv` should report every
directory as `skipping, existing cache is valid`.

## See also

- [Databases stamped into the image](../../kdos/05-developer/build-system.md#databases-stamped-into-the-image): where the font cache sits among the three indexes
- [Fonts](../../kdos/02-user-guide/theming.md#fonts): the fonts KDOS ships and how to choose one
- [Reproducible packages](../../kdos/03-architecture/packaging.md#reproducible-packages): what `SOURCE_DATE_EPOCH` is for

<!-- book-nav -->
---

*Part XV. The image, chapter 374.* Previous: [373. The manual index](080-whatis.md) · [Contents](../README.md) · Next: [375. The software catalogue](086-swcatalog.md)
