# What the bootstrap leaves

This page takes stock of the tree the bootstrap built, before [Part IV](../04-chroot/intro.md)
enters it. It answers three questions: what is there, what is still missing, and why the first
package phase builds much of it a second time.

When `130_kinstall.sh` finishes, `build/fs` is a small but complete Linux userland, meaning the
programs and libraries that run on top of a kernel. It holds a C library, a shell, the GNU command
line, a native compiler and linker, make, and the package manager. You could `chroot` into it,
which means running a shell that sees `build/fs` as `/` (see
[chroot](../17-appendices/glossary.md#chroot)), and compile a program there.

## What is in the tree

The layout comes first. [`000_file_system.sh`](000-file-system.md) did three things:

- It made the directory skeleton.
- It made the merged-`/usr` links: `/bin`, `/sbin`, `/lib` and `/lib64` point into `/usr`.
- It copied the repository's `fs/` overlay over the skeleton. The overlay carries KDOS's own
  configuration and makes `/usr/lib64` a link to `lib`.

Everything every later step installed went into those directories.

On that layout the steps of this part left the following. A
[step](../17-appendices/glossary.md#step) is one numbered script of the phase, and each name in
the table links to its page.

| Area | Steps | What it gives the tree |
|---|---|---|
| Kernel interface and C library | [Linux headers](010-linux-headers.md), [musl](020-musl-libc.md) | `/usr/include/linux` and the rest of the kernel's user-space headers, musl's `libc.so` and its dynamic loader |
| C++ and terminals | [libstdc++](030-libstdcxx.md), [ncurses](040-ncurses.md) | The C++ standard library and the terminal library readline and bash link |
| Unpacking sources | [xz](050-xz.md), [gzip](060-gzip.md), [tar](061-tar.md) | What a build inside the chroot opens its `.tar.xz` and `.tar.gz` with |
| The command line | [coreutils](062-coreutils.md), [diffutils](063-diffutils.md), [findutils](064-findutils.md), [gawk](065-gawk.md), [grep](066-grep.md), [patch](067-patch.md), [sed](068-sed.md) | The tools every `build.sh` and configure script runs |
| The shell | [readline](070-readline.md), [bash](080-bash.md) | `/usr/bin/bash`, with `/usr/bin/sh` a link to it |
| The toolchain | [binutils](090-binutils.md), [GCC](100-gcc.md), [make](110-make.md) | A native assembler, linker, C and C++ compiler, `cc`, and make |
| KDOS's own | [kpkg](120-kpkg.md), [kinstall](130-kinstall.md) | The package manager under five names with `/etc/kpkg.conf`, and the installer |

Beside `build/fs`, two more directories carry the phase's result:

- `build/cross` still holds the [cross toolchain](../17-appendices/glossary.md#cross-toolchain) of
  [Part II](../02-cross/intro.md). Nothing inside the chroot uses it.
- `build/mark/bootstrap/` holds one mark per step that built a package. A mark is a file named
  after its step, and a later run of `10_bootstrap` skips every step whose mark is present. Two
  steps differ: `000_file_system.sh` writes no mark and runs every time, and `120_kpkg.sh` keeps a
  hash of kpkg's sources and of the step script in its mark, and skips only while that hash still
  matches. See
  [Marks and KDOS_REPLAY](intro.md#marks-and-kdos_replay).

A [snapshot](../17-appendices/glossary.md#snapshot) is an archive of a finished phase's result
that a later build can restore and continue from. When a run writes a snapshot of this phase, it
archives exactly those three paths, `cross`, `fs` and `mark`, as
`script/phases/10_bootstrap/phase.env` declares them. It leaves out `fs/tmp`, `fs/dev`, `fs/proc`,
`fs/sys`, `fs/run` and the two mount points, `fs/kdos` and `fs/ports`. See
[Snapshots](../../kdos/05-developer/build-system.md#snapshots).

## What is not there yet

The tree works, but it is a starting point and not a finished system. Four things are missing.

**No package owns anything.** Every file in the tree was put there by a step script with
`make DESTDIR=$SYSROOT install`, `install` or `cp`. kpkg exists but has installed nothing. So there
is no package database under `/var/lib/kpkg/db`, and no record of which file came from where.

**The toolchain is minimal.** The native GCC compiles C and C++ only. It has none of the
atomic-operations, OpenMP, quad-precision or sanitizer runtimes, the support libraries a compiled
program needs when it uses those features. GCC and binutils also installed copies of themselves
under their target name, `x86_64-kdos-linux-musl`. The compiler that replaces them never uses
those copies.

**The tools carry almost no optional features.** Beyond what earlier steps built, no step found
an optional library to link. The result is:

- coreutils without ACLs (access control lists), extended attributes, libcap, GMP or OpenSSL;
- grep without `-P`, its option for Perl-compatible regular expressions;
- gawk without readline or MPFR;
- patch and sed without ACL or extended-attribute support.

Native-language support, which shows a program's messages in the user's language, is off in every
step that passes `--disable-nls`: libstdc++, xz, tar, coreutils, diffutils, findutils, gawk, grep,
sed, bash, binutils, GCC and make. So no step installs a message catalogue, a file of translated
messages, under `/usr/share/locale`. ncurses, gzip, patch and readline have no native-language
support to switch.

The compiler flags are plain too. The package steps compile with the `-O2 -pipe` of
`script/env/host.env` (C at `-std=gnu99`), not the
[release flags](../../kdos/05-developer/writing-ports.md#the-release-flags). Only kpkg and kinstall
carry hardening flags, which are compiler options that make a program harder to attack, and they
carry them on their own compile lines. Nothing has been compiled against
[`fortify-headers`]{.idx}, the headers that add buffer-size checks to calls into the C library.
readline and bash are built without their upstream patch series.

**Whole parts of a build environment are absent.** There is no zlib, no m4, no Perl, no Python, no
`pkg-config`, no autotools, no CMake or Meson, and no gettext. There is no init system, kernel or
boot loader either, so you can enter the tree as a chroot but you cannot boot it. Every one of
these is a [port](../17-appendices/glossary.md#port) in a later phase.

## Why `20_selfhost` builds it again

The next phase is the first one that runs inside the chroot. Its list rebuilds the toolchain as
packages: `fortify-headers`, `tar`, `musl`, `zlib`, `binutils`, `diffutils`, `m4`, `gawk` and
`gcc`, with the libraries they depend on. The phase has two jobs.

The first is ownership. When kpkg installs a package over a path no package claims, it adopts the
path (see [Who owns a file](../../kdos/03-architecture/packaging.md#who-owns-a-file)). So each of
those ports turns files this part left into files a package records in its manifest, the list of
every path the package owns. Other phases do the same for the rest:

- `30_foundation` adopts the rest of the bootstrap's programs, bash among them.
- `41_system`'s [kdos-installer](#port-kdos-installer) adopts kinstall, its
  [kdos-kpkg](#port-kdos-kpkg) adopts kpkg, and its [kdos-base-files](#port-kdos-base-files) what
  `fs/` put under `/usr`.

The second is [self-hosting]{.idx}, which means the system can build itself. After `20_selfhost`
the C library and the compiler are themselves compiled by a compiler running on KDOS, inside KDOS,
and depend on nothing the container built. That compiler is native to `x86_64-pc-linux-musl`. The
`gcc` package's install hook, a script kpkg runs after it places the package's files, deletes the
`x86_64-kdos-linux-musl` trees the bootstrap left. The mechanism, and the full list of what the
phase installs, are in
[The toolchain rebuilt as packages](../../kdos/05-developer/how-kdos-is-built.md#the-toolchain-rebuilt-as-packages-20_selfhost).

Each step page of this part ends with a "Built again later" section. It says where that step's
package is rebuilt and how the port build differs.

## See also

- [kinstall](130-kinstall.md), the last step of this part
- [Entering the chroot](../04-chroot/entering.md): how the next phase runs inside this tree
- [Part V](../05-selfhost/intro.md): the self-hosting phase
- [A minimal KDOS](../../kdos/05-developer/how-kdos-is-built.md#a-minimal-kdos-10_bootstrap): the
  phase as `docs/kdos` describes it

<!-- book-nav -->
---

*Part III. The bootstrap, chapter 30.* Previous: [29. kinstall](130-kinstall.md) · [Contents](../README.md) · Next: [Part IV. The chroot and kpkg](../04-chroot/intro.md)
