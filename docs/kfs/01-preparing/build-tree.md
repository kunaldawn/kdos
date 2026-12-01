# The build tree

Everything a build makes goes under one directory, `build/` at the top of the repository, which is
the only part of the repository the build container may write. Read this chapter when you need to
find a log, free disk space or start a build again from nothing. It goes through what is in
`build/`: the root being built, the cross toolchain, the markers and logs, the [snapshots]{.idx term="snapshot"} and caches,
and the keys. It ends with what the two clean targets remove and how to start again from nothing.

## The layout

A tree built as far as the middle of `41_system` holds this much at its top:

```text
build/
├── .devplan.json      the build plan in force
├── .kdosbuild         the compiled orchestrator
├── .kdosbuild.sum     the hash of what it was compiled from
├── .snap-lineage/     the index each next snapshot is compared against
├── ccache/            the compiler cache
├── cross/             the cross toolchain
├── fs/                the root filesystem being built
├── logs/              one log per step
├── mark/              the early phases' "already done" markers
├── snapshots/         phase snapshots and the build's timings
└── tmp/               scratch space for the early phases
```

Later phases and opt-in settings add more: `iso-build/` with the finished `kdos.iso`, `keys/`,
`pkgstore/`, `image-ports/`, `kdos-base/`, `binhost/` and `binhost-key/`, the image stage's
`image-upper/`, `image-work/`, `image-root/` and `image-stage.ok`, and the `jobserver` FIFO
of a run given `--port-jobs` above 1. Other targets add their own: `kdos.qcow2` from `make run`,
`fetch-home/` from `make fetch`, and `kfs/`, where `make book` renders this book. The full table,
with every file and who writes it, is in
[Where the build puts things](../../kdos/05-developer/developing.md#where-the-build-puts-things).

### fs: the root being built

`build/fs` is the target tree, the root filesystem of the system being built. `10_bootstrap`
creates it, every later phase installs into it, and the image phase makes the binhost from it and
the ISO's `system.sfs` from a stage over it, trimmed to the base (see
[The image stage](../15-image/017-stage.md)); under `KDOS_IMAGE=full` the ISO is made from
`build/fs` itself. It is also the chroot every phase from `20_selfhost` on runs inside.

