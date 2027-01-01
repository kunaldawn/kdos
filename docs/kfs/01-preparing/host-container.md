# The build host and the builder image

KDOS is built inside a [container]{.idx term="build container"}: an isolated environment with its
own files and programs, kept apart from those of your machine and started by a container engine
such as Docker or Podman. Every [phase](../17-appendices/glossary.md#phase) of the KDOS build runs
inside one container image, the *builder image*. A container image is the packaged set of files a
container starts from.

There are two builder images:

- **The KDOS SDK**, the default. It is KDOS's own build tools from the release before this tree.
  The file `ports/sdk.idx` pins it, which means the file records exactly which SDK to use.
- **`os-dev`**, built on Alpine Linux from the repository's own `Dockerfile`.

Read this chapter before your first build, or when you need to look inside a build by hand. It
explains:

- how the container engine and the builder are chosen;
- what each builder holds;
- the container run that `make build` starts, switch by switch;
- how to open a shell in the same container yourself.

## Why a container, and no other host

The container is there so that every build starts from the same tools, whichever machine runs it.

Your machine provides three things: a container engine (Docker or Podman), the network for
fetching sources, and disk space. It provides no compiler, no library and no tool that reaches the
result.

The first two phases, `00_cross` and `10_bootstrap`, compile with whatever compiler and userland
they find. The userland is the set of basic command-line tools of a system, such as the shell and
the file utilities. What those phases find is the container's compiler and userland, which are the
same on every machine. Every later phase runs inside the root those two phases built, the
directory tree that becomes the new system, and uses that root's own compiler. So a build on one
developer's machine and a build on another's start from identical tools, whatever distribution
each runs.

There is no supported way around the container. A build on your machine's own toolchain (its
compiler and the tools that go with it) would:

- make the cross compiler with your compiler;
- configure the bootstrap with your userland;
- possibly link against your libraries.

None of that is tested, and the result would depend on the machine that made it.

The container also gives the build two properties it relies on:

