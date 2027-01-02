# The offline media

The live ISO carries the [base](../17-appendices/glossary.md#base), and a machine gets everything else
over a network. This step puts all the release's packages on [offline media]{.idx}, for a machine that
has none. It makes two forms:

- the **full offline ISO**, the live ISO with every package on it, for one stick;
- the **application volumes**, the same packages in archives of at most 2,040 MiB, for any second stick
  or disk, FAT32 included.

It runs only when you ask, on an image and a [binhost](../17-appendices/glossary.md#binhost) you have
already built:

```bash
make build KDOS_ISO_OFFLINE=1 KDOS_MAKE_BINHOST=1 \
    BUILD_ARGS="--phases 70_image --steps 70_image:112_offline.sh"
```

`KDOS_ISO_OFFLINE=iso` or `KDOS_ISO_OFFLINE=volumes` makes only one of them.

**Reads:** `build/iso-build/kdos.iso`, `build/binhost`, `ports/noncommercial`\
**Writes:** `build/iso-build/kdos-full.iso` and `build/iso-build/volumes/`

How a machine finds and checks these media is in
[The offline media](../../kdos/03-architecture/packaging.md#the-offline-media).

## Before anything is written

<!-- kfs:include script/phases/70_image/112_offline.sh lines=51-74 pin=f33dbc8ea0ea -->

The step stops with `FATAL:` unless the ISO and the binhost are one build: the index is signed with this
build's key, the files are exactly those it names, it holds every package the ISO was made from, and both
name the same release. An ISO from an untagged checkout names none. The step goes on, but a system started
from it uses the packages only when `binhost =` names them.

## The full offline ISO

<!-- kfs:include script/lib/offline.sh lines=127-146 pin=f5ba113a3e3e -->

xorriso copies the finished live ISO and adds the binhost as `/sources/binhost`. The root is not
compressed again, so both ISOs hold the same system. The result passes
[the live ISO's checks](110-iso.md#the-checks), and its `system.sfs` must equal the live one's.

## The application volumes

You can also make the volumes by hand, on any machine with bash, GNU tar and awk:

```bash
script/app-volumes.sh build/binhost ~/volumes
```

It writes `kdos-apps-<version>-01-of-NN.tar` and so on. The output directory must hold no volumes of that
version; the build step deletes `build/iso-build/volumes/` first. Each volume carries the signed index and
whole packages, so a lost one costs only its own. Games come last, in volumes of their own. `KDOS_VOLUME_MAX` sets another size, in bytes.

## The licence text

`LICENCES.txt` on both forms says where the sources are, and names the packages of
[`ports/noncommercial`]{.idx}, which may not be sold. Read it before you sell or pass on a medium.

## See also

- [The binhost](010-binhost.md): the packages these media carry
- [Developing](../../kdos/05-developer/developing.md#the-offline-media): publishing them with a release

<!-- book-nav -->
---

*Part XV. The image, chapter 388.* Previous: [387. The ISO](110-iso.md) · [Contents](../README.md) · Next: [389. The SDK image](115-sdk.md)
