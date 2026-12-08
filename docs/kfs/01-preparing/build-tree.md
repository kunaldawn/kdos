# The build tree

The build tree is `build/`, a directory at the top of the repository. Everything a build makes
goes there, and it is the only part of the repository the build container may write. Read this
chapter when you need to find a log, free disk space or start a build again from nothing.

The chapter goes through what is in `build/`:

- the root being built
- the cross toolchain
- the markers and logs
- the [snapshots]{.idx term="snapshot"} and caches
- the keys

It ends with what the two clean targets remove and how to start again from nothing.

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

The names with numbers in front, such as `41_system`, are
[phases](../17-appendices/glossary.md#phase): the stages of the build, which run in name order.
Each phase is made of [steps](../17-appendices/glossary.md#step), and a step is one numbered script
or the install of one [port](../17-appendices/glossary.md#port).

Later phases and opt-in settings add more entries:

- `iso-build/`, with the finished `kdos.iso`
- `keys/`, `pkgstore/`, `image-ports/`, `kdos-base/`, `binhost/` and `binhost-key/`
- the image stage's `image-upper/`, `image-work/`, `image-root/` and `image-stage.ok`
- the `jobserver` FIFO of a run given `--port-jobs` above 1

Other targets add their own:

- `kdos.qcow2` from `make run`
- `fetch-home/` from `make fetch`
- `kfs/`, where `make book` renders this book

The full table, with every file and who writes it, is in
[Where the build puts things](../../kdos/05-developer/developing.md#where-the-build-puts-things).

### fs: the root being built

`build/fs` is the target tree: the root filesystem of the system being built, which is the
directory that system sees as `/`. Three things happen to it during a build:

- `10_bootstrap` creates it.
- Every later phase installs into it.
- The image phase makes the binhost from it, and makes the ISO's `system.sfs` from a stage over
  it, trimmed to the base (see [The image stage](../15-image/017-stage.md)). Under
  `KDOS_IMAGE=full` the ISO is made from `build/fs` itself.

A [binhost](../17-appendices/glossary.md#binhost) is a directory of prebuilt packages with a signed
index, and the [base](../17-appendices/glossary.md#base) is the subset of the built packages the
ISO carries.

`build/fs` is also the [chroot](../17-appendices/glossary.md#chroot) every phase from
`20_selfhost` on runs inside. A chroot is a directory that a program enters and then treats as
`/`, so those phases run their commands inside the system they are building.

#### Why it belongs to root

`build/fs` belongs to root on your machine and stays that way. When a build ends,
`script/kdosbuild.sh` hands every other entry of `build/` back to your user, with two exceptions:
`build/fs`, and the image stage's `image-upper`, `image-work` and `image-root`, which are layers of
the same root.

The reason is what changing a file's owner does. It clears the file's setuid bit and rewrites its
owner. The setuid bit is the permission flag that makes a program run as the user who owns the
file, whoever starts it. The root's setuid programs and its `/etc/shadow` must ship exactly as the
packages installed them, so the build leaves their ownership alone.

Reading or removing `build/fs` therefore needs root, or a container such as the one in
[A shell in the container](host-container.md#a-shell-in-the-container).

A rootless engine is a container engine that runs without root privileges, and it changes who
owns these files. Under one, the container's root is you. The files the root's packages give to
root are then yours on your machine, and the files they give to another user belong to one of your
subordinate ids. Subordinate ids are a range of extra user ids set aside for your account, which a
rootless engine uses for the other users inside a container. `podman unshare` reaches both without
a container.

#### The package database

The root's package database is `build/fs/var/lib/kpkg/db`. It is the record of what is installed,
which recipe each package came from, and which files it owns.
[The database entry](../04-chroot/kpkg-install.md#the-database-entry) shows one.

### cross: the cross toolchain

`build/cross` holds the binutils and GCC that `00_cross` builds. Together they are the
[cross toolchain](../17-appendices/glossary.md#cross-toolchain): they run in the container and
produce programs for `x86_64-kdos-linux-musl`, the build's target. `10_bootstrap` compiles the
first root with them. Nothing in `build/cross` is installed into the root.

### mark: what the early phases have done

A marker is a file whose presence says that a step has already done its work. Every script of
`00_cross` and `10_bootstrap`, except the first step of `10_bootstrap`, ends by creating one. Each
of those scripts also starts by looking for its marker, and exits at once when the marker is
already there.

The markers are under `build/mark/cross/` and `build/mark/bootstrap/`, one empty file per step,
named after what the step built:

```text
build/mark/cross:      binutils  gcc
build/mark/bootstrap:  bash  binutils  coreutils  diffutils  findutils  gawk  gcc  grep  gzip
                       kinstall  kpkg  libstdc++  linux_headers  make  musl_libc  ncurses  patch
                       readline  sed  tar  xz
```

The guard at the top of `00_cross/00_binutils.sh` is typical:

<!-- kfs:include script/phases/00_cross/00_binutils.sh lines=17-19 pin=25be1f575482 -->

This is why a second run of the two early phases costs seconds.

You can still make a step run again. A marker stands down when kdosbuild, the program that runs
the build, exports `KDOS_REPLAY=1`. It does that for a step a build plan names explicitly, so a
named step runs again whatever its marker says. A build plan is a request to run only part of the
build, on the tree already in place.

The marker for `kpkg` is the one exception to "empty". It holds a hash of every source file kpkg
is compiled from and of the step script that compiles it. A hash is a short fingerprint computed
from a file's contents, which changes when the contents change. A change to kpkg, its libraries or
its compile line therefore rebuilds it. See
[Guards in the early phases](../../kdos/05-developer/build-system.md#guards-in-the-early-phases).

### logs: one file per step

When a step fails, its log is the first thing to read. Every step writes all its output, verbatim,
to its own file:

```text
build/logs/<phase>/<NNNN>_<name>.log
```

`NNNN` is the step's position within its phase, counted from zero. The name depends on the kind of
step:

- A script step is named after its script, less the number in front.
- A package step is named after its port, with `.install` added.

```text
build/logs/00_cross/0000_binutils.sh.log
build/logs/10_bootstrap/0000_file_system.sh.log
build/logs/41_system/0437_pv.install.log
```

A port's number is its step's position in the phase's resolved order. That order counts every step
before it, the level commit steps of `--port-jobs` included, so the number changes whenever ports
are added to or removed from the phase.

`--port-jobs` is the kdosbuild option that builds several ports of a package phase at once, by
dependency level. When it builds a phase level by level, each level's install step has a log of
its own, `<NNNN>_L<level>.commit.log`.

A few files are not step logs. These sit directly under `build/logs/`:

- `snapshots.log` holds every notice the build shows, with the time.
- `chroot.log` holds warnings from the chroot wrapper.
- `pkgstore-check.log` appears after a run with `KDOS_PKG_STORE=check`. It lists every port whose
  rebuild differed from its stored package.

A phase whose package list could not be resolved gets an `expansion.log` in its own directory
saying why.

For help reading the log of a failed step, see
[Build troubleshooting](../../kdos/05-developer/build-troubleshooting.md).

### snapshots: restore points and timings

A snapshot is an archive of a completed phase's result. A later build can start from it instead of
from the beginning. When a run is asked to write snapshots, each phase from `00_cross` to
`50_desktop` is archived as it completes into `build/snapshots/<phase>/`.

A snapshot directory holds one compressed archive per path the phase declares, and a
`manifest.json` describing it:

```text
build/snapshots/30_foundation/
├── fs.tar.zst
└── manifest.json
```

The first snapshot of a path holds the whole tree. Each later one is a layer holding only what
changed since the one before, compared against the index in `build/.snap-lineage/`. When a
snapshot is replaced while other snapshots still layer on it, it is moved to
`build/snapshots/.held/` until nothing needs it.

Writing snapshots is off unless a run asks for it.
[Writing and listing snapshots](kdosbuild.md#writing-and-listing-snapshots) shows how to ask, and
[Resuming and restoring](kdosbuild.md#resuming-and-restoring) shows how to start a build from one.

The same directory holds `timings.json`. It records the seconds each step took the last time it
did its work, and the machine each was measured on. The book's build times are computed from it;
see [Typographical conventions](../00-front/conventions.md#build-times-and-the-sbu). Like the
snapshots, it survives `make cleanbuild`.

### Caches and the package store

Two directories make a build faster and change nothing about what it produces:

- `build/ccache` is the compiler cache that CMake ports in the chroot compile through, up to
  20 GB. A compiler cache keeps the results of earlier compilations, so an unchanged file is not
  compiled again.
- `build/pkgstore` is the [package store](../17-appendices/glossary.md#package-store). It holds
  every package the chroot phases build when `make build KDOS_PKG_STORE=1` is given. A later build
  can then install a port whose inputs have not changed instead of building it again.

See [The compiler cache](../../kdos/05-developer/how-kdos-is-built.md#the-compiler-cache) and
[The package store](../../kdos/05-developer/how-kdos-is-built.md#the-package-store).

### keys: signing keys

`build/keys` holds keys, not build output. A signing key is a secret file used to sign something,
so that whoever holds the matching public half can check where it came from. The directory holds:

- the kernel's [module-signing]{.idx term="module-signing key"} key, which the `linux` port
  writes there the first time it builds without one
- the release-signing key, when a maintainer has made one

The directory survives both clean targets. Losing the module-signing key means the next kernel
carries a new certificate, so modules from earlier builds load only as tainted under it.

### tmp and the rest

The remaining entries are these:

- `build/tmp` is scratch space for `00_cross` and `10_bootstrap`, emptied at the start of each of
  their steps.
- `build/.kdosbuild` is the orchestrator, the program that runs the phases. It is compiled from
  source at the start of every `make build` when its sources, flags or compiler differ from the
  hash in `build/.kdosbuild.sum`.
- `build/.devplan.json` is the build plan in force, which the plan picker opens on.
- `build/jobserver` is a FIFO, a special file that programs pass data through. It holds the job
  slots that the ports of one level share when a run is given `--port-jobs` above 1. kdosbuild
  makes it at the first such level and replaces one left by a killed run.

## Cleaning

Cleaning frees disk space by removing what a build made. Two targets empty `build/`, and they
differ in what they keep:

<!-- kfs:include Makefile lines=452-476 pin=88231f703ea7 -->

`make cleanbuild` keeps the snapshots, the compiler cache and the package store, which stay valid
for the next build. `make clean` removes those too.

Both keep `build/keys` and `build/binhost-key`, because a key is not a build artefact. Every image
built beside the release key trusts its public half. A binhost signed with a new key is refused by
every machine that holds the old `kdos-binhost.pub`.

Neither target can remove `build/fs`. Both run on your machine as your user, and `build/fs`
belongs to root. The `find` fails on it, the target ignores the failure, and the old root is still
there for the next build to run on. The image stage's directories are root's too.

Remove them from a container, where the command runs as root. This one starts the image
`make build` runs in, with `build/` mounted at `/b`, and deletes the four directories:

```bash
docker run --rm --pull=never -v "$PWD/build:/b" "$(script/lib/sdk.sh builder)" rm -rf /b/fs /b/image-upper /b/image-work /b/image-root
```

## Starting from nothing

A build does not empty the tree it finds. Every early step whose marker exists exits at once, and
every port installed from an unchanged recipe is skipped. That is what makes a second build cheap.

To build from nothing, remove the three directories that record that progress, together with what
the last image steps and logs left. Do it from a container, then run every phase:

```bash
docker run --rm --pull=never -v "$PWD/build:/b" "$(script/lib/sdk.sh builder)" rm -rf /b/fs /b/mark /b/cross /b/tmp /b/logs \
    /b/iso_root /b/iso-build /b/initramfs /b/initramfs.cpio.gz /b/ucode /b/ucode.cpio \
    /b/image-upper /b/image-work /b/image-root /b/image-stage.ok
make build KDOS_MAKE_BINHOST=1 BUILD_ARGS=--fresh
```

The first command deletes those paths from inside the image `make build` runs in. The second runs
every phase: `--fresh` skips the plan picker, and `KDOS_MAKE_BINHOST=1` asks the build to make a
binhost.

The snapshots, caches, keys, binhost and releases are left alone. Neither cleaning target is used
here, because both delete `build/release` and `build/binhost`.

Budget a day or more for the build that follows.
[Building from scratch](../../kdos/05-developer/developing.md#building-from-scratch) says how to
drop the old snapshots and which variables every restart repeats.

A tree that was built before, and that later commits have moved past, does not need all of this.
It needs only what `testing/passplan.sh <its commit>` prints; see
[Everything since a build](../../kdos/05-developer/developing.md#everything-since-a-build).

## See also

- [Where the build puts things](../../kdos/05-developer/developing.md#where-the-build-puts-things): every path under `build/`, and the helpers under `ports/`
- [Snapshots](../../kdos/05-developer/build-system.md#snapshots): layers, the index and what a restore does
- [Step logs](../../kdos/05-developer/build-system.md#step-logs): the log names and the files beside them
- [kdosbuild](kdosbuild.md): the program that writes most of this tree

<!-- book-nav -->
---

*Part I. Preparing, chapter 4.* Previous: [3. The fs/ overlay](fs-overlay.md) · [Contents](../README.md) · Next: [5. kdosbuild](kdosbuild.md)
