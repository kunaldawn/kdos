# The build host and the builder image

KDOS is built inside a [container]{.idx term="build container"}. Your machine provides the container
engine (Docker or Podman), the network for fetching sources, and the disk. It provides no compiler and
no library, so a build starts from the same tools whichever distribution you run.

Building outside the container is not supported. The first two phases use whatever compiler and tools
they find, so the result would depend on your machine.

## The engine and the builder

Nothing needs setting for a first build: `make build` finds the engine and downloads the builder
image once. Set these on the `make` command line to choose otherwise:

| Variable | Effect |
|:--|:--|
| `KDOS_ENGINE=docker` or `podman` | The engine. Unset, `script/lib/engine.sh` takes Docker when its daemon answers, and Podman otherwise |
| `KDOS_BUILDER=kdos` | The default: build in the KDOS SDK |
| `KDOS_BUILDER=alpine` | Build in `os-dev`, made from the repository's `Dockerfile` |
| `KDOS_SDK=<ref>` | Build in another SDK image that the engine already holds |

Both images are built on [musl](../../kdos/06-reference/glossary.md#musl), as KDOS is. A builder with
another C library does not work: six `10_bootstrap` steps would take the build for a cross build; see
[Part III](../03-bootstrap/intro.md).

## The KDOS SDK

The SDK is KDOS's own build tools, from an earlier release than the tree: GCC, binutils, musl, the GNU
userland, Python, git, curl and [kpkg](../17-appendices/glossary.md#kpkg), and the Rust, Go, Node.js
and Haskell tools that [vendor bundles](../17-appendices/glossary.md#vendor-bundle) are made with.

`ports/sdk.idx` pins it in one line:

```text
<sha256> <size> <release> <asset> <ref>
```

`<asset>` is a file of `<release>` on GitHub, and `<ref>` is the name the image loads as. When the
engine does not hold that image, `make build` downloads the file into `build/sdk/`, checks its size
and SHA-256, and loads it. A file that does not match is deleted. The pin is all a clone has to trust
the download by.

`make sdk-pull` does the same on its own. `KDOS_SDK_BASE` replaces the address releases are downloaded
from with a mirror, or with a `file://` directory that holds `<release>/<asset>`.

To build in an SDK of your own, load its archive first. Nothing checks it:

```bash
make sdk-load SDK_FILE=build/sdk/kdos-sdk-<tag>.tar.xz
make build KDOS_SDK=localhost/kdos-sdk:<tag>
```

## The Alpine image

`os-dev` trusts no KDOS binary. It is the way to bootstrap KDOS from nothing, the builder of a tree
whose `ports/sdk.idx` pins no SDK, and a check on the SDK: the same tree built in both gives the
[same packages](../../kdos/03-architecture/packaging.md#reproducible-packages), with a few exceptions.

This is the whole image:

<!-- kfs:include Dockerfile lines=11-41 pin=6c10733f337a -->

- **`gcc`, `g++`, `musl-dev`, `linux-headers`** build the
  [cross toolchain](../17-appendices/glossary.md#cross-toolchain) and `kdosbuild`. The cross compiler
  then builds the root, so nothing these compile is installed in it.
- **[`make`]{.idx}, [`bison`]{.idx}, [`flex`]{.idx}, [`texinfo`]{.idx}** are what binutils, GCC and the
  GNU packages call while they build.
- **`bash`, `coreutils`, `grep`, `sed`, `gawk`, `findutils`, `diffutils`, `patch`** are the GNU
  tools that upstream tests against, in place of Alpine's BusyBox. The build scripts are bash scripts.
- **`tar`, `xz`, [`zstd`]{.idx}** unpack the sources and pack the [snapshots]{.idx term="snapshot"}.
- **`rsync`** is called by the kernel's `headers_install`.
- **`python3`, [`git`]{.idx}, `curl`, `wget`, `nano`** and the `-doc` packages are for a person working
  in the image. `.git` is not mounted in the build, so `git` cannot see the checkout there.

Under this builder, `make build` rebuilds the image when the `Dockerfile` has changed, which needs the
network.

## How make build starts the container

`make build` refuses to start when:

- `build/iso-build/kdos.iso` is in use, normally by a virtual machine, which would then get I/O errors.
  Only a machine with `fuser` can tell. `ALLOW_ISO_IN_USE=1` overrides it;
- the checkout is on a `release/*` branch or a release tag and `KDOS_MAKE_BINHOST=1` is not set,
  because a release keeps every package it builds. `KDOS_NO_BINHOST='<reason>'` lets one run through;
- a setting has a value it cannot use, or the commit carries several
  [release tags](../../kdos/05-developer/build-system.md#the-release-tag) and `KDOS_GIT_TAG` names none
  of them.

It then starts the builder image:

<!-- kfs:include Makefile lines=316-350 pin=73793d4fcea9 -->

### The meaning of the switches

`--pull=never`
:   A missing image is an error. Without this the engine could fetch an image of the same name from a
    public registry.

`--network none`
:   The build cannot download anything. A port that tries fails at once; see
    [Offline by construction](../../kdos/01-philosophy/principles.md#offline-by-construction).

`--cpu-shares`, `--cpus`
:   `KDOS_CPU_SHARES`, 256 by default, is the build's weight against other programs: an idle machine
    still gives it every thread. `KDOS_JOBS` sets a hard cap as well as the job count. Neither is
    passed to a rootless engine that has no cgroup `cpu` controller.

`--privileged`
:   The later phases mount `/proc`, `/sys` and `/dev` in the new root and `chroot` into it.

`-e HOST_UID`, `-e HOST_GID`
:   When the build ends, the files under `build/` are given back to this user, except
    [the root being built](build-tree.md#fs-the-root-being-built) and the image phase's layers over it.
    Under a rootless engine both are
    empty, because the container's root is already you.

`-e KDOS_GIT_…`
:   The commit, its date and time, whether the checkout has changes, and the release tag. The container
    has no `.git`, so it cannot ask. The image phase stamps them into the image, the tag only
    when the checkout has no changes.

The other `-e KDOS_…` lines
:   The settings of the build and the image.
    [The first build](../../kdos/05-developer/developing.md#the-first-build) lists them with their
    defaults.

`-v …/build:/workspace/build`
:   The one place the build can write. Everything it makes is there.

`-v …:ro`
:   The rest of what the build reads. It is read-only, so a build cannot change its own sources.

`$(ENGINE_TTY)`
:   `-it` when `make` is reading from a terminal. Without one, `kdosbuild` prints plain lines.

The last line names the image and runs [`script/kdosbuild.sh`](kdosbuild.md) with your `BUILD_ARGS`.

## A shell in the container

To look at a tree with the tools the build has, open a shell in the builder image:

```bash
make sdk-shell
```

You are root in `/workspace`, which is your checkout, writable and with the network on. To have the
build's own mounts and no network, type the run by hand, with `podman` in place of `docker` if that is
your engine:

```bash
docker run --rm -it --pull=never --network none --privileged \
    -v "$PWD/build:/workspace/build" \
    -v "$PWD/src:/workspace/src:ro" -v "$PWD/fs:/workspace/fs:ro" \
    -v "$PWD/script:/workspace/script:ro" -v "$PWD/ports:/workspace/ports:ro" \
    -v "$PWD/docs:/workspace/docs:ro" -v "$PWD/testing:/workspace/testing:ro" \
    -v "$PWD/Makefile:/workspace/Makefile:ro" -v "$PWD/Dockerfile:/workspace/Dockerfile:ro" \
    -v "$PWD/LICENSE:/workspace/LICENSE:ro" \
    "$(script/lib/sdk.sh builder)" bash
```

Under rootful Docker, a file you create here belongs to root on your machine. Remove it from a
container again.

To go on into the root being built, run `script/chroot/exec.sh bash`; see
[A shell in the chroot](../04-chroot/entering.md#a-shell-in-the-chroot).

## See also

- [Container engines and the builder image](../../kdos/05-developer/developing.md#container-engines-and-the-builder-image): the same choices, in the KDOS book
- [What a development machine needs](../../kdos/05-developer/developing.md#what-a-development-machine-needs): the engine, the disk and the optional tools
- [Sources and the archive](sources.md): what to fetch before the first build

<!-- book-nav -->
---

*Part I. Preparing, chapter 1.* Previous: [Part I. Preparing](intro.md) · [Contents](../README.md) · Next: [2. Sources and the archive](sources.md)
