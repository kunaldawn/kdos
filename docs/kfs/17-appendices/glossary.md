# Glossary

These are the KDOS words this book uses. Most have a longer entry in
[the KDOS book's glossary](../../kdos/06-reference/glossary.md), which is the authority.

## Terms

### area

A directory of KDOS's own software under `src/`: `system`, `art`, `desktop` or `daemons`. A
[port](#port) of KDOS's own is filed in an area instead of on a [shelf](#shelf), and its page is in the
chapter `src-<area>`. See [area](../../kdos/06-reference/glossary.md#area).

### base

The packages on the ISO: the ports that `ports/base` names and everything they need to run. A machine
installs every other package from the release's [binhost](#binhost). See
[The image stage](../15-image/017-stage.md) and
[The base image](../../kdos/03-architecture/packaging.md#the-base-image).

### binhost

A directory of prebuilt packages with a signed index, from which a machine installs software without
compiling it. `KDOS_MAKE_BINHOST=1` makes the build write one. See
[The binary host](../15-image/010-binhost.md) and
[binhost](../../kdos/06-reference/glossary.md#binhost).

### box

A container that one application, or one working environment, runs in, without root. Boxes belong to
the running desktop and not to the build. See [Boxes](../16-wiki/boxes.md) and
[box](../../kdos/06-reference/glossary.md#box).

### build-state snapshot

The measurements of a built tree that this book prints: sizes, contents, build times and program
descriptions. They are the files under `docs/kfs/data/`, which `make book-data` writes. It is not a
phase [snapshot](#snapshot). See
[Reading a package page](../00-front/reading-a-package-page.md#the-header).

### chroot

In this book, the root being built, `build/fs`, entered as `/` with `script/chroot/exec.sh`. Every
[phase](#phase) from `20_selfhost` on runs its commands there, with only the environment variables that
script names. See [Entering the chroot](../04-chroot/entering.md).

### cross toolchain

The compiler and linker that `00_cross` builds into `build/cross`. They run in the container and
produce programs for KDOS, before KDOS has a compiler of its own. See [Part II](../02-cross/intro.md).

### group

A named set of ports in `ports/groups` that `kdos update install <group>` and the installer install in
one step. The boxed applications have groups of their own, some with the same names. See
[Installing software](../16-wiki/updating.md#installing-software).

### kpkg

The KDOS package manager. It builds a [recipe](#recipe) into a package and installs it. See
[Anatomy of a kpkg install](../04-chroot/kpkg-install.md), and [kpkg](../16-wiki/kpkg.md) for its use on
a running machine.

### kpkgbuild

The file with a [port](#port)'s metadata, as `key = value` lines. kpkg reads it and never runs it. See
[kpkgbuild](../../kdos/05-developer/writing-ports.md#kpkgbuild).

### kpkgdepends

The tool that puts a list of ports in the order they must be installed, by their `depends =` lines. The
pages of a chapter are in that order. See
[kpkgdepends](../../kdos/06-reference/glossary.md#kpkgdepends).

### pack

One application, runtime, base or dataset as a single signed file: a read-only filesystem image with
its metadata appended. [Boxes](#box) are made from packs. See [Packs](../16-wiki/packs.md) and
[pack](../../kdos/06-reference/glossary.md#pack).

### package lint

The checks kpkg runs over the [staging tree](#staging-tree) before it makes the package. It refuses,
among others, a path outside the system's layout, a wrong file mode, and a program with an `RPATH` into
a build tree. See
[What the package lint refuses](../../kdos/05-developer/writing-ports.md#what-the-package-lint-refuses).

### package list

The ports a [phase](#phase) installs: its `packages.txt`, or the files of its `packages.d/`. The
comment above a name is what a package page quotes as
[*Why it is in KDOS*](../00-front/reading-a-package-page.md#about-and-why-it-is-in-kdos). See
[Package lists](../../kdos/05-developer/build-system.md#package-lists).

### package store

`build/pkgstore`, where the build keeps its packages when `KDOS_PKG_STORE` is on. A port whose recipe,
environment and dependencies have not changed is installed from there and not built again. See
[The package store](../../kdos/03-architecture/packaging.md#the-package-store).

### phase

One stage of the build: a directory under `script/phases/`, such as `41_system`. The phases run in name
order, and each has a part of this book. Three run numbered scripts, and the others install a
[package list](#package-list). See [kdosbuild](../01-preparing/kdosbuild.md#phases).

### port

One piece of software as the tree describes it: a directory with a [kpkgbuild](#kpkgbuild) and a
`build.sh`, on a [shelf](#shelf) under `ports/core/` or in an [area](#area) under `src/`. It is known
by its bare name, and each has a page in this book. See
[port](../../kdos/06-reference/glossary.md#port).

### recipe

The files that tell kpkg how to build a [port](#port): `kpkgbuild`, `build.sh`, and any
`postinstall.sh` and patches beside them. See
[Writing ports](../../kdos/05-developer/writing-ports.md).

### recipe hash

The SHA-256 of a port's recipe and of the other files beside it that no `sha256 =` line names, except
the [sidecar](#sidecar). A port is built again when it changes. For a port of KDOS's own it covers
`src/libs` too, so an edit to a library rebuilds every such port. See
[The recipe hash](../../kdos/03-architecture/packaging.md#e--the-recipe-hash).

### SBU

The standard build unit: the time `00_cross/binutils` took. Every build time in this book is given in
it. See [Build times and the SBU](../00-front/conventions.md#build-times-and-the-sbu).

### self-hosting

Able to build itself. `20_selfhost` rebuilds the C library, the linker and the compiler inside the
[chroot](#chroot), so nothing in the toolchain of the later phases comes from the container. See
[Part V](../05-selfhost/intro.md).

### shelf

The subject directory a [port](#port) of upstream software is filed under, as `cli` in
`ports/core/cli/pv/`. `ports/shelves` is the closed list. Each has a chapter in a phase's part. See
[shelf](../../kdos/06-reference/glossary.md#shelf).

### sidecar

A port's note for this book, `kfs.md` beside its recipe. Editing it rebuilds nothing. See
[The port's note](../../kdos/05-developer/writing-ports.md#the-ports-note-kfsmd).

### slot

- **On an installed disk**, one of the two root filesystems, A and B. See
  [A/B slots and rollback](../16-wiki/ab-slots-and-rollback.md).
- **Among the ports**, a second version of some software beside the main one, as `llvm21` beside
  `llvm`. See
  [A second version beside the first](../../kdos/05-developer/writing-ports.md#a-second-version-beside-the-first).
- **In the colours**, a named colour role. See [slot](../../kdos/06-reference/glossary.md#slot).

### snapshot

An archive of the tree at the end of a [phase](#phase), under `build/snapshots/`. A later build can
restore it and continue after it. See
[Snapshots](../01-preparing/build-tree.md#snapshots-restore-points-and-timings).

### source archive

KDOS's own copy of every upstream file the recipes name, kept as releases on GitHub. See
[The archive](../01-preparing/sources.md#the-archive).

### source cache

`ports/.srccache`, which holds every source `make fetch` has verified, by hash. See
[The cache](../01-preparing/sources.md#the-cache).

### source hash

A `sha256 =` line in a [kpkgbuild](#kpkgbuild), which identifies one source file by its contents. It is
not the [recipe hash](#recipe-hash). See
[How a recipe names a source](../01-preparing/sources.md#how-a-recipe-names-a-source).

### staging tree

`$PKG`, the empty directory that `build.sh` installs into instead of `/`. kpkg checks it with the
[package lint](#package-lint) and makes the package from it. See
[Build](../04-chroot/kpkg-install.md#build).

### step

One unit of work that the build runs, logs and times: a numbered script, or the install of one port.
See [kdosbuild](../01-preparing/kdosbuild.md).

### tier

Which kind of page a port has: a full page for Tier A and B, a card for Tier C. See
[The three tiers](../00-front/reading-a-package-page.md#the-three-tiers).

### vendor bundle

A tarball of a port's Rust, Go, Python, Haskell or Node dependencies, made beforehand so that the build
needs no network. See [Vendor bundles](../01-preparing/sources.md#vendor-bundles).

## See also

- [The KDOS glossary](../../kdos/06-reference/glossary.md): every term of the system
- [Typographical conventions](../00-front/conventions.md): how the book writes paths, commands and times

<!-- book-nav -->
---

*Part XVII. Appendices, chapter 458.* Previous: [457. Licences](licences.md) · [Contents](../README.md)
