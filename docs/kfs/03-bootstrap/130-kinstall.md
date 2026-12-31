# kinstall

kinstall is the KDOS [installer]{.idx}. It is a wizard that runs in a terminal: it partitions a
disk, copies the system onto it and writes the boot loader, the program that starts the system
when the machine is switched on.

Building it is the last [step](../17-appendices/glossary.md#step) of the bootstrap. It is compiled
by hand the same way as [kpkg](120-kpkg.md), so that every tree from this
[phase](../17-appendices/glossary.md#phase) onward, and every image made from one, has an
installer. A tree here is the directory, `build/fs`, in which the new system is being assembled.

The script `130_kinstall.sh` does the work. It builds the program from
`src/system/kdos-installer` and `src/system/kinstall-core` with the cross compiler, a compiler
that runs on one system and produces programs for another: here it produces programs for KDOS (see
[cross toolchain](../17-appendices/glossary.md#cross-toolchain)). It then installs the program as
`/usr/bin/kinstall`.

**Source:** `src/system/kdos-installer`, `src/system/kinstall-core`, `src/system/kdos-appbox/catalogue.c` and `src/libs` in this repository\
**Installs into:** `build/fs/usr/bin`\
**Approximate build time:** 0.2 SBU

The [SBU](../17-appendices/glossary.md#sbu) is this book's unit of build time.

## What it is built from

kinstall links no library at all beyond musl, the C library KDOS is built on. It does not even
link ncurses, the library terminal programs commonly use to draw their screens. Everything else it
needs is compiled into it from source:

- **The terminal wizard.** Every `.c` file in `src/system/kdos-installer`, by glob. A glob is a
  pattern such as `*.c` that the shell expands to every file name that matches it.
- **The installer's core.** Every `.c` file in `src/system/kinstall-core`, by glob: the probe, the
  answers and their check, the reader of a disk's partition table, the install and repair steps, the
  dumps and the event stream. Every front end of
  the installer uses this code.
- **The catalogue reader.** `catalogue.c` from `src/system/kdos-appbox`, the reader for the
  application catalogue. The installer runs before anything it could call exists, so it reads the
  catalogue itself. The file needs nothing from `libkbase` that the installer does not already
  carry. It and its header are reached through links in `src/system/kdos-installer/appbox`, which
  is on the include path, the list of directories the compiler searches for header files.
- **Three of KDOS's libraries, as source.** `libkbase`; `libktui`, the terminal toolkit the wizard
  is drawn with; and `libkcolor`, which holds the palette numbers `libktui`'s theme code includes.

Each of the three keeps [the constraint](../../kdos/05-developer/c-libraries.md#the-constraint) of
linking nothing but the C library. That is what lets the installer be built this early. A library
on the compile line that needed a real `-l`, the compiler option that links an external library,
would move the installer to a package phase, one of the later phases that install packages, and
take it off every tree before that phase.

## Installation of kinstall

The step names its sources and its output:

<!-- kfs:include script/phases/10_bootstrap/130_kinstall.sh lines=36-40 pin=66ec9924c9e9 -->

and compiles everything in one invocation:

<!-- kfs:include script/phases/10_bootstrap/130_kinstall.sh lines=57-66 pin=e591c5659022 -->

The flags are those of [kpkg's compile line](120-kpkg.md#the-compile-line). The binary is every
tree's installer until `41_system` builds the package, so the line carries the tree's hardening
itself. Hardening here means the compiler and linker options that make a program harder to
exploit.

The `-I` options are the include paths. They name:

- the three libraries;
- the installer's own directory;
- its link `kinstall-core`, for `kinstall-core.h`;
- its `appbox` directory, for `catalogue.c`'s header.

The installer's source directory is also a [port](../17-appendices/glossary.md#port), one piece
of software as the tree describes it. `kinstall-core` and `appbox` are links inside the port's
directory, so the port's [recipe hash](../17-appendices/glossary.md#recipe-hash) covers what they
point at. The build uses that hash to tell whether a port has changed.

Every `.c` file in `src/system/kdos-installer` and `src/system/kinstall-core` is compiled by glob,
never by a list of names. The reason is that the installer is built in two places. The port recipe
beside the sources builds the same program from the same two directories, and the two must compile
the same files. A name list in either place would miss the next file added on one side only, and
the two installers would stop being the same program.

`install -Dm755` places the result at `/usr/bin/kinstall`. The command copies the file, creates
any directory missing from the destination path, and sets the mode to 755: the owner may write the
file, and everyone may read and run it.

The step then touches `build/mark/bootstrap/kinstall`, which creates that file. The file is the
step's mark, and the step is skipped while that file exists. Unlike kpkg's, which holds a hash of
kpkg's sources, this mark is empty. A change to the installer therefore reaches this copy only
when a build plan names the step. A build plan is a request to run only part of the build. The
image's copy comes from the package, which `41_system` rebuilds whenever its recipe hash moves. See
[Rebuilding one thing](../../kdos/05-developer/developing.md#rebuilding-one-thing).

## Contents of kinstall

**Installed program:** kinstall

## Built again later

In `41_system`. The copy this step makes serves the trees before that phase; from there on the
installer comes from a package.

`src/system/kdos-installer` has a recipe, the [kdos-installer](#port-kdos-installer) port, the
last name in that phase's `src-system.txt`. Its package adopts the `/usr/bin/kinstall` this step
installed, a file no package owned. The kinstall on the image and on the
[binhost](../17-appendices/glossary.md#binhost) is therefore the package's.

The port builds the program in two parts:

1. It compiles the installer's backend, every `.c` file in `src/system/kinstall-core` with
   `catalogue.c`, into a static archive, a file of compiled code that is linked into a program
   when the program is built. The graphical installer
   [kdos-installer-gui](#port-kdos-installer-gui) shares this backend.
2. It then compiles the terminal front end over that archive.

The port uses native `gcc` and the [chroot](../17-appendices/glossary.md#chroot)'s
[release flags](../../kdos/05-developer/writing-ports.md#the-release-flags) (`$CFLAGS` before its
own options and `$LDFLAGS` after the sources) instead of this step's fixed line. Native means the
compiler inside the system being built, not the cross compiler. The port depends on `sysvinit`.

## See also

- [kpkg](120-kpkg.md), the step before this one, and [what you have](what-you-have.md) when the
  phase ends
- [kinstall](../../kdos/04-programs/kinstall.md): the installer's pages, steps and answer files
- [libktui](../../kdos/05-developer/c-libraries.md#libktui): the toolkit the wizard is drawn with

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 29.* Previous: [28. kpkg](120-kpkg.md) · [Contents](../README.md) · Next: [30. What the bootstrap leaves](what-you-have.md)
