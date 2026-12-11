# Glossary

This glossary explains the KDOS terms you meet in this book. Look a word up here when a chapter
uses it without explaining it. The entries are in alphabetical order. Each one opens with a
plain-words definition, then gives the sense this book uses the word in, and ends with a link to
the entry or chapter that defines it fully.

Most of the terms are defined at length in
[the KDOS book's glossary](../../kdos/06-reference/glossary.md), which is the authority. A term
that belongs to this book alone, such as *tier* or *SBU*, links to the chapter of this book that
defines it. A linked word in *italics* inside an entry has an entry of its own.

## Terms

### area

A place in the tree for software that KDOS wrote itself. There are four areas, each a directory
under `src/` that holds ports of KDOS's own: `src/system/`, `src/art/`, `src/desktop/` and
`src/daemons/`. A [*port*](#port) is one piece of software as the tree describes it.

A port of KDOS's own sits in an area rather than on a [*shelf*](#shelf). Its pages are in the
chapter named `src-<area>` of the part for its phase.
See [area in the KDOS glossary](../../kdos/06-reference/glossary.md#area).

### base

The packages that ship on the ISO, the disc image you install KDOS from. The base is a subset of
the built packages: the ports `ports/base` names and their closure over `depends =`. The closure is
every port those ports depend on, and every port those depend on in turn. The closure is not
followed into the ports `ports/buildonly` lists, which are the ports a build needs and a running
system does not.

`70_image`'s `017_stage.sh` trims an overlay over `build/fs` to the base. An overlay is a layer
placed over a directory, so the removals land in the layer and `build/fs` keeps every package.
Every other package is installed on a machine from the release's [*binhost*](#binhost). See
[The image stage](../15-image/017-stage.md) and
[The base image](../../kdos/03-architecture/packaging.md#the-base-image).

### binhost

A store of packages that are already compiled, so a machine can install them without building
them. It is a directory of prebuilt packages with a signed index. `kdos update install` and
`kpkg binhost` install from it when a package's hashes match the machine's.

A release's binhost holds every port it built and is that release's package repository. The build
in this book makes one only when asked, with `KDOS_MAKE_BINHOST=1`. See
[binhost in the KDOS glossary](../../kdos/06-reference/glossary.md#binhost).

### box

A container that one application, or one working environment, runs in. A container is a group of
processes the kernel gives its own view of the filesystem. A box is rootless, which means it runs
as you, without the privileges of root, the administrator account.

Boxes belong to the running desktop, not to the build, and the medium (the installation image
this book builds) carries none. This book meets them as what the base pack `kdos` is for: a box
built over it gives a running KDOS a clean KDOS to build ports in. See
[box in the KDOS glossary](../../kdos/06-reference/glossary.md#box) and
[Boxes](../16-wiki/boxes.md).

### build-state snapshot

The recorded measurements of a finished build, which this book prints its figures from. It is the
set of files under `docs/kfs/data/` that `make book-data` writes from a built tree. They hold:

- each package's installed version, size, file count and build time;
- its programs, libraries, pkg-config modules and manual-page summaries;
- the size of every source;
- the stamp that names the checkout's commit when the data was gathered.

The package pages take every figure about a built package from it. Not to be confused with a phase
[*snapshot*](#snapshot). See
[Reading a package page](../00-front/reading-a-package-page.md#the-header).

### chroot

A way to run a program so that it sees one directory as `/`, the top of the filesystem. In this
book the chroot is the root being built, `build/fs`, entered as `/` with `script/chroot/exec.sh`,
with a cleared environment: the commands receive only the environment variables that script
names, not those of the shell that started the build. Every phase from `20_selfhost` on runs its
commands there. See
[chroot in the KDOS glossary](../../kdos/06-reference/glossary.md#chroot) and
[Entering the chroot](../04-chroot/entering.md).

### cross toolchain

A compiler and linker that run on one system and produce programs for another. In this book it is
the compiler and linker `00_cross` builds into `build/cross`. They run in the container and
produce programs for KDOS, before KDOS exists to run a compiler of its own. See
[cross toolchain in the KDOS glossary](../../kdos/06-reference/glossary.md#cross-toolchain) and
[Part II](../02-cross/intro.md).

### group

A named set of ports that you install together. The sets are listed in `ports/groups`, which is
staged into every image as `/ports/groups`. `kdos update install <group>` and the installer
install a group in one step, each member as the port it is.

These groups are separate from the catalogue's groups of boxed applications, though some ids are
the same. See [Installing software](../16-wiki/updating.md#installing-software).

### kpkg

The package manager: the program that builds and installs software on KDOS. It reads a
[*recipe*](#recipe), builds it into a package and installs it. Every package page stands for one
`kpkg install`. See [kpkg in the KDOS glossary](../../kdos/06-reference/glossary.md#kpkg)
and [Anatomy of a kpkg install](../04-chroot/kpkg-install.md); on a running system, see
[kpkg](../16-wiki/kpkg.md).

### kpkgbuild

The file that describes a [*port*](#port): its metadata, written as `key = value` lines. kpkg
parses these lines and never runs them. See
[kpkgbuild in the KDOS glossary](../../kdos/06-reference/glossary.md#kpkgbuild).

### kpkgdepends

The tool that works out install order. It turns a list of ports into the order they must be
installed in, following their `depends =` lines. Within each shelf's chapter, the pages are in the
order it resolves. See
[kpkgdepends in the KDOS glossary](../../kdos/06-reference/glossary.md#kpkgdepends).

### pack

One application, runtime, base or dataset as a single signed file. The file is an EROFS image, a
read-only filesystem stored in one file, with metadata appended.

`70_image` creates the directories packs are installed into. With `KDOS_PACK_KDOS=1` it also packs
the built root itself as the base pack `kdos`. See
[pack in the KDOS glossary](../../kdos/06-reference/glossary.md#pack) and [Packs](../16-wiki/packs.md).

### package lint

The checks kpkg runs over the [*staging tree*](#staging-tree) before it rolls a package, that is,
before it turns the installed files into the package. The lint refuses the package for any of
these:

- a path outside the system's layout (`usr/lib64`, `usr/etc` or `usr/local`, among others);
- a file mode it does not allow;
- a `.pc` file that cannot be resolved (a `.pc` file tells pkg-config how to compile and link
  against a library);
- a program with an executable stack or an `RPATH` into a build tree (an `RPATH` is a library
  search path recorded inside a program).

It warns about lesser faults, such as a plain `/usr/lib` `RPATH`. See
[What the package lint refuses](../../kdos/05-developer/writing-ports.md#what-the-package-lint-refuses)
and [The package lint](../../kdos/03-architecture/packaging.md#the-package-lint).

### package list

The list of ports a [*phase*](#phase) installs. It is kept in the phase's `packages.txt` or in the
files of its `packages.d/` directory. The comment above a port's name in the list is what a
package page quotes as *Why it is in KDOS*. See
[package list in the KDOS glossary](../../kdos/06-reference/glossary.md#package-list)
and [About, and why it is in KDOS](../00-front/reading-a-package-page.md#about-and-why-it-is-in-kdos).

### package store

A place where the build keeps the packages it has made, so that it can reuse them. It is the
directory `build/pkgstore`, and the build keeps every package it makes there when `KDOS_PKG_STORE`
is on. When a port's recipe, environment and dependencies match a package made before, the build
installs that package from the store instead of building the port again.

A port installed from the store records no new build time: the book keeps the figure of the last
run that built it. See
[The package store](../../kdos/03-architecture/packaging.md#the-package-store) and
[Caches and the package store](../01-preparing/build-tree.md#caches-and-the-package-store).

### phase

One stage of the build. Each phase is a directory under `script/phases/`, such as `41_system`.
kdosbuild, the build orchestrator, runs the phases in name order.

Three phases, `00_cross`, `10_bootstrap` and `70_image`, are a series of numbered step scripts.
Each of the others installs a [*package list*](#package-list). Every phase has a part of this book
to itself. See [phase in the KDOS glossary](../../kdos/06-reference/glossary.md#phase) and
[kdosbuild](../01-preparing/kdosbuild.md#phases).

### port

One piece of software as the tree describes it. A port is a directory holding a
[*kpkgbuild*](#kpkgbuild) and a `build.sh`. It is filed on a [*shelf*](#shelf) under `ports/core/`
or in an [*area*](#area) under `src/`, and it is known everywhere by its bare name. Every port has
a page in this book. See [port in the KDOS glossary](../../kdos/06-reference/glossary.md#port).

### recipe

The files that tell kpkg how to build a port. They are the port's [*kpkgbuild*](#kpkgbuild), its
`build.sh`, and any `postinstall.sh` and patches beside them. See
[recipe in the KDOS glossary](../../kdos/06-reference/glossary.md#recipe).

### recipe hash

A fingerprint of a port's build files, which the build uses to tell whether the port has changed.
A hash is a short value computed from a file's contents, and it changes when the contents change.
The recipe hash is the SHA-256, a standard hash, over a port's recipe files and the other files in
its directory that no `sha256 =` line names, except the [*sidecar*](#sidecar).

The build rebuilds a port when its recipe hash differs from the one recorded at its install, and
skips it otherwise. A port of KDOS's own names no source, and its recipe hash covers all of
`src/libs` as well, so an edit to any library rebuilds every such port. See
[recipe hash in the KDOS glossary](../../kdos/06-reference/glossary.md#recipe-hash).

### SBU

The standard build unit: the unit in which this book gives every build time. One SBU is the time
`00_cross/binutils` took. See
[Build times and the SBU](../00-front/conventions.md#build-times-and-the-sbu) and
[Build times](sbu.md).

### self-hosting

Able to build itself. From `20_selfhost` on, every port is built inside the [*chroot*](#chroot).
`20_selfhost` itself rebuilds the C library, the assembler, the linker and the compiler there.
The result is that no file of the toolchain every later phase uses comes out of the build
container. See
[self-hosting in the KDOS glossary](../../kdos/06-reference/glossary.md#self-hosting) and
[Part V](../05-selfhost/intro.md).

### shelf

The subject directory a port of upstream software is filed under, as `cli` in
`ports/core/cli/pv/`. Upstream software is software written by another project. The shelves come
from the closed list in `ports/shelves`. Within a part, the pages are grouped into one chapter per
shelf. See [shelf in the KDOS glossary](../../kdos/06-reference/glossary.md#shelf).

### sidecar

A port's note for this book. It is the file `kfs.md` beside the port's recipe, with up to four
sections: *About*, *Flags*, *Patches* and *Notes*. It is not part of the
[*recipe hash*](#recipe-hash), so editing it never rebuilds the port. See
[The port's note: kfs.md](../../kdos/05-developer/writing-ports.md#the-ports-note-kfsmd).

### slot

Three things share the word:

- **In the chapter on writing ports**, a slot is a port that installs a second version of some
  software beside the tree's main one, under names or a prefix of its own, as `llvm21` beside
  `llvm`. See
  [A second version beside the first](../../kdos/05-developer/writing-ports.md#a-second-version-beside-the-first).
- **On an installed disk**, a slot is one of the two root filesystems, A and B. See
  [root slot in the KDOS glossary](../../kdos/06-reference/glossary.md#root-slot) and
  [A/B slots and rollback](../16-wiki/ab-slots-and-rollback.md).
- **In libkcolor and the terminal tools drawn with it**, a slot is a named colour role. See
  [slot in the KDOS glossary](../../kdos/06-reference/glossary.md#slot).

### snapshot

A saved copy of the build at the end of a phase. It is the archive of a completed phase's result
under `build/snapshots/<phase>/`. A later build restores it to continue from the phase after it.
Not to be confused with the [*build-state snapshot*](#build-state-snapshot).
See [snapshot in the KDOS glossary](../../kdos/06-reference/glossary.md#snapshot) and
[Snapshots](../01-preparing/build-tree.md#snapshots-restore-points-and-timings).

### source archive

The project's own copy of the source code it builds from. It is the release assets of the KDOS
repository on GitHub that hold every upstream source file the recipes name. `make fetch` reads it
when the [*source cache*](#source-cache) lacks a file. See
[source archive in the KDOS glossary](../../kdos/06-reference/glossary.md#source-archive) and
[The archive](../01-preparing/sources.md#the-archive).

### source cache

The local store of downloaded source files. It is the directory `ports/.srccache`, and it holds
every source file `make fetch` has verified. Each file is stored by its hash and hard-linked into
the port directories. A hard link is a second name for the same file on disk, so the file is not
copied. See [source cache in the KDOS glossary](../../kdos/06-reference/glossary.md#source-cache) and
[The cache](../01-preparing/sources.md#the-cache).

### source hash

The fingerprint a recipe uses to name a source file. It is a `sha256 =` line in a
[*kpkgbuild*](#kpkgbuild), naming one source file by the SHA-256 of its contents. A copy that
matches is the right file wherever it came from. Not to be confused with the
[*recipe hash*](#recipe-hash). See
[source hash in the KDOS glossary](../../kdos/06-reference/glossary.md#source-hash) and
[How a recipe names a source](../01-preparing/sources.md#how-a-recipe-names-a-source).

### staging tree

The directory a port is installed into while its package is being made. It is `$PKG`, the empty
directory a port's `build.sh` installs into instead of `/`. kpkg then tidies it, checks it with the
[*package lint*](#package-lint) and rolls it into the package. See
[Anatomy of a kpkg install](../04-chroot/kpkg-install.md#build).

### step

One unit of work kdosbuild runs and logs. A step is either a numbered script of `00_cross`,
`10_bootstrap` or `70_image`, or the install of one port in a package phase. A step is what a
build time is measured for and what a failed build stops at. See
[kdosbuild](../01-preparing/kdosbuild.md).

### tier

Which of three kinds of page a port gets in this book: a full page for Tier A and Tier B, a
compact card for Tier C. See
[The three tiers](../00-front/reading-a-package-page.md#the-three-tiers).

### vendor bundle

A tarball, a single archive file, of a port's language dependencies: Rust crates, Go modules,
Python distributions, Haskell packages or npm packages. It is made in advance so that the build
needs no network. See
[vendor bundle in the KDOS glossary](../../kdos/06-reference/glossary.md#vendor-bundle) and
[Vendor bundles](../01-preparing/sources.md#vendor-bundles).

## See also

- [The KDOS glossary](../../kdos/06-reference/glossary.md): every term of the system, defined in full
- [Typographical conventions](../00-front/conventions.md): how the book writes paths, commands and times
- [Reading a package page](../00-front/reading-a-package-page.md): where the terms of a package page appear in use

<!-- book-nav -->
---

*Part XVII. Appendices, chapter 453.* Previous: [452. Licences](licences.md) · [Contents](../README.md)
