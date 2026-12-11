# The /etc release lists

This page explains how an installed machine tells a file KDOS put in `/etc` from one somebody
changed. Read it if an update left a configuration file of the old release in place, or if you cut
a release.

Most files under `/etc` belong to a package, and the package database records the hash each was
installed with. Two kinds belong to no package. The files KDOS ships from its own `fs/` tree are
one: `os-release`, `inittab`, `rcS` and the service scripts, the polkit rules, SDDM's
configuration. The files the image build writes are the other: the CA bundle `/etc/ssl/cert.pem`,
the signing keys, `kpkg.conf`, the accent and the theme files of `/etc/skel`. For those, a
[release list]{.idx} records the bytes a release shipped. Each list is a
file in [`/usr/share/kdos/etc-pristine/`]{.idx} with one line per file:

```text
bc41313e8dd04400178d4cf6f423881354d23dcccd7e07f3b1addcf08ce91eec  etc/os-release
```

A kept file whose bytes a list gives for its path is a default nobody edited, and an update
replaces it with the newer release's. Two programs read the lists:

- `kdos image carry`, when an update arms a slot, reads the lists of the running root and of the
  slot;
- `kdos-bootctl settle`, which the [initramfs](091-initramfs-init.md#mounting-and-switching-root)
  runs on every boot from a disk, reads the lists of the root it boots, and settles a slot that an
  older client armed without them.

[Boot and init](../../kdos/03-architecture/boot-and-init.md#settling-a-slots-etc) explains why the
second program exists.

**Runs in:** the stage, `build/image-root`, under `KDOS_IMAGE=base`; `build/fs` under
`KDOS_IMAGE=full`\
**Reads:** every regular file under `/etc`\
**Writes:** `/usr/share/kdos/etc-pristine/image`

## The step

`script/phases/70_image/108_etc_pristine.sh` writes the image's own list, `image`:

<!-- kfs:include script/phases/70_image/108_etc_pristine.sh lines=34-46 pin=32ce05ddf277 -->

It hashes every regular file under `/etc` in path order and leaves out two kinds:

- the account files and `fstab`, which an update merges and never replaces;
- `kdos-release`, `mtab`, `ld.so.cache` and `udev/hwdb.bin`, which an update never carries.

The file is written beside its final name and renamed into place, so a step that stops half way
leaves no half list.

## Why it runs here

The list has to hold the bytes the image ships, so it is taken after the last step that writes
`/etc` and before the root is squashed:

- [045_identity.sh](045-identity.md) appends `BUILD_ID` and `KDOS_BUILD_DATE` to `os-release`;
- [050_theme.sh](050-theme.md) seeds `/etc/skel` with `kdos theme` and writes `/etc/kdos/accent`;
- [105_ports.sh](105-ports.md) puts the signing keys in `/etc/kdos/keys`;
- [110_iso.sh](110-iso.md) squashes the root.

A file changed after this step would be listed with bytes no machine holds, and would never take
the next release's default.

## The lists of earlier releases

A release's own `image` list is on the machines it was installed on, and its carry reads it there
when it arms the next release. KDOS 0.2's image has no list and its carry reads none, so the
release after it carries 0.2's list in its own image, for the settle at boot. A list for a release
whose image had none is committed under `fs/usr/share/kdos/etc-pristine/`, named by its tag, and
written in two parts:

```bash
script/etc-pristine.sh --measure v0.2 <root> > script/etc-measured/v0.2
script/etc-pristine.sh v0.2 > fs/usr/share/kdos/etc-pristine/v0.2
```

The first command is run once, when the release is published. `<root>` is its published image
unpacked: the `etc` and `var/lib/kpkg/db` of its `system.sfs`. The second command writes the list
from that and from the tag:

- every regular file under `fs/etc` at the tag, with `os-release` given the `BUILD_ID` and
  `KDOS_BUILD_DATE` that `045_identity.sh` appends, the tag's commit and its date;
- every line of `script/etc-measured/<tag>`: each regular file of the image's `/etc` that the tag's
  `fs/etc` does not give and that no package installed with those bytes. These are the files the
  image build and the packages' install scripts write, and the files of `/etc/skel` that
  `050_theme.sh` rewrites with `kdos theme`, whose names the tag's `theme.c` gives. Git holds no
  source for their bytes, so they are measured;
- no account file, `fstab`, `kdos-release`, `mtab`, `ld.so.cache` or `udev/hwdb.bin`.

Three checks hold the lists to what each release shipped:

- `script/etc-pristine.sh --check`, which preflight runs, writes every committed list again from
  its tag and its measured part and fails on any difference, or on a measured part with no list.
- `testing/updatecompat.sh` compares the `v0.2` list with the `/etc` of the published 0.2 ISO, then
  runs 0.2's carry and the candidate's settle on a copy of the candidate slot's `/etc`. A file of
  0.2's left in place of the candidate's, with the candidate's copy beside it, fails it, so a
  missing line fails it as soon as a release changes that file.
- `make release-check`'s `etc` item fails while an earlier release whose tree has the slot carry
  and whose image writes no list of its own has no list or no measured part.

## What it leaves

`/usr/share/kdos/etc-pristine/image` on the image, beside the committed lists of earlier releases.

## See also

- [What the arm carries into the slot](../../kdos/03-architecture/packaging.md#what-the-arm-carries-into-the-slot): the carry's rules
- [Settling a slot's `/etc`](../../kdos/03-architecture/boot-and-init.md#settling-a-slots-etc): the step at boot
- [A/B slots and rollback](../16-wiki/ab-slots-and-rollback.md#updating-through-the-inactive-slot): what the slot receives

<!-- book-nav -->
---

*Part XV. The image, chapter 382.* Previous: [381. The recipe tree and the source offer](105-ports.md) · [Contents](../README.md) · Next: [383. The ISO](110-iso.md)