It belongs to root on your machine and stays that way. When a build ends, `script/kdosbuild.sh`
hands every other entry of `build/` back to your user, but not this one, nor the image stage's
`image-upper`, `image-work` and `image-root`, which are layers of the same root: changing the owner
of a file clears its setuid bit and rewrites its owner, and the root's setuid programs and its
`/etc/shadow` must ship exactly as the packages installed them. Reading or removing `build/fs`
therefore needs root, or a container such as the one in
[A shell in the container](host-container.md#a-shell-in-the-container). Under a rootless engine the
container's root is you, so the files the root's packages give to root are yours on your machine,
and those they give to another user belong to one of your subordinate ids; `podman unshare` reaches
both without a container.

Its package database, `build/fs/var/lib/kpkg/db`, is the record of what is installed, which recipe
each package came from, and which files it owns.
[The database entry](../04-chroot/kpkg-install.md#the-database-entry) shows one.

### cross: the cross toolchain

`build/cross` holds the binutils and GCC that `00_cross` builds, which run in the container and
produce programs for `x86_64-kdos-linux-musl`. `10_bootstrap` compiles the first root with them.
Nothing in `build/cross` is installed into the root.

### mark: what the early phases have done

Every script of `00_cross` and `10_bootstrap` except the first step of `10_bootstrap` ends by
creating a marker file, and starts by exiting at once when its marker is already there. The markers
are under `build/mark/cross/` and `build/mark/bootstrap/`, one empty file per step, named after
what the step built:

```text
build/mark/cross:      binutils  gcc
build/mark/bootstrap:  bash  binutils  coreutils  diffutils  findutils  gawk  gcc  grep  gzip
                       kinstall  kpkg  libstdc++  linux_headers  make  musl_libc  ncurses  patch
                       readline  sed  tar  xz
```

The guard at the top of `00_cross/00_binutils.sh` is typical:

<!-- kfs:include script/phases/00_cross/00_binutils.sh lines=17-19 pin=25be1f575482 -->

This is why a second run of the two early phases costs seconds. A marker stands down when kdosbuild
exports `KDOS_REPLAY=1`, which it does for a step a build plan names explicitly, so a named step
runs again whatever its marker says. The marker for `kpkg` is the one exception to "empty": it
holds a hash of every source file kpkg is compiled from and of the step script that compiles it, so
that a change to kpkg, its libraries or its compile line rebuilds it. See
[Guards in the early phases](../../kdos/05-developer/build-system.md#guards-in-the-early-phases).

### logs: one file per step

Every step writes all its output, verbatim, to its own file:

```text
build/logs/<phase>/<NNNN>_<name>.log
```

`NNNN` is the step's position within its phase, counted from zero. A script step is named after its
script, less the number in front, and a package step after its port with `.install` added:

```text
build/logs/00_cross/0000_binutils.sh.log
build/logs/10_bootstrap/0000_file_system.sh.log
build/logs/41_system/0437_pv.install.log
```

A port's number is its step's position in the phase's resolved order, which counts every step
before it, the level commit steps of `--port-jobs` included, so it changes whenever ports are added
to or removed from the phase.

When `--port-jobs` builds a phase level by level, each level's install step has a log of its own,
`<NNNN>_L<level>.commit.log`. A few files are not step logs. Directly under `build/logs/` sit
`snapshots.log`, every notice the build shows, with the time; `chroot.log`, warnings from the
chroot wrapper; and, after a run with `KDOS_PKG_STORE=check`, `pkgstore-check.log`, every port
whose rebuild differed from its stored package. A phase whose package list could not be resolved
gets an `expansion.log` in its own directory saying why. When a step fails, its log is the first
thing to read; see
[Build troubleshooting](../../kdos/05-developer/build-troubleshooting.md).

### snapshots: restore points and timings

When a run is asked to write snapshots, each phase from `00_cross` to `50_desktop` is archived as it
completes into `build/snapshots/<phase>/`, so that a later build can start from it instead of from
the beginning. A snapshot directory holds one compressed archive per path the phase declares and a
`manifest.json` describing it:

```text
build/snapshots/30_foundation/
├── fs.tar.zst
└── manifest.json
```

The first snapshot of a path holds the whole tree; each later one is a layer holding only what
changed since the one before, compared against the index in `build/.snap-lineage/`. A snapshot
other snapshots still layer on is moved to `build/snapshots/.held/` when it is replaced, until
nothing needs it. Writing snapshots is off unless a run asks for it;
[Writing and listing snapshots](kdosbuild.md#writing-and-listing-snapshots) shows how to ask, and
[Resuming and restoring](kdosbuild.md#resuming-and-restoring) how to start a build from one.

The same directory holds `timings.json`, the seconds each step took the last time it did its work
and the machine each was measured on, which the book's build times are computed from; see
[Typographical conventions](../00-front/conventions.md#build-times-and-the-sbu). Like the
snapshots, it survives `make cleanbuild`.

### Caches and the package store

`build/ccache` is the compiler cache that CMake ports in the chroot compile through, up to 20 GB.
`build/pkgstore` holds every package the chroot phases build when `make build KDOS_PKG_STORE=1` is
given, so that a later build can install a port whose inputs have not changed instead of building
it again. Both make a build faster and change nothing about what it produces; see
[The compiler cache](../../kdos/05-developer/how-kdos-is-built.md#the-compiler-cache) and
[The package store](../../kdos/05-developer/how-kdos-is-built.md#the-package-store).

### keys: signing keys

`build/keys` holds keys, not build output: the kernel's [module-signing]{.idx term="module-signing key"} key, which the `linux` port
writes there the first time it builds without one, and the release-signing key when a maintainer
has made one. It survives both clean targets. Losing the module-signing key means the next kernel
carries a new certificate, so modules from earlier builds load only as tainted under it.

### tmp and the rest

`build/tmp` is scratch space for `00_cross` and `10_bootstrap`, emptied at the start of each of
their steps. `build/.kdosbuild` is the orchestrator, compiled from source at the start of every
`make build` when its sources, flags or compiler differ from the hash in `build/.kdosbuild.sum`.
`build/.devplan.json` is the build plan in force, which the plan picker opens on.
`build/jobserver` is a FIFO holding the job slots that the ports of one level share when a run is
given `--port-jobs` above 1; kdosbuild makes it at the first such level and replaces one left by
a killed run.

## Cleaning

Two targets empty `build/`, and they differ in what they keep:

<!-- kfs:include Makefile lines=420-444 pin=88231f703ea7 -->

`make cleanbuild` keeps the snapshots, the compiler cache and the package store, which stay valid
for the next build. `make clean` removes those too. Both keep `build/keys` and
`build/binhost-key`, because a key is not a build artefact: every image built beside the release
key trusts its public half, and a binhost signed with a new key is refused by every machine that
holds the old `kdos-binhost.pub`.

Both run on your machine as your user, and `build/fs` belongs to root, so neither can remove it:
the `find` fails on it, the target ignores the failure, and the old root is still there for the
next build to run on. The image stage's directories are root's too. Remove them from a container:

```bash
docker run --rm --pull=never -v "$PWD/build:/b" "$(script/lib/sdk.sh builder)" rm -rf /b/fs /b/image-upper /b/image-work /b/image-root
```

## Starting from nothing

A build does not empty the tree it finds. Every early step whose marker exists exits at once, and
every port installed from an unchanged recipe is skipped, which is what makes a second build cheap.
To build from nothing, remove the three directories that record that progress and what the last
image steps and logs left, from a container, and run every phase:

```bash
docker run --rm --pull=never -v "$PWD/build:/b" "$(script/lib/sdk.sh builder)" rm -rf /b/fs /b/mark /b/cross /b/tmp /b/logs \
    /b/iso_root /b/iso-build /b/initramfs /b/initramfs.cpio.gz /b/ucode /b/ucode.cpio \
    /b/image-upper /b/image-work /b/image-root /b/image-stage.ok
make build KDOS_MAKE_BINHOST=1 BUILD_ARGS=--fresh
```

The snapshots, caches, keys, binhost and releases are left alone; neither cleaning target is used,
because both delete `build/release` and `build/binhost`. Budget a day or more for the build that
follows; [Building from scratch](../../kdos/05-developer/developing.md#building-from-scratch) says
how to drop the old snapshots and which variables every restart repeats. A tree built before, moved
on by later commits, needs only what `testing/passplan.sh <its commit>` prints; see
[Everything since a build](../../kdos/05-developer/developing.md#everything-since-a-build).

## See also

- [Where the build puts things](../../kdos/05-developer/developing.md#where-the-build-puts-things): every path under `build/`, and the helpers under `ports/`
- [Snapshots](../../kdos/05-developer/build-system.md#snapshots): layers, the index and what a restore does
- [Step logs](../../kdos/05-developer/build-system.md#step-logs): the log names and the files beside them
- [kdosbuild](kdosbuild.md): the program that writes most of this tree

<!-- book-nav -->
---

*Part I. Preparing, chapter 4.* Previous: [3. The fs/ overlay](fs-overlay.md) · [Contents](../README.md) · Next: [5. kdosbuild](kdosbuild.md)
