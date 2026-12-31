# The image

<!-- kfs:phase 70_image -->
<!-- kfs:order 010-binhost 015-pkgstore 017-stage 018-accounts 020-cleanup 030-launchers 040-orphans 045-identity 050-theme 060-udev-hwdb 070-user 080-whatis 085-fontcache 086-swcatalog 087-gates 088-ledger 090-initramfs 091-initramfs-init 100-packs 105-ports 108-etc-pristine 110-iso 112-offline 115-sdk -->

This part follows the last phase of the build, `70_image`. A [phase](../17-appendices/glossary.md#phase)
is one stage of the build, and this one turns the installed tree of packages into the ISO you write
to a USB stick. An ISO is a disc image: a single file that holds the whole contents of a disc.

Read this part when you are building KDOS yourself and want to know what happens between the last
package and `build/iso-build/kdos.iso`. Read it too when an image step has stopped your build.

The phase makes no packages. It starts from the root that the package phases built in `build/fs`,
and does seven things in order:

1. With `KDOS_MAKE_BINHOST=1`, it makes the [binary host]{.idx}, the signed set of prebuilt
   packages that machines can install from. It also trims the package store to its size limit.
2. It trims the stage down to the [base]{.idx term="base image"} the ISO carries, gives every
   account the number every release keeps for it, and removes what only the build needed. The
   stage is an overlay over that root, and its changes land in `build/image-upper`.
3. It writes the launchers, the identity stamp, the theme, the user homes and the indexes that the
   shipped system expects.
4. It checks the result and writes a ledger of what the image spends its bytes on.
5. It builds the initramfs, the optional base pack, the recipe tree, the list of the `/etc` files
   the image ships, and the ISO.
6. With `KDOS_ISO_OFFLINE=1`, it writes the [offline media]{.idx}, the same packages for a machine
   with no network, from the finished ISO and the binhost.
7. With `KDOS_SDK_IMAGE=1`, it writes the [SDK image]{.idx} from `build/fs`. The SDK image is the
   container image the build itself runs in.

Several words in that list have glossary entries: the
[binhost](../17-appendices/glossary.md#binhost), the
[package store](../17-appendices/glossary.md#package-store), the
[base](../17-appendices/glossary.md#base), the [overlay](../../kdos/06-reference/glossary.md#overlay),
the [initramfs](../../kdos/06-reference/glossary.md#initramfs) and the
[pack](../17-appendices/glossary.md#pack).

Each step script has a chapter here, in the order the phase runs them. This page covers what every
step has in common:

- where it runs;
- the environment it gets;
- why the phase keeps no snapshot;
- the order the steps depend on;
- the checks that can stop the phase.

## Where the steps run

This section tells you which directory a step sees as `/`, so that you can find a path from these
pages on your own machine.

`70_image` is a script phase, like [Part III](../03-bootstrap/intro.md): its work is a series of
numbered step scripts. It is also a chroot phase, like every package phase: its commands run in the
[chroot](../17-appendices/glossary.md#chroot), the root being built, entered as `/`. kdosbuild, the
build orchestrator, runs each script in sorted order, in the container, as

```bash
script/chroot/exec.sh bash script/phases/70_image/<step>.sh
```

That command enters the chroot and runs one step script there with `bash`. The step itself
therefore runs in the chroot, as root, in `/kdos` (see
[Where a command runs](../00-front/conventions.md#where-a-command-runs)). Which tree is `/`
depends on the step and on `KDOS_IMAGE`:

| Steps | `KDOS_IMAGE=base`, the default | `KDOS_IMAGE=full` |
|:--|:--|:--|
| `010_binhost.sh`, `015_pkgstore.sh` | `build/fs` | `build/fs` |
| `017_stage.sh` to `115_sdk.sh` | the [image stage]{.idx}, `build/image-root`: an overlay whose lower layer is `build/fs` and whose upper layer, `build/image-upper`, takes every write | `build/fs` |

Under `base`, `017_stage.sh` removes every package outside the base from the stage, and every
later step works on what is left. The ISO then carries the base, and `build/fs` keeps every
package for the next build and the binhost. [The image stage](017-stage.md) describes that step.

A path such as [`/etc/skel`]{.idx} on these pages is therefore the stage's `/etc/skel` under
`base`, and `build/fs/etc/skel` on your machine under `full`. The steps that write outside the
root write under `/kdos/build`, which is `build/` on your machine.

No step of this phase has a mark. A [mark](../03-bootstrap/intro.md#marks-and-kdos_replay) is the
empty file that lets a later run skip a step that has already finished. Without one, each step runs
in full every time the phase runs. `017_stage.sh` also starts the stage from an empty upper layer.
A step that writes a file therefore first removes the copy an earlier run wrote. Each of these is
made from nothing, not updated:

- the stamp in [`/etc/os-release`]{.idx};
- the hardware database;
- the manual index;
- the font cache;
- the software catalogue;
- the staged recipe tree;
- the base pack.

## No snapshot

A [snapshot](../17-appendices/glossary.md#snapshot) is the archive of a finished phase's result,
which a later build can restore and continue from. This phase keeps none, and you need to know
that before you re-run it. Its `phase.env` says so:

<!-- kfs:include script/phases/70_image/phase.env lines=15-23 pin=d9a7e476a26d -->

`KDOS_SNAPSHOT_PATHS` is empty, so kdosbuild archives nothing when this phase ends, and there is
no `70_image` restore point to pick. The phase is re-run on the tree it finds. Two things follow.

The first is about which tree a re-run changes:

- Under `KDOS_IMAGE=base` the steps that change `/` change the stage. The trim and the orphan
  sweep uninstall packages there, and the homes are written there. `build/fs` keeps every package,
  so a later `--continue-from` or a port rebuild carries on from the whole tree. `020_cleanup.sh`
  cleans the stage's copy of the build's caches and `/root`, not `build/fs`'s.
- Under `KDOS_IMAGE=full` every step changes `build/fs` itself, and a later build carries on from
  the swept, cleaned tree.

The second is that running only this phase makes a new image from the tree as it stands. That is
all a change to packaging alone needs. On your machine:

```bash
make build BUILD_ARGS="--phases 70_image"
```

That command runs the build with only the `70_image` phase. After one port's rebuild it is
`--phases <its phase>,70_image --rebuild <port>`, as
[Narrowing a build](../01-preparing/kdosbuild.md#narrowing-a-build) shows.

## The environment

A step is controlled by environment variables, the named values a program is given by whatever
starts it. This section lists the ones the phase sets for itself and the ones you can pass to
`make build`.

The rest of [`phase.env`]{.idx} is short:

<!-- kfs:include script/phases/70_image/phase.env lines=25-38 pin=fbccbb28caec -->

[KDOS_ACCENT]{.idx} names the [accent]{.idx} the medium ships in. An
[accent](../../kdos/06-reference/glossary.md#accent) is one of KDOS's colour palettes, and the
[medium](../../kdos/06-reference/glossary.md#medium) is the USB stick or disc image KDOS boots
from. Two steps use the name: `050_theme.sh` seeds that accent's theme into `/etc/skel`, and
`110_iso.sh` draws the boot menu in it.

The same default is compiled into libkcolor as `KCOL_DEFAULT_ID`. Every program of KDOS's own
falls back to it when no accent is configured. A shell script cannot read a C macro, so the name
is written twice, once here and once in `src/libs/libkcolor/kcolor.h`.
[050_theme.sh](050-theme.md#the-accent-check) stops the build when the two differ. To change the
default accent, change both. The accents are listed in
[Theming](../../kdos/02-user-guide/theming.md#the-eight-accents).

[`chroot.env`]{.idx}, and the `common.env` it sources, supply what every chroot phase has. Two of
those values matter here:

- `SOURCE_DATE_EPOCH`, which `085_fontcache.sh` clamps the font directories to;
- `KPKG_SKIP_INDEX=man`, which is why the manual index is written by `080_whatis.sh` and not by
  each install.

The phase builds no port, so it drops the pkg-config search path and the answered C++ configure
probe that `chroot.env` sets for the package phases.

The chroot is entered with a cleared environment. A `make build` variable therefore reaches a step
only when `script/chroot/exec.sh` names it (see
[env -i means every variable must be named](../../kdos/05-developer/build-system.md#env--i-means-every-variable-must-be-named)).
These are the ones this phase reads:

| Variable | Read by | Effect |
|:--|:--|:--|
| `KDOS_MAKE_BINHOST=1` | `010_binhost.sh`, `087_gates.sh`, `110_iso.sh` | Writes a signed binary host to `build/binhost/`, checks that every package in it records its run-time needs, and lets a sources medium carry it |
| `KDOS_IMAGE` | `script/chroot/exec.sh`, `017_stage.sh`, `087_gates.sh`, `110_iso.sh` | `base`, the default, makes the ISO from the stage trimmed to the base; `full` makes it from `build/fs`, every package, and skips the base checks and the size gate |
| `KDOS_PKG_STORE`, `KDOS_PKG_STORE_MAX` | `015_pkgstore.sh` | Evicts the package store down to the size given |
| `KDOS_GIT_COMMIT`, `KDOS_GIT_DIRTY`, `KDOS_GIT_DATE`, `KDOS_GIT_TIME` | `010_binhost.sh`, `045_identity.sh`, `105_ports.sh`, `115_sdk.sh` | Stamp the commit into the binhost index, `/etc/os-release`, `/ports/TREE`, `/usr/share/kdos/SOURCES` and the SDK image's name and labels |
| `KDOS_GIT_TAG`, `KDOS_GIT_RELEASE` | `010_binhost.sh`, `045_identity.sh`, `105_ports.sh`, `110_iso.sh`, `115_sdk.sh` | Name the release the image is: `KDOS_GIT_RELEASE` is the tag on `HEAD` only when the checkout is clean, and all five read it, `110_iso.sh` to find that release's [slot image](../../kdos/06-reference/glossary.md#slot-image) and record its signed manifest in the root; `105_ports.sh` alone reads `KDOS_GIT_TAG`, the tag whatever the checkout's state, and stops the build when it is not a valid release name |
| `KDOS_PACK_KDOS=1` | `100_packs.sh`, `110_iso.sh` | Packs the root as the base pack `kdos` and puts it on the medium |
| `KDOS_SDK_IMAGE=1` | `115_sdk.sh` | Writes the SDK container image to `build/sdk/` |
| `KDOS_ISO_OFFLINE` | `112_offline.sh` | `1` writes the full offline ISO, `kdos-full.iso`, and the application volumes; `iso` or `volumes` one of them; `0`, the default, neither |
| `KDOS_ISO_SOURCES=1`, `KDOS_ISO_COMP`, `KDOS_ISO_BLOCK` | `110_iso.sh` | Copy the tree onto the medium, written as `kdos-sources.iso`; choose the codec and block size of `system.sfs` |
| `KDOS_ISO_MAX`, `KDOS_ISO_GATE`, `KDOS_ISO_SOURCES_MAX` | `110_iso.sh` | The release size gate: a base ISO larger than `KDOS_ISO_MAX` bytes (2,040 MiB) fails the step unless `KDOS_ISO_GATE=0`; a sources image is held to `KDOS_ISO_SOURCES_MAX` instead, `0` for no limit |

The `Makefile` works out the `KDOS_GIT_*` values from your clone. A build started any other way
has none of them. The steps that read them then leave their stamps out, or write `unrecorded`,
so that no step invents a value.

Every step sources `phase.env` itself, with one exception. `100_packs.sh` sources nothing and runs
with only what `exec.sh` passes; see [The pack store and the base pack](100-packs.md).

## The order of the steps

The steps depend on each other, and this section says how. The step numbers are the only
sequencing, and these orderings matter:

- `010_binhost.sh` and `015_pkgstore.sh` run before `017_stage.sh`. The binhost and the package
  store are therefore made on `build/fs`, from every package. The binhost moves the kept packages
  out of `build/fs`'s cache, which `020_cleanup.sh` then never touches under `KDOS_IMAGE=base`.
- `017_stage.sh` runs before every step that reads or writes the root, so each of them, and the
  ISO, sees only the base.
- `018_accounts.sh` renumbers the accounts before any step reads an owner from `/etc/passwd` or
  copies it: the greeter's home, the user homes and the initramfs all take the numbers the image
  ships ([The account numbers](018-accounts.md)).
- `030_launchers.sh` and `050_theme.sh` write into `/etc/skel`, and run before `070_user.sh`, which
  copies `/etc/skel` into every home. A skel changed after that step reaches no home on this image.
- `040_orphans.sh` runs before the indexes: `060_udev_hwdb.sh`, `080_whatis.sh`,
  `085_fontcache.sh` and `086_swcatalog.sh`. A swept package's rules, manual pages, fonts and
  applications are therefore not indexed.
- `045_identity.sh` runs before `100_packs.sh`, so the base pack carries the stamped
  `/etc/os-release`.
- `087_gates.sh` runs after the trim, the sweep and every index, so it checks the tree the image
  carries, and proves the base closure whole: every package a kept package needs at run time is
  still there. It runs before `090_initramfs.sh` and `110_iso.sh`, so a tree that fails it is never
  written into an image.
- `088_ledger.sh` runs after `087_gates.sh`, so the ledger measures the tree the gates passed. It
  runs before `110_iso.sh`, whose size gate prints it.
- `105_ports.sh` stages the recipe tree that `110_iso.sh` appends as `/ports` to `system.sfs`, the
  SquashFS image of the root that the ISO carries. SquashFS is a compressed, read-only filesystem
  stored in one file.
- `108_etc_pristine.sh` runs after `105_ports.sh`, the last step that writes `/etc`, and before
  `110_iso.sh`, so its list holds the bytes `system.sfs` carries.
- `112_offline.sh` runs after `110_iso.sh`, whose finished ISO it copies, and after
  `010_binhost.sh`, whose packages it adds. It squashes nothing again, so the live ISO and the
  offline one hold the same system.
- `115_sdk.sh` runs last and reads `build/fs`, never the stage. It therefore adds no time before
  the ISO, and its image carries the compilers the trim took off the stage.

## The gates

A gate is a check that stops the build. Come here when the phase has stopped and you want to know
which check did it.

Several steps check their own result and stop the phase when it is wrong. Most of them do so
because the tool they ran would have exited 0 either way, and an exit status of 0 is how a program
reports success. When the phase stops, the step's last lines in the build log name the check that
failed. Most of those lines start `FATAL:` or `ERROR:`.

[087_gates.sh](087-gates.md) is the [image gate]{.idx} over the whole tree. The others are local to
their step:

| Step | Stops the phase when |
|:--|:--|
| `010_binhost.sh` | The flag is on and no package was kept, every kept package is superseded, the index does not verify, or a current package is larger than one release asset |
| `017_stage.sh` | `/` is not the stage's overlay, `imageset.py --check` finds a name in `ports/base`, `ports/buildonly` or `ports/groups` that does not exist, `kpkg remove` fails, or a package to remove is still installed after the removal |
| `018_accounts.sh` | An account of the root is not in `ports/accounts`, a file carries a POSIX ACL, or a file is owned by a number no account names that the table gives to an account |
| `020_cleanup.sh` | A Python module a package owns has no bytecode |
| `030_launchers.sh` | No launcher table was written, or launchers survive a reconcile that found no packs |
| `040_orphans.sh` | No recipe is found under `/ports/core`, or more than half the installed packages would be removed |
| `045_identity.sh` | The build names a release whose version, without its `v`, is not the `VERSION_ID` in `/etc/os-release` |
| `050_theme.sh` | `KDOS_ACCENT` is not libkcolor's default, `/etc/skel` does not name the accent, a new home's global theme is not that accent's, the qt5ct configuration names no KDOS palette, an installed colour scheme fails the contrast floors, the `sddm` account's home is not under `/var/lib` or the accent's greeter set is missing a file, or `glib-compile-schemas` writes no `gschemas.compiled` |
| `060_udev_hwdb.sh` | There is no `*.hwdb` source, or no trie was written |
| `070_user.sh` | A user's home is not one directory under `/home` |
| `080_whatis.sh` | No manual root exists, or no `mandoc.db` was written |
| `085_fontcache.sh` | `/usr/share/fonts` is missing, no cache file was written, or fontconfig rejects it |
| `086_swcatalog.sh` | The catalogue it wrote lists no application |
| `087_gates.sh` | `testing/linkcheck.py`, `testing/entrycheck.py`, `testing/accountcheck.py` or `testing/firmwarecheck.py` reports a finding, `script/lib/imageset.py --verify` finds a kept package's run-time need only a dropped package provides, `testing/unowned.py` finds a file no package owns under `/usr/share/locale`, `man`, `doc` or `info`, or, with `KDOS_MAKE_BINHOST=1`, a binhost package carries no record of its run-time needs (`N:` line) |
| `090_initramfs.sh` | No `readelf` reads a program's libraries; a program the initramfs carries, or a library one of them links, is installed nowhere or missing from the archive; a program that must be util-linux's or GNU's is another userland's; lvm2 is installed without `lvm`, `dmsetup`, `thin_check` or `cache_check`, or its udev rules run them from outside `/usr/sbin`; a udev rule a root needs is left out or runs a program the initramfs lacks; installed microcode left an empty or missing bundle; or `/lib/modules` is empty |
| `100_packs.sh` | With `KDOS_PACK_KDOS=1`: `mkfs.erofs` does not honour the excludes |
| `105_ports.sh` | `ports/shelves`, `sources.idx`, `groups`, `RELEASE`, `buildonly` or `buildheaders`, every recipe under `/ports/core`, or one of the book directories is missing; `ports/RELEASE` is over 16 KiB; the tag on `HEAD` is not a valid release name; a file over 16 MB is in the recipe tree; or no installed package's source is in `sources.idx` |
| `110_iso.sh` | `KDOS_ISO_COMP` names no known codec or `KDOS_ISO_BLOCK` no block size, `KDOS_ISO_MAX`, `KDOS_ISO_SOURCES_MAX` or `KDOS_ISO_GATE` is malformed, the kernel, the initramfs, the staged recipe tree or Limine is missing, on a release build the release's slot image does not verify or names another version or tree, `/ports` is not at its path in `system.sfs` after the append, or the finished image has no EFI partition, no MBR signature or no BIOS boot code, or a base ISO is larger than `KDOS_ISO_MAX` (a sources image than a non-zero `KDOS_ISO_SOURCES_MAX`) with `KDOS_ISO_GATE=1` |
| `112_offline.sh` | With `KDOS_ISO_OFFLINE` other than `0`: there is no live ISO, the binhost's index is unsigned, signed by another key or a published one, a file it names has other bytes, a package the live ISO was installed from is not in it, the two name different releases, or the written ISO would not boot, carries another `system.sfs` or lacks a file of the binhost |
| `115_sdk.sh` | With `KDOS_SDK_IMAGE=1`: the build names no commit, `ports/sdk` names something that is not a port, a package of its closure or a toolchain is not installed in `build/fs`, a path a manifest lists is missing, or `xz` fails |

A step whose tool is not installed at all prints a line saying so and exits 0, so a tree built
without that package still makes an image. The tools are `kdos-appbox`, `udevadm`, `makewhatis`,
`fc-cache` and `kdos-discover-catalog`.

## What the phase leaves

This section lists where the phase's output is.

Most steps change the root they run on. That root is the stage, or `build/fs` under
`KDOS_IMAGE=full`, and `110_iso.sh` squashes it into `system.sfs`. Each chapter says where its
step's output lands. Outside the root, under `build/`:

| Path | Written by |
|:--|:--|
| `build/binhost/`, `build/binhost-key/`, `build/binhost-superseded/` | `010_binhost.sh`, with `KDOS_MAKE_BINHOST=1` |
| `build/image-upper/`, `build/image-work/`, `build/image-root/`, `build/image-stage.ok` | `script/chroot/exec.sh` and `017_stage.sh`, under `KDOS_IMAGE=base` |
| `build/image-ledger` | `088_ledger.sh` |
| `build/initramfs/`, `build/initramfs.cpio.gz`, `build/ucode/`, `build/ucode.cpio` | `090_initramfs.sh` |
| `build/kdos-base/kdos.kpack` | `100_packs.sh`, with `KDOS_PACK_KDOS=1` |
| `build/image-ports/` | `105_ports.sh` |
| `build/sfs-var.pseudo`, `build/iso_root/`, `build/iso-build/kdos.iso` | `110_iso.sh` |
| `build/sdk/kdos-sdk-<tag>.tar.xz` and its `.sha256` | `115_sdk.sh`, with `KDOS_SDK_IMAGE=1` |

## See also

- [Packaging: 70_image](../../kdos/05-developer/how-kdos-is-built.md#packaging-70_image): the phase in the whole journey
- [The packaging steps](../../kdos/05-developer/build-system.md#the-packaging-steps): every step in one table
- [Databases stamped into the image](../../kdos/05-developer/build-system.md#databases-stamped-into-the-image): the three indexes
- [Boot and init](../../kdos/03-architecture/boot-and-init.md): the initramfs and the A/B slots this phase writes
- [Packs and boxes](../../kdos/03-architecture/packs-and-boxes.md): the pack store and the base pack
- [The base image](../../kdos/03-architecture/packaging.md#the-base-image): what the ISO carries and why

<!-- book-nav -->
---

*Part XV. The image.* Previous: [361. Installing the kernel](../14-kernel/installing.md) · [Contents](../README.md) · Next: [364. The binary host](010-binhost.md)
