# The application launchers

A boxed application, one that runs in its own [box](../17-appendices/glossary.md#box), comes as a
[pack](../17-appendices/glossary.md#pack). It reaches the desktop through generated files: a
[desktop entry]{.idx}, its [MIME]{.idx term="MIME type"} types, a line in the table of commands, and a
command in `/usr/local/bin`. This step makes those files match the packs the image carries.

The standard medium carries no application pack, so there the step only removes launchers that an
earlier build left.

## The step

<!-- kfs:include script/phases/70_image/030_launchers.sh lines=49-62 pin=6d8af2dadcf1 -->

`kdos-appbox genlaunchers` removes every [launcher]{.idx} it wrote before, and writes the set again from
the packs it finds. `--packs-dir` reads unpacked packs, one in each subdirectory, because no pack can be
mounted in the build chroot. `/` is the root to write into.

The directory is `/var/tmp/kdos-pack-extract`. No step of the phase fills it, so on a standard
build it is empty.

The command also writes one window rule for each box, in `/etc/skel/.config/kwinrulesrc`.
[Launcher generation](../../kdos/04-programs/kdos-appbox.md#launcher-generation) describes all it
writes.

Without the `kdos-appbox` package, the step prints a line and the tree ships the launchers it has.

## The check

<!-- kfs:include script/phases/70_image/030_launchers.sh lines=68-83 pin=b9ba0e6bd5ac -->

`genlaunchers` exits 0 even when it wrote nothing, so the step looks at the files. The table,
[`/usr/share/kdos/alien-apps`]{.idx}, must exist. If it has no row and menu entries of boxed
applications are still there, the phase stops: the menu would offer applications the machine does not
have.

## Why it runs before 070_user.sh

The menu entries go into [`/etc/skel`]{.idx}, and `070_user.sh` copies that into `/home/kdos`. A
launcher removed after that copy would stay in the home.

## What it leaves

| Path | Holds |
|:--|:--|
| `/etc/skel/.local/share/applications/` | A menu entry for each application, and `mimeinfo.cache` |
| `/usr/share/kdos/alien-apps` | The table of commands |
| `/usr/local/bin/` | A command for each application |

On a standard build, the table has only its header and the other two hold no launcher.

## See also

- [Launcher generation](../../kdos/04-programs/kdos-appbox.md#launcher-generation): every form of `genlaunchers`
- [Creating the homes](070-user.md): the step that copies `/etc/skel`

<!-- book-nav -->
---

*Part XV. The image, chapter 371.* Previous: [370. Cleaning up the root](020-cleanup.md) · [Contents](../README.md) · Next: [372. Sweeping orphaned packages](040-orphans.md)
