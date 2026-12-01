# kinstall

kinstall is the KDOS [installer]{.idx}: the terminal wizard that partitions a disk, copies the system onto
it and writes the boot loader. It is the last step of the bootstrap, compiled by hand the same way
as [kpkg](120-kpkg.md), so that every tree from this phase onward, and every image made from one,
has an installer. `130_kinstall.sh` builds it from `src/system/kdos-installer` and
`src/system/kinstall-core` with the cross compiler and installs it as `/usr/bin/kinstall`.

**Source:** `src/system/kdos-installer`, `src/system/kinstall-core`, `src/system/kdos-appbox/catalogue.c` and `src/libs` in this repository\
**Installs into:** `build/fs/usr/bin`\
**Approximate build time:** 0.2 SBU

## What it is built from

kinstall links no library at all beyond musl, not even ncurses. Its sources are:

- every `.c` file in `src/system/kdos-installer`, the terminal wizard, by glob;
- every `.c` file in `src/system/kinstall-core`, by glob: the probe, the answers and their check,
  the install steps, the dumps and the event stream, which every front end of the installer uses;
- `catalogue.c` from `src/system/kdos-appbox`, the reader for the application catalogue. The
  installer runs before anything it could call exists, so it reads the catalogue itself, and the
  file needs nothing from `libkbase` the installer does not already carry. It and its header are
  reached through links in `src/system/kdos-installer/appbox`, which is on the include path;
- three of KDOS's libraries, as source: `libkbase`, `libktui`, the terminal toolkit the wizard is
  drawn with, and `libkcolor`, which holds the palette numbers `libktui`'s theme code includes.

Each of the three keeps [the constraint](../../kdos/05-developer/c-libraries.md#the-constraint) of
linking nothing but the C library. A library on this line that needed a real `-l` would move the
installer to a package phase and take it off every tree before that phase.

## Installation of kinstall

The step names its sources and its output:

<!-- kfs:include script/phases/10_bootstrap/130_kinstall.sh lines=36-40 pin=66ec9924c9e9 -->

and compiles everything in one invocation:

<!-- kfs:include script/phases/10_bootstrap/130_kinstall.sh lines=57-66 pin=e591c5659022 -->

The flags are those of [kpkg's compile line](120-kpkg.md#the-compile-line): the binary is every
tree's installer until `41_system` builds the package, so the line carries the tree's hardening
itself. The include paths are
the three libraries, the installer's own directory, its link `kinstall-core` for
`kinstall-core.h`, and its `appbox` directory for `catalogue.c`'s header. `kinstall-core` and
`appbox` are links inside the port's directory, so the port's recipe hash covers what they point
at.

Every `.c` file in `src/system/kdos-installer` and `src/system/kinstall-core` is compiled by glob,
never by a list of names. The port recipe beside the sources builds the same program from the same
two directories, and the two must compile the same files; a name list in either place would miss the next file added on one side
only, and the two installers would stop being the same program.

`install -Dm755` places the result at `/usr/bin/kinstall`. The step touches
`build/mark/bootstrap/kinstall` and is skipped while that file exists. Unlike kpkg's, this mark
is empty, so a change to the installer reaches this copy only when a build plan names the step;
the image's copy comes from the package, which `41_system` rebuilds whenever its recipe hash
moves. See
[Rebuilding one thing](../../kdos/05-developer/developing.md#rebuilding-one-thing).

## Contents of kinstall

**Installed program:** kinstall

## Built again later

In `41_system`. `src/system/kdos-installer` has a recipe, the
[kdos-installer](#port-kdos-installer) port, the last name in that phase's `src-system.txt`. Its
package adopts the `/usr/bin/kinstall` this step installed, a file no package owned, so the
kinstall on the image and on the binhost is the package's. The port
compiles the installer's backend, every `.c` file in `src/system/kinstall-core` with `catalogue.c`,
into a static archive first, the backend the graphical installer
[kdos-installer-gui](#port-kdos-installer-gui) shares, and then the terminal front end over it,
with native `gcc` and the chroot's
[release flags](../../kdos/05-developer/writing-ports.md#the-release-flags) (`$CFLAGS` before its
own options and `$LDFLAGS` after the sources) instead of this step's fixed line. It depends on
`sysvinit`.

## See also

- [kpkg](120-kpkg.md), the step before this one, and [what you have](what-you-have.md) when the
  phase ends
- [kinstall](../../kdos/04-programs/kinstall.md): the installer's pages, steps and answer files
- [libktui](../../kdos/05-developer/c-libraries.md#libktui): the toolkit the wizard is drawn with

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 29.* Previous: [28. kpkg](120-kpkg.md) · [Contents](../README.md) · Next: [30. What the bootstrap leaves](what-you-have.md)
