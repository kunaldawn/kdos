# The font cache

A program that finds no valid font cache scans every font before it draws text. This step writes the
cache for the whole system into [`/usr/lib/fontconfig/cache`]{.idx}, where the
[fontconfig](#port-fontconfig) port looks. Without it, the scan would happen for every user, and on the
live medium at every boot.

## Clamping the directory times

<!-- kfs:include script/phases/70_image/085_fontcache.sh lines=39-46 pin=f1bd0b00f773 -->

A cache counts as valid only when it holds its font directory's own time. During the build, `fc-cache`
records `SOURCE_DATE_EPOCH` instead. So the step gives every directory under [`/usr/share/fonts`]{.idx}
that time first. `mksquashfs` uses the same time, so the two still agree on the medium.

The phase stops when there are no fonts or `SOURCE_DATE_EPOCH` is not set. Without [`fc-cache`]{.idx},
the step prints a line and the build goes on.

## Writing the cache

<!-- kfs:include script/phases/70_image/085_fontcache.sh lines=48-54 pin=80780c33cafc -->

`-s` covers the system's fonts only, and `-f` scans them even when a cache looks valid.

## Checking it

<!-- kfs:include script/phases/70_image/085_fontcache.sh lines=59-63 pin=26ab7ca93a96 -->

The second run tests each directory as a program does. If it rejects or rewrites a cache, every program
would scan the fonts again, and the phase stops.

## Why it runs here

It runs after [040_orphans.sh](040-orphans.md), so a removed package's fonts are not cached, and before
the ISO is made.

## What it leaves

The cache, and the font directories with their new time. On a running system, this should report each
directory as `skipping, existing cache is valid`:

```bash
fc-cache -sv
```

## See also

- [Databases stamped into the image](../../kdos/05-developer/build-system.md#databases-stamped-into-the-image): the three indexes of this phase
- [Fonts](../../kdos/02-user-guide/theming.md#fonts): the fonts KDOS ships

<!-- book-nav -->
---

*Part XV. The image, chapter 378.* Previous: [377. The manual index](080-whatis.md) · [Contents](../README.md) · Next: [379. The software catalogue](086-swcatalog.md)
