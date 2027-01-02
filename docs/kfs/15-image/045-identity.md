# Stamping the build identity

This step records which commit the image was built from, in two files: [`/etc/os-release`]{.idx}, which
System Settings → **About this System** shows, and [`/etc/kdos-release`]{.idx}, which the update tools
read.

## Where the values come from

The `Makefile` reads them from your clone when it starts the build:

<!-- kfs:include Makefile lines=321-324 pin=8fb27fb790d2 -->

They are the short commit, whether the tree had changes, and the commit's date and time. They are not
the clock's, so two builds of one commit write the same files.

## The step

<!-- kfs:include script/phases/70_image/045_identity.sh lines=53-77 pin=ae19db69132a -->

### Removing an earlier stamp

The first lines remove the stamp of an earlier run and keep the file's mode and owner.

### The release check

A build of a clean checkout with a release tag on `HEAD` is a release build. It stops when the tag and
`VERSION_ID` in `/etc/os-release` differ:

```text
FATAL: release v0.5.1 but /etc/os-release says VERSION_ID=0.5 — bump fs/etc/os-release, or run 10_bootstrap:000_file_system.sh again if it is bumped
```

Otherwise the new release would call itself by the old name in the boot menu, in `kdos version` and
in System Settings. If you have already changed `fs/etc/os-release`, the root still has the old
copy. Copy it again, and make the image:

```bash
make build KDOS_MAKE_BINHOST=1 BUILD_ARGS="--phases 10_bootstrap,41_system,70_image --steps 10_bootstrap:000_file_system.sh"
```

### Writing the stamp

The end of the file then reads, with `-dirty` after the commit when the tree had changes:

```text
BUILD_ID="<short commit>"
KDOS_BUILD_DATE="<YYYY-MM-DD>"
```

A build that `make build` did not start has no commit. It writes no stamp, and removes
`/etc/kdos-release`.

### The release record

<!-- kfs:include script/phases/70_image/045_identity.sh lines=79-94 pin=d4677780c904 -->

| Field | Value |
|---|---|
| `VERSION` | The release without its `v`, such as `0.5`. On any other build, `VERSION_ID`, a `+` and the build id |
| `BUILD_ID`, `BUILD_DATE` | As in `/etc/os-release` |
| `TREE`, `TREE_TIME` | The commit and its time |
| `INSTALLED_BY` | `medium` |

`kdos update` offers a slot image only when it is newer than `TREE_TIME`, and a system without this
file is never offered one. `kdos-bootctl` copies the file to the
[ESP](../../kdos/06-reference/glossary.md#esp) for the boot menu. `kdos update` writes it again in each
[slot](../17-appendices/glossary.md#slot) it fills.

## Why it runs here

The stamp has to be in the root before [100_packs.sh](100-packs.md) makes the base pack from it and
`110_iso.sh` makes `system.sfs`.

## What it leaves

`/etc/os-release` with two more lines, and `/etc/kdos-release`. The installer copies the root, so an
installed system carries the stamp of its medium.

## See also

- [Files used as an interface](../../kdos/06-reference/filesystem-and-ipc.md#files-used-as-an-interface): who reads `/etc/os-release`
- [Build](../../kdos/06-reference/filesystem-and-ipc.md#build): the `KDOS_GIT_*` variables
- [Reproducible packages](../../kdos/03-architecture/packaging.md#reproducible-packages): what the same tree gives again

<!-- book-nav -->
---

*Part XV. The image, chapter 373.* Previous: [372. Sweeping orphaned packages](040-orphans.md) · [Contents](../README.md) · Next: [374. Seeding the theme](050-theme.md)
