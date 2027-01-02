# The pack store and the base pack

This step makes the empty [pack]{.idx} store on the image. With `KDOS_PACK_KDOS=1` it also packs the
whole root as one file, the base pack `kdos`, from which a running KDOS can make a clean KDOS
[box](../17-appendices/glossary.md#box) to build and test ports in.

**Runs in:** the [image stage](017-stage.md) under `KDOS_IMAGE=base`; `build/fs` under
`KDOS_IMAGE=full`\
**Writes:** [`/var/lib/kdos/packs/staging`]{.idx} and [`/var/lib/kdos/packs/mnt`]{.idx} in the root; with
the flag, `build/kdos-base/kdos.kpack`

## The store directories

<!-- kfs:include script/phases/70_image/100_packs.sh lines=30-33 pin=a711dc612448 -->

[`kdos-packd`]{.idx}, the root daemon that installs packs, mounts each one under `mnt`, read-only,
`nosuid` and `nodev`. `staging` is where a user puts a pack to import, so it is mode 01777: anybody may
add a file, and only its owner or root may remove it. With a tighter mode, imports on the first boot
would fail until the daemon had started once.

## Making the base pack

```bash
make build KDOS_PACK_KDOS=1 BUILD_ARGS="--phases 70_image"
```

The pack is off by default, because it compresses the whole root a second time. It needs
[`mkfs.erofs`]{.idx}, from [erofs-utils](#port-erofs-utils), and [`kdos-pack`]{.idx}. If either is
missing the step says so, makes no pack, and the build goes on.

`110_iso.sh` copies the pack to `/packs/kdos.kpack` on the medium. On a machine booted from it:

```bash
kdos-box create ports base=pack:kdos
```

<!-- kfs:include script/phases/70_image/100_packs.sh lines=87-87 pin=e38eb30704cb -->

An earlier run's pack is deleted first, flag or no flag, so the medium never carries an old one.

### The metadata

<!-- kfs:include script/phases/70_image/100_packs.sh lines=97-106 pin=791b9692ba67 -->

`make build` does not pass `KDOS_VERSION` into the chroot, so `version` is always the script's own
default.

### Testing the excludes

<!-- kfs:include script/phases/70_image/100_packs.sh lines=112-132 pin=e96fc5daf610 -->

`mkfs.erofs` accepts a path that matches nothing and says nothing. Written as `/kdos`, with its leading
slash, the exclusion would do nothing, and the repository would be packed into the image until the disk
was full. The step therefore packs a small test tree first, and stops when an exclusion did not work.

### Packing the root

<!-- kfs:include script/phases/70_image/100_packs.sh lines=155-163 pin=456e1d17e4bf -->

`-T … --all-time`, `-U`
: One fixed time for every file, and a filesystem UUID made from the pack's id. Without them each build
  of the same tree would give another image.

`--force-uid=1000 --force-gid=1000`
: The process in a box runs as user 1000. With root as the owner it could create nothing, and podman
  would fail at the first file it has to make.

`--exclude-regex=…`
: Leaves out what is inside `proc`, `sys`, `dev`, `tmp`, `run`, `mnt`, `media`, `var/cache` and
  `var/log`, and keeps the directories. A container cannot start without them.

`--exclude-path=…`
: Leaves out the repository's mounts (`kdos`, `ports`), `build`, the pack store and podman's own store.
  Write these with no leading slash.

<!-- kfs:include script/phases/70_image/100_packs.sh lines=173-175 pin=f1550f4c3c9e -->

`kdos-pack assemble` joins the image and the metadata into a `.kpack`. It is written outside the root:
in the pack store it would end up inside `system.sfs`, and the medium would carry the root twice.

## See also

- [Where a pack comes from](../../kdos/03-architecture/packs-and-boxes.md#where-a-pack-comes-from): the other ways a pack reaches a machine
- [Building the root-filesystem pack](../../kdos/03-architecture/packs-and-boxes.md#building-the-root-filesystem-pack): the rules to keep when you change this step
- [Create with a box base](../../kdos/04-programs/kdos-appbox.md#create-with-a-box-base): `kdos-box create` and `base=`

<!-- book-nav -->
---

*Part XV. The image, chapter 384.* Previous: [383. The initramfs init](091-initramfs-init.md) · [Contents](../README.md) · Next: [385. The recipe tree and the source offer](105-ports.md)