- **It has no network.** A [port](../17-appendices/glossary.md#port) that tries to download
  something fails at once instead of quietly depending on the download.
- **It is privileged.** The later phases can mount filesystems inside the new root and `chroot`
  into it, which means running programs with that directory as their `/` (see
  [chroot](../17-appendices/glossary.md#chroot)).

Both builders are built on [musl](../../kdos/06-reference/glossary.md#musl), the C library KDOS
itself uses. A C library is the library nearly every program on a system links against to reach
the kernel. Because the builders use musl:

- the compilers that start the bootstrap already produce musl programs;
- the tools `make build` compiles for itself inside the container, kdosbuild among them, are musl
  programs as well. kdosbuild is the build orchestrator, the program that runs the phases (see
  [kdosbuild](../../kdos/06-reference/glossary.md#kdosbuild)).

Four `10_bootstrap` steps depend on this. Each leaves it to configure to decide whether it is
cross-compiling. Configure is the script a source package runs to examine the system before it
builds, and cross-compiling means building programs for a different kind of system from the one
doing the building. Configure decides by running a test program against
`/lib/ld-musl-x86_64.so.1`, which both builders have. A builder on another C library would turn
those four steps into cross builds.

Two pages of the KDOS book give the reasons behind these choices:

- [musl as the host C library](../../kdos/01-philosophy/decisions.md#musl-as-the-host-c-library)
  says why the system is musl at all.
- [GNU at every name](../../kdos/01-philosophy/decisions.md#gnu-at-every-name-no-multi-call-userland)
  says why the bootstrap builds the GNU userland rather than relying on a smaller one.

## The engine and the builder

Two choices are made before any container starts: which container engine runs it, and which
builder image it runs. These are the `Makefile`'s lines that choose both:

<!-- kfs:include Makefile lines=172-203 pin=1c4fd9751659 -->

### The meaning of the settings

`KDOS_ENGINE`
:   The command every container of the tree is started with, `docker` or `podman`. When you leave
    it unset, `script/lib/engine.sh` answers: a real Docker whose daemon (its background service)
    replies, else Podman. A `docker` command that is really Podman's compatibility shim says so in
    `docker --version`. It counts as Podman, since it has Podman's rootless behaviour and none of
    Docker's.

`kdos_rootless`, `kdos_cpu`, `kdos_kvm`
:   What `script/lib/engine.sh rootless`, `cpu` and `kvm` answer for that engine. Each is asked
    once, by the first target that needs it.

    - A *rootless* engine runs its containers in a user namespace you own. A user namespace is a
      kernel feature that gives a group of processes their own set of user ids. The container's
      root is you, and any other user inside is one of your subordinate ids on the host, the
      extra user ids the host sets aside for your account.
    - `cpu` says whether `--cpus` and `--cpu-shares` take effect. For a rootless engine that needs
      the cgroup `cpu` controller delegated to your user. A cgroup is the kernel's way of limiting
      and measuring the resources a group of processes uses.
    - `kvm` is how the [rig](../../kdos/06-reference/glossary.md#rig), the virtual-machine harness
      used for testing, is handed `/dev/kvm`.

`KDOS_BUILDER`
:   `kdos`, the default, or `alpine`; `make build` refuses anything else.

`KDOS_SDK`
:   The KDOS SDK image's name.

    - Unset, it is the `<ref>` of the pin in `ports/sdk.idx`, read by `script/lib/sdk.sh ref`. The
      read is quiet, so a target that starts no container never reports on the pin.
    - Set, it names another SDK the engine already holds.

    A malformed pin reads as none here. `make build` and `make sdk-shell` then run `sdk.sh ref`
    again, which stops them with what is wrong with the line.

`kdos_builder`, `kdos_builder_image`
:   The builder in force and its image. `kdos` with an SDK named gives the SDK; `alpine`, or a tree
    whose `ports/sdk.idx` pins nothing, gives `os-dev`.

## The KDOS SDK

The SDK is the default builder: a ready-made image, downloaded once per pin, that holds KDOS's own
build tools.

`localhost/kdos-sdk:<tag>` holds the build tools of a released KDOS build tree:

- GCC, binutils and musl;
- GNU make, bash and the GNU userland;
- bison, flex, texinfo and the kernel headers;
- Python, git and curl;
- `kpkg`, the [package manager](../17-appendices/glossary.md#kpkg);
- the toolchains that [vendor bundles](../17-appendices/glossary.md#vendor-bundle) are generated
  with: Rust, Go, Node.js, GHC and cabal.

It is published as the release asset `kdos-sdk-<tag>.tar.xz`. It carries the labels
`io.kdos.toolchain.rust`, `.go`, `.node`, `.ghc` and `.cabal`, which hold the versions of those
five toolchains. [`make fetch`](sources.md) compares them with this tree's recipes.

`ports/sdk.idx` pins the SDK. Its first line that is neither blank nor a `#` comment is

```text
<sha256> <size> <release> <asset> <ref>
```

The fields mean:

- `<asset>` is a release asset of `<release>` on GitHub.
- `<sha256>` and `<size>` are that file's SHA-256 checksum and size. A checksum is a short value
  computed from a file's contents, which changes if the file does.
- `<ref>`, always under `localhost/`, is the name the image loads as.

The release signing key is not in git, so this line is the whole of a clone's trust in the
download.

An image cannot carry the hash of the commit that pins it. So a tree pins the SDK of the release
before it, and the pin for a release is committed after that release is published.

`make build` runs `script/lib/sdk.sh ensure` first. When the engine does not hold the pinned image,
it runs `make sdk-pull`, which:

1. downloads the asset into `build/sdk/` with `curl`;
2. deletes it unless its size and SHA-256 are the pin's;
3. decompresses it with `xz` into `<engine> load`;
4. checks that the engine now holds `<ref>`.

That is the one download `make build` makes, once per pin.

Two settings change where the SDK comes from:

- `KDOS_SDK_BASE` replaces the address release names are joined to,
  `https://github.com/kunaldawn/kdos/releases/download`. A mirror, or a `file://` directory
  holding `<release>/<asset>`, then serves the same pin.
- `make sdk-load SDK_FILE=<archive>` loads a local archive with nothing to check it against, and
  `make build KDOS_SDK=<ref>` then builds in it.

## The Alpine image

`os-dev` is the builder that trusts no KDOS binary. It has three roles:

- It is the bootstrap from nothing.
- It is the builder of a tree whose `ports/sdk.idx` pins no SDK.
- It is the other half of a reproducibility check. The same tree built in both builders gives the
  same packages, which the package store's check mode (`KDOS_PKG_STORE=check`) compares byte for
  byte. `linux`, `python3` and `libcamera` are the exceptions: they differ between any two builds
  in either builder (see
  [Reproducible packages](../../kdos/03-architecture/packaging.md#reproducible-packages)).

The base image:

<!-- kfs:include Dockerfile lines=11-11 pin=ef0b31e6ca9d -->

and everything installed on top of it, with the settings the build expects:

<!-- kfs:include Dockerfile lines=14-41 pin=1e5d163c64f2 -->

### The meaning of the packages

`gcc`, `g++`, `musl-dev`, `linux-headers`
:   The compilers that build the [cross toolchain](../17-appendices/glossary.md#cross-toolchain)
    in `00_cross` and kdosbuild itself, and the C library headers and kernel headers they compile
    against. Nothing they produce is installed into the new root: they build the cross compiler,
    and the cross compiler builds the root. The libraries GCC itself needs, GMP, MPFR and MPC, are
    not taken from Alpine. The cross GCC script unpacks them from their own ports and builds them
    inside GCC's source tree.

[`make`]{.idx}, [`bison`]{.idx}, [`flex`]{.idx}, [`texinfo`]{.idx}
:   What the configure scripts and makefiles of binutils, GCC and the GNU userland call while they
    build: `bison` and `flex` generate parsers, and `texinfo` provides `makeinfo` for their manuals.

`bash`, `coreutils`, `grep`, `sed`, `gawk`, `findutils`, `diffutils`, `patch`
:   The GNU userland. With it, `00_cross` and `10_bootstrap` configure and build under the same
    tools upstream tests against, and that the tree's own later phases use, rather than under the
    BusyBox applets an Alpine image has by default. The build scripts are bash scripts.

`tar`, `xz`, [`zstd`]{.idx}
:   Three archive tools:

    - GNU tar unpacks the sources of `00_cross` and `10_bootstrap` and writes every
      [snapshot]{.idx}, the archive of a completed phase's result (see
      [snapshot](../17-appendices/glossary.md#snapshot)).
    - `xz` is for the many sources shipped as `.tar.xz`.
    - `zstd` is what kdosbuild compresses phase snapshots with when it is present.

    The later phases unpack their sources with the tools of the root being built.

`rsync`
:   Called by the kernel's `headers_install` target, which `10_bootstrap` uses to install the Linux
    API headers into the root.

`python3`, [`git`]{.idx}, `curl`, `wget`, `nano`, `bash-doc`, `coreutils-doc`, `gcc-doc`
:   No step of `00_cross` or `10_bootstrap` names these. They make the image a usable shell for
    looking at a tree by hand. The repository's `.git` directory is never mounted into the
    container, so `git` there cannot see the checkout.

`ENV LANG=C.UTF-8`
:   The snapshot archives hold UTF-8 file names, and kdosbuild draws its build screen in UTF-8.

`WORKDIR /workspace`, `CMD`
:   The repository is mounted at `/workspace`, and a container started with no command runs the
    build. `make build` names the command explicitly.

Under `KDOS_BUILDER=alpine` the image is rebuilt by every `make build`, which runs
`<engine> build -t os-dev .` first. The engine's cache makes that instant when the `Dockerfile` has
not changed. When it has changed, building the image is the one part of `make build` that uses the
network: it pulls the Alpine image and its packages.

## How make build starts the container

`make build` is the command that builds KDOS. Before it starts the container it checks its
settings and works out which release it is building. This is the whole of the `make build` target,
with the release tag it works out first:

<!-- kfs:include Makefile lines=259-350 pin=17b7fa213174 -->

### The meaning of the switches

`check-iso-free`
:   A prerequisite target, which is one `make` runs before the target itself. It refuses to start
    while `build/iso-build/kdos.iso` is held open by another process, normally a virtual machine
    booted from it, because rewriting an image under a running guest gives that guest I/O errors.
    It asks `fuser`, so on a machine without `fuser` it checks nothing.
    `make build ALLOW_ISO_IN_USE=1` overrides it.

`check-binhost-flag`
:   A prerequisite target that refuses a build without `KDOS_MAKE_BINHOST=1` while the checkout is
    on a `release/*` branch or has a release tag on `HEAD`. A release keeps every package it
    builds for its [binhost](../15-image/010-binhost.md), its repository of prebuilt packages. A
    run without the flag keeps none, so the binhost's gate would fail the next run with it.
    `KDOS_NO_BINHOST='<reason>'` lets one run through and prints the reason; a blank reason is
    refused.

The first six `case` lines
:   Check six settings before anything else runs. They refuse:

    - a `KDOS_IMAGE` that is not `base` or `full`;
    - a `KDOS_JOBS` that is not a positive whole number;
    - a `KDOS_ISO_GATE` that is not `0` or `1`;
    - a `KDOS_ISO_MAX` that is not a positive number of bytes;
    - a `KDOS_ISO_SOURCES_MAX` that is neither `0` nor a positive number of bytes;
    - a `KDOS_ISO_OFFLINE` that is not `0`, `1`, `iso` or `volumes`, or one other than `0` together
      with `KDOS_ISO_SOURCES=1`, which writes no live ISO to make the offline media from.

    An empty `KDOS_JOBS`, the default, passes.

The three tag lines
:   Work out which release this image is. A release tag is a git tag named `v` followed by a
    digit, such as `v0.2`, lightweight or annotated; the archive tags `sources-N`, `src-*` and
    `packs-*` never name a release.

    - With `KDOS_GIT_TAG` empty, the default, the release is the one release tag on `HEAD`
      (`git tag --points-at HEAD --list 'v[0-9]*'`). A `HEAD` with no release tag gives no
      release name, and so does `KDOS_GIT_TAG=none`.
    - With `KDOS_GIT_TAG=<tag>`, the release is that tag.

    The build stops before anything runs in three cases: when `HEAD` carries several release tags
    and `KDOS_GIT_TAG` names none of them, when the name is not a release tag on `HEAD`, or when
    it is not a name `ports/publish --release` accepts. Each error message is listed in
    [The release tag](../../kdos/05-developer/build-system.md#the-release-tag).

The `KDOS_BUILDER` and engine lines
:   Refuse a `KDOS_BUILDER` other than `kdos` or `alpine`, and stop when there is no container
    engine at all.

The builder lines
:   Make sure the builder image exists.

    - Under the KDOS SDK, `script/lib/sdk.sh ensure` makes sure the engine holds it, pulling the
      pinned one when it is missing (see [The KDOS SDK](#the-kdos-sdk)).
    - Under `os-dev`, the engine builds it from the `Dockerfile`. When that is because
      `ports/sdk.idx` pins nothing, the build says so first, and stops instead on a pin it cannot
      read.

`--pull=never`
:   A missing image is an error, never a download. Without it an engine asked for a name it does
    not hold could fetch an image of that name from a public registry.

`--network none`
:   The container has no network interface but loopback, the interface a machine uses to talk to
    itself. The build is a function of the sources `make fetch` placed beforehand, and a port
    whose build tries to download anything fails immediately. See
    [Offline by construction](../../kdos/01-philosophy/principles.md#offline-by-construction).

`--cpu-shares=$(KDOS_CPU_SHARES)`
:   A weight, 256 unless you set `KDOS_CPU_SHARES`, not a limit: an idle machine gives the build
    every thread, and a busy one shares the processor between the build and everything else. It
    is passed only when the engine can apply it, because a rootless engine without the cgroup
    `cpu` controller refuses to start a container that asks.

`--cpus=...`
:   Present only when you set `KDOS_JOBS`, on the same condition. It caps the container at that
    many processors, because cargo and go size their own parallelism from the container's
    processor limit rather than from the job count. The cap is lowered to the number the machine
    has when that is fewer, since the engine refuses a larger one.

`--rm`
:   The container is deleted when the build ends. Everything the build keeps is under `build/`,
    which is on your disk.

`--privileged`
:   The package phases mount `/proc`, `/sys`, `/dev` and the repository inside `build/fs` and
    `chroot` into it, in a mount namespace of their own, so that those mounts are visible only to
    them. A container needs these privileges to do so. Under a rootless engine they are the
    privileges of your own user namespace.

`-e HOST_UID`, `-e HOST_GID`
:   Your user and group, under a rootful engine, which is one whose containers run as the
    machine's real root. The build runs as the container's root, and when it ends,
    `script/kdosbuild.sh` gives every entry of `build/` back to you, with these exceptions:

    - `build/fs`, which must stay root's because it is the root filesystem of the system being
      built;
    - the image stage's `build/image-upper`, `build/image-work` and `build/image-root`, which
      are layers of that root;
    - `build/podman`, if one exists. No step creates it, but a podman container store there must
      keep its owner, because podman refuses a store owned by anyone other than the user running
      it.

    See [kdosbuild](kdosbuild.md). Under a rootless engine both are empty and nothing is handed
    back: the container's root already is you, and a chown to your uid from inside would give the
    files to one of your subordinate ids.

`-e KDOS_JOBS`
:   The job count every phase uses for make, `cmake --build`, ninja and cargo. Empty, it is computed
    inside the build from the machine's threads and memory.

`-e KDOS_GIT_COMMIT`, `KDOS_GIT_DIRTY`, `KDOS_GIT_DATE`, `KDOS_GIT_TIME`, `KDOS_GIT_TAG`
:   The current commit, whether the working tree has changes (untracked files count), the
    commit's date and time, and the release tag worked out above. The container cannot ask git,
    so they are passed in. kdosbuild records them in each snapshot. The image phase stamps the
    commit into `/etc/os-release` and `/ports/TREE`, and the tag into `/ports/TREE` only when
    the tree is clean (see
    [The recipe tree](../15-image/105-ports.md#the-stamp-and-the-key)).

`-e KDOS_ISO_SOURCES`, `KDOS_ISO_OFFLINE`, `KDOS_PACK_KDOS`, `KDOS_MAKE_BINHOST`, `KDOS_SDK_IMAGE`, `KDOS_ISO_COMP`, `KDOS_ISO_BLOCK`, `KDOS_ISO_MAX`, `KDOS_ISO_GATE`, `KDOS_ISO_SOURCES_MAX`, `KDOS_IMAGE`
:   Switches that change what the image phase produces. All are off or at their defaults unless you
    set them on the `make` command line:

    - `KDOS_IMAGE` is `base`, an ISO of the base alone (see
      [The image stage](../15-image/017-stage.md)).
    - `KDOS_ISO_GATE` is `1`, which fails a base ISO larger than `KDOS_ISO_MAX`, 2,040 MiB.
    - `KDOS_ISO_SOURCES_MAX` is `0`, no limit on a `KDOS_ISO_SOURCES=1` image (see
      [The ISO](../15-image/110-iso.md#the-size-gate)).

    The table in [The first build](../../kdos/05-developer/developing.md#the-first-build) gives
    each.

`-e KDOS_CCACHE`, `KDOS_PKG_STORE`, `KDOS_PKG_STORE_MAX`
:   The compiler cache, on by default, and the package store, off by default. Both change how much a
    build rebuilds and nothing about what it produces; see
    [The compiler cache](../../kdos/05-developer/how-kdos-is-built.md#the-compiler-cache) and
    [The package store](../../kdos/05-developer/how-kdos-is-built.md#the-package-store).

`-v $(pwd)/build:/workspace/build`
:   The one writable mount. Everything a build makes, from the cross compiler to the ISO, is under
    `build/`.

`-v ...:ro` for `src`, `fs`, `script`, `ports`, `docs`, `testing`, the `Makefile`, the `Dockerfile` and `LICENSE`
:   The rest of the repository, read-only, so that a build cannot change its own sources.

    - `docs` is there for the two ports that render the books, `kdos-doc` for the KDOS book and
      `kdos-kfs` for this one.
    - `testing` is there for the checks the image phase runs.
    - The `Makefile` and the `Dockerfile` are there so that this book, rendered inside the build,
      can show the listings of this chapter, and so that a developer medium made with
      `KDOS_ISO_SOURCES=1` carries both.
    - `LICENSE` is there for the `10_bootstrap` step that installs it into the root as
      `/usr/share/licenses/kdos/LICENSE`.

    Nothing else of the repository is mounted: the container has no `.git` and none of the other
    files at the top of the checkout.

`$(ENGINE_TTY)`
:   `-it` when `make` itself is reading from a terminal, and nothing otherwise. The engine refuses
    `-it` without a terminal, so a build whose output is sent to a file still starts, and kdosbuild
    then prints plain lines instead of its full-screen view.

`$(kdos_builder_image) script/kdosbuild.sh $(BUILD_ARGS)`
:   The builder image, and the command: compile the orchestrator if it changed and run it, with
    whatever you put in `BUILD_ARGS`. [kdosbuild](kdosbuild.md) explains both.

## A shell in the container

A shell in the builder image lets you look at a tree by hand with exactly the tools the build has.
There are two ways to open one.

The first is `make sdk-shell`. It starts the builder image as root, with the whole checkout mounted
read-write at `/workspace` and the network left on.

The second starts the image with the build's own mounts and no network instead. Run this from the
top of the repository on your machine:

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

Under Podman, put `podman` in place of `docker`. `script/lib/sdk.sh builder` prints the builder
image `make build` uses, after pulling the SDK or building `os-dev` when the engine lacks it.

You are root in `/workspace`. Who owns what you create under `build/` from this shell depends on
the engine:

- Under a rootful engine, it is owned by root on your machine, since nothing hands it back, and
  is removed again from a container rather than with `sudo`.
- Under a rootless one it is yours.

To go on into the root being built, run `script/chroot/exec.sh bash` from this shell;
[A shell in the chroot](../04-chroot/entering.md#a-shell-in-the-chroot) explains what that gives
you.

## See also

- [What your machine needs, and why everything runs in a container](../../kdos/05-developer/how-kdos-is-built.md#what-your-machine-needs-and-why-everything-runs-in-a-container): the same container described in the KDOS book
- [Container engines and the builder image](../../kdos/05-developer/developing.md#container-engines-and-the-builder-image): every answer `script/lib/engine.sh` gives, and the SDK targets
- [What a development machine needs](../../kdos/05-developer/developing.md#what-a-development-machine-needs): the engine, disk and the optional tools
- [Sources and the archive](sources.md): what must be fetched before the first build
- [kdosbuild](kdosbuild.md): what runs inside the container

<!-- book-nav -->
---

*Part I. Preparing, chapter 1.* Previous: [Part I. Preparing](intro.md) · [Contents](../README.md) · Next: [2. Sources and the archive](sources.md)
