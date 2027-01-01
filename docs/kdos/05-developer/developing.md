# Developing

This chapter is the working manual for anyone who builds KDOS from source or changes it. Read it
when you want to turn a fresh copy of the repository into a system you can boot, or when you have
changed something and want to see the result without rebuilding everything.

The chapter assumes you know what KDOS is. Other chapters cover the neighbouring subjects:

- [How KDOS is built](how-kdos-is-built.md) tells the build as one continuous story, from
  `git clone` to a bootable image. Read it first if the build is new to you.
- [The build system](build-system.md) explains the mechanism behind `make build`.
- [Writing ports](writing-ports.md) explains the recipe format.
- [Testing](testing.md) explains the test harnesses.

Terms such as *port*, *pack* and *box* are defined in the
[glossary](../06-reference/glossary.md).

The path from a clone to a running system has five steps:

1. Clone the repository and enable the pre-push check, which git runs before each push.
2. Run `make fetch` to download every upstream source, the original code each piece of software
   is built from. It is the only step the build needs the network for; apart from its builder
   image, the first time, `make build` downloads nothing.
3. Run `make build` to compile everything into `build/iso-build/kdos.iso`. An ISO is a disc image:
   one file that a computer or a virtual machine can start from.
4. Run `make run` to boot the ISO in a virtual machine.
5. After a change, rebuild only what changed, using the table in
   [Rebuilding one thing](#rebuilding-one-thing).

The sections below follow those steps, starting with what your machine needs. Later sections cover
where the build puts its files, what you can check with no build at all, and how a release is cut.

## What a development machine needs

The build runs inside a container: an isolated environment that runs its own set of programs on
your machine's kernel. A container engine is the program that starts containers, and KDOS works
with two, Docker and Podman. An engine is *rootful* when it runs as root and *rootless* when it
runs as your own user.

Each row of this table names one requirement, the steps that need it, and what to know about it.
You need only the rows for the steps you run.

| Need | For | Notes |
|---|---|---|
| Docker or Podman, rootful or rootless | `make build`, `make fetch`'s vendor bundles, the rig, `make plasmatest` | `KDOS_ENGINE` names one; unset, `script/lib/engine.sh` takes a real Docker whose daemon answers, else Podman. The builder image carries every compiler the build uses; see [Container engines and the builder image](#container-engines-and-the-builder-image) |
| Docker | `make run-hw`, `make rundisk-hw` | `testing/qemu-hw/run.sh` calls `docker` itself, with `--gpus all`, and the NVIDIA Container Toolkit is Docker's |
| Network access for images | The first `make build`, the first `make run-hw` | The first `make build` downloads the KDOS SDK image `ports/sdk.idx` pins, about 600 MB; with `KDOS_BUILDER=alpine`, or with no SDK pinned, it builds `os-dev`, which pulls Alpine and its packages, again whenever the `Dockerfile` changes. The `run-hw` image is built from Ubuntu on first use |
| `curl`, `sha256sum`, `xz` | `make fetch`, `make sdk-pull` | All ordinary downloading happens on your machine; `xz` decompresses the SDK image into the engine |
| `git`, `curl`, Python 3, and network access to the source archive | The pre-push hook | The hook reads hashes with `git grep` and checks each one against the archive with `curl`, and runs the book checks, which are Python |
| A C compiler (`$CC`, default `cc`) | `make fetch-check`, `make snapshots`, `ports/fetch --tree`, `ports/publish`, `testing/preflight.sh`, `testing/selftest.sh`, `make updates` | Optional for `make fetch`: without one, the whole fetch runs inside the fetch container. `testing/preflight.sh` and `make updates` (`ports/update`) always run `cc` and ignore `$CC` |
| `fuser` (from psmisc) | `check-iso-free`, which `make build` runs first | Without it the check is skipped, and nothing stops a build rewriting an ISO a virtual machine is booted from |
| QEMU, OVMF firmware at `/usr/share/ovmf/OVMF.fd`, and `/dev/kvm` | `make run`, `make rundisk` | Only to boot the result. Both pass `-enable-kvm -cpu host`, so without `/dev/kvm` they print a warning and QEMU then refuses to start |
| A container engine and `/dev/kvm` | The rig: `make quick`, `make session-probe`, `make shots`, `make atspi` | The rig carries its own QEMU in the `kdos-qemu-py` image (`make rig-image`, network once); see [The QEMU rig](testing.md#the-qemu-rig). Under rootless Podman the container reaches `/dev/kvm` through your `kvm` group only with the crun runtime; under runc it needs an ACL on `/dev/kvm` naming you |
| A container engine, the SDK image and a binhost of the tree | `make plasmatest`, through `testing/devdeps-image.sh plasmatest` | The development image `kdos-devdeps` is the SDK with the tree's own Qt 6, KDE Frameworks 6 and Plasma packages installed over it, which the Qt suite needs and no bare host has. The packages come from `build/binhost`, which a `make build` with `KDOS_MAKE_BINHOST=1` writes, or the binhosts `KDOS_DEVDEPS_BINHOST` names; see [The machine where nothing is skipped](testing.md#the-machine-where-nothing-is-skipped) |
| Disk space | Everything | See below |

No language toolchain (Rust, Go, Node, Python, Haskell) is needed on your machine. The one step
that uses them is generating a
[vendor bundle](../06-reference/glossary.md#vendor-bundle), a tarball of a port's language
dependencies, and that step runs them inside a container.

No step needs you to log in as root or use `sudo`. Two things still amount to root access under a
rootful engine:

- Permission to use Docker, or rootful Podman, is equivalent to root on that machine, since a
  container can mount any part of it.
- `build/fs`, the target root filesystem, is owned by root, so reading or deleting it takes root
  or a container. The target root filesystem is the directory tree the build assembles and turns
  into the ISO; see [Where the build puts things](#where-the-build-puts-things).

Under rootless Podman the build's root is you, and `build/` stays yours. Some files of `build/fs`
belong to another user in the shipped system. Those land on one of your subordinate ids, the extra
user ids your account may use inside containers, and `podman unshare rm -rf build/fs` removes
them.

**Disk.** Three things take the space:

- **The sources.** The upstream sources for the current tree take about 42.7 GB (39.7 GiB). That
  is the 2,858 distinct files the recipes fetch, and it is what `ports/.srccache/` holds after a
  complete `make fetch`. Each distinct file is held once in the cache and hard-linked into every
  port directory that names it. A hard link is a second name for the same file, so the file takes
  its space on disk once.
- **The build.** A complete build adds about 70 GB under `build/`. About 52 GB of it is the target
  tree and about 11 GB is the compiler cache, which is capped at 20 GB. Writing a binary host as
  well (`KDOS_MAKE_BINHOST=1`) takes about 18 GB more. A binary host, or
  [binhost](../06-reference/glossary.md#binhost), is a directory of prebuilt packages with a
  signed index.
- **Phase snapshots.** These take more again. A
  [snapshot](../06-reference/glossary.md#snapshot) is an archive of what a completed build phase
  produced, which a later build can restore instead of starting again. The first of the eleven
  phases from `00_cross` to `50_desktop` archives the target tree compressed. Each later one
  archives a layer of what it added, changed or rewrote. `60_kernel` and `70_image` take none. On
  a synthetic ten-phase tree the layers came to 23% of what full copies take; a complete set from
  a real build has not been measured.

Snapshots are off unless a run asks for them (`--snapshot`, or `S` in the startup picker), and a
phase can opt out of its own; see [Snapshots](build-system.md#snapshots).

## Getting the source

```sh
git clone <this repository> kdos && cd kdos
git config core.hooksPath script/hooks    # the pre-push check; once per clone
make fetch                                # downloads every source
```

The three commands above give you a working checkout. The first copies the repository and enters it,
the second turns on the pre-push check, and the third downloads the sources. The rest of this
section explains the last two.

**What `make fetch` does.** A clone carries recipes, patches and KDOS's own code. A
[recipe](../06-reference/glossary.md#recipe) is the set of files that describes how to build one
port. The upstream source archives the recipes name are not in git. `make fetch` downloads each
one, checks it against the `sha256 =` line in its recipe, and puts it in its port directory. That
line holds a SHA-256 checksum, a fingerprint computed from the file's contents, so a file that
differs from the one the recipe names fails the check.

After the fetch, the build itself runs with no network for as long as the recipes do not change.
The orchestrator is the program that runs the build, and its container is started with
`--network none`. Only getting the builder image downloads anything:

- the KDOS SDK image, once per pin, or
- the Alpine packages of `os-dev`, the first time and after the `Dockerfile` changes.

Both images are described in
[Container engines and the builder image](#container-engines-and-the-builder-image).

Run `make fetch` again after pulling or switching branches; it downloads only what is new.
`make fetch-check` confirms, offline, that nothing is missing or corrupt.

**What the hook does.** `git config core.hooksPath script/hooks` points git at `script/hooks/`. A
hook is a script git runs at a set moment, and the `pre-push` hook there runs before a push. It
refuses a push that does any of these:

- breaks the ports layout;
- adds a patch that does not say what it changes;
- leaves either book out of step with the tree;
- has recipes naming a source the archive does not hold. The archive is the
  [source archive](../06-reference/glossary.md#source-archive), the store of every upstream source
  file the recipes name. This check is there so that a recipe you publish can be fetched by
  everyone else;
- pins in `ports/sdk.idx` an SDK its release does not hold.

Where each source is kept and how `make fetch` finds it are described in
[Where sources come from](#where-sources-come-from), and each of the hook's checks in
[The pre-push check](#the-pre-push-check).

## The first build

```sh
make build            # compile everything; the orchestrator runs with no network
```

`make build` is the one command that turns the checkout into an ISO. A full build from scratch
takes many hours. The finished ISO is `build/iso-build/kdos.iso`.

**The builder image.** `make build` first makes sure the container engine holds the builder image,
the container image that carries the compilers. That is the KDOS SDK that `ports/sdk.idx` pins,
and it is downloaded the first time. With `KDOS_BUILDER=alpine`, or when no SDK is pinned, the
builder is `os-dev`, built from the repository's `Dockerfile` (Alpine 3.23 with GCC, musl, bash
and the other tools the orchestrator needs).

**The container.** `make build` then runs the orchestrator inside that image. These flags shape
the run:

- `--pull=never`, so the engine downloads no image of its own accord;
- `--network none`, so the container has no network;
- `--privileged`, which lifts the engine's usual restrictions on a container;
- `--cpu-shares=256`, a weight that lets an idle host give the build every thread.

`KDOS_JOBS=N` also caps the container with `--cpus`. A rootless engine is given the two CPU flags
only when the cgroup `cpu` controller is delegated to you. Cgroups are the kernel feature that
limits how much of the machine a group of processes may use.

**What the build can see.** The repository is mounted with `build/` writable and `src/`, `fs/`,
`script/`, `ports/`, `docs/`, `testing/`, the `Makefile` and the `Dockerfile` and `LICENSE`
read-only; nothing else in the checkout reaches the build. The current commit and whether the
working tree is dirty are passed in and recorded with each snapshot.

**Who owns the output.** Under a rootful engine your user and group ids are passed in as well.
When the orchestrator exits, whether the build succeeded or failed, it gives ownership of
everything under `build/` back to you, with five exceptions: `build/fs`, the image stage's
`build/image-upper`, `build/image-work` and `build/image-root`, and `build/podman`.

- The first four hold the shipped system's own file owners; see
  [Where the build puts things](#where-the-build-puts-things).
- No step creates `build/podman`, and a container store there has to stay root's, because podman
  refuses a store owned by anyone but the user running it.

Under a rootless engine the ids are passed empty and nothing is handed back: the container's root
is you already.

**The orchestrator.** The orchestrator is
[`kdosbuild`](../06-reference/glossary.md#kdosbuild), the program that runs the phases of the
build in order. `script/kdosbuild.sh` compiles it from `src/devtools/kdosbuild/` at the start of a
build when its sources, flags or compiler changed. On a terminal it first opens a picker. The
picker asks whether to start fresh or restore a snapshot, and whether to write snapshots as it
goes, which it does not unless asked; see
[The startup picker](build-system.md#the-startup-picker). Without a terminal it prints plain lines
instead, so a build can be logged to a file.

Two things to know before the first run:

- **The ISO carries no boxed applications.** A boxed application runs in a
  [box](../06-reference/glossary.md#box), a container of its own. The natively ported
  applications, KDE Gear among them, are in the image. The application
  [catalogue](../06-reference/glossary.md#catalogue)'s boxed applications are not. Each is built by podman on the machine that wants it, from Discover
  ([Applications](../02-user-guide/applications.md)) or with `kdos app install`, and an exported
  set of packs imports offline.
- **The build refuses to overwrite an ISO a virtual machine is using.** QEMU, the program that
  runs the virtual machine, reads the image lazily. Rewriting the image under a running guest
  therefore turns every block the guest has not cached into an I/O error. Shut the guest down
  first, or override with `make build ALLOW_ISO_IN_USE=1`.

The build reads a number of variables, which you can set on the `make` command line, as in the
example after the two tables below. They fall into two groups.

The variables in the first group change how much of the host the build takes, or how much it
rebuilds, and nothing about what it produces:

| Variable | Effect |
|---|---|
| `KDOS_JOBS=N` | The job count for every phase, which is how many compile jobs run at once. It sets `MAKEFLAGS=-jN`, `CMAKE_BUILD_PARALLEL_LEVEL`, `CARGO_BUILD_JOBS` and `-jN` on every ninja call that names no job count. It also puts a `--cpus` cap of N on the build container, no higher than the host's thread count, so cargo and go follow it. Unset, `script/env/common.env` takes the host's thread count clamped to one job per 2 GiB of memory. Under `--port-jobs` it is the size of the jobserver the ports of a level share. Lower it when a large C++ port is OOM-killed, which is the kernel stopping a process because memory ran out |
| `KDOS_CPU_SHARES=N` | The build container's CPU weight, default `256`. It is not a cap. An idle host still gives the build every thread, and the weight only orders the build against other containers and system services |
| `KDOS_CCACHE=0` | Turns off the compiler cache; the default is `1`. With the cache on, CMake ports inside the chroot compile through ccache into `build/ccache`, and a cached object is byte-identical to a compiled one (see [The compiler cache](how-kdos-is-built.md#the-compiler-cache)). `script/chroot/exec.sh` forwards the variable into the chroot |
| `KDOS_PKG_STORE=1` | Turns on the package store; the default is `0`. With the store on, a port whose recipe, environment and dependencies' exact bytes match a package built before is installed from `build/pkgstore` instead of being built, and every package built is stored. `check` builds every hit anyway and logs any difference to `build/logs/pkgstore-check.log`. Use `0` or `check` for a release. See [The package store](../03-architecture/packaging.md#the-package-store) |
| `KDOS_PKG_STORE_MAX=SIZE` | The size `70_image` evicts the store down to, least recently used first. The default is `60G` |
| `KDOS_NO_BINHOST='<reason>'` | Lets one `make build` without `KDOS_MAKE_BINHOST=1` run on a `release/*` branch or a release tag, and prints the reason. Only the `Makefile` reads it |

The [chroot](../06-reference/glossary.md#chroot) these rows mention is how every phase from
`20_selfhost` onwards runs its commands: inside `build/fs`, with that directory as `/`, so that a
build uses the tools earlier phases put there and nothing from the build container. The one
exception is the end of `70_image` under `KDOS_IMAGE=base`, where `/` is an overlay over
`build/fs`, as the `KDOS_IMAGE=full` row below says.

Twelve variables change what the build produces. The `Makefile` passes each one, and
`script/chroot/exec.sh` forwards it into the chroot:

| Variable | Effect |
|---|---|
| `KDOS_IMAGE=full` | Makes the ISO carry every package `build/fs` holds instead of the [base](../03-architecture/packaging.md#the-base-image), which is the default, `KDOS_IMAGE=base`. A full image is the medium for a machine that installs with no network, and for the rig when it needs an application the base leaves out. Under `base` the `70_image` steps from `017_stage.sh` on run in an overlay over `build/fs` that `017_stage.sh` trims to the closure of `ports/base` (see [The image stage](build-system.md#the-image-stage)). Any value but `base` or `full` stops `make build` |
| `KDOS_ISO_SOURCES=1` | Copies the tree onto the ISO under `/sources`, beside `system.sfs` rather than inside it. The copy holds `src/`, `script/`, `fs/`, the `Makefile`, the `Dockerfile`, and `ports/` with every recipe and fetched source but without its dot-directories (the source cache and the compiled helpers). A `SOURCES` stamp gives the port count, the size and the build time. A binhost this build wrote with `KDOS_MAKE_BINHOST=1` goes beside them as `/sources/binhost`, which `kdos update` installs from when it names the medium's release. The image is written as `build/iso-build/kdos-sources.iso`, never over `kdos.iso`, and is many times the size of the live ISO. It is a developer stick and no part of a release |
| `KDOS_ISO_OFFLINE=1` | Writes the [offline media](#the-offline-media) from the finished live ISO and `build/binhost`: `build/iso-build/kdos-full.iso`, the live ISO with every prebuilt package on it, and `build/iso-build/volumes/`, the same packages in archives a FAT32 stick holds. `iso` or `volumes` writes one of them, and the default `0` neither. Needs a binhost of the same build. Any other value stops `make build`, and so does `KDOS_ISO_SOURCES=1` with it, since that run writes no live ISO |
| `KDOS_PACK_KDOS=1` | Also packs the root filesystem as the base pack `kdos`, in `build/kdos-base/kdos.kpack`, and puts it on the ISO under `/packs`. `kdos-box create ports base=pack:kdos` then gives a running KDOS a clean KDOS to build ports in. `build/kdos-base` is deleted at the start of every `100_packs.sh` run, so the only pack there is one this run made. With the flag set and `mkfs.erofs` or `kdos-pack` missing, the step prints a note and makes no pack |
| `KDOS_ISO_COMP=zstd:3` | Compresses `system.sfs` with zstd at level 3 instead of the default level 19. That gives a faster `70_image` and a larger image, which suits the rig and never a release. `xz`, `xz-bcj` (xz with the x86 branch filter) and `zstd:1` to `zstd:22` are accepted; any other value stops `110_iso.sh`. The measured sizes and read speeds are in [The codec](build-system.md#the-codec) |
| `KDOS_ISO_BLOCK=128K` | The squashfs block size of `system.sfs`, `4K` to `1M` in powers of two; empty is `1M`. Any other value stops `110_iso.sh` |
| `KDOS_ISO_GATE=0` | Lets a base ISO larger than `KDOS_ISO_MAX` through, as a developer image. The default `1` fails `110_iso.sh` on such an ISO and prints the [image ledger](build-system.md#the-image-ledger-and-the-size-gate)'s top twenty. A `KDOS_IMAGE=full` ISO is never held to `KDOS_ISO_MAX`. Any value but `0` or `1` stops `make build` |
| `KDOS_ISO_MAX=BYTES` | The release limit the gate enforces, default `2139095040` (2,040 MiB: one GitHub release asset, with 8 MiB to spare under GitHub's 2 GiB). Anything but a positive number stops `make build` |
| `KDOS_ISO_SOURCES_MAX=BYTES` | The limit on a `KDOS_ISO_SOURCES=1` image, which `KDOS_ISO_MAX` does not gate because it is never published. The default `0` sets none; any other limit applies to a base and a full image alike, unless `KDOS_ISO_GATE=0`. Anything but `0` or a positive number stops `make build` |
| `KDOS_MAKE_BINHOST=1` | Keeps every package the build makes and writes them into a signed binhost in `build/binhost/`, which `kpkg binhost` and `kdos update install` install from. It is the release's package repository: every package the base ISO leaves out is installed from it. Each run adds what it built, so a complete binhost needs one `--fresh` build with the flag set. `70_image` fails a run that leaves a port of the tree without its current package there or with one other than the build installed. On a `release/*` branch, or with a release tag on `HEAD`, `make build` refuses to run without it |
| `KDOS_SDK_IMAGE=1` | Ends `70_image` with `115_sdk.sh`, which writes the KDOS SDK container image to `build/sdk/kdos-sdk-<tag>.tar.xz` with its `.sha256`. The image is the closure of `ports/sdk` read from `build/fs`. `xz -dc` it into `docker load` or `podman load` and it is `localhost/kdos-sdk:<tag>`. About 650 MB, and two and a half minutes more. See [The SDK image](build-system.md#the-sdk-image) |
| `KDOS_GIT_TAG=<tag>` | The release the image names, empty by default. Empty takes the one release tag on `HEAD`, a tag named `v<digit>…` (`git tag --points-at HEAD --list 'v[0-9]*'`), lightweight or annotated. An archive tag (`sources-N`, `src-*`, `packs-*`) never names a release, a `HEAD` with several release tags needs this variable to pick one, and `none` builds a tagged commit as an unreleased one. On a clean checkout, untracked files included, `70_image/105_ports.sh` writes the tag into `/ports/TREE` as `version <tag>`, which is how a machine installed from the image finds the release's binhost. `make build` stops before the container starts in three cases: when `HEAD` has several release tags and none is picked, when the tag is not a release tag on `HEAD`, or when it is outside the names `ports/publish --release` accepts. The messages are in [The release tag](build-system.md#the-release-tag) |

For example, `make build KDOS_ISO_SOURCES=1` builds an ISO with the tree's sources on it.

### Container engines and the builder image

This section is for when you want to choose between Docker and Podman, or to build in an image
other than the default.

**The engine.** The build's container, the fetch container, the rig's and the development image's
are all started with the engine `script/lib/engine.sh` names, so they all agree. The accelerated
run targets, `make run-hw` and `make rundisk-hw`, are the exception: `testing/qemu-hw/run.sh` calls
`docker` itself. The script answers a different question for each argument it is given:

| Asked | Answer |
|---|---|
| `script/lib/engine.sh` | `$KDOS_ENGINE` when set; else `docker`, when a real Docker's daemon answers; else `podman`. A `docker` command that is Podman's shim counts as Podman |
| `script/lib/engine.sh rootless` | `1` under rootless Podman or rootless Docker, whose containers run in a user namespace you own |
| `script/lib/engine.sh cpu` | `1` when `--cpus` and `--cpu-shares` take effect: always for a rootful engine, and for a rootless one only with the cgroup `cpu` controller delegated to you |
| `script/lib/engine.sh user` | How a container runs as you: `--user <uid>:<gid>` under a rootful engine, `--userns=keep-id` under rootless Podman, nothing under rootless Docker, whose container root is you |
| `script/lib/engine.sh kvm` | `--device /dev/kvm`, with `--group-add keep-groups` under rootless Podman so the container keeps your `kvm` group; that needs the crun runtime, and under runc only an ACL on `/dev/kvm` naming you lets the container open it |

**The builder image.** `KDOS_BUILDER` chooses the builder image, and every run of it passes
`--pull=never`, so the engine never downloads the image of its own accord:

- **`kdos`, the default.** The KDOS SDK that `ports/sdk.idx` pins. The pin is the file's first
  line that is not blank or a `#` comment, `<sha256> <size> <release> <asset> <ref>`. `<asset>` is
  a release asset of `<release>`, and `<ref>` is the name it loads as, always
  `localhost/kdos-sdk:<tag>`.

  `make sdk-pull` fetches the image in four steps. It downloads the asset into `build/sdk/`,
  deletes it unless its size and SHA-256 are the pin's, decompresses it with `xz` into
  `<engine> load`, and checks the engine now holds `<ref>`. `make build` runs it by itself when
  the engine lacks the image.

  `KDOS_SDK_BASE` replaces the URL release names are joined to
  (`https://github.com/kunaldawn/kdos/releases/download`), so a mirror, or a `file://` directory
  holding `<release>/<asset>`, serves the same pin.

  A tree pins the SDK of the release before it, since an image cannot carry the hash of the commit
  that pins it. The pin for a release is committed after that release is published.
- **`alpine`.** `os-dev`, built from the repository's `Dockerfile` on every `make build`. This is
  the bootstrap from nothing, which trusts no KDOS binary. It is also the other half of the
  cross-check that a build's packages come out the same in either image, all but the three that
  differ between any two builds
  ([Reproducible packages](../03-architecture/packaging.md#reproducible-packages)). A tree whose
  `ports/sdk.idx` pins nothing builds here and prints `ports/sdk.idx pins no KDOS SDK image`.

`KDOS_SDK=<ref>` builds in another SDK the engine already holds, such as one `make sdk-load`
loaded from a local archive; `make build` refuses rather than pull it. `make sdk-shell` opens a
root shell in the builder image with the checkout mounted read-write at `/workspace`.

These four commands show the choices in use:

```sh
make build KDOS_ENGINE=podman                 # rootless Podman
make build KDOS_BUILDER=alpine                # in os-dev, from the Dockerfile
make sdk-load SDK_FILE=build/sdk/kdos-sdk-v0.3.tar.xz
make build KDOS_SDK=localhost/kdos-sdk:v0.3
```

## The phases

A [phase](../06-reference/glossary.md#phase) is one stage of the build. You need the phase names
whenever you tell the build where to resume or which part to run, with options such as
`--continue-from` and `--phases` under [Make targets](#make-targets).

The orchestrator runs thirteen phases, each a directory under `script/phases/`, in sorted order. A
phase can be named by its directory or by its short name, the word after the number:

| Directory | Short name | Title |
|---|---|---|
| `00_cross` | `cross` | Cross Toolchain |
| `10_bootstrap` | `bootstrap` | Base Userland |
| `20_selfhost` | `selfhost` | Self-Hosting Bootstrap |
| `30_foundation` | `foundation` | Build Foundation |
| `31_compilers` | `compilers` | Compilers |
| `40_lang` | `lang` | Languages |
| `41_system` | `system` | System |
| `42_graphics` | `graphics` | Graphics Stack |
| `43_toolkits` | `toolkits` | Toolkits |
| `44_apps` | `apps` | Applications |
| `50_desktop` | `desktop` | Desktop |
| `60_kernel` | `kernel` | Kernel |
| `70_image` | `image` | Image |

The phases come in two kinds:

- `00_cross`, `10_bootstrap` and `70_image` are directories of numbered scripts, run in order.
- The other ten each have a [package list](../06-reference/glossary.md#package-list), a list of
  port names. Such a phase installs the ports its package list names and the dependencies those
  need. From `30_foundation` on, each list names exactly the ports its phase installs;
  `20_selfhost`'s nine names pull in six more.

The numbers leave gaps so that a phase can be added between two others without renaming any. What
each phase contains, and how one runs, is in [The build system](build-system.md#phases).

## Make targets

Everything in this chapter is started from the `Makefile` at the root of the checkout. A target is
the word after `make` that names a job, as `build` is in `make build`. `make help` prints the
targets with a one-line description each. This table says what each one does and what it needs on
your machine; use it to look a target up, and read the notes after it for the variables the
targets take.

| Target | Does | Needs |
|---|---|---|
| `all` | The default target; the same as `build` | |
| `build` | The whole build, in the builder image (`KDOS_BUILDER`; see [Container engines and the builder image](#container-engines-and-the-builder-image)). Runs `check-iso-free` first, and `sdk-pull` when the engine lacks the pinned SDK | A container engine |
| `sdk-pull` | Download the KDOS SDK image `ports/sdk.idx` pins into `build/sdk/`, check its size and SHA-256 against the pin, and load it into the engine | Network, a container engine, `curl`, `sha256sum`, `xz` |
| `sdk-load` | Load a local SDK archive, `SDK_FILE`, into the engine, checked against nothing | A container engine, `xz` |
| `sdk-shell` | A root shell in the builder image, the checkout read-write at `/workspace` | A container engine |
| `fetch` | Fetch every port's sources into `ports/core`, generating vendor bundles the archive lacks. `ports/fetch <port>` narrows it | Network; a container only to generate |
| `fetch-check` | List, offline, every archived source that is missing or fails its hash | A C compiler |
| `updates` | Check every port for a newer upstream release | Network, `curl`, `git`, `cc` |
| `publish` | Upload every source the archive lacks that a recipe names and the upstream branch's recipes do not, or that `ports/sources.idx` does not, each into its shelf's volume `sources-<N>` (or the lowest-numbered volume with room when that one is full); `PORTS` names the ports instead, `PUBLISH_ARGS=--all` takes every recipe | Network, the archive token |
| `publish-dry` | Print what `publish` would upload, under which names and into which volumes | A C compiler |
| `publish-check` | List the sources `publish` would upload, by anonymous requests; `PUBLISH_ARGS=--all` checks every recipe's | Network |
| `publish-plan` | Give every shelf in `ports/shelves` that has no volume one, packing them in sorted order to about 650 assets a volume; never changes an assigned shelf. `PUBLISH_ARGS=--dry-run` only prints the plan | A C compiler |
| `publish-describe` | Rewrite every archive release's title and notes from `ports/sources.idx` | Network, the archive token |
| `publish-rehome` | Move each archived file that is not in its shelf's volume under its `<shelf>--` name there; run it, push the index, and run it again to delete the old copies | Network, the archive token |
| `publish-retire` | Delete every `src-<shelf>` release of the older one-release-per-shelf layout that holds no asset, and its tag; refuse any that still holds assets | Network, the archive token |
| `publish-orphans` | List index entries no recipe names any more | |
| `freeze` | Attach `sources.sha256` for `TAG` to that system release | Network, the archive token |
| `release-image` | Write the slot image of `TAG`, a release tag on `HEAD`, into `build/release/TAG/image`: `script/release-image.sh` over the image stage, as root in the builder image `build` runs in, with no `--prev` | Docker or Podman, the engine that built `build/fs`; a finished build, `build/keys/kdos-release.key` |
| `release-check` | Check that the tree and `build/` are release `TAG`, printing each item that is not; see [Cutting a release](#cutting-a-release) | A C compiler, a finished build |
| `release` | Create or update `TAG`'s system release as a draft: the ISO, `SHA256SUMS`, its signature, `sources.sha256` and the binhost and slot image lanes, and with `PUBLISH_ARGS="--volumes <dir> --full-iso <path>"` the [offline media](#the-offline-media); it refuses a missing lane or a binhost that is not the tag's | Network, the archive token, a finished build |
| `release-publish` | Make `TAG`'s release public and Latest, then check Latest and every release's title and tag | Network, the archive token |
| `audit-release` | Check that published release `TAG` is Latest, sits at its tag and downloads; see [Auditing a published release](#auditing-a-published-release) | Network, no token |
| `snapshots` | List the phase snapshots, compiling `build/.kdosbuild` with your machine's compiler when your compiler did not build it | A C compiler |
| `run` | Boot the ISO in a virtual machine, with `build/kdos.qcow2` attached as a disk. A missing disk is created as a sparse qcow2 of `KDOS_DISK`, 192 GB by default. That is above the install `kinstall` checks the disk against and the least the two A/B slots need, about 30.5 GiB with the default 4 GiB swap and 26.5 GiB with none, so an install to it gets both, with room in each slot for native groups | QEMU, OVMF |
| `rundisk` | Boot `build/kdos.qcow2` instead of the ISO | QEMU, OVMF, an existing disk image |
| `run-hw` | Boot the ISO with hardware-accelerated graphics | Docker, the NVIDIA Container Toolkit |
| `rundisk-hw` | The same, from the disk image | Docker, the NVIDIA Container Toolkit |
| `debug-boot` | Boot the built kernel and initramfs directly, with the serial console on your terminal, for early-boot debugging | QEMU, a finished build |
| `check-iso-free` | Refuse to rewrite an ISO a process has open | `fuser`; without it the check is skipped |
| `check-hw` | Check the accelerated-graphics setup: an error without Docker, warnings without the `nvidia` runtime or `/dev/udmabuf` | |
| `cleandisk` | Replace `build/kdos.qcow2` with a new, empty, sparse disk image of `KDOS_DISK` (192 GB by default) | QEMU |
| `cleanbuild` | Delete everything in `build/` except `snapshots`, `ccache`, `pkgstore`, `keys` and `binhost-key`, and except what only root can remove (see below) | |
| `clean` | Delete everything in `build/` except `keys` and `binhost-key`, and except what only root can remove | |
| `help` | List every target that carries a one-line description; `check-iso-free`, `check-hw` and `need-tag` (the guard the release targets run first) carry none | |
| `check` | Run `preflight`, `selftest`, `docscheck`, `anchorcheck`, `booknav`, `kfscheck`, `sitecheck`, `phaseclosure`, `clicheck`, `defaultscheck`, `xdgcheck`, `lnfcheck`, `aboutcheck`, `atspi-selftest` and `updatecompat` in turn | |
| `preflight`, `selftest`, `docscheck`, `phaseclosure` | Run that check alone; see [Working without a build at all](#working-without-a-build-at-all) | A C compiler for `preflight` and `selftest`; Python 3 for `preflight`, `docscheck` and `phaseclosure` |
| `clicheck` | Prove the command-line check can fail, then hold `kpkg`, `ksvc`, `kdos-pack`, `kdos-appbox`, `kdos-boxsock` and `kdos search` to one convention (help on standard output and exit 0, a usage error on standard error and exit 2), each `kdos update` verb's and `kinstall`'s bash completion to the options its source parses, every bash and zsh completion to the verbs its program has, and the `kdos` subcommands to [The kdos command](../04-programs/kdos-command.md#finding-a-subcommand)'s table. See [Testing](testing.md#clicheckpy) | A C compiler, Python 3; `pkg-config` with `wayland-client` and `wayland-protocols` for `kdos-boxsock` |
| `defaultscheck`, `xdgcheck` | Read every KDOS default for a KDE program back through the XDG configuration cascade against `testing/fixtures/defaultscheck/defaults.tsv`; check that KDOS's defaults stay in `/usr/share/kdos/xdg` and out of `/etc/xdg`. See [Testing](testing.md#the-desktops-defaults) | Python 3; bash |
| `lnfcheck`, `aboutcheck` | Hold the KDOS global themes and desks to what Plasma reads, and prove each of that check's verdicts can fail; prove each verdict of the About-page check can fail, the check itself needing a booted tree. See [Testing](testing.md#the-desktops-defaults) | Python 3; bash |
| `updatecompat` | Check every hold in `ports/holds-v0.3` against its recipe's version, and every port at v0.3's version and release with another recipe against `ports/kept-v0.4`, then run the published v0.3 update client against the release candidate in `build/rc` that `testing/rclanes.sh` writes. With none it passes when those hold and says the client was not run, so that pass is no evidence about the v0.3 client (`UPDATECOMPAT_ARGS` reaches it). See [Testing](testing.md#updatecompatsh) | A C compiler, `fakeroot` or root, `xorriso`, `unsquashfs`, Python 3, the published v0.3 ISO and `PACKAGES` |
| `plasmatest` | The Qt half of the checks: build every KDOS Qt port with its QtTest suites, load its plugins, install its Plasma packages into a scratch root and lint its QML (`PLASMATEST_ARGS` reaches it, e.g. `--selftest`). Not part of `check`; it refuses on a host without the tools. See [Testing](testing.md#plasmatestsh) | The development image: `testing/devdeps-image.sh plasmatest` |
| `anchorcheck`, `booknav`, `kfscheck` | Check every `#fragment` link in both books and the port notes; every chapter footer and *KDOS from Scratch*'s contents; that book's port notes, includes, patch headers, kernel option table and recipe stamp against the tree, and that its whole source generates without a warning (`KFSCHECK_ARGS` reaches it, e.g. `--strict`). See [Testing](testing.md#kfscheckpy) | Python 3 |
| `booknav-write` | Rewrite every chapter footer of both books, and *KDOS from Scratch*'s contents | Python 3 |
| `selftest-asan` | `selftest` compiled with `SELFTEST_CC`, by default AddressSanitizer and UBSan | A compiler with the sanitizers |
| `depdrift` | Read `build/fs` for undeclared same-phase link dependencies; advisory | Read access to `build/fs`: a container or root; Python 3 |
| `debuginfo` | Fail when `build/fs` ships more than 1 MiB of DWARF outside the allowlist (ghc's `-debug` runtimes); lists it by package | Read access to `build/fs`; Python 3 |
| `unowned` | List the files in `build/fs` no package and no `fs/` path provides | Read access to `build/fs`; Python 3 |
| `linkcheck`, `entrycheck` | Fail on an undeclared `DT_NEEDED` owner, an interpreter that does not resolve or OpenSSL 3 and 4 in one process; or on a dangling link, a dead desktop or D-Bus `Exec=`, a missing `Icon=` or udev program. `70_image` runs both and stops on a failure | Read access to `build/fs`; Python 3 |
| `netnames` | Fail when `build/fs`'s eudev, under this checkout's `fs/etc/udev`, gives a network interface a name other than the one [Network interface names](../02-user-guide/administration.md#network-interface-names) states. See [Testing](testing.md#network-interface-names) | A container engine and the builder image |
| `book` | Render *KDOS from Scratch* into `build/kfs`: the HTML book under `html/`, `kfs.pdf` and `kfs-html.tar.zst`. Every package page is generated from its recipe on each run. About two minutes | Python 3; pandoc and typst, by default the ones in `BUILDFS` |
| `book-data` | Rewrite the book's committed snapshot, `docs/kfs/data`, from `BUILDFS`'s package database and `build/snapshots/timings.json`, with the recipe stamp beside it | Python 3; read access to a built tree's `var/lib/kpkg/db` |
| `book-stamp` | Rewrite the book's recipe stamp, `docs/kfs/data/recipes.stamp`, alone, from the checkout | Python 3 |
| `site` | Write `README.md` and kdos.dev's pages, into `SITE_OUT` (`build/site`), from `site/`; see [Rebuilding one thing](#rebuilding-one-thing) | Python 3 |
| `sitecheck` | Fail, printing the difference, when `README.md` is not what `site` would write. See [Testing](testing.md#sitecheck) | Python 3 |
| `quick` | The fast loop: rebuild the ports named by `QUICK` and patch them into a booted ISO; `QUICK_ARGS` reaches the rig | A container engine, `/dev/kvm`, the rig image, a finished ISO |
| `session-probe` | Boot the ISO on the rig, measure the time to the Plasma panel and the idle memory (`testing/session-cost.sh`, given `SESSION_ARGS`), then check the session is whole (`testing/plasma-probe.sh`, given `PROBE_ARGS`) | A container engine, `/dev/kvm`, the rig image, a finished ISO |
| `shots` | Boot the ISO and photograph the desktop, Kickoff, KRunner and the Overview into `build/shots` | The same |
| `atspi`, `atspi-selftest` | Dump every KDOS surface's accessibility tree on the booted ISO and compare it with its golden (`ATSPI_ARGS=--update` writes the goldens); the dump format and the gate on fixtures, and that every surface file loads, with no ISO. See [Testing](testing.md#goldens) | The same for `atspi`; Python 3 for `atspi-selftest` |
| `rig-image`, `devdeps-image` | Build the rig container, or the development container and run `testing/selftest.sh` in it (`testing/devdeps-image.sh plasmatest` runs the Qt suite there instead) | A container engine, network once |

Every archive target except `publish-retire`, and also `freeze`, `release`, `release-publish` and
`release-check`, compiles the recipe reader first, so each needs a C compiler as well.

**What the cleans leave behind.** Both cleans, `cleanbuild` and `clean`, run on your machine as
your user. `build/fs` is owned by root, so they cannot remove it, and the target ignores the
failure. After `make clean` the old root filesystem is therefore still there, and the next build
runs on it. To remove it, delete it from a container, or as root. This command does it from a
container:

```sh
docker run --rm --pull=never -v "$PWD/build:/b" "$(script/lib/sdk.sh builder)" rm -rf /b/fs
```

`script/lib/sdk.sh builder` prints the builder image `make build` runs in, pulling or building
it first if the engine lacks it. Under rootless Podman, `podman unshare rm -rf build/fs` does the
same with no container.

**Passing arguments.** Several targets hand a variable's value to the program they run. Arguments
reach the orchestrator through `BUILD_ARGS` and the version checker through `PORTUP_ARGS`:

```sh
make build BUILD_ARGS="--continue-from 41_system"
make updates PORTUP_ARGS="--check curl"
```

The archive targets work on the [source archive](../06-reference/glossary.md#source-archive), the
store of every upstream source file the recipes name. They take three variables:

- `PORTS`, a space-separated port list;
- `PUBLISH_ARGS`, passed to `ports/publish` unchanged;
- `TAG`, the system tag `freeze` and the release targets act on.

For example:

```sh
make publish PORTS="zstd lz4"
make release TAG=v0.3 PUBLISH_ARGS=--dry-run
```

**The book targets.** `book` and `book-data` work on *KDOS from Scratch*, the second book. Both
take `BUILDFS`, the built tree they read, `build/fs` by default:

- `book-data` reads its package database.
- `book` reads the same database for the full file list of each installed package. By default it
  renders with the pandoc and typst that tree carries, run through its own loader
  (`$(BUILDFS)/usr/lib/libc.so --library-path $(BUILDFS)/usr/lib`), so the book is made by KDOS's
  own binaries on any Linux host.

Four more variables change how `book` renders:

- `KFS_PANDOC` and `KFS_TYPST` replace either program with any command, such as a host's own.
- `KFSGEN_ARGS` is passed to `kfsgen.py`. kdos.dev's render gives it
  `--kdos-book https://kdos.dev/book/`, which sends the book's links into the KDOS book to the
  site's copy instead of GitHub.
- `KFSRENDER_ARGS` is passed to `kfsrender.py`. kdos.dev's render gives it
  `--home https://kdos.dev/`, a link to the homepage in every page's top bar.

For example:

```sh
make book BUILDFS=../kdos/build/fs
make book KFS_PANDOC=pandoc KFS_TYPST=typst
make book KFSGEN_ARGS="--kdos-book https://kdos.dev/book/" \
    KFSRENDER_ARGS="--home https://kdos.dev/"
make book-data                     # after a build
make book-stamp                    # after any change that stales the stamp; no built tree
```

**The recipe stamp.** The stamp lets a check tell whether the tree has changed since the stamp was
written. `docs/kfs/data/recipes.stamp` holds one hash, a fingerprint, computed over all of these:

- every port's recipe hash and `kfs.md`;
- the phase lists and environments;
- the `00_cross` and `10_bootstrap` step scripts;
- `ports/shelves`, `ports/sources.idx` and `testing/optdeps.py`;
- `fs/etc/os-release` (whose `VERSION` is on the title page);
- every file a page of the book includes.

[kfscheck.py](testing.md#kfscheckpy) fails while the stamp is not this tree's. The two ports that
link a book under `docs/`, `kdos-doc` and `kdos-kfs`, are left out: their own hashes cover those
books, and `kdos-kfs`'s covers the stamp itself.

A change to any of these files therefore needs `book-stamp` even when no port was built. That
includes every `ports/publish` that adds a line to `ports/sources.idx`. The rewritten stamp is
what rebuilds `kdos-kfs`, since none of those files is in its own recipe hash. A port whose
snapshot version is not its recipe's renders with a note naming the version the snapshot was taken
from.

**Orchestrator options.** These go inside `BUILD_ARGS`. The ones used most often are in this
table; the full list is in [The build system](build-system.md#flags):

| Option | Effect |
|---|---|
| `--fresh` | Skip the startup picker and run every phase on the existing tree |
| `--restore PHASE` | Restore a snapshot and continue after it (`PHASE` is a name, a directory, a 1-based index or `latest`) |
| `--continue-from PHASE` | Resume at `PHASE` on the existing tree, restoring nothing |
| `--phases LIST` | Run only these phases |
| `--steps LIST` | Run only these scripts, each written `PHASE:script.sh` |
| `--rebuild LIST` | Rebuild these ports even though they are installed |
| `--snapshot` | Write a snapshot of each phase as it completes; off by default |
| `--full-snapshots` | Write every snapshot as a whole tree, never as a layer on the one before |
| `--port-jobs N` | Build up to `N` ports of a package phase at once, by dependency level; 1, the default, builds one at a time |
| `--plain`, `--json` | No interface: plain lines, or one JSON object per event |

**Building ports side by side.** By default the build builds one port at a time.
`make build BUILD_ARGS="--port-jobs 3"` runs each package phase level by level instead:

- A level is the set of ports whose dependencies are all installed. Those ports build together.
- They take their jobs from one jobserver of `KDOS_JOBS` slots, so a port left building alone
  uses them all. A jobserver is a shared pool of job slots that several builds draw from.
- One commit step then installs the level in the serial order.

What each port builds against is decided by the tree, not by timing, so the result matches a
serial build as long as every recipe declares its dependencies.

The option pays where a phase has many ports too small to use every CPU, the configure, install
and packaging time of a userland phase above all. A phase ruled by one large port gains little.

2 or 3 is the useful range. Each running port has its own compilers and linkers, and a new port
starts beside running ones only while a quarter of the memory is free. On a machine with little
memory to spare, lower `KDOS_JOBS` as well or leave it at 1. How a level is built, and what a
failure in one does, is in
[Building a package phase by level](build-system.md#building-a-package-phase-by-level).

**The exit status of `make updates`.** `ports/update --check` (and `--revdeps`) exits 1 when it
finds an update, so `make updates` treats status 1 as success and fails only on status 2 or
higher.

## Running the result

```sh
make run          # plain graphics: KWin on software GL, Phosphor mode refused
make run-hw       # accelerated: KWin on the host GPU, Phosphor mode available
```

Once a build has finished, these two commands boot the ISO in a virtual machine so you can use the
system you built. The machine inside is called the guest, and your own machine the host. The two
commands differ in how the guest draws its screen.

**Plain graphics.** `make run` uses a plain virtual display (`virtio-vga` with QEMU's GTK window).
On it [KWin](../06-reference/glossary.md#kwin), the program that draws the desktop's windows,
composites with OpenGL on llvmpipe, Mesa's software rasteriser. A software rasteriser draws with
the CPU instead of a graphics card. Everything in the session works there except an effect that
refuses software rendering. Phosphor mode's full-screen CRT effect, `kdos_crt`, is one that does: a pass over every
pixel of every frame would be the whole budget of a software renderer. Turning Phosphor mode on
there is refused before anything is changed, with
`phosphor mode needs GPU rendering (this session renders in software)`.

**Accelerated graphics.** `make run-hw` runs a containerised QEMU 10 with GPU-accelerated graphics
(virgl) through `testing/qemu-hw/run.sh`. On it KWin composites on the host's GPU and the effect
loads. [Phosphor mode](../03-architecture/design-language.md) is the look the effect belongs to.

**What the guest is given.** `make run` and `make rundisk` set the virtual machine up the same
way:

- 4 GB of memory and as many CPUs as your machine has;
- the serial console on your terminal, so the guest's console text prints where you ran `make`;
- QEMU's user-mode networking.

`make run` also attaches a USB tablet, so the pointer tracks the window without being grabbed.
Every run target asks `testing/qemu-audio.sh` for a sound card. The script probes which audio
backend the local QEMU can use. It adds an Intel HDA controller when there is one, or nothing when
the host cannot play sound.

**The screen size.** All run targets come up at 1920x1080. `KDOS_RES` changes that:

```sh
make run KDOS_RES=2560x1440
```

The variable is needed because KDOS never asks for a display mode. KWin and the login screen take
the one the virtual screen says it prefers. For QEMU's virtio GPU that is whatever its `xres` and
`yres` properties say. Left unset they default to 1280x800, at which Plasma sizes its panel,
Kickoff and its windows for a screen no 1080p machine has.

`KDOS_RES` sets those two properties, and the `Makefile` passes it to `testing/qemu-hw/run.sh`.
`testing/vnc-shot.py` sets the same properties from its own `--size` (whose default is 1280x800).

The accelerated run scales the picture to fit its window instead of resizing the guest
(`zoom-to-fit=on`). Otherwise QEMU's window would report its own size to the guest, and the session
would follow whatever size the window happened to open at. `KDOS_QEMU_DISPLAY` overrides the display
option:

- `KDOS_QEMU_DISPLAY=gtk,gl=es` makes the guest follow the window;
- `KDOS_QEMU_DISPLAY=egl-headless` runs with no window at all.

**Debugging an early boot.** Under `make debug-boot`, QEMU loads the kernel itself, with no boot
loader in between: the target boots `build/fs/boot/vmlinuz-kdos` and
`build/fs/boot/initramfs.cpio.gz` directly. The first file is the kernel. The second is the
[initramfs](../06-reference/glossary.md#initramfs), the small filesystem the kernel starts from
before the real one is mounted. The ISO is attached, and the kernel's console is on both the
screen and the serial port (`-serial stdio`), so the serial console prints in your terminal.

The kernel command line carries `quiet loglevel=3`, the same as the default Limine entry, so only
kernel messages at error level or above appear there. Limine is the boot loader, the program that
shows the boot menu and loads the kernel. For every kernel message, boot the
`KDOS Live (verbose)` entry from the Limine menu under `make run`, or edit the `-append` line of
the `debug-boot` target. The target uses no KVM and no firmware.

## Where the build puts things

Everything the build writes goes under `build/`, and a few tools keep helpers and data under
`ports/`. Look here when you want to find a log, free some disk space, or learn what a directory
you came across is for. Each row of the first table names a path, what it holds, and what to know
about it.

| Path | Holds | Notes |
|---|---|---|
| `build/fs` | The target root filesystem | Owned by root on purpose; see below |
| `build/iso-build/kdos.iso` | The ISO | |
| `build/logs/<phase>/` | One log per step | The first thing to read when a build fails |
| `build/logs/chroot.log` | Warnings from `script/chroot/exec.sh`: a cgroup tree it could not bind read-only, an open-files limit it could not raise | |
| `build/snapshots/<phase>/` | Phase snapshots | Kept by `cleanbuild` |
| `build/snapshots/.held/<phase>@<id>/` | Snapshots replaced or deleted while later snapshots still layer on them | Deleted by the orchestrator once nothing needs them |
| `build/snapshots/timings.json` | The seconds each step and phase last took when it did its work, and the machine that measured each | Merged on every step, so a partial run keeps the figures it did not measure. Kept by `cleanbuild`. See [Step timings](build-system.md#step-timings) |
| `build/.snap-lineage/` | One index per snapshot path, describing the tree as the last snapshot or restore left it; the next snapshot is a layer of the difference | Removed by `cleanbuild`, which makes the next snapshot full |
| `build/ccache/` | The compiler cache CMake ports compile through, up to 20 GB | Kept by `cleanbuild`, removed by `clean`. Root's while a build runs and after a killed one, when it is removed from a container; a build that exits hands it back |
| `build/jobserver` | The job-slot FIFO the ports of a level share under `--port-jobs`, holding `KDOS_JOBS` − 1 tokens | Made when the first package phase under `--port-jobs` starts, replacing one a killed run left |
| `build/pkgstore/` | The package store, `<key[0:2]>/<key>/` holding one package and its `META`, up to `KDOS_PKG_STORE_MAX` | Written only with `KDOS_PKG_STORE` on. Kept by `cleanbuild`, removed by `clean` |
| `build/kfs/` | *KDOS from Scratch* as `make book` renders it: `src/` the generated Markdown, `html/`, `kfs.pdf`, `kfs-html.tar.zst` | Rewritten on every `make book`; nothing in it is committed |
| `build/logs/pkgstore-check.log` | What `KDOS_PKG_STORE=check` found: one line per port whose rebuild differed from its stored package, then the members that differ | See [Testing](testing.md#reading-pkgstore-checklog) |
| `build/mark/` | The early phases' "already done" markers | See [Building from scratch](#building-from-scratch) |
| `build/cross/` | The cross toolchain (binutils and GCC for `x86_64-kdos-linux-musl`) that the first two phases compile with | |
| `build/tmp/` | Scratch space for the early phases | Emptied at the start of every step of those phases |
| `build/keys/` | Signing keys: `kdos-release.key` and `kdos-release.pub`, which `ports/publish --release` signs a release's `SHA256SUMS` with, and `linux-module-signing.pem`, which signs every kernel module | Kept by both cleans. `kpkg keygen build/keys/kdos-release` writes the release key, once; the `linux` port writes the module-signing key the first time it builds without one |
| `build/kdos.qcow2` | The virtual machine's disk | Created by `make run` |
| `build/sdk/` | The KDOS SDK archive `make sdk-pull` downloaded, `kdos-sdk-<tag>.tar.xz`, kept so a second pull of the same pin only loads it; `.part` while a download runs | Removed by both cleans; the next pull downloads it again |
| `build/.kdosbuild` | The compiled orchestrator, with `build/.kdosbuild.sum` beside it | Recompiled at the start of a build when its sources, flags or compiler changed |
| `build/.devplan.json` | The build plan in force | |
| `build/kdos-base/` | The base pack, with `KDOS_PACK_KDOS=1` | |
| `build/binhost/` | The signed binhost, with `KDOS_MAKE_BINHOST=1` | Each run adds what it built and keeps the current packages earlier runs added; superseded ones are moved to `build/binhost-superseded/` |
| `build/binhost-superseded/` | The package files, with their `.sig`, that `70_image/010_binhost.sh` moves out of `build/binhost/` because their index stanza has an empty `E:` (a superseded release, or a port the tree has no recipe for); the step names each in its log, and one moved back into `build/binhost/` is indexed again on the next run | Each binhost run adds to it; nothing reads it |
| `build/binhost-key/` | `kdos-binhost.key`, which signs the binhost's index, made on the first `KDOS_MAKE_BINHOST=1` run, and its `.pub` | Kept by both cleans, so every later binhost is signed with the same key |
| `build/sdk/` | `kdos-sdk-<tag>.tar.xz` and its `.sha256`, the SDK image, with `KDOS_SDK_IMAGE=1` | Each run replaces its own tag's image and keeps other tags' |
| `build/image-ports/` | The recipe-only ports tree `70_image/105_ports.sh` stages, which `110_iso.sh` appends to `system.sfs` as `/ports` and `script/release-image.sh --upper` lays over the stage | Rewritten by every image build |
| `build/image-upper/` | The image stage's upper layer over `build/fs`: every change the `70_image` steps from `017_stage.sh` on made, the whiteouts of the packages the base leaves out among them | Emptied each time `017_stage.sh` starts. Root's, like `build/fs`, and never handed back. See [The image stage](build-system.md#the-image-stage) |
| `build/image-work/` | The overlay's work directory | Emptied with `build/image-upper` |
| `build/image-root/` | The mount point of the stage, the root each step from `017_stage.sh` on is chrooted in and `110_iso.sh` squashes | Mounted only inside a build's own chroot entries; empty from your machine |
| `build/image-stage.ok` | Written when `017_stage.sh` has trimmed the stage | Deleted when `017_stage.sh` starts; a later `70_image` step refuses to run without it |
| `build/fetch-home` | The fetch container's home and toolchain caches, and the recipe reader each fetch image compiles, in `sdk/` and `debian/` | Written as your user |
| `build/freeze/` | `sources-<tag>.sha256`, written by `ports/publish --freeze` | |
| `build/release/<tag>/` | What `ports/publish --release` uploads besides the ISO: `SHA256SUMS`, `SHA256SUMS.sig`, `kdos-release.pub`, `sources.sha256`, `kdos-ports.tar.xz`, `kdos-update.idx` and their signatures, and the notes; and `image/`, the slot image `script/release-image.sh` writes | The ISO's parts are cut here and deleted when the run ends; each run clears the files and keeps `image/` |

Git ignores `build/` in its entirety.

Some tools keep compiled helpers and data under `ports/`. Git ignores all of these too:

| Path | Holds |
|---|---|
| `ports/.srccache/` | The source cache. Plain data; survives both cleans |
| `ports/.kpkgbin/` | The recipe reader `ports/fetch` and `ports/publish` compile, recompiled whenever its sources are newer than the binary |
| `ports/.portup` | The version checker `ports/update` compiles, recompiled when a `.c` or `.h` file under `src/devtools/kdos-portup/` or the three libraries it links (`libkbase`, `libkpkg`, `libkbuild`) is newer than the binary |
| `ports/.portup-tools/` | The version checker's own copy of the recipe reader, compiled when missing or when it cannot run; a change to its sources does not trigger it |
| `ports/.update-cache.json` | The version checker's results, kept for 24 hours |

**Switching between a container and your machine.** The compiled helpers in that table depend on
a C library, the library through which a compiled program reaches the kernel. They are compiled
against whichever C library ran them last: [musl](../06-reference/glossary.md#musl) in an Alpine
container, usually glibc on your machine. A binary built against one cannot run under the other,
and the failure does not say so:

- `ports/fetch` and `ports/publish` report every recipe as unreadable
  (`cannot read its kpkgbuild`, `kpkg cannot read its recipe`);
- `ports/update` fails to start its checker with the shell's `No such file or directory`.

The version checker's own recipe reader under `ports/.portup-tools` is tested before each use and
rebuilt when it exits with status 127, so it recovers from a C-library switch by itself. The other
two do not.

Two commands leave these helpers alone. `make build` mounts `ports/` read-only, and `make fetch`'s
container keeps its own recipe reader under `build/fetch-home`, so neither touches them. Running
`ports/update`, `ports/fetch` or `ports/publish` yourself inside a container that mounts the
repository read-write does touch them, for example in any Alpine-based development container.
After such a run, delete `ports/.portup`, `ports/.portup-tools` and `ports/.kpkgbin`, and let the
next run recompile them. A container that runs as root leaves those paths owned by root, so remove
them from a container rather than with `sudo`. The source cache, `ports/.srccache`, is plain data
and does not need clearing.

**Why `build/fs` belongs to root.** `build/fs` is deliberately not handed back to your user, and
neither are the image stage's layers, which hold the same files. Changing ownership across that
tree would do two kinds of damage:

- It would clear every setuid bit. A setuid bit is a file permission that makes a program run with
  the rights of the file's owner, whoever starts it. Two cases show the cost. One is pam_unix's
  password checker `unix_chkpwd`, without which the lock screen and the login refuse every
  password. The other is the two user-namespace mapping helpers, without which no container can
  start.
- It would leave the account and privilege files owned by an ordinary user.

Reading `build/fs` from your machine therefore needs a container or root.

## Where sources come from

A recipe names the upstream files its port is built from, and git does not carry them. This
section says where those files are kept, how `make fetch` finds each one, and which variables
change that. Read it when a fetch fails, when a recipe of yours names a new source, or when the
pre-push check refuses a push.

**The archive.** Every source file that git does not carry is stored in the repository
`kunaldawn/kdos` as a release asset, a file attached to a release on GitHub. The archive is a run
of numbered volumes:

- Each volume is a release. The releases are tagged `sources-1`, `sources-2` and on, each titled
  `Sources N: <first shelf> … <last shelf>` after the shelves it holds. A
  [shelf](../06-reference/glossary.md#shelf) is the subject directory a port is filed under.
- The second field of a shelf's line in `ports/shelves` is its volume.
- A volume holds the files of its shelves as `<shelf>--<file>`. A file only old history names is
  `attic--<file>` in the highest volume.
- These releases are pre-releases and never the latest release, so the repository's latest release
  is always a KDOS system release.

**The index.** The committed file `ports/sources.idx` says which release and which asset hold each
hash. It has one line per file, sorted by hash, after a header whose first line is
`# kdos-sources-index 2`. A line looks like this:

```text
8dadd7d2536a314f982ad05a651b713f426bf7d02cc2c76cffb9796f2218e6c5 sources-3 net-libs--curl-8.23.0.tar.xz curl/curl-8.23.0.tar.xz
```

so that file's address is

```text
https://github.com/kunaldawn/kdos/releases/download/sources-3/net-libs--curl-8.23.0.tar.xz
```

The fields of a line after the hash are:

- **The second field is the volume.** It is the shelf's own unless that volume was full when the
  file was stored; the file then went to the lowest-numbered volume with room, or opened the next
  one. A line whose tag is `src-<shelf>` names a file still in the older layout of one release per
  shelf; it fetches the same way until `ports/publish --rehome` moves it.
- **The third field is the name GitHub stored**, which is what the address uses.
- **The fourth is the file's own name.**

The asset name is `<shelf>--<file>`. It differs further in two cases:

- GitHub rewrote a character outside `[A-Za-z0-9._-]`. Each such character becomes `.` and a run
  of dots becomes one, so `libsigc++2` is stored as `libsigc.2`.
- That name was already taken in the volume, and the file was stored as `<shelf>--<port>--<file>`
  or `<shelf>--<port>--<hash12>--<file>`.

A file larger than 1900 MiB is stored in parts, `<asset>.part01` … `<asset>.partNN`, each under
GitHub's 2 GiB limit per asset. Its line ends in `parts=<N>:<h1>,…,<hN>`, the hash of each part in
order.

**A name is only an address.** The hash a recipe names and the digest GitHub computes for the
asset are the same string, so a file that verifies is the file the recipe meant, whichever route
it came by.

The archive is append-only by default: an asset whose digest matches its index line is never
replaced or deleted. An old checkout can therefore still find the exact bytes it was written
against after upstream has moved on or gone. There are two deliberate exceptions:

- `ports/publish --rehome` moves a file to the volume and name of the shelf its port now sits on.
  It deletes the old copy only after an index naming the new one is pushed.
- `ports/publish --orphans --prune=yes-delete` deletes files no current recipe and no recipe at
  any `v*` tag names.

Each volume's notes on GitHub hold a section per shelf: its description, then a table of every
file of that shelf the volume holds, with links. A file can therefore also be found by browsing
the Releases page.

`ports/srclib.sh` holds this addressing. `ports/fetch`, `ports/publish` and the pre-push hook all
read it from there, so the three cannot disagree about where a hash lives. An index whose first
line is not the format-2 header is not read at all: `ports/fetch` warns once and goes upstream for
everything.

**How a file is found.** `ports/fetch` is the script `make fetch` runs. It resolves each file a
`sha256 =` line names, other than files git tracks itself (such as patches). It tries these
locations in order and stops at the first copy that verifies, that is, whose contents hash to the
value on that line:

| | Location |
|---|---|
| 1 | The port directory: a file already there |
| 2 | The cache, `ports/.srccache/sha256-XX/<hash>` (`XX` is the hash's first two hex digits) |
| 3 | The archive, `$KDOS_SOURCES_BASE/<tag>/<asset>` from the hash's line in `ports/sources.idx`; for a file in parts, every part, each checked against its own hash and then joined and checked as a whole. A hash the index does not name skips this step |
| 4 | The recipe's `source =` URL for that file |
| 5 | Generation, only for the port's own `<name>-vendor-<version>.tar.xz` |

A copy that fails its hash, or is empty, is removed and the next location is tried. If the archive
cannot be reached, the fetch falls through to upstream. The archive is asked before upstream because
it does not disappear when an upstream host does.

**The cache.** The cache is what lets a second fetch, or a switch of branch, download nothing
already fetched. It works like this:

- Every copy that verifies is entered into the cache, and the port directory holds the same file.
- Both are hard links when the cache and the checkout share a filesystem, so the cache costs no
  extra space. Otherwise each is a copy, so a cache on another disk holds a second copy of every
  source.
- A cache entry whose bytes do not hash to its name is deleted rather than served.
- The cache holds each file under its hash. It is split into `sha256-XX/` directories by the first
  two hex digits only to keep each directory small.
- Git ignores it and it survives `make clean`. Deleting it costs a full re-download and nothing
  else.
- It belongs to one checkout. A second checkout or a fresh clone starts with an empty cache unless
  `KDOS_SRCCACHE` points both at a shared path, or unless it is fetched with `ports/fetch
  --tree <dir>` from a checkout that already has the cache.

**Unhashed files.** A file named by a recipe with no hash yet (for example, just after bumping
`version =`) is downloaded from upstream only, with a warning, and never from the archive or the
cache. `KDOS_ALLOW_UNVERIFIED=1` silences the warning. A vendor bundle with no hash is generated.

**Leftover archives.** Git does not track source files, so a pull or branch switch that moves a
port to another version leaves the old file in the port directory. No build reads it. It would
still rebuild the port, because the
[recipe hash](../03-architecture/packaging.md#e--the-recipe-hash) covers every file beside a recipe
that no `sha256 =` line names. The recipe hash is a fingerprint of a port's recipe: when it
changes, the port is rebuilt. What happens to the leftover file depends on whether it is a hard
link into the cache:

- When it is a hard link to its own entry in `ports/.srccache`, the next `make fetch` removes it,
  and the cache keeps the bytes. `make fetch-check` lists it.
- A copy with no link into the cache is left where it is, because it may be the only copy on the
  machine. `testing/preflight.sh` lists it as a stale fetched archive.

See [Archives preflight accepts](writing-ports.md#archives-preflight-accepts).

**Interrupted downloads.** A download goes to `<file>.part` and is renamed into place only once it
verifies. The next run resumes the partial file. If a resumed download fails its hash, it is fetched
once more from the beginning from the same URL before the next location is tried, because the
partial file may have held the start of different bytes.

**Vendor bundles.** Ports written in Rust, Go, Node, Python and Haskell build offline from a *vendor
bundle*: a tarball of their dependencies, generated by the language's own package manager.

- For Rust, Go, Node and Haskell that toolchain is the version this tree compiles with.
- Python bundles are resolved by the `python3` and `pip` of the fetch image: the tree's own in the
  KDOS SDK, Debian's in `kdos-fetch`.

A recipe asks for a bundle with `vendoring =` (`rust`, `go`, `node`, `haskell` or `python`) or with
`pypackages =`. In the current tree 81 recipes use `rust`, 39 `go`, 43 `python`, 4 `haskell` and
2 `node`, and one more asks for a Python bundle with `pypackages =` alone.

**The two passes.** A default `make fetch` runs in two passes. In the first, your machine resolves
everything it can from the first four locations with `curl` and `sha256sum`. In the second, only a
port whose vendor bundle is still missing is handed to a container, which generates it. A clone
whose archive is complete starts no container. A port missing any other file is not handed over,
because its bundle cannot be generated without its source; it fails on your machine.

**The fetch container.** Which image the container runs depends on the toolchain versions the
pinned SDK carries:

- It is the KDOS SDK that `ports/sdk.idx` pins when the SDK's `io.kdos.toolchain.rust`, `.go`,
  `.node`, `.ghc` and `.cabal` labels equal the versions of the `rust`, `go`, `nodejs`, `ghc` and
  `cabal-install` recipes. `ports/fetch` pulls it first if the engine lacks it.
- Otherwise it is `kdos-fetch`, built from `ports/Containerfile.fetch` on Debian trixie with those
  versions. That is also what no pin, a pin listed in `FETCH_DEBIAN_PINS` in `ports/fetch`
  (`sdk-v0.2`) and `KDOS_FETCH_BUILDER=debian` give.

A tree tagged for a release pins the SDK of the release before it, whose toolchains are older.
Under any other pin, a label that differs stops the fetch and names each difference.

The container runs with host networking and as you (`--user` under a rootful engine,
`--userns=keep-id` under rootless Podman), so everything it writes is yours. Its home directory
and each toolchain's cache live in `build/fetch-home`, and the recipe reader each image compiles
in `build/fetch-home/sdk/` or `build/fetch-home/debian/`.

A generated bundle is held to its recipe hash like a download. Bundles are built reproducibly
(sorted names, a fixed timestamp, owner 0, `xz -9 -T1`), so the same inputs give the same bytes.

**Running `ports/fetch` yourself.** The script takes these forms:

| Command | Does |
|---|---|
| `ports/fetch [port…]` | Fetch every port, or only the named ones |
| `ports/fetch --check [port…]` | Offline: list each archived file that is missing or fails its hash, and each recipe that cannot be read; exit 1 if any. `make fetch-check` runs it over every port |
| `ports/fetch --tree <dir> [port…]` | Fetch for the `ports/core` of another checkout `<dir>`, using this tree's archive logic, recipe reader, cache and index. Never generates a vendor bundle |

A port is always named by its bare name, never by its shelf: `ports/fetch pv` fetches
`ports/core/cli/pv`. A named port that does not exist fails the run, in every mode, so a typo is not
mistaken for a port whose sources are all in place. `ports/publish <port>` behaves the same way.

**Fetching for another checkout.** A checkout with no `ports/srclib.sh` cannot fetch from the
archive by itself. This tree's `ports/fetch` cannot be copied into it either, because it needs
`srclib.sh` beside it. Fetch for it from a checkout that has one instead:

```sh
ports/fetch --tree ../other-checkout
```

This works because the newest `ports/sources.idx` names every file an older checkout's recipes can
ask for, wherever it now sits. The one exception is a file pruned as an orphan, which comes from
upstream. In this mode, a file the other checkout tracks through a Git LFS filter counts as an
archive to fetch, because without LFS its working copy is only a pointer.

**Variables.** These variables change where the fetch looks and how it runs:

| Variable | Default | Effect |
|---|---|---|
| `KDOS_SOURCES_REPO` | `kunaldawn/kdos` | The archive repository |
| `KDOS_SOURCES_BASE` | `https://github.com/$KDOS_SOURCES_REPO/releases/download` | The archive's download base. Set it empty to use upstream only. A path with no scheme is a directory laid out as `<dir>/<tag>/<asset>`, such as a copy of the archive on a disk; `ports/fetch` reads it, and `ports/publish` and the pre-push hook refuse it, since it cannot show what is published |
| `KDOS_SOURCES_INDEX` | `ports/sources.idx` | The index to read |
| `KDOS_SRCCACHE` | `ports/.srccache` | The cache. A path outside the repository is mounted into the fetch container |
| `KDOS_FETCH_HOST` | unset | `1`: one pass on your machine, generating vendor bundles with its own toolchains |
| `FETCH_JOBS` | `8` under `make`, `1` for `ports/fetch` alone | How many ports `ports/fetch` works on at once, `--check` included; `make fetch` and `make fetch-check` pass it through. Above 1, each port's lines print together when it finishes, and a run that generates vendor bundles still generates them one at a time |
| `KDOS_ALLOW_UNVERIFIED` | unset | `1`: no warning for a file its recipe gives no hash |
| `KDOS_ENGINE` | `script/lib/engine.sh`'s choice | The container engine for generating vendor bundles |
| `KDOS_FETCH_BUILDER` | unset | `debian`: generate in `kdos-fetch` whatever the SDK's labels say |
| `CC` | `cc` | The compiler for the recipe reader, `ports/.kpkgbin/kpkg` |

### The pre-push check

The `pre-push` hook is the script git runs before each push, once
`git config core.hooksPath script/hooks` has pointed git at it. It makes four checks, in this
order, and stops at the first that fails. Each prints the variable that skips it.

**The ports layout.** This check looks at the tip of each pushed ref that no remote already holds.
It reads git's own tree there, not your working copy, and requires three things:

- every `kpkgbuild` under `ports/core` is exactly at `ports/core/<shelf>/<name>/kpkgbuild`, with
  `<shelf>` listed in that commit's `ports/shelves`;
- every bare port name is unique across `ports/core` and the `src/` areas;
- no listed shelf is named `libs` or `core`, shares its name with a port, or uses anything but
  lowercase letters, digits and `-`.

It needs no network. Only the tip is checked, because only the tip is built: an intermediate
commit whose breach a later commit repairs passes. A refusal starts
`pre-push: the ports layout is broken at <commit>:` and lists each breach.
`testing/preflight.sh` checks the same and more; the hook holds when preflight was not run. Set
`KDOS_SKIP_LAYOUT_CHECK=1` to skip it.

**Patch headers.** A patch is a file of changes to apply to a source. This check covers every
`.patch` or `.diff` under `ports/` or `src/` that a pushed commit no remote holds adds or changes.
Each must carry a `Subject:` line in its mail header, before its first `diff `, `--- ` or
`Index: ` line, because *KDOS from Scratch* prints that line on the port's page. A `[PATCH]` tag
alone is not a subject. A patch moved without a change is not new. Set `KDOS_SKIP_PATCH_CHECK=1`
to skip it.

**The books.** `testing/docscheck.sh`, `testing/kfscheck.py` and `script/site/mksite.py --check`
run over the working copy, not the pushed commit, so push from a checkout of what you are pushing.
Two things fail here until a command has run:

- a stale recipe stamp, until `make book-stamp` has run;
- a `README.md` that is not what the pages under `site/` make, until `make site` has run.

See [Make targets](#make-targets) for both. Set `KDOS_SKIP_BOOK_CHECK=1` to skip it.

**The archive.** The hook then enforces the archive's side of fetching. For each ref pushed, it
takes the hashes the pushed commit's recipes name and the remote's current commit does not. It
requires each to be listed in `ports/sources.idx` as of the pushed commit and present at the
archive address that line gives, every part of a file stored in parts. For a new branch the
comparison is against every remote-tracking ref.

A file git itself carries, such as a patch, is not checked. A Git LFS pointer is not the file, so
the file it stands for is checked.

The hook also refuses the push in these cases:

- it cannot reach the archive, or the archive answers anything other than 200 or 404, since it
  then cannot prove the sources are there;
- `KDOS_SOURCES_BASE` is empty or a local directory.

Each new line of `ports/sdk.idx` is held to the same rule: the asset it pins must answer 200 in the
release it names (see [the pre-push hook](writing-ports.md#the-pre-push-hook)). Set
`KDOS_SKIP_PUBLISH_CHECK=1` for a push you know is safe; it skips these two checks only.

Setting `core.hooksPath` replaces `.git/hooks` entirely, including any hooks git-lfs installed. How
a new source reaches the archive is in [Publishing sources](writing-ports.md#publishing-sources).

## Rebuilding one thing

A full build takes hours, and almost no change needs one. This section shows the shortest build
for each kind of change. Most of its commands name the phases to run, the numbered stages of the
build listed in [The phases](#the-phases). Find what you changed in this table:

| Changed | Run |
|---|---|
| Something under `fs/` | `make build BUILD_ARGS="--phases 10_bootstrap,41_system,70_image --steps 10_bootstrap:000_file_system.sh"` |
| One port's recipe | `make build BUILD_ARGS="--phases <its phase>,70_image --rebuild <port>"`, for example `--phases 41_system,70_image --rebuild pv` |
| A Plasma module, or a KDOS desktop component (`src/desktop`, `src/daemons`, or `src/art`'s login theme and add-ons) | `make build BUILD_ARGS="--phases 50_desktop,70_image --rebuild <port>"`; leave `70_image` out to look at it with `testing/quick.sh` instead |
| A KDE Frameworks, Plasma or Gear release | Every recipe of that family in one change, then `make build BUILD_ARGS="--continue-from 41_system"` for Frameworks or `--continue-from 43_toolkits` for Plasma or Gear; see below |
| The book under `docs/` | `make build BUILD_ARGS="--phases 41_system,70_image"`; see below |
| kdos.dev or `README.md` (`site/`) | `make site`; no build. See below |
| A library under `src/libs/` | `make build BUILD_ARGS="--phases 10_bootstrap,41_system,42_graphics,43_toolkits,50_desktop,70_image --steps 10_bootstrap:120_kpkg.sh,10_bootstrap:130_kinstall.sh"`; see below |
| The installer (`src/system/kdos-installer`, `src/system/kinstall-core`, or `kdos-appbox`'s `catalogue.c`) | `make build BUILD_ARGS="--phases 41_system,70_image"`; see below |
| Only packaging | `make build BUILD_ARGS="--phases 70_image"` |
| Only packaging, for the rig | `make build KDOS_ISO_COMP=zstd:3 BUILD_ARGS="--phases 70_image"` |
| Nothing; a step failed and the fix is in the tree | `R` in the failure panel, without quitting; see [When a build fails](#when-a-build-fails) |
| Nothing; resuming a run after quitting it | `make build BUILD_ARGS="--continue-from <the phase it stopped in>"` |
| Many things, since a build whose commit you know | `testing/passplan.sh <that commit>`, then the commands it prints, in order; see [Everything since a build](#everything-since-a-build) |
| Every phase, on the existing tree, skipping the startup picker | `make build BUILD_ARGS=--fresh` |

The rest of this section explains the rows that say "see below", and how to find a port's phase.

**Finding a port's phase.** Use the phase that installs the port. Add `70_image` whenever you want
a new ISO from the change.

A new port is built only once a phase list names it. A phase list is the file, or set of files,
that names the ports a phase installs. It takes one of two forms:

- In `40_lang` to `44_apps` the list is a directory, `packages.d/`. Each of its files is named for
  a shelf (`<shelf>.txt`) or a `src/` area (`src-<area>.txt`) and names only ports filed there. A
  `packages.d/` may also hold `00-order.txt`, which sorts first and installs its ports ahead of
  every shelf in the order written. It is for a run whose order a comment pins, and it is the one
  file there that may name a port an earlier phase installs. `41_system` carries one that names no
  port.
- Every other package phase has a single `packages.txt`.

[Which phase lists a port](writing-ports.md#which-phase-lists-a-port)
says which phase a new port belongs to.
[The ports catalogue](../06-reference/ports-catalogue.md) lists every port by shelf with its phase.
To find the phase from the tree:

```sh
grep -lx '<port>' script/phases/*/packages.txt script/phases/*/packages.d/*.txt   # the lists that name it
ls build/logs/*/*_<port>.install.log                                            # the phase whose logs hold its install
```

From `30_foundation` on, every port a phase installs is named in that phase's list, so for almost
every port the first command prints one file, and the phase is the directory in its path.

**Ports named in more than one list.** 9 ports are named in more than one list: `20_selfhost`'s
`fortify-headers`, `musl`, `gcc`, `binutils`, `m4`, `tar`, `diffutils`, `gawk` and `zlib` are named
again in `30_foundation`'s pinned run. A later list names a port again so that it is rebuilt there
when its recipe has changed, before the ports after it use it. For these the first command prints
several files.

Pass only one of those phases. `--rebuild` forces the port in every selected phase whose resolved
install order contains it, as a listed port or as a dependency, so selecting two such phases
compiles it twice. The latest phase that names it is the usual choice, because a port rebuilt
under a phase is built with that phase's environment, and the latest one is the environment it was
last built with. The environments differ:

- `20_selfhost` names no compiler, while every later phase sets `CC=gcc` and `CXX=g++`.
- `PORT_REPO`, the list of directories a phase looks for recipes in, differs too: `src/system` and
  `src/art` are on it from `40_lang` on, and `src/desktop` and `src/daemons` only in `50_desktop`.

**Ports named in no list.** Four ports in `ports/core` are named in no list. They are dependencies
of `20_selfhost`'s list (`gmp`, `mpfr`, `mpc` and `xxhash`), so that phase installs them, and the
second command finds it. Every other recipe is named by a phase list. `ports/unbuilt` is the list
of recipes no phase builds on purpose, kept for `kpkg install` on a machine that wants one, and it
names none. `testing/bookcounts.py` fails on a recipe no phase installs that `ports/unbuilt` does
not name.

**Editing a library rebuilds every port of KDOS's own**, not only the ones that use it. KDOS's own
programs are recipes under `src/system/`, `src/art/`, `src/desktop/` and `src/daemons/`.
Such a recipe has no upstream tarball, so its recipe hash covers its own directory and the whole of
`src/libs`. The hash covers all of it because working out which libraries a `build.sh` actually
compiles would need a shell parser inside the package manager. In practice:

- Each of these ports takes seconds to compile. The Qt ports of `src/desktop` compile in minutes
  rather than seconds; a change to a library none of them links still rebuilds them.
- Upstream ports are unaffected.
- The phase lists install every one, in `41_system`, `42_graphics`, `43_toolkits` and
  `50_desktop`, and their changed hash is enough to rebuild them, so they need no `--rebuild`.

The installer is built in two places. `kdos-installer`, at the end of `41_system`'s
`src-system.txt`, also compiles `src/system/kinstall-core` and `catalogue.c` from
`src/system/kdos-appbox`. It reaches them through links in its own directory that its recipe hash
follows, so an edit to either rebuilds it like any other of these ports. Its package adopts the
`/usr/bin/kinstall` that the `10_bootstrap` step `130_kinstall.sh` compiled from the same sources
for the trees before `41_system`, so the package's copy is the one on the image and on the
binhost. That step runs again only when its mark is gone or
`--steps 10_bootstrap:130_kinstall.sh` names it.

**The book is a port too.** `src/system/kdos-doc` is the port that puts this book and the manual
pages on an installed system, which is why editing `docs/` calls for a build. It does three things:

- It renders `docs/kdos` to HTML under `/usr/share/doc/kdos`.
- It writes `kdos(7)`, which says where the book is and lists its chapters.
- It writes one manual page for every `kdos-*` command in
  [the command index](../06-reference/command-index.md), and for the commands of ours named
  without the prefix (`kdos`, `kpkg`, `kpkgadd`, `kpkgdel`, `kpkgbuild`, `kpkgdepends`, `ksvc`,
  `service`, `kinstall`, `xdg-terminal-exec`, listed in `mkbook.py`).

Each manual page is made from the command index and the book:

- The page's DESCRIPTION is the book section that command's row links to, with the section's
  "this chapter" read as "this page". Each link to another page of the book is printed as its text
  and the `kdos-doc` command that opens it, `Installation (kdos-doc 02-user-guide/installation)`.
- A preformatted line of a section a manual page is made from stays within 72 columns, because man
  sets it 7 columns in and never wraps it. Selftest fails one that does not.
- A page's NAME line, which `whatis` and `apropos` print, is that row's description cell as plain
  ASCII text. lowdown, a Markdown converter, renders every manual page with smart typography off
  (`--out-no-smarty`), the markdown specials in the cell are escaped, and typographic dashes,
  quotes and ellipses become their ASCII forms, so `--json` and `$XDG_RUNTIME_DIR` read as typed.
  Each description cell has to make sense read alone, with no neighbouring row.

The port's directory holds two symbolic links, `kdos` to `docs/kdos` and `screenshots` to
`docs/screenshots`, and the recipe hash follows them. An edit anywhere in the book or its pictures
therefore changes `kdos-doc`'s hash, and the next `41_system` run rebuilds it with no `--rebuild`.
An edit elsewhere under `docs/` does not. The build container mounts `docs/` read-only, and
`script/chroot/exec.sh` binds it read-only at `/kdos/docs`.

The generator, `mkbook.py`, fails the build when a row of the index links a section the book does
not have. It leaves out a command whose own port ships its manual page (`kdos-bb.1`).

`mkbook.py --html DOCS DEST` writes the HTML book alone, into `DEST`, from any directory holding
`kdos/` and `screenshots/`. The published site is made that way from `docs/`, with
`--site https://kdos.dev/`. That option does three things:

- it gives each page its canonical address;
- it sends a link into `docs/kfs` to that page of the site's *KDOS from Scratch*;
- it sends a link to the repository's `README.md` to the homepage, which is written from the same
  source.

The site's bar along the top of each published page is `mksite.py`'s, not `mkbook.py`'s, so the
book on a machine has none.

*KDOS from Scratch* is a port the same way. `src/system/kdos-kfs`, also in `41_system`, renders
`docs/kfs` with pandoc and typst and installs the HTML under `/usr/share/doc/kfs` with `kfs.pdf`
beside it. `ports/base` names `kdos-doc` and not `kdos-kfs`, so the image carries the KDOS book
alone. A machine adds the second with `sudo kdos update install kdos-kfs`.

What rebuilds `kdos-kfs`:

- Its directory holds `docs`, a link to `docs/kfs`, and `book`, a link to `script/book`. So an edit
  to either book's pages rebuilds only its own port, and an edit to the renderer rebuilds
  `kdos-kfs`.
- A package page is generated from its recipe, its `kfs.md` and the phase lists, which no link
  reaches, and Parts I to IV show lines of the step scripts, the `Makefile` and the `Dockerfile`.
  An edit to any of those reaches `kdos-kfs` through `docs/kfs/data/recipes.stamp` once
  `make book-stamp` or `make book-data` has rewritten it.

The port renders from `/kdos`, the checkout as the chroot sees it, and reads the recipes at
`/kdos/ports`; it takes about two minutes. The [chroot](../06-reference/glossary.md#chroot) is the
environment the build compiles in, whose root directory is the tree being built. The full file
list on each package page comes from the chroot's package database, so it names only what is
installed before `kdos-kfs` builds.

**Both books are also published, at kdos.dev.** `.github/workflows/books.yml` builds the site on
every push to `main` and deploys it to GitHub Pages. The deployed site holds:

- the site's pages from `site/`;
- the KDOS book under `book/`;
- *KDOS from Scratch* under `kfs/` with `kfs/kfs.pdf`;
- at the root, a stub for every page of the KDOS book that sends the reader on to the same page
  under `book/`, `#fragment` and all.

The workflow renders the two books with different tools:

- `docs/kdos` with `mkbook.py --html` and Ubuntu's lowdown;
- `docs/kfs` with `make book` and upstream's pandoc and typst release binaries at the ports'
  versions, each checked against a sha256 written in the workflow. A version bump in either recipe
  is a bump there too.

The site comes last, from `script/site/mksite.py --check`. That run puts the site's bar at the top
of every page of both rendered books and writes the stubs and `sitemap.xml` from them. It stops
the run before anything is deployed when `README.md` is stale or a link from the KDOS book into
*KDOS from Scratch* lands on no page or heading of it.

When a `v*` release is published the workflow renders the book from its tag and attaches `kfs.pdf`
and `kfs-html.tar.zst` to it.

The repository's Pages source must be *GitHub Actions*: the tree carries no Jekyll configuration,
and a branch-built site would try to render all of it. The custom domain, kdos.dev, is set in the
repository's Pages settings.

**kdos.dev and `README.md` are one source.** The website and the repository's front page say the
same things, so they are written once, as Markdown pages under `site/`, and
`script/site/mksite.py` makes both from them. A page's address is its file name:

- `site/home.md` is the homepage, `/`.
- `site/pages/NAME.md` is the page `/NAME/`: the tour, the features, the spec sheet, the
  comparison, the books, the FAQ, the press kit, Build it yourself and Get KDOS. `pages/news.md`
  is `/news/`, the list of releases.
- `site/news/TAG.md` is one release's page, `/news/TAG/`, whose front matter carries the day it
  was published.
- `site/menu.md` is the menu. Each of its `## Label` groups of links is one entry of the bar
  along the top of every page: a group of one link is a plain link, a group of more a dropdown.
  The same groups make the phone's menu, the footer's columns and the bar `mksite.py` puts at the
  top of every page of both books, so none of them can drift from the others.

`make site` runs `mksite.py`, which writes two things.

The site goes into `build/site` (`SITE_OUT` names another directory). Each page is written as
`NAME/index.html`, made from `site/template.html` and dressed by `site/style.css` and
`site/site.js`. Beside the pages it writes:

- `404.html` and `robots.txt`;
- a `sitemap.xml` of every page;
- `news/feed.xml`, an Atom feed of the release pages that every page's head names for a feed
  reader;
- the pictures and fonts of `site/assets`.

`README.md` goes at the root of the checkout, as GitHub-flavoured Markdown made from the pages
whose front matter gives a `readme:` position: the homepage first, then the Get KDOS page, whose
headings drop one level there.

Edit the pages and run `make site`. An edit to `README.md` alone is undone by the next run, and
[`make sitecheck`](testing.md#sitecheck), which `make check` and the pre-push hook run, fails
until the two agree.

**Links on a site page.** Each kind of link has its own prefix, and every one is checked:

- `page:NAME#id` is another page of the site. The README turns it into `#id` when that page is in
  the README and into the page's kdos.dev address otherwise.
- `book:PAGE.md#id` is a page of the KDOS book.
- `kfs:PAGE.md` is a page of *KDOS from Scratch*, `kfs:` that book's rendered contents and
  `kfs:kfs.pdf` its PDF, both on kdos.dev from either output. A `kfs:` link is always to a whole
  page, with no `#fragment`.
- `repo:PATH` is a file of the checkout.
- `asset:PATH` is a file under `site/assets`.

A page is a small subset of Markdown with block directives (`::: hero`, `::: tiles`, `::: books`,
`::: facts`, `::: gallery`, `::: accents`, `::: include`, `::: news` and the rest), each described
in the comment at the top of `mksite.py`.

**Numbers on a site page.** Every number on a page is a `{{NAME}}` the script reads from the tree:

- the release from `fs/etc/os-release`;
- the port count from `ports/core` and KDOS's own recipes under `src/`;
- the boxed applications from the catalogue;
- the Plasma, Frameworks, Gear, kernel and musl versions from their recipes;
- the accents from `KCOL_SCHEMES`;
- the licences of KDOS's own packages from their recipes and of `kpkg` from the bootstrap step
  that compiles it;
- the developer from `LICENSE`;
- the disk two system slots need from kinstall-core's own sizes, which `ports/RELEASE` must state
  as well, and the smallest disk one slot takes from `ports/RELEASE`;
- the release key's id from [Getting started](../02-user-guide/getting-started.md#download);
- each book's parts and chapters from its contents;
- the disk a first build needs from [What a development machine
  needs](#what-a-development-machine-needs).

A name the script does not know, or a fact it cannot find, stops it. So do these:

- a link to a page of the site or of the book whose page or heading is missing;
- a screenshot `shots.tsv` lists that no page shows;
- an accent whose colours would set text below WCAG AA contrast;
- artwork drawn from inputs that have changed since.

The pages' colours are custom properties written from `KCOL_SCHEMES`, one rule per accent. Their
scripts and stylesheets request nothing from another host, which the script checks in what it
writes. It needs only Python 3's standard library.

**Looking at the site.** Serve `build/site` (`python3 -m http.server -d build/site`) and open it.
`?accent=amber` picks an accent and `?phosphor=1` turns Phosphor mode on for one visit, without
remembering either.

The deployed site adds the two books. `mksite.py --out DIR` gives every page of `DIR/book` and
`DIR/kfs` these things:

- the site's bar, with a link past it to the page's first heading that has an id (or to its
  `<main>` when none has);
- the description and Open Graph card the site's own pages carry;
- for a page of the KDOS book, the book's name after its own in its title, as every page of
  *KDOS from Scratch* has already.

It writes the stubs (the root `README.html` sends the reader to `book/`, that page's canonical
address) and lists the books in `sitemap.xml` when it finds them there, as the workflow puts them.
`--check --out DIR` writes the site all the same while `README.md` is stale, and exits 1.

**The site's pictures and fonts are generated, and committed.** No picture under
`site/assets/art/` is drawn by hand: `site/art/genart.py` draws every one of them from the tree.

In each of the eight accents it draws:

- the block wordmark banner;
- the boot splash's penguin;
- a swatch card of the accent's colours;
- the covers of both books, the KDOS book (`cover-book-<accent>.png`) and *KDOS from Scratch*
  (`cover-kfs-<accent>.png`), which the Books page and the homepage show.

Once each, it draws:

- the 88x31 buttons (the small badges the homepage lines up, in the style of an old web page);
- a CRT bezel to lay a screenshot under;
- the social card a link preview shows;
- the README's banner, a dithered rule, a bullet and the favicons;
- the pixel icons that head the site's cards and tiles: `pixel-book`, `pixel-books`, `pixel-code`,
  `pixel-compare`, `pixel-faq`, `pixel-floppy`, `pixel-news`, `pixel-package`, `pixel-press`,
  `pixel-shield`, `pixel-slots`, `pixel-terminal` and `pixel-window`.

Beside them it writes two files:

- `art.tsv`, one line per file with its size, its purpose and its alt text, empty for a decorative
  one;
- `inputs.tsv`, the SHA-256 of each input below but the fonts, which `mksite.py` recomputes on
  every run and stops on when one differs.

Its inputs are these:

- the accents, from `KCOL_SCHEMES` in `src/libs/libkcolor/kcolor.h`;
- the wordmark, from `fs/usr/share/kdos/logo.txt`;
- the penguin, from `src/art/kdos-splash/penguin.h`;
- `kdos.png` and the `kdos-icons` marks;
- for its captions, the Terminus and misc-fixed bitmap strikes of a built tree's
  `build/fs/usr/share/fonts` (`--fontdir` names another).

A change to any of them is therefore a re-run, never an edit of a picture.

Any Python 3 with Pillow runs it from the checkout, `python3 site/art/genart.py`. Two options
change what it does:

- `--check` draws in memory instead and exits 1 when a committed picture's pixels differ from what
  the inputs give, or when `site/assets/art/` holds a file it does not draw.
- `--fonts` also writes the page's web fonts to `site/assets/fonts/` with their licences: Terminus
  as a whole WOFF2, since its licence reserves the name for an unmodified font, and JetBrains Mono
  subset to Latin, box drawing and blocks, without hinting or ligatures.

`--fonts` needs fontTools and brotli, which the built tree's own Python carries:

```sh
PYTHONHOME=$PWD/build/fs/usr build/fs/usr/lib/libc.so --library-path build/fs/usr/lib \
    build/fs/usr/bin/python3 -I site/art/genart.py --fonts
```

**Three programs link the libraries outside any recipe.** No recipe hash covers these builds, so
a changed hash does not rebuild them:

- The orchestrator is recompiled at the start of every build.
- The package manager `kpkg` is compiled by the `10_bootstrap` step `120_kpkg.sh`, which recompiles
  whenever its sources' hash differs from the one it recorded. The `kdos-kpkg` recipe compiles it
  again in `41_system`.
- The installer `kinstall` is compiled by the `10_bootstrap` step `130_kinstall.sh`. That step
  exits at once when its completion marker under `build/mark/` exists, unless the
  [build plan](build-system.md#build-plans) names it. That section also explains what a plan
  suppresses and why only the named ports are forced.

`kpkg` and `kinstall` are why the command for a library under `src/libs/`, in the table above,
names those two steps. Leave the `10_bootstrap` part out when your change touches neither
program's libraries.

**A KDE release is bumped as a family.** KDE Frameworks, Plasma and KDE Gear are each released
as one set built and tested together, and preflight refuses a tree holding two releases of one
family ([preflight.sh](testing.md#preflightsh)). A bump, a move to a newer version, therefore
changes every recipe of the family in one change, each with its new `sha256 =` line published. It
rebuilds from the earliest phase that holds one of the family's ports:

- For Frameworks that is `41_system`, which installs `extra-cmake-modules`.
- Plasma's and Gear's first ports are in `43_toolkits` (Plasma's libraries, Breeze, its sound
  themes and wallpapers; Gear's libraries, `kdeedu-data` and the first applications).

A port whose recipe did not change is skipped as installed and current, and every one that did is
rebuilt where its list names it. `grep -rlx <port> script/phases/*/packages*` names the phase of
any one of them.

Some of KDOS's own components are locked to one version of their family. They follow it, and a
bump is not done until each of them builds and passes its tests against the new release:

| Family | Component | Locked to |
|---|---|---|
| Plasma | `kdos-discover`: the backend, the update notifier's plugin and the model | The exact Discover release; its CMake refuses any other |
| Plasma | `ksystemstats-kdos` | libksysguard's sensor plugin interface, which is not stable |
| Plasma | `plasmoid-kdos-privacy` | Plasma's applet interface (`find_package(Plasma 6.8)`) |
| Plasma | The patches to Plasma's modules: `kwin` (Phosphor mode's `kdos-crt`, `sandbox-policy`, `sandbox-badge`), `kdecoration`, `plasma-desktop`, `plasma-workspace`, `libksysguard`, `discover`, `kde-gtk-config`, `plasma-setup`, `plasma-welcome`, `systemsettings`, `breeze`, `kdeplasma-addons`, `krdp`, `ksystemstats`, `plasma-systemmonitor`, `xdg-desktop-portal-kde` and `kup` (`restic-backend`), and `kdos-sddm-theme`'s `kdos-sddm.patch` to `plasma-desktop`'s Breeze greeter | The sources of that release; each is rebased |
| Frameworks | The patches to `kio`, `kcmutils`, `kguiaddons`, `kwidgetsaddons` and `qqc2-desktop-style` | The same |
| Gear | The patches to the Gear applications that carry one, about thirty of them, `dolphin`, `ark` and `kio-extras` among them | The same |

`ls ports/core/*/*/*.patch src/*/*/*.patch` lists every patch the tree carries, and a port's
`kfs.md` says what each of its patches does. `testing/plasmatest.sh` builds and tests every Qt
port of KDOS's own against the Frameworks and Plasma in the development image.

**A faster loop for a desktop component.** `testing/quick.sh` shows a change in a running
system without building an image. It does three things:

- it builds only the named ports into `build/fs`, with no packaging;
- it patches the files they own into the RAM overlay of a booted ISO, the writable layer the
  running system keeps in memory;
- it restarts what reads them, KWin or plasmashell or nothing.

It cannot carry anything under `fs/`, a new port, an SDDM theme (the look of the login screen), or
a program that owns a D-Bus name, a name on the message bus that desktop programs reach each other
through. What it shows is not evidence about the shipped image. See
[Testing](testing.md#the-fast-loop).

### Everything since a build

Use this when `build/fs` was built from one commit and the checkout has moved on by many.
`testing/passplan.sh <that commit>` works out what the next
build has to run and prints it as `make` commands, each carrying `KDOS_MAKE_BINHOST=1`.

The script reads git and the tree only: every path that differs between the commit and the working
tree, untracked files included. It builds nothing and reads nothing under `build/`. An edit to
`src/libs/libkpkg`, for example:

```console
$ testing/passplan.sh 4dd4a1091
# passplan: 1 paths changed since 4dd4a1091865
# 10_bootstrap:120_kpkg.sh  (src/libs/libkpkg/kp_vercmp.c)
# 41_system: 11 port(s) — kdos-bb kdos-boxinit kdos-doc kdos-icons kdos-installer kdos-kfs kdos-kpkg kdos-pack …
# 42_graphics: 2 port(s) — kdos-boxsock kdos-tools
# 43_toolkits: 2 port(s) — kdos-appbox kdos-sounds
# 50_desktop: 30 port(s) — kcm-kdos-boxes kcm-kdos-firewall kcm-kdos-health kcm-kdos-look kcm-kdos-system kded-kdos kdos-addons kdos-discover …
# continue from 41_system (kdos-bb)
make build KDOS_MAKE_BINHOST=1 BUILD_ARGS="--phases 10_bootstrap --steps 10_bootstrap:120_kpkg.sh"
make build KDOS_MAKE_BINHOST=1 BUILD_ARGS="--continue-from 41_system"
```

Run the commands in the order printed, from a terminal. Each changed path counts as follows:

| A change under | Counts as |
|---|---|
| A port's directory, `ports/core/<shelf>/<name>/` or `src/<area>/<name>/` | That port, whose recipe hash it moves. Its `kfs.md`, a `__pycache__` and a top-level file its `sha256 =` line names move no hash and count for nothing |
| `src/libs/` | Every port under `src/`, whose hash covers the whole of `src/libs` |
| A directory a port links to | That port: the hash follows the link. `docs/kdos` and `docs/screenshots` are `kdos-doc`'s, `docs/kfs` and `script/book` `kdos-kfs`'s |
| `src/system/kinstall-core`, or `kdos-appbox`'s `catalogue.c` or its header | `kdos-installer`, whose hash follows the links to them in its own directory; the planner names it for `--rebuild` only when no hash of its moved |
| `fs/` | `kdos-base-files`, whose hash follows its link to it, beside the step below |
| `docs/kdos`, `docs/screenshots`, `docs/kfs`, `script/book` | `kdos-doc` and `kdos-kfs`; `--rebuild` names whichever of the two the hash does not reach |
| A recipe file or a `kfs.md` of any port, `ports/shelves`, `ports/sources.idx`, `script/phases/`, `testing/optdeps.py`, `fs/etc/os-release` | `kdos-kfs`, forced: its generator renders a page from each of them |
| `src/art/kdos-splash` | `kdos-plasma-look` as well, forced: its build reads the splash's sources |
| A manual page named `kdos-*.1` to `kdos-*.8` anywhere under `src/` | `kdos-doc`, forced: the book leaves that command's page to the program that ships it |
| `src/system/kdos-kpkg`, or a `.c` or `.h` of `libkbase`, `libkpkg` or `libksig` | The `10_bootstrap` step `120_kpkg.sh`, which compiles `/usr/bin/kpkg` from exactly those, and `kdos-kpkg`, forced after it: the step writes over the file that port's package owns |
| `src/system/kdos-installer`, `kinstall-core`, `kdos-appbox`'s `catalogue.c` and headers, or a `.c` or `.h` of `libkbase`, `libktui` or `libkcolor` | The step `130_kinstall.sh`, which compiles `/usr/bin/kinstall` from exactly those, and `kdos-installer`, forced after it: the step writes over the file that port's package owns, and an image whose `kinstall` its package does not record fails every `kpkg check` |
| `fs/`, `LICENSE` | The step `000_file_system.sh` |
| `testing/entrycheck.py`, `linkcheck.py`, `unowned.py`, `accountcheck.py`, `firmwarecheck.py` and its `firmware.allow` | `70_image`, whose gates run them |
| `script/phases/<phase>/` | That phase |

**Where the ports are rebuilt.** The ports are rebuilt where the phase lists install them:

- a port, in the earliest phase whose list names it;
- a port no list names, such as `gmp`, in the earliest phase naming a port whose `depends =`
  closure reaches it. The closure is everything the port depends on, directly or through another
  port.

**Why the commands come in that order.** The second command continues from the earliest phase any
of the ports needs and runs to the end, so `70_image` always comes last. A change that needs only
a `10_bootstrap` step still ends in `70_image`, because the image carries `kpkg`, `kinstall` and
`fs/`.

The `10_bootstrap` steps run first and in a run of their own. The build uses the `kpkg` its step
compiled until `41_system` replaces it. A `--continue-from` past `10_bootstrap` never reaches the
steps, and naming a step with `--steps` runs it even when its mark says it is done.

**Options.** The planner takes three:

- `--make VAR=VALUE` adds a make variable to every command.
- `--last VAR=VALUE` adds one to the final command only. Either option refuses
  `KDOS_MAKE_BINHOST` and `BUILD_ARGS`, which the planner writes itself.
- `-v` lists every port with the path that counted it.

**Paths the planner leaves out.** A path the planner does not plan for is printed on a
`# not planned:` line. There are three kinds:

- the build machinery (`script/env`, `script/chroot`, `script/lib`, the `Makefile`, the
  `Dockerfile`), which moves no recipe hash and so rebuilds nothing already built;
- a toolchain step of `00_cross` or `10_bootstrap`, which only a build from empty runs again;
- a port removed since the commit.

A `--continue-from` rebuilds only the ports whose hash moved, so a port whose own recipe is
unchanged keeps the libraries it was linked against. A change that moves a library's soname, the
versioned name programs load the library by, is therefore a build from empty, below.

### Building from scratch

Use this when you want every package compiled again from nothing, for example after a change that
moves a library's soname. `--fresh`, and *start fresh* in the picker, do not do that.
They run every phase on the tree already in `build/` and do not empty it: each `00_cross` and
`10_bootstrap` script exits at once when its marker under `build/mark/` exists, and the build
skips every port already installed from the same recipe.

To build from nothing, first empty the three trees that record that progress, `build/fs`,
`build/mark` and `build/cross`. Empty with them what the last build's image steps and logs left,
so that nothing a later step reads was made from the old tree. `build/fs` and the image stage
belong to root, so do it from a container:

```sh
docker run --rm --pull=never -v "$PWD/build:/b" "$(script/lib/sdk.sh builder)" rm -rf /b/fs /b/mark /b/cross /b/tmp /b/logs \
    /b/iso_root /b/iso-build /b/initramfs /b/initramfs.cpio.gz /b/ucode /b/ucode.cpio \
    /b/image-upper /b/image-work /b/image-root /b/image-stage.ok
make build KDOS_MAKE_BINHOST=1 BUILD_ARGS=--fresh
```

The first command deletes those paths from inside a container. The second starts the build.

Delete the old snapshots as well, unless you want the old trees kept as a point to restore. They are
the phase directories under `build/snapshots/` and the layers held for them in `.held`, with
`build/.snap-lineage`, which describes the tree they last saw. `build/snapshots/timings.json`
beside them holds the step timings `make book-data` reads, and stays:

```sh
docker run --rm --pull=never -v "$PWD/build:/b" "$(script/lib/sdk.sh builder)" sh -c 'rm -rf /b/snapshots/[0-9][0-9]_* /b/snapshots/.held /b/.snap-lineage'
```

`make cleanbuild` and `make clean` are the wrong tools for this, because both also delete:

- `build/release`, whose `image/` directories are what a later release's slot image is cut against
  (`--prev`);
- `build/binhost` and `build/binhost-superseded`;
- `build/freeze` and `build/image-ledger`.

`build/keys` and `build/binhost-key` survive everything; losing either changes the keys every
installed machine trusts.

**The variables to pass.** Leave out `KDOS_MAKE_BINHOST=1` only for a tree whose packages are never
to be installed from a binhost. A build without it keeps none of the packages it makes, so
`build/binhost` goes on offering the older ones. Repeat the same variables on every restart,
`make build KDOS_MAKE_BINHOST=1 BUILD_ARGS="--continue-from <the phase it stopped in>"`, and add
`KDOS_ISO_GATE=0` to both when the image may come out larger than `KDOS_ISO_MAX`.

Start the build from a terminal, where the build's screen offers `R` to retry a failed port in
place. A build started from a shell that exits dies with it.

**Time and disk.** Budget a day or more for the build that follows. It writes no snapshots unless
given `--snapshot` (`make build BUILD_ARGS="--fresh --snapshot"`) or `S` in the picker. With
snapshots, budget the disk as well: `00_cross` archives `build/cross`, `build/fs` and `build/mark`
compressed, and each later phase to `50_desktop` a layer of what it changed. A complete set has
not been measured; see [Snapshots](build-system.md#snapshots), which also says how a phase opts
out of its snapshot.

## Things to avoid while a build runs

A few things done while a build runs spoil its result. Each of the four below says what goes
wrong and what to do instead.

- **Leave a port's sources alone while that port is being rebuilt.** `kpkg` takes the
  [recipe hash](../06-reference/glossary.md#recipe-hash) when it starts building the port, and
  records it once the install succeeds. An edit made in the middle is rebuilt on the next run, but
  the package being installed now was compiled from a mix of the two trees.
- **While snapshots are being written, do not re-run an early phase on a tree that is already past
  it.** Snapshots are written by any run given `--snapshot` or the picker's `S`. The early phase's
  snapshot would be overwritten with the later tree, filed under the early phase's name. Two kinds
  of run are safe:
  - a run that writes no snapshots, which is the default;
  - a [build plan](build-system.md#build-plans) that narrows the run with `--phases` or `--steps`,
    as the commands in [Rebuilding one thing](#rebuilding-one-thing) do, unless `--snapshot` is
    given with it.

  To resume an interrupted run, use `--continue-from` with the phase it stopped in, not an earlier
  one.
- **Clear the `ports/` helpers when you switch between running them in a container and running
  them on your machine.** The two sides use different C libraries, musl in an Alpine container and
  usually glibc on your machine, and a helper compiled against the other one fails without saying
  why. [Where the build puts things](#where-the-build-puts-things) says which ones recover by
  themselves.
- **Run long builds where they will survive your shell.** A build started from a shell that exits
  dies with it, so use `tmux`, `screen` or similar.

## Working without a build at all

A full build takes hours, and many mistakes can be caught in minutes. Much of the system can be
checked on your development machine, with no container and no virtual machine:

```sh
testing/preflight.sh                              # the wiring: a few minutes
testing/selftest.sh                               # libraries, daemons and their consumers: a few minutes
testing/devdeps-image.sh plasmatest               # the Qt code, in the development image
make snapshots                                    # compiles build/.kdosbuild for this machine if needed
build/.kdosbuild --preview build 132x43 vt        # a build screen, drawn as text
```

**The wiring.** `testing/preflight.sh` checks the wiring a full build would otherwise fail on:

- that the ports tree is shelved and every name is one port;
- that every package phase from `30_foundation` on installs exactly the ports its list names;
- that every recipe parses;
- that the phase scripts are valid shell;
- and similar.

**The C programs.** `testing/selftest.sh` compiles `kdosbuild`, `kinstall` and the other C programs
it tests into a temporary directory, and runs their assertions. It deletes the directory when it
exits. Among other things:

- it resolves the installer's plan over the shipped catalogue (`kinstall --dump plan`);
- it runs the root daemons (background programs that run as root) against recorded `/proc` trees,
  and on a private bus with stand-ins for their peers.

Its Unix sockets and pack store live in a short directory of their own under `/tmp`, so a `TMPDIR`
of up to 172 characters serves; see [TMPDIR](testing.md#tmpdir).

On one development machine each script took about two and a half minutes.

**The Qt code.** `testing/plasmatest.sh` is the Qt half. No bare host has Qt 6, KDE Frameworks 6
and Plasma's development files, so it runs in the development image and refuses anywhere else.

What each harness proves is in [Testing](testing.md#what-each-tool-proves).

**The build screen.** `build/.kdosbuild` is the compiled
[kdosbuild](../06-reference/glossary.md#kdosbuild), the program that runs the build and draws its
screen. It runs on your machine only when your machine's compiler built it, which
`make snapshots` does. `make build` replaces it with a musl binary compiled in the build image
([musl](../06-reference/glossary.md#musl) is the C library KDOS uses). A glibc machine cannot run
that binary: the shell reports `No such file or directory`, without mentioning the missing musl
loader. `build/.kdosbuild.sum` names the compiler as well as the sources, so each side recompiles
when the other built the binary last. After a build you have two choices: run `make snapshots`
again, or keep a separate copy with
`KDOSBUILD_BIN=build/.kdosbuild-host script/kdosbuild.sh --list`.

`--preview` draws one screen at the size you give. The screen is one of `build`, `activity`,
`failure`, `pinned`, `complete`, `startup`, `plan` or `packages`. The last argument is one of the
[glyph tiers](../06-reference/glossary.md#glyph-tier) `rich`, `vt` or `ascii` (which set of drawing
characters the screen may use).

## When a build fails

A failed step stops the build and tells you where to look. Work through these in order:

1. Read the failing step's log, under `build/logs/<phase>/`. The orchestrator names it. In the
   panel it opens when a step fails, `O` opens the log and `C` copies its path (see
   [Keys](build-system.md#keys)).
2. Look in [Build troubleshooting](build-troubleshooting.md), which lists the failures that recur,
   by symptom. Check it before debugging from scratch.
3. If a configure script failed, read the port's own `config.log`. A configure script is the script
   many ports run first to inspect the system they are built on. `kpkg` leaves a failed port's
   unpacked source in place at `build/fs/var/cache/kpkg/work/<name>/<name>-<version>/`. `build/fs`
   is owned by root, so read it from a container or as root. The message
   `C compiler cannot create executables` rarely means what it says. The real error is in the log,
   next to the test program that failed.
4. Run `testing/preflight.sh`. It catches wiring mistakes (a missing dependency, an unlisted port)
   before a build that runs for hours finds them.

**Fix and retry without quitting.** You can repair the cause and carry on in the same run:

1. Leave the failure panel up.
2. In another terminal, fix the recipe, the phase list, a `depends =` line or `kpkg` itself.
3. Press `R`.

For a phase after `10_bootstrap`, the orchestrator first runs `10_bootstrap/120_kpkg.sh`. That
script does nothing unless a source `kpkg` is compiled from has changed, and then it compiles
`kpkg` into the tree again. The orchestrator then runs the failed step's phase again, from its list
as it reads now:

- a package phase is resolved again with `kpkgdepends`, and its ports that are already installed
  and current are skipped, as on any pass;
- a script phase runs again from the step that failed.

The run then carries on through the rest of the phases it was started with. See
[Retrying a failed phase](build-system.md#retrying-a-failed-phase).

`--continue-from` is for the other cases: a run that was quit, a change that needs an earlier phase
run again, or a build with no terminal.

## Cutting a release

This section is for whoever publishes a KDOS version: it is the procedure from a finished tree to
a public download. If you only build KDOS for yourself, you can skip it.

A KDOS release is a git tag and the GitHub release of that tag on `kunaldawn/kdos`. The GitHub
release carries:

- the base ISO;
- the [binhost](../06-reference/glossary.md#binhost) every other package is installed from (a
  binhost is a directory of prebuilt packages with a signed index);
- a list of every source hash the tag's recipes name;
- the tag's recipe tree, signed for `kdos update fetch`;
- a signed checksum list over all of them.

The source list says what the release needs to build. The hashes themselves are pinned by the tag,
whose recipes git cannot change without changing the tag.

Make the release key before the build. The build copies the key's public half into the image's
`/etc/kdos/keys/tree`, and that is how an installed machine knows which trees to accept. An image
built with no key takes no tree.

The whole procedure is the commands below, in this order. The comment on each line says what it
does, and the rest of this section explains each step.

```sh
kpkg keygen build/keys/kdos-release          # once; build/keys survives both cleans
$EDITOR ports/RELEASE fs/etc/os-release     # this version's notes, at most 16 KiB; VERSION and VERSION_ID = <tag> without its v
git add ports/RELEASE fs/etc/os-release && git commit -m "RELEASE: <tag>"
git tag <tag> && git push origin <tag>        # exactly one release tag (v<digit>…) on the commit
git switch --detach <tag>                     # build from the tag, not the working tree
git status --porcelain                        # must print nothing: untracked files count
make fetch && make build KDOS_MAKE_BINHOST=1   # the base ISO, and the binhost in build/binhost with its index;
                                               # fails when the ISO passes 2,040 MiB
grep 'names release' build/logs/70_image/*_ports.sh.log    # /ports/TREE names release <tag>
make release-image TAG=<tag>                    # the slot image, build/release/<tag>/image, whole
make build KDOS_MAKE_BINHOST=1 BUILD_ARGS="--phases 70_image --steps 70_image:110_iso.sh"
                                               # the ISO again, recording that image's signed manifest
testing/rclanes.sh build/rc                     # as root: the build's three update lanes, as a candidate
make updatecompat                               # the v0.3 update client against build/rc
make release-check TAG=<tag>                    # every item below, each failure named; uploads nothing
make release TAG=<tag> PUBLISH_ARGS=--dry-run   # the plan and build/release/<tag>/notes.md: no network, no token
make release TAG=<tag>                          # a DRAFT release with every asset
make release-publish TAG=<tag>                  # make it public and Latest, then check both
```

A release that carries the [offline media](#the-offline-media) builds them and adds them to the
draft before `make release-publish`.

In this section an update lane is one set of update files an installed machine reads: the recipe
tree, the binhost or the slot image.

**Checking before you publish.** `make release-check TAG=<tag>` runs `script/release-check.sh`. It
uploads nothing and writes only scratch: the recipe reader it compiles and
`testing/updatecompat.sh`'s work directory. It checks every item and prints each as `ok` or
`FAILED` with what to do, so one run lists all that stand in the way. It exits 1 when any failed:

| Item | Passes when |
|---|---|
| `tag` | `<tag>` is a release tag (`v<digit>…`) on `HEAD` and `git status --porcelain` prints nothing |
| `os-release` | `fs/etc/os-release` and `build/fs/etc/os-release` both say `VERSION_ID` is the tag without its `v` |
| `RELEASE` | `ports/RELEASE` exists and is at most 16 KiB |
| `etc` | Every earlier release tag (`v<digit>…`, an ancestor of `HEAD`) whose tree has the slot carry (`src/system/kdos-tools/image.c`; 0.1 installed nowhere) but whose image writes no `/etc` list of its own (no `70_image/108_etc_pristine.sh`) has its list, `fs/usr/share/kdos/etc-pristine/<tag>`, and the list's measured part, `script/etc-measured/<tag>`, and `script/etc-pristine.sh --check` passes. A slot that such a release arms keeps that release's `/etc` defaults wherever the new image has no list of them; a release whose image has its own list needs none, since its carry reads it on the running root (see [Settling a slot's `/etc`](../03-architecture/boot-and-init.md#settling-a-slots-etc)) |
| `binhost` | `build/binhost/kdos-update.idx` exists and the [binhost gate](../03-architecture/packaging.md#publishing-a-release) passes with `HEAD`'s recipes and `build/fs`'s package database |
| `image` | `build/release/<tag>/image/kdos-update.idx` is version `<tag>` and names `image/` files |
| `keys` | `build/keys/kdos-release.key`, `build/binhost-key/kdos-binhost.key` and both `.pub` halves exist; nothing of them is printed |
| `secdb` | `src/system/kdos-tools/secdb/secdb.txt` was generated less than 120 days ago |
| `ISO` | `build/iso-build/kdos.iso` is at most `KDOS_ISO_MAX` bytes |
| `record` | The image stage's `/var/lib/kdos/image/MANIFEST` and `.sig` are `build/release/<tag>/image`'s `kdos-image.manifest` and its signature, byte for byte, and the ISO is newer than them |
| `update` | `testing/updatecompat.sh` is in the tree, `build/rc` holds the candidate's `tree/`, `binhost/` and `image/` lanes that `testing/rclanes.sh build/rc` writes, and the v0.3 client takes them. An absent candidate fails the item, since `updatecompat.sh` passes with nothing to read |

`KDOS_BUILD_DIR` points it at a build directory other than `build/`, and
`KDOS_RELEASE_CANDIDATE` at a candidate other than `<build>/rc`.

**Making the slot image.** `make release-image TAG=<tag>` makes the release's
[slot image](../06-reference/glossary.md#slot-image), the signed copy of the whole system that an
installed machine updates from. It refuses a `TAG` that is not a release tag on `HEAD`, and a
`build/` without the release key or the image stage (`build/image-upper` and `build/image-ports`,
which the `70_image` phase leaves). It runs this command:

`script/release-image.sh --root
build/fs --upper build/image-upper --ports build/image-ports --out build/release/<tag>/image --key
build/keys/kdos-release.key --version <tag>`

How it runs matters in a few ways:

- It runs as root in the builder image `make build` runs in, picked by the same `KDOS_ENGINE`,
  `KDOS_BUILDER` and `KDOS_SDK`: the KDOS SDK image, or `os-dev` under `KDOS_BUILDER=alpine` or
  with no pin.
- The container is privileged, which allows the script's mount namespace, its tmpfs and its
  overlay.
- Under a rootful engine a second container gives `build/release` and the output back to your
  user. Under a rootless one the output is already yours.
- Run it under the engine that built `build/fs`. A rootless container sees a tree a rootful build
  made as nobody's, and the image stops at the first file only root may read.
- It stops on a `build/fs` without `/usr/share/kdos/accounts-pristine/v0.2`, which the
  `10_bootstrap:000_file_system.sh` step installs from `fs/`; the image's account files are made
  from it (see the slot image, below).
- It passes no `--prev`, so the image carries no
  [delta](../06-reference/glossary.md#delta) from an earlier release. For one, run the script by
  hand, as root (see the slot image, below).

**The ISO records the image it ships with.** A machine takes the next release's delta from the
version its `/var/lib/kdos/image/MANIFEST` names, and a machine installed from the ISO has the
record only if the ISO does.

On a release build `110_iso.sh` runs `script/lib/imagerecord.sh`. Before the squash, the step
that compresses the stage into `system.sfs`, that script copies `build/release/<tag>/image`'s
signed manifest into the stage as that record. First it checks
that the manifest verifies against the stage's `/etc/kdos/keys`, and that it names version `<tag>`
and the tree the stage's `/ports/TREE` names. It stops the step when the manifest does not.

The image is made from the stage, so the first image build has none to record and says so. That is
why the ISO step runs again after `make release-image`, as above. `release-check`'s `record` item
refuses an ISO built before it. The image never lists the record: every image leaves
`var/lib/kdos/image` out.

Six conditions make the build a release:

1. `ports/RELEASE` holds the notes of the version being built. It is Markdown with no top-level
   title, at most 16 KiB, committed in the tagged commit. `105_ports.sh` copies it to
   `/ports/RELEASE`, where `kdos update notes` and What's New read it. Nothing reads past 16 KiB,
   so `105_ports.sh` stops the build in two cases:
   - with `FATAL: /ports/RELEASE is missing` when the file is not there;
   - with `FATAL: ports/RELEASE is over 16 KiB; kdos
   update notes shows only the first 16 KiB` when it is larger.
2. The commit carries exactly one release tag (`v<digit>…`), or `KDOS_GIT_TAG=<tag>` names the one
   that is the release.
3. The checkout is clean, untracked files included. Only then does the image's `/ports/TREE` name
   the release, as `version <tag>`, and only then does a machine find the release's binhost with
   no `binhost =` (see [The release tag](build-system.md#the-release-tag)).
4. The `70_image` log says `/ports/TREE names release <tag>`.
5. `ports/publish --release` is given the same tag. It refuses an ISO that does not name it.
6. `fs/etc/os-release` says `VERSION` and `VERSION_ID` are the tag without its `v` (`0.3.1` for
   `v0.3.1`), committed in the tagged commit. About this System, `kdos version`, the boot menus,
   What's New and `/etc/kdos-release` all name the release from that file. Two checks hold you to
   it:
   - `045_identity.sh` stops a release build with
     `FATAL: release <tag> but /etc/os-release says VERSION_ID=<v> —
   bump fs/etc/os-release, or run 10_bootstrap:000_file_system.sh again if it is bumped`;
   - `ports/publish --release` refuses an ISO whose `/etc/os-release` says another `VERSION_ID`.

   The build root takes the file from `fs/` in `10_bootstrap`'s `000_file_system.sh`. A tree built
   before the bump therefore needs that step run again
   (`--phases 10_bootstrap,41_system,70_image --steps 10_bootstrap:000_file_system.sh`).

**Every build of a release keeps its packages.** On a `release/*` branch, or with a release tag on
`HEAD`, `make build` refuses to start without `KDOS_MAKE_BINHOST=1`. That covers the whole build,
every restart of it and every narrow rebuild. The reason is what a run without the flag leaves
behind. It replaces the packages it rebuilds in `build/fs`, and leaves the binhost's older files of
the same names. The next run with the flag then stops in `70_image` with
`FATAL: /kdos/build/binhost is not this tree's build`, naming every port whose current package is
missing or is not the one installed (see
[The binary host](../03-architecture/packaging.md#the-binary-host)). `KDOS_NO_BINHOST='<reason>'`
lets one run through when its packages are not meant for the release, and prints the reason.

**A release that updates installed machines keeps the build configuration.** Every package in a
binhost carries the build-config hash `B:` of the build that made it
([`B:` — the build-config hash](../03-architecture/packaging.md#b--the-build-config-hash)). The
hash covers:

- the compiler's version (`KPKG_CC_ID`, the gcc port's);
- the `CFLAGS`, `CXXFLAGS`, `LDFLAGS` and target that `script/env/chroot.env` and
  `script/env/common.env` set.

A machine of the previous release judges whether the new binhost covers the applications it holds
under its own `/etc/kdos/chroot.env`. So a release whose `B:` differs from the previous one's gives
every machine with an application installed a source build of each, and `kdos update` refuses the
update after Discover has offered it.

For that reason a release keeps the previous release's `B:` until a release has shipped whose
`kdos update` judges coverage by the target release's `B:` instead of its own. Until then, a change
to any of those inputs waits, a compiler bump included. To check it, compare
`grep -m1 '^B:'
build/binhost/PACKAGES` against the same line of the previous release's `PACKAGES`.

**The three publishing commands.** The last three commands of the procedure, the two
`make release` lines and `make release-publish`, are `ports/publish --release <tag>` with
`--dry-run`, with nothing, and with `--publish`.

A tag that is also a branch name on `origin` is refused. GitHub creates the draft of such a tag
untagged, so a rerun cannot find it and the release would go public with no tag. Release from a
tag no branch is named after.

GitHub may still list a draft as `untagged-<hex>`. A draft of that form titled for the tag, `KDOS
<tag>` with or without its edition, is therefore taken as the tag's when no release carries the tag itself, and `--publish` then sets its
tag.

**A release ISO is one asset.** The build itself fails a base ISO larger than 2,040 MiB
(`KDOS_ISO_MAX`). `110_iso.sh` stops after writing it and prints the size, the limit and the top
twenty of `build/image-ledger`. The ledger lists every package on the image with its bytes and the
dependency path that put it there (see
[The image ledger and the size gate](build-system.md#the-image-ledger-and-the-size-gate)).

The cure is a cut to `ports/base`, which the ledger names. `KDOS_ISO_GATE=0` is not a cure: it
makes a developer image. `script/lib/imageset.py --why <port>` answers why one port is on the
medium.

**The ISO and the binhost of one tag are one unit.** The default `KDOS_IMAGE=base` makes the ISO
carry the [base](../03-architecture/packaging.md#the-base-image) alone. A machine installed from it
takes everything else from the binhost of the release its `/ports/TREE` names, built against
exactly that base. So a release is the base ISO and the `KDOS_MAKE_BINHOST=1` binhost of the same
build. An ISO without its binhost leaves every package outside the base uninstallable prebuilt.

The slot image is made from the root the ISO was squashed from:

- Under `KDOS_IMAGE=base` that root is the image stage, `build/image-upper` over `build/fs`. The
  build mounts it only inside its own chroot entries, so it is mounted again read-only for
  `script/release-image.sh`, as above.
- Under `KDOS_IMAGE=full` that root is `build/fs`.

**A bump that does not build goes back to the released recipe.** A bump is a recipe moved to a
newer upstream version. `ports/update --revert <port> --reason <text>` restores the port's
directory from the `v0.2` tag. `--from <ref>` names another ref to restore from, such as the
commit an earlier pass built. The command also records `<port> <version> <reason>` in
`ports/holds-v0.3`, the ports the next release retries (see
[Reverting a bump](writing-ports.md#reverting-a-bump)).

A hold is the recipe's version for as long as it stands. `make updatecompat`, with a release
candidate or without one, fails on a hold line in three cases:

- its recipe names another version;
- it names no port;
- it has no reason.

So a recipe bumped again drops its line in the same change.

The reverted port is then rebuilt from that recipe, in the same build and against the current
libraries, with `KDOS_MAKE_BINHOST=1`. A package the earlier release built is never put back into
`build/binhost`, because it links that release's libraries.

`ports/update --revdeps` answers which bumps can be built alone: it lists the installed packages
that link each offered library (see
[Installed consumers of a bump](writing-ports.md#installed-consumers-of-a-bump)).

**What the publishing command does.** `ports/publish --release <tag>`:

1. **Checks the tag.** The tag must exist locally and, by an anonymous `git ls-remote`, on
   `origin` at the same commit. The command exits 1 otherwise, because a release names a tree
   everyone else must be able to check out.
2. **Checks the sources.** It runs the `--freeze` list below for the tag, and stops unless every
   source it names is archived.
3. **Takes the ISO.** The ISO comes from `--iso <path>`, by default `build/iso-build/kdos.iso`,
   and becomes the asset `kdos-<tag>.iso`. (An asset is one file attached to a GitHub release.)
   - GitHub refuses an asset of 2 GiB or more, so an ISO that size or larger is cut into
     `kdos-<tag>.iso.part01`, `.part02`, … of `$KDOS_PART_SIZE` bytes (1,900 MiB) under
     `build/release/<tag>/`.
   - The threshold is GitHub's limit, `KDOS_ASSET_MAX` (2 GiB), and not the part size. A live ISO
     at the 2,040 MiB size gate is larger than one part and goes up whole, as the one file people
     download. Only a developer image built past the gate is cut.
   - The parts are deleted when the run ends and cut again on the next.
   - Sources keep the part size as their threshold (`ports/srclib.sh`).
   - With `--volumes <dir>` the [application volumes](#the-offline-media) go up as they are.
   - With `--full-iso <path>` the [full offline ISO](#the-offline-media) goes up in parts whatever
     its size, each cut just before its upload: `kdos-full-<tag>.iso.part01` onwards, with the tag's
     `script/kdos-get-full.sh` as `kdos-get-full.sh`.
4. **Checks the ISO and the tag against each other**, before anything is hashed or sent. It reads
   the ISO's `/ports/TREE`, `/ports/RELEASE` and `/etc/os-release` from `system.sfs` in place, with
   `xorriso` and `unsquashfs`, and needs those two and `xxd`. It refuses:
   - an ISO whose `TREE` names another commit, names no release or names another one, since a
     machine installed from it would never find this release's prebuilt packages;
   - an ISO with no `/ports/RELEASE`;
   - an ISO whose `/etc/os-release` says a `VERSION_ID` other than the tag without its `v`
     (`<iso>'s /etc/os-release says VERSION_ID=<v>, not <tag without v> for <tag>: bump
   fs/etc/os-release in the release commit`);
   - a tag with no `ports/RELEASE`, or one over 16 KiB.

   It also works out the disk two slots need for the notes (step 9). Each refusal is a `FAILED`
   line. The real run then stops with `ports/publish:
   <iso> is not a release image of <tag>; build the ISO from a clean checkout of the tag, then run
   again`. `--dry-run` prints the refusals, goes on, and exits 1.
5. **Packs and signs the recipe tree.** It makes `build/release/<tag>/kdos-ports.tar.xz`, the
   tag's recipe tree as an image's `/ports` holds it, from `git archive`. The archive holds:
   - `ports/core`, `ports/shelves`, `ports/sources.idx`, `ports/groups`, `ports/RELEASE`, `src/`
     and `docs/`;
   - `script/book`, placed at `script/book` so that `kdos-kfs`'s `book` link resolves;
   - a `TREE` stamp naming the commit, its time and `version <tag>`.

   It is a reproducible tar compressed with `xz -9 -T1`. The command signs the tree with the
   release key as `kdos-ports.tar.xz.sig` and checks that signature against the public key.

   Some tags are refused before anything else: a tag outside letters, digits and `. _ + ~ -`, one
   that starts with `.` or `-`, or one longer than 40 characters. The reason is that the tag names
   the update releases and is read back from a machine's `/ports/TREE`.
6. **Publishes the updates.** Two update lanes go up in this step, each from its own directory
   ([The three lanes](../03-architecture/packaging.md#the-three-lanes) says how a machine updates
   through each):
   - the binhost from `--binhost <dir>` (default `build/binhost`) goes into public pre-releases
     `binhost-<tag>-01`, `binhost-<tag>-02`, … of at most 1,000 assets each, its files sorted by
     path;
   - the slot image from `--image <dir>` (default `build/release/<tag>/image`, which must be
     version `<tag>`) goes into the pre-release `image-<tag>`.

   A lane whose directory has no `kdos-update.idx` is a `FAILED` line, and the real run stops
   before uploading anything. A release that carries no binhost or no slot image says so with
   `--no-binhost` or `--no-image`, which leave that lane out.

   The binhost must be the tag's. The
   [binhost gate](../03-architecture/packaging.md#publishing-a-release) runs over it with the recipe
   hash of every port at the tag and `build/fs`'s package database (`KDOS_RELEASE_PKGDB` names
   another). It refuses two things, with one `FAILED` line listing each: a port with no package
   of its recipe, and a package whose file is not the one the build installed.

   Every file is hashed against its directory's index before anything is sent, every name is
   flat, and every upload is append-only and resumable. A lane release is created public and the
   run prints `created prerelease <name>`; only a draft found in its place is changed to public.

   The command then writes `build/release/<tag>/kdos-update.idx`, the
   [release index](../06-reference/glossary.md#release-index). It names each file by path with
   the release and asset name GitHub stored, its size and its SHA-256. The command signs it with
   the release key and, when `build/binhost-key/kdos-binhost.key` is there, the binhost key as
   well. `kdos update` finds every update file through it; see
   [Publishing a release](../03-architecture/packaging.md#publishing-a-release).
7. **Writes the checksum list**, `build/release/<tag>/SHA256SUMS`, in `sha256sum` format. A
   checksum is a short fingerprint of a file, which changes when the file does. The list names:
   - the whole ISO, even when only its parts are uploaded, and each part;
   - each application volume;
   - the whole full offline ISO, each of its parts and `kdos-get-full.sh`;
   - the SDK;
   - `sources.sha256`;
   - the tree and its signature;
   - the release index and its signature;
   - `kdos-release.pub`.

   The SDK is there only with `--sdk <path>` (the image `70_image/115_sdk.sh` writes as
   `build/sdk/kdos-sdk-<tag>.tar.xz`), uploaded as `kdos-sdk-<tag>.tar.xz`. Its `manifest.json`
   must name an image config labelled `org.opencontainers.image.version=<tag>` and
   `org.opencontainers.image.revision=<the tag's
   commit>` (at least seven hex digits, either it or the commit the other's prefix), and it must
   be smaller than one asset. Anything else is a `FAILED` line, as for the ISO. The notes then
   gain a section naming the SDK and the command that loads it,
   `xz -dc kdos-sdk-<tag>.tar.xz | docker load`.
8. **Signs the checksum list** with `kpkg sign`, which writes `SHA256SUMS.sig`. The key is
   `--key <path>`, else `$KDOS_RELEASE_KEY`, else `build/keys/kdos-release.key`. Its public half is
   the `.pub` beside it, uploaded as `kdos-release.pub`. The signature is checked against that
   public key before anything is uploaded. A missing key stops the run. `--unsigned` releases
   without the signatures and the key, and no machine then takes its tree.
9. **Finds or creates the draft, and writes its notes.** It finds the release among all of the
   repository's releases, drafts included, and creates it as a **draft** when there is none. The
   draft is titled `KDOS <tag>`, followed by ` — <edition>` when the `PRETTY_NAME` of the tagged
   commit's `fs/etc/os-release` names one after an em dash: `KDOS v0.3 — Winter edition`. A create GitHub answers with 422 is a release that came to exist since the
   listing, so the listing is read once more and the release found there is taken. Only when it
   is still absent does the run stop.

   While the release is a draft its notes are rewritten on every run. They are the same text
   `--dry-run` writes to `build/release/<tag>/notes.md`, in this order:
   - About this release: the tag's `ports/RELEASE` with each of its headings one level down.
   - The live ISO `kdos-<tag>.iso`, which starts logged in as `kdos` (password `kdos`, also
     root's), and the joining of its parts when there are several.
   - What a machine needs: x86-64, UEFI or BIOS, 4 GB of memory and Secure Boot off.
   - What the image carries. This is left out when the tag has a `ports/RELEASE`, whose opening
     paragraph says it.
   - The medium the ISO fits.
   - The disk two slots need. It is worked out from the ISO's `system.sfs` and the tag's
     `src/system/kinstall-core` (the limits, `KI_DISK_MARGIN` and `KI_ROOT_FREE_MB` of
     `kinstall-core.h`, and `KI_VOLUME_META_MB` and the default `cfg.swap_mb` of `conf.c`). For
     the current base it is about 30.5 GiB with the default 4 GiB swap, 26.5 GiB with none and
     7.5 GiB for one root. It is left out, with a `FAILED` line, when a figure cannot be read.
   - Links to the tag's Getting started and Installation guides.
   - The check: the `sha256sum -c` command for the download.
   - The signature check with OpenSSL 3, below.
   - With `--volumes` or `--full-iso`, a section `With no network`: what to do with the volumes, the
     full offline ISO's size and parts, `sh kdos-get-full.sh <tag>`, the join by hand on Linux,
     macOS and Windows, and what `LICENCES.txt` says.

   When `ports/RELEASE` has a `What it needs` section of its own, that section is the release's
   requirements and names the live account. The machine sentence, the disk sentence and the live
   account clause are then left out, and only the medium line stays, under Download.
10. **Uploads the assets.** These are the ISO or its parts, the application volumes, the full
    offline ISO's parts and `kdos-get-full.sh`, the SDK, `sources.sha256`, `kdos-ports.tar.xz` and its `.sig`,
    `kdos-update.idx` and its `.sig`, `SHA256SUMS`, `SHA256SUMS.sig` and `kdos-release.pub`. Each
    is hashed again immediately before its upload.
    - An asset already there with the same bytes is kept, so an interrupted run is resumed by
      running it again.
    - An asset already there with other bytes stops the run with exit 2. Delete it by hand, and
      only while the release is still a draft.
    - `SHA256SUMS` and `SHA256SUMS.sig` are the exception while the release is a draft. They list
      this run's files, so a run that adds `--full-iso` or `--volumes` to a draft an earlier run filled replaces
      them.
    - A public release whose `SHA256SUMS` differs from this run's is refused with exit 2 before
      anything is uploaded. So is a run without `--full-iso` or `--volumes` on a release that
      holds the files it adds.
11. **With `--publish`, makes the release public and Latest.** It then checks three things, and
    exits 1 with a `FAILED` line for each that fails.
    - Latest is read the way a visitor's browser reads it: the `Location` an anonymous `HEAD` of
      `https://github.com/kunaldawn/kdos/releases/latest` answers must end in
      `/releases/tag/<tag>`. That costs no API quota, which the anonymous API spends per address.
    - Then every release of the repository is listed with the token, page by page. The run
      refuses a draft still named `untagged-<hex>` (a release GitHub has detached from its tag)
      whose title is the tag's, `KDOS <tag>` with or without its edition or `KDOS <tag>: …`, and
      a second release titled `KDOS <tag>`. A detached draft titled for any other release is
      printed as a `WARNING` and does not change the exit status, because the release this run
      published is already public and Latest; delete it on the releases page.
    - Last, `SHA256SUMS` and `kdos-update.idx` are downloaded from the tag's address with no token
      and compared with the files the run uploaded.
      [Auditing a published release](#auditing-a-published-release) runs these checks on their own.

The draft is visible only to the repository's writers, so the assets go out together when you
publish it. Once it is Latest, an installed machine takes its tree the next time someone asks for
updates: *Refresh* on Discover's Updates page, or `kdos update fetch` at a shell. The nightly update
check reads only what is already on the machine and fetches nothing.

The archive's `sources-<N>` volumes are pre-releases created with `make_latest` false, so none of
them ever takes Latest from a system release.

**The slot image.** Every release carries the signed whole-slot image an installed machine writes
into its inactive A/B slot. (An installed KDOS keeps two copies of the system, A and B, and
updates the one it is not running from; see
[root slot](../06-reference/glossary.md#root-slot).)

Without the image the release has no image lane. `ports/publish --release` prints
`no slot image is published` and goes on, and an installed machine updates through the binhost lane
alone. That lane takes only the packages that are behind, so a package whose recipe did not change
keeps a build against libraries the release may have replaced (see
[The three lanes](../03-architecture/packaging.md#the-three-lanes)).

`script/release-image.sh` makes the image from the root the ISO's `system.sfs` is made from. It
runs as root, because that root holds files only root can read. Which root that is depends on the
build:

- For a `KDOS_IMAGE=base` build that root is the image stage. `--upper
build/image-upper` has the script mount that layer read-only over `--root build/fs` in a mount
  namespace of its own run, so the image holds the base and nothing else.
- Without `--upper` the root is `build/fs` itself. That is right for a `KDOS_IMAGE=full` build,
  and makes an image of every package for a base one.

A layer of the run's own goes on top with `/mnt`, `/media`, an empty `/boot/efi` and the account
files. The manifest therefore names the [ESP](../06-reference/glossary.md#esp) mount point. A v0.2
machine's apply makes no fstab mount points, and would otherwise delete it.

The layer's `/etc/passwd`, `group`, `shadow`, `gshadow`, `subuid` and `subgid` are the root's less
every person's account `/usr/share/kdos/accounts-pristine/v0.2` names (a number in the root's
`login.defs` range for one), which is the live account `kdos` and its group, so the image's account
files differ from the ISO's. A v0.2 machine's apply adds every account only the slot has, and would
otherwise give a machine whose installer renamed or dropped `kdos` a second account at the owner's
uid 1000. The system accounts stay, because a `postinstall.sh` the update runs in the slot reads
the slot's own files (see [Account lists](../03-architecture/packaging.md#account-lists)). The run stops on a root without
that list, which `build/fs` has once `fs/` has been installed into it
(`10_bootstrap:000_file_system.sh`).

```sh
script/release-image.sh --root build/fs --upper build/image-upper --out build/release/<tag>/image \
    --key build/keys/kdos-release.key --version <tag> [--prev <an earlier release's image directory> [--prev-root <its root>]]
```

The script writes these into the output directory:

- `kdos-image.manifest` and its signature;
- the full bundle, cut into parts under 2 GiB;
- one `.delta` per `--prev`;
- the directory's `kdos-update.idx` with its signature, which names each of them.

With `--prev-root` a changed file travels as a zstd patch against the earlier copy; without it,
whole.

A delta serves only a machine whose running slot was written from that earlier image. Filling a
slot from an image records the image in `/var/lib/kdos/image/MANIFEST`, the record a delta is
chosen by. A
machine installed from an ISO has none, so it copies the files it already holds from its running
root and takes the rest from the full bundle. A release whose predecessor published no image, as
v0.2 did not, has no `--prev` to give.

`--version <tag>` makes the image the release's, which `ports/publish --release` requires. The
script compiles the image code from this checkout's `src/system/kdos-tools`, the code every machine
runs to read the image, and verifies the result against the key's public half before it ends.

`ports/publish --release` publishes the directory as `image-<tag>` (step 6). The files at the top
of `build/release/<tag>/` are cleared on each run, while `image/` is kept, as the next release's
`--prev`. What a machine does with them is in
[Packaging](../03-architecture/packaging.md#slot-images).

**The candidate, and the client that reads it.** An installed machine reads the next release with
the update code it already runs, and nothing the release ships changes that code before it has
been read. So before anything is published, a build is turned into a candidate and read by the
client the last release installed, v0.3's.

`testing/rclanes.sh build/rc`, run as root after a build with `KDOS_MAKE_BINHOST=1`, writes the
candidate's three lanes. Each goes in the directory a machine's `update.conf` names with `tree =`,
`binhost =` and `image =`:

- `build/rc/tree/`, the staged `build/image-ports` packed as step 5 above packs a release's tree,
  its `TREE` naming the commit and no release, signed with `build/keys/kdos-release.key`;
- `build/rc/binhost/`, `build/binhost`'s packages hard-linked (copied when `build/rc` is on
  another filesystem) and every other file copied, so the next build's `PACKAGES`, signatures and
  release index leave the lane as it was staged, with its own `kdos-update.idx` of `-` lines whose
  `version` is the commit's first twelve characters, signed again with the binhost key when the
  build wrote another version;
- `build/rc/image/`, `script/release-image.sh` over `build/image-upper` and `build/fs` with
  `--version` that same short commit.

`--no-image` writes the first two without root, and `--key` and `--binhost-key` sign with other
keys. No key is printed.

Root on a build machine is usually the builder container, run as `make release-image` runs it
(`--privileged`, the checkout's `build/` writable). The script signs with the `kpkg` that
`ports/srclib.sh` keeps in `ports/.kpkgbin/`, built by whichever C library first ran it. One the
host built against glibc does not execute in the musl container, and the run stops at `signing the
tree failed`. `KPKG_BIN` names another, such as a copy of the tree's own `build/fs/usr/bin/kpkg`
newer than its sources:

```sh
docker run --pull=never --rm --privileged --network none -v "$PWD:/workspace" -w /workspace \
    -e OWNER="$(id -u):$(id -g)" localhost/kdos-sdk:<tag> sh -c 'cp build/fs/usr/bin/kpkg /root/kpkg &&
    touch /root/kpkg && KPKG_BIN=/root/kpkg bash testing/rclanes.sh build/rc; chown -R "$OWNER" build/rc'
```

`make updatecompat` then runs v0.3's own client, compiled from the `v0.3` tag, against `build/rc`
on a sysroot (a directory holding a system's files) unpacked from the published v0.3 ISO. It fails
on anything a v0.3 machine would refuse or break on:

- more than one build-config hash;
- a signature by another key;
- an asset past a limit;
- a `RELEASE` over 16 KiB;
- a world package the binhost does not cover;
- a slot v0.3's `kpkg check` fails;
- an argument vector of v0.3's `update.c` the candidate's `kpkg` refuses;
- a boot menu line v0.3's `kdos-bootctl` never writes;
- a v0.3 port missing from the tree without a line in `ports/removed-v0.4`;
- a port at v0.3's version and release with another recipe, under `src/` or not named in
  `ports/kept-v0.4`, whose v0.3 build a one-slot machine would keep;
- a slot where an SSH server switched on is off, or an in-place update that loses an edited `/etc`
  file or leaves one nobody edited at v0.3's default;
- a kept v0.3 build that links a soname the candidate lacks or binds a moved Qt's private API;
- an upgrade that empties a directory another package lists, which v0.3's `kpkg` removes.

See [updatecompat.sh](testing.md#updatecompatsh).

**How a download is checked.** Someone who downloads the release checks it, in the directory
holding the ISO and `SHA256SUMS`, with the command below. It takes the ISO's line from the list
and checks the file against it. GNU's `--ignore-missing` would do the same for every downloaded
file, but BusyBox's `sha256sum` refuses that option, so the published command selects the line
instead:

```sh
grep ' kdos-<tag>.iso$' SHA256SUMS | sha256sum -c
```

A release whose ISO is stored as `kdos-<tag>.iso.part01`, `.part02`, … is joined first, in a
command of its own, and only then. On a single-file download the shell would empty the ISO before
`cat` found no part:

```sh
cat kdos-<tag>.iso.part?? > kdos-<tag>.iso
```

The checksum list is itself signed, so that a reader can tell it came from the release key. The
signature over `SHA256SUMS` is checked with OpenSSL 3 and `xxd`, on any system, before KDOS runs.
`<keyid>` is the release's key id, which the notes name:

```sh
{ printf 302a300506032b6570032100; cut -d' ' -f2 kdos-release.pub; } | xxd -r -p > kdos-release.der
awk '$2=="<keyid>"{print $3}' SHA256SUMS.sig | xxd -r -p > SHA256SUMS.sig.bin
openssl pkeyutl -verify -pubin -keyform DER -inkey kdos-release.der -rawin -in SHA256SUMS -sigfile SHA256SUMS.sig.bin
```

It prints `Signature Verified Successfully`. The key id is the first 16 hex digits of the public
key's SHA-256, which `cut -d' ' -f2 kdos-release.pub | xxd -r -p | sha256sum | cut -c1-16` prints.
On a running KDOS the same check is:

```sh
KPKG_KEYRING=<dir holding kdos-release.pub> kpkg verify-pkg SHA256SUMS
```

A public key downloaded beside the list it signs proves only that the two agree. What to compare
against a copy obtained another way is the key id, which `kpkg keygen` and `kpkg sign` print and
the release notes repeat.

**The source list.** `ports/publish --freeze <tag>` writes the list of every source the tag's
recipes name, and `--release` runs it as its step 2. It does four things:

1. Extracts the tag's recipes with `git archive`, so the list reflects the tag and not your working
   tree.
2. Writes `build/freeze/sources-<tag>.sha256` in `sha256sum` format, one `<hash>  <port>/<file>`
   line per source, sorted.
3. Checks every hash against the archive, and exits 1 listing any that are missing. Publish those
   with `ports/publish` first.
4. On its own, attaches the list as `sources.sha256` to the release `<tag>` on `$KDOS_REPO`
   (default `kunaldawn/kdos`), creating a draft release pointing at the tag when none exists.

It never replaces an existing `sources.sha256` with different contents; it exits 2 instead. Two
options stop it early:

- with `--check` it stops after step 3 and says what it would attach;
- with `--dry-run`, as with `--release --dry-run`, it stops after step 2, since it uses no network.

Uploading needs a token in `$KDOS_SOURCES_TOKEN` or `~/.config/kdos/sources-token`. The file is
refused when anyone but you can read it; see
[Publishing sources](writing-ports.md#publishing-sources).

Leave GitHub's immutable releases **off** on `kunaldawn/kdos`. The source archive's `sources-<N>`
volumes live in the same repository, and the setting applies to all of them. It would freeze each
volume at its first publication, after which no new source could be added to it.

### The offline media

A release can carry its prebuilt packages for a machine with no network, as application volumes for
any stick and as a full offline ISO.
[The offline media](../03-architecture/packaging.md#the-offline-media) says what each is and how a
machine finds it.

Both are made from the same tag after the live ISO, by one step. The first command below makes them,
and the next three run the publishing steps with them:

```sh
make build KDOS_MAKE_BINHOST=1 KDOS_ISO_OFFLINE=1 BUILD_ARGS="--phases 70_image --steps 70_image:112_offline.sh"
make release TAG=<tag> PUBLISH_ARGS="--volumes build/iso-build/volumes --full-iso build/iso-build/kdos-full.iso --dry-run"
make release TAG=<tag> PUBLISH_ARGS="--volumes build/iso-build/volumes --full-iso build/iso-build/kdos-full.iso"   # before release-publish
make release-publish TAG=<tag> PUBLISH_ARGS="--volumes build/iso-build/volumes --full-iso build/iso-build/kdos-full.iso"
```

`script/app-volumes.sh <binhost dir> <output dir>` writes the volumes alone, on any machine with
bash, GNU tar and awk, and needs no build container.

**What the step checks.** `112_offline.sh` stops, with a `FATAL:` line, unless:

- the live ISO is there;
- `build/binhost`'s index is a build's own and signed by this build's key;
- every file the index names has its SHA-256, and no other file but a public key lies there;
- every package the live ISO was installed from is in that index;
- the live ISO's `/ports/TREE` and the index name the same release, or the tree names none and the
  build is of no tag;
- the written ISO boots by the tests of `110_iso.sh`, carries the live ISO's `system.sfs` byte for
  byte, and holds every file of the binhost at its size.

**Size and disk.** `KDOS_ISO_MAX` does not gate either. The ISO is the live ISO and the binhost
together, and the volumes are the binhost again, so the two take a little over twice the binhost
beside it. `ports/publish` hashes the parts where they lie and cuts them one at a time, so an
upload needs 1,900 MiB more and no second copy.

**Publishing them.** `ports/publish --release <tag> --full-iso <path>` checks the ISO as it checks
the live one (its `/ports/TREE`, `/ports/RELEASE` and `/etc/os-release` name the tag). It also
checks:

- that its `/sources/binhost/kdos-update.idx` is a medium's index, names `version <tag>` and, when
  the binhost lane goes up in the same run, is that lane's index byte for byte;
- that the tag has `script/kdos-get-full.sh`;
- that the script's `KEYID` is the key `SHA256SUMS` is signed with.

`--volumes <dir>` checks that the directory holds the whole set of volumes of the tag, that each is
smaller than one asset and opens with the same index and signature as the binhost lane, and that
together they hold each package the index names once, with the SHA-256 it gives.

Each failure is a `FAILED` line. The ISO always goes up in parts of `$KDOS_PART_SIZE` bytes, at most
99, which `SHA256SUMS` lists with the whole image. The volumes go up as they are.

Run it while the release is a draft. Once the release is public its `SHA256SUMS` is never
replaced, and the run is refused. Every later run for the tag, `make release-publish` among them,
passes the same `--full-iso` and `--volumes`. A run without one on a release that holds its files is
refused, since its `SHA256SUMS` and notes would leave them out.

**Downloading the ISO.** `kdos-get-full.sh`, published in the release, is how a person on Linux gets
the image. `sh kdos-get-full.sh
<tag>` does this:

1. It downloads `SHA256SUMS`, its signature and the key.
2. It checks the key's id against the one the script carries, and the signature with
   `openssl pkeyutl -verify`, as the download page does by hand.
3. It fetches each part from the GitHub release into `<part>.dl`, continuing one a stopped run
   left, and checks it. A part whose bytes do not match is fetched once more from the start.
4. It joins the parts and checks the image.

It needs a POSIX shell, curl or wget, OpenSSL 3 and `xxd`. `-d DIR` names the directory,
`-k KEYID` another key, and `--remove-parts` deletes the parts once the image is checked.
`KDOS_GET_GITHUB` replaces the download root for a test.

### Auditing a published release

`make audit-release TAG=<tag>` checks a published release the way a visitor reaches it, with no
token. It runs `ports/publish --audit <tag>`, changes nothing, and exits 1 with a `FAILED` line for
each of these that is not so:

- GitHub's Latest is the tag's release.
- `SHA256SUMS` and `kdos-update.idx` download from `releases/download/<tag>/`. An installed machine
  and the download page both read that address, and a release GitHub has moved to an
  `untagged-<hex>` tag answers 404 there while its own page still opens.
- No public release sits on an `untagged-<hex>` tag under the tag's title.

`--release <tag> --publish` runs the same checks after it makes a release public, and compares the
two downloads with the files it uploaded. Each download is tried three times, `KDOS_LINK_WAIT`
seconds apart, since GitHub can take a moment to serve a release it has just published.

### Withdrawing a release

Use this to take a release down from GitHub. `ports/publish --withdraw <tag>` deletes a release
whole:

- the system release `<tag>`;
- its lanes `binhost-<tag>-NN` and `image-<tag>`;
- any draft named `untagged-<hex>` titled `KDOS <tag>`, `KDOS <tag> — <edition>` or `KDOS <tag>: …`;
- the tags `<tag>`, `image-<tag>` and `binhost-<tag>-NN` on GitHub.

It takes only a release tag (`v<digit>…`), so no archive volume and no other release can match. It
lists what it found, each release with its asset count, and asks for the tag to be typed back on
standard input. Anything else deletes nothing. `--dry-run` lists and stops.

```sh
ports/publish --withdraw <tag> --dry-run     # what would go
ports/publish --withdraw <tag>               # type <tag> to confirm
```

The deletion goes in this order:

1. The assets go first, `KDOS_PUBLISH_JOBS` (16) at a time, because GitHub answers 502 to deleting
   a release of a thousand assets and keeps it. An asset that does not go is tried three more
   rounds, after a minute when GitHub throttled.
2. Then each emptied release goes.
3. Then the tags go, but only once every release is gone, since a tag deleted under a release that
   stays leaves that release detached.

A fresh paged listing and a lookup of each tag must then find none of them, or the run exits 1 and
names what is left. Running it again finishes the job. The tag in your clone is left for
`git tag -d <tag>`.

Fixes after a release is public are a new tag, not a withdrawal: a machine that fetched the
withdrawn tree keeps it.

## See also

- [How KDOS is built](how-kdos-is-built.md): the whole build as one story, from clone to ISO
- [How KDOS differs](../01-philosophy/how-kdos-differs.md): why the sources are pinned and the
  build is self-hosting, compared with other distributions
- [The ports catalogue](../06-reference/ports-catalogue.md): every port, by shelf and phase
- [The build system](build-system.md): phases, snapshots, build plans, the chroot
- [Writing ports](writing-ports.md): adding or changing a recipe, and publishing its sources
- [Build troubleshooting](build-troubleshooting.md): recurring failures, by symptom
- [Testing](testing.md): what to run before believing a change
- [The C libraries](c-libraries.md): what KDOS programs are built on
- [Getting started](../02-user-guide/getting-started.md): the same build, from a user's side

<!-- book-nav -->
---

*Part V — Building and developing, chapter 31.* Previous: [30. How KDOS is built](how-kdos-is-built.md) · [Contents](../README.md) · Next: [32. The build system](build-system.md)
