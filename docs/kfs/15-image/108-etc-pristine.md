# The /etc release lists

This step records what every file in `/etc` held when the image was made. An update compares your files
with that [release list]{.idx}: a file that still has the shipped bytes is replaced by the new release's,
and a file you changed is kept.

Files that belong to a package need no list, because the package database has their hashes. The list is
for the others: what `fs/` ships, such as `inittab`, `rcS` and the service scripts, and what the image
build writes, such as the signing keys and the theme files in `/etc/skel`.

**Runs in:** the stage, `build/image-root`, under `KDOS_IMAGE=base`; `build/fs` under
`KDOS_IMAGE=full`\
**Reads:** every regular file under `/etc`\
**Writes:** [`/usr/share/kdos/etc-pristine/`]{.idx}`image`

## The step

<!-- kfs:include script/phases/70_image/108_etc_pristine.sh lines=34-46 pin=32ce05ddf277 -->

Each line is a SHA-256 and a path. The account files and `fstab` are left out, because an update merges
them, and so are `kdos-release`, `mtab`, `ld.so.cache` and `udev/hwdb.bin`, which it never carries.

Nothing may write to `/etc` between this step and the squash in [110_iso.sh](110-iso.md). A file changed
after it is listed with bytes no machine has, and would never take a later release's default.

Two programs read the lists: `kdos image carry`, when an update fills a slot, and
[`kdos-bootctl settle`](091-initramfs-init.md#mounting-and-switching-root), at each boot from a disk.

## The lists of earlier releases

A release whose image carried no list needs one in `fs/usr/share/kdos/etc-pristine/`, named by its tag.
KDOS 0.2 is such a release. Make it in two parts:

```bash
script/etc-pristine.sh --measure v0.2 <root> > script/etc-measured/v0.2
script/etc-pristine.sh v0.2 > fs/usr/share/kdos/etc-pristine/v0.2
```

`<root>` is the published image unpacked: `etc` and `var/lib/kpkg/db` from its `system.sfs`. The first
command records the files that git cannot give, and is run once, when the release is published. The
second writes the list from that and the tag.

`script/etc-pristine.sh --check`, which preflight runs, writes every committed list again and fails on a
difference. `make release-check` fails when an earlier release lacks a list it needs.

## See also

- [What the arm carries into the slot](../../kdos/03-architecture/packaging.md#what-the-arm-carries-into-the-slot): the rules of an update
- [Settling a slot's `/etc`](../../kdos/03-architecture/boot-and-init.md#settling-a-slots-etc): the same at boot
- [A/B slots and rollback](../16-wiki/ab-slots-and-rollback.md#updating-through-the-inactive-slot): updating, step by step

<!-- book-nav -->
---

*Part XV. The image, chapter 386.* Previous: [385. The recipe tree and the source offer](105-ports.md) · [Contents](../README.md) · Next: [387. The ISO](110-iso.md)
