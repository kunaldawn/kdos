## About

`kdos-packd` is the only program on a KDOS machine that mounts an application [pack]{.idx}: a
signed, read-only [EROFS](../../../docs/kdos/06-reference/glossary.md#erofs) image holding an
application, a runtime it needs, or data. To mount an image is to attach its files to the
machine's directory tree so that programs can read them. The daemon runs in the background as
root and does four jobs:

- It verifies a pack's signature before it mounts it.
- It composes a [box](../../../docs/kdos/06-reference/glossary.md#box)'s root filesystem as an
  [overlay](../../../docs/kdos/06-reference/glossary.md#overlay) of the packs that box is made of.
- It installs and rolls back packs in the store under `/var/lib/kdos/packs`.
- It places data packs where their consumers look.

A client names a pack by an id out of the list the daemon published, never by a path. Mounting as
root is what makes the overlay's
[whiteouts](../../../docs/kdos/06-reference/glossary.md#whiteout) real. A whiteout is the marker
one layer uses to hide a file that a layer below it holds. A box's root is therefore composed
from the packs as they are, with no flattening step. The daemon's clients are
[kdos-appbox](#port-kdos-appbox) and `kdos doctor`. The pack format is in
[Packs and boxes](../../../docs/kdos/03-architecture/packs-and-boxes.md), and the daemon's verbs, paths and
configuration in [kdos-packd](../../../docs/kdos/04-programs/daemons.md#kdos-packd).

The port is KDOS's own C, with no upstream source. `build.sh` compiles the daemon's files with
the sources of `libkbase`, `libksig`, `libkpkg` and `libkpack`, and nothing else, because every
library a root daemon links is code running as root. `libksig` has the Monocypher code inside it,
which is compiled too and is where the recipe's `BSD-2-Clause OR CC0-1.0` licence comes from. See
[How the libraries are built](../../../docs/kdos/05-developer/c-libraries.md#how-the-libraries-are-built).

## Notes

The package installs `/var/lib/kdos/packs/staging` and `/var/lib/kdos/packs/mnt` as ordinary
directories. The staging directory is where an unprivileged client copies a pack before asking
for `install`. The daemon sets that directory to mode 01777 itself when it starts, so until the
daemon has run once, nobody but root can write there.

The recipe depends on [erofs-utils](#port-erofs-utils), but the daemon runs no program of it: it
mounts with the kernel's `erofs` driver. `/etc/init.d/59_packd.sh` skips the daemon at boot when
`erofs` is missing from `/proc/filesystems` after `modprobe erofs`, so a kernel without EROFS
boots with no pack support at all.
