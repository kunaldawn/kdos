# The image

<!-- kfs:phase 70_image -->
<!-- kfs:order 010-binhost 015-pkgstore 017-stage 018-accounts 020-cleanup 030-launchers 040-orphans 045-identity 050-theme 060-udev-hwdb 070-user 080-whatis 085-fontcache 086-swcatalog 087-gates 088-ledger 090-initramfs 091-initramfs-init 100-packs 105-ports 108-etc-pristine 110-iso 112-offline 115-sdk -->

The last [phase](../17-appendices/glossary.md#phase), `70_image`, builds no package. It turns the tree
of installed packages, `build/fs`, into `build/iso-build/kdos.iso`:

1. It saves the packages as a signed [binary host]{.idx}, when asked, and trims the package store.
2. It cuts a working copy of the tree down to the [base]{.idx term="base image"}, fixes the account
   numbers and removes what only the build needed.
3. It writes the launchers, the release stamp, the theme, the home directories and the indexes.
4. It checks the result and lists what the image spends its bytes on.
5. It builds the initramfs, the recipe tree and the ISO.
6. When asked, it writes the [offline media]{.idx} and the [SDK image]{.idx}.

Each step is one script, with a chapter here.

## Where the steps run

To run the phase again on the tree as it stands, which is all that a change to packaging needs:

```bash
make build BUILD_ARGS="--phases 70_image"
```

After rebuilding one port, use `--phases <its phase>,70_image --rebuild <port>`
([Narrowing a build](../01-preparing/kdosbuild.md#narrowing-a-build)).

The build runs the scripts in the order of their numbers, each in the
[chroot](../17-appendices/glossary.md#chroot):

```bash
script/chroot/exec.sh bash script/phases/70_image/<step>.sh
```

Which tree is `/` depends on the step and on `KDOS_IMAGE`:

| Steps | `KDOS_IMAGE=base`, the default | `KDOS_IMAGE=full` |
|:--|:--|:--|
| `010_binhost.sh`, `015_pkgstore.sh` | `build/fs` | `build/fs` |
| `017_stage.sh` to `115_sdk.sh` | the [image stage]{.idx}, `build/image-root` | `build/fs` |

The stage is an [overlay](../../kdos/06-reference/glossary.md#overlay) over `build/fs`. Its changes
go to `build/image-upper`, so `build/fs` stays whole for the next build. A path in these chapters,
such as [`/etc/skel`]{.idx}, is the stage's. With `full`, every step changes `build/fs` itself, and
the next build goes on from the cleaned and swept tree. `/kdos/build` is `build/` on your machine.

Every step runs in full each time, and replaces what an earlier run wrote.

## No snapshot

The phase keeps no [snapshot](../17-appendices/glossary.md#snapshot), because it can always run again
on the tree it finds:

<!-- kfs:include script/phases/70_image/phase.env lines=15-23 pin=d9a7e476a26d -->

## The environment

<!-- kfs:include script/phases/70_image/phase.env lines=25-38 pin=fbccbb28caec -->

[KDOS_ACCENT]{.idx} is the [accent](../../kdos/06-reference/glossary.md#accent) of the medium.
`050_theme.sh` seeds it into new homes, and `110_iso.sh` draws the boot menu in it. The same default
is compiled into KDOS's programs as `KCOL_DEFAULT_ID`, in `src/libs/libkcolor/kcolor.h`. Change both
together: [050_theme.sh](050-theme.md#the-accent-check) stops the build when they differ.

These variables of `make build` change what the phase does.
[Build](../../kdos/06-reference/filesystem-and-ipc.md#build) lists their values and defaults:

| Variable | Effect |
|:--|:--|
| `KDOS_MAKE_BINHOST=1` | Writes the signed binary host |
| `KDOS_IMAGE=full` | Puts every package on the ISO |
| `KDOS_PKG_STORE`, `KDOS_PKG_STORE_MAX` | Turn the package store on, and limit its size |
| `KDOS_ISO_COMP`, `KDOS_ISO_BLOCK` | Choose how `system.sfs` is compressed |
| `KDOS_ISO_MAX`, `KDOS_ISO_GATE` | Set the largest ISO allowed, or turn the limit off |
| `KDOS_ISO_SOURCES=1`, `KDOS_ISO_SOURCES_MAX` | Put the source tree on the medium, and limit that image |
| `KDOS_ISO_OFFLINE` | Writes the offline media |
| `KDOS_PACK_KDOS=1` | Packs the root as a base pack |
| `KDOS_SDK_IMAGE=1` | Writes the SDK container image |
| `KDOS_GIT_TAG` | Names the release, when `HEAD` has several release tags |

The `Makefile` also passes the commit, in the `KDOS_GIT_*` variables. A build started any other way has
none, and the steps then leave their stamps out. A variable reaches a step only if
`script/chroot/exec.sh` [names it](../../kdos/05-developer/build-system.md#env--i-means-every-variable-must-be-named).

## The order of the steps

If you add a step, its number decides what it sees:

- The binhost and the package store come before `017_stage.sh`, so they hold every package.
- `018_accounts.sh` comes before every step that reads an owner from `/etc/passwd`.
- What writes `/etc/skel` comes before `070_user.sh`, which copies it into the home.
- `040_orphans.sh` comes before the indexes, so they name no removed package.
- `087_gates.sh` comes after everything that removes or indexes files, and before the initramfs and the
  ISO, so a tree that fails it never becomes an image.
- `105_ports.sh` is the last step that writes `/etc`. `108_etc_pristine.sh` records it.
- `112_offline.sh` copies the finished ISO, and `115_sdk.sh` reads `build/fs`, never the stage.

## The gates

A gate is a check that stops the build. When the phase stops, the last lines of the step's log name
the check, most often after `FATAL:` or `ERROR:`, and the step's chapter explains it.
[087_gates.sh](087-gates.md) is the [image gate]{.idx} over the whole tree.

Some steps use a tool that a smaller tree may not have: `kdos-appbox`, `udevadm`, `makewhatis`,
`fc-cache` or `kdos-discover-catalog`. Without it, the step prints a line and the build goes on.

## What the phase leaves

Besides the ISO, in `build/`:

| Path | Written by |
|:--|:--|
| `binhost/`, `binhost-key/`, `binhost-superseded/` | `010_binhost.sh` |
| `image-upper/`, `image-work/`, `image-root/`, `image-stage.ok` | `exec.sh` and `017_stage.sh` |
| `image-ledger` | `088_ledger.sh` |
| `initramfs/`, `initramfs.cpio.gz`, `ucode/`, `ucode.cpio` | `090_initramfs.sh` |
| `kdos-base/kdos.kpack` | `100_packs.sh` |
| `image-ports/` | `105_ports.sh` |
| `sfs-var.pseudo`, `iso_root/` | `110_iso.sh` |
| `sdk/kdos-sdk-<tag>.tar.xz` and its `.sha256` | `115_sdk.sh` |

## See also

- [The packaging steps](../../kdos/05-developer/build-system.md#the-packaging-steps): every step in one table
- [The base image](../../kdos/03-architecture/packaging.md#the-base-image): what the ISO carries and why

<!-- book-nav -->
---

*Part XV. The image.* Previous: [363. Installing the kernel](../14-kernel/installing.md) · [Contents](../README.md) · Next: [366. The binary host](010-binhost.md)
