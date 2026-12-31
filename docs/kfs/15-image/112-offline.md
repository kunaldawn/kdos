# The offline media

The live ISO carries the [base](../17-appendices/glossary.md#base), and everything else installs from
the release's packages over a network. The [offline media]{.idx} hold those packages for a machine
that has none. Read this page if you want such a medium made from your own build, or if this step
stopped the build.

The step `script/phases/70_image/112_offline.sh` writes two forms of it:

- the **full offline ISO**, the live ISO with every package on it, for one stick;
- the **application volumes**, the same packages in archives of at most 2,040 MiB, for any stick or
  disk beside the live ISO's, a FAT32 one among them.

It runs only when you ask for it. This command makes both from an image and a
[binhost](../17-appendices/glossary.md#binhost) you have already built:

```bash
make build KDOS_ISO_OFFLINE=1 KDOS_MAKE_BINHOST=1 \
    BUILD_ARGS="--phases 70_image --steps 70_image:112_offline.sh"
```

`KDOS_ISO_OFFLINE=iso` or `KDOS_ISO_OFFLINE=volumes` makes one of them.

**Runs in:** the stage under `KDOS_IMAGE=base`, `build/fs` under `KDOS_IMAGE=full`\
**Reads:** `build/iso-build/kdos.iso`; `build/binhost`; `ports/noncommercial`; the shelves of
`/ports/core`\
**Writes:** `build/iso-build/kdos-full.iso` and `build/iso-build/volumes/`, outside the root

How a machine finds these media and what it checks before it trusts them is in
[The offline media](../../kdos/03-architecture/packaging.md#the-offline-media).

## Before anything is written

The step can run long after the two things it reads were made, so it first proves that they belong
together:

<!-- kfs:include script/phases/70_image/112_offline.sh lines=51-74 pin=f33dbc8ea0ea -->

It stops, with a line starting `FATAL:`, when one of these is not so:

1. The live ISO is there.
2. The binhost's index, `kdos-update.idx`, is a build's own, every file it names has the SHA-256 it
   gives, and no other file but a public key lies beside them.
3. The index is signed with this build's key.
4. Every package the live ISO was installed from is in the index, byte for byte. The ISO's own
   package database keeps the hash of each, and `unsquashfs` reads it out of `system.sfs` where it
   lies.
5. The two name the same release. An image built from an untagged checkout names none. The step says
   so and goes on: a system started from it uses the binhost only when `binhost =` names it.

## The full offline ISO

The ISO is the live one with the packages added, not an image built again. A root squashed twice
would be two different systems under one release name.

<!-- kfs:include script/lib/offline.sh lines=127-146 pin=f5ba113a3e3e -->

`-indev` and `-outdev`
:   Read the live ISO and write a new one. The packages are read where they lie in `build/binhost`,
    so no second copy of them is made.

`-boot_image any …`
:   State the two boot records again, with the values [110_iso.sh](110-iso.md) gives them.
    xorriso can also replay the records of the ISO it reads, but `limine bios-install` has turned
    that ISO's GPT into an MBR, which xorriso reads and cannot write.

`-map`
:   Put the binhost at `/sources/binhost`, and `LICENCES.txt` at the top.

`limine bios-install`
:   Write the BIOS boot code into the first sector, as `110_iso.sh` does for the live ISO.

The finished image then passes the same boot checks as the live one ([The checks](110-iso.md#the-checks)),
and two more. Its `system.sfs` must be the live ISO's byte for byte, and it must hold every file of
the binhost at its size.

## The application volumes

`script/app-volumes.sh` writes `kdos-apps-<version>-01-of-NN.tar` onwards from the binhost. You can
also run it by hand, on any machine with bash, GNU tar and awk:

```bash
script/app-volumes.sh build/binhost ~/volumes
```

Every volume opens with the signed index, the package list, the software catalogue, `LICENCES.txt`
and `kdos-apps.list`, which says which volume holds which file. Whole packages follow, each with its
signature. The largest go first, each into the first volume with room, and the games come last in
volumes of their own.

The archives are plain tar with sorted names, one time and one owner, so the same binhost gives the
same bytes. The output directory must hold no volumes of the same version.

## The licence text

`LICENCES.txt` says that the medium holds no source, where the source of every package is, and what
that means for somebody who passes the medium on. It then names each package of
[`ports/noncommercial`]{.idx}, whose terms forbid selling it, with the reason. `testing/preflight.sh`
fails when that list names a port that does not exist, or one that
[Known gaps](../../kdos/06-reference/known-gaps.md) does not name.

## See also

- [The binhost](010-binhost.md): the packages these media carry
- [The ISO](110-iso.md): the live image the full one is made from
- [Developing](../../kdos/05-developer/developing.md#the-offline-media): publishing them with a release

<!-- book-nav -->
---

*Part XV. The image, chapter 386.* Previous: [385. The ISO](110-iso.md) · [Contents](../README.md) · Next: [387. The SDK image](115-sdk.md)
