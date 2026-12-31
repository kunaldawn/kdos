# Entering the chroot

A [chroot]{.idx} is a directory that a command is made to treat as the root of the filesystem, `/`.
The build uses one so that packages are compiled by the system being built and not by the tools of
the container the build runs in. Every [phase](../17-appendices/glossary.md#phase) from
`20_selfhost` on runs inside `build/fs`, the root the bootstrap built, entered as a chroot. This
chapter calls `build/fs` the tree.

Read this chapter when:

- a step behaves differently inside the chroot than you expect,
- you add a build setting, or
- you want a shell in the tree to try something by hand.

kdosbuild is the program `make build` runs inside the build container to order and run every step.
It enters the chroot once for every command it runs there, and always through one script,
`script/chroot/exec.sh`.

The chapter goes through that script part by part:

- the mount [namespace]{.idx} it takes,
- the filesystems and repository directories it mounts,
- the limit it raises, and
- the empty environment it starts the command in.

It then shows how to open a shell in the chroot by hand, with the same script or with its
interactive counterpart, `script/chroot/enter.sh`.

## Why a chroot

`chroot` makes a directory the root directory for the command it starts. Inside, `/usr/bin/gcc` is
`build/fs/usr/bin/gcc`, the compiler the bootstrap built. The container's own compiler, libraries
and tools are out of reach. From `20_selfhost` on, a package is therefore built only by what the
tree itself holds.

The script also starts each command in an empty environment, which does the same for variables. An
environment variable is a named setting, such as `PATH`, that a program inherits from whatever
started it. Nothing set in the container reaches a build unless the script names it.

## script/chroot/exec.sh

kdosbuild runs every command of a chroot phase as `script/chroot/exec.sh <command>`, from the top of
the repository in the container. A package step's command is

```bash
script/chroot/exec.sh bash -c 'source script/phases/41_system/phase.env && kpkg install pv'
```

and a script step's is `script/chroot/exec.sh bash script/phases/70_image/<script>`.
[kpkg](../17-appendices/glossary.md#kpkg) is the package manager, and `pv` is a
[port](../17-appendices/glossary.md#port), one piece of software as the repository describes it.

The sections below follow the script from its first line to its last.

### A private mount namespace

<!-- kfs:include script/chroot/exec.sh lines=13-29 pin=5922b403a114 -->

The script requires root. It then runs itself again under `unshare --mount --propagation private`.
That gives the new copy a mount namespace of its own. A mount namespace is the kernel's list of
which filesystems are mounted where, as one group of processes sees it. Every mount the script
makes from here on is visible only to it and to the processes it starts. `KDOS_CHROOT_NS` tells
the second copy that it is the second copy.

This buys two things:

- **Nothing to clean up.** When the command's last process exits, the namespace and every mount in
  it disappear, even when the command is killed. There is nothing to unmount afterwards and nothing
  a stopped build can leave mounted.
- **Commands can run side by side.** Two commands running at once, as two ports do under
  `--port-jobs`, each have their own `/proc`, `/tmp` and repository mounts and never see the
  other's.

### Finding the tree

<!-- kfs:include script/chroot/exec.sh lines=31-49 pin=dfb38997d9bc -->

The script finds the repository root from its own path: the root is two directories up. The tree
is `build/fs` under that root, and the script stops if the tree does not exist.

Warnings go to `build/logs/chroot.log` and never to the command's output. The reason is that
kdosbuild runs `kpkgdepends` through this script and reads its output as a list of package names.
A stray line there would be taken for one.

### The image stage

<!-- kfs:include script/chroot/exec.sh lines=51-89 pin=14d57a3b40cb -->

This part matters only when the image is being made. It applies to a step of `70_image` numbered
`017_stage.sh` or later, run under `KDOS_IMAGE=base`, which is the default. Every other command,
and every step under `KDOS_IMAGE=full`, runs on `build/fs` itself.

For those steps the script mounts an [overlay]{.idx}. An overlay filesystem stacks a writable
layer on top of a read-only one and shows the two as a single directory. Here:

- `build/fs` is the read-only lower layer,
- `build/image-upper` is the layer that receives every write, and
- `build/image-root` is the merged view.

The script makes that merged view the root that the rest of it enters.

`017_stage.sh` starts from an empty upper layer and removes the stage mark `build/image-stage.ok`.
It writes the mark again when it has trimmed the stage. Every later step mounts the overlay again
over the same upper layer. A later step is refused while the mark is missing, because it would
otherwise image a tree nobody trimmed. [The image stage](../15-image/017-stage.md) is the step.

### The home directory

<!-- kfs:include script/chroot/exec.sh lines=91-99 pin=dd60329fe977 -->

The script creates the mount points when they are missing, and then the build's home directory.

The build's `HOME` is `/var/tmp/kdos-home` rather than `/root`. Every tool's dotfiles, caches and
package registries therefore land under `/var/tmp`, which no
[snapshot](../17-appendices/glossary.md#snapshot) archives and the image does not ship. The
directory is on disk rather than in the per-command `/tmp`, because a Go or Rust build keeps
gigabytes in its cache there.

### Virtual filesystems

<!-- kfs:include script/chroot/exec.sh lines=101-119 pin=0abb9df868ed -->

A virtual filesystem is not stored on a disk. The kernel provides it, most often to show devices,
processes and other state as files. Programs expect to find several of them, so the script
provides each one inside the tree:

- `/dev` is the container's, bound in. A bind mount makes an existing directory or file appear at
  a second path.
- `/proc` and `/sys` are mounted fresh, so that inside the chroot they describe the processes of
  this namespace.
- The container's cgroup tree is bound read-only over the fresh `/sys/fs/cgroup`. A cgroup is the
  kernel's way of limiting what a group of processes may use. cargo and go read their processor
  limit from that tree. Without it they would see every thread of the machine, whatever `--cpus`
  cap the container has.
- `/tmp` and `/run` are new, empty `tmpfs` filesystems for every command. A `tmpfs` keeps its files
  in memory. Nothing one step leaves there survives into the next.

### The repository

<!-- kfs:include script/chroot/exec.sh lines=121-164 pin=658824265f7f -->

The build needs to read the recipes and scripts from inside the chroot, so the script binds the
repository into the tree:

- the repository at `/kdos`, writable,
- `build/` at `/kdos/build`, writable, and
- `ports/` at `/ports`, the path that every phase's `PORT_REPO` and kpkg's own configuration name.

A bind mount of a directory does not carry the mounts beneath it. In the container, `script/`,
`src/`, `fs/`, `docs/`, `testing/`, the `Makefile`, the `Dockerfile` and `LICENSE` are each a
separate read-only mount. The script therefore binds each of them again, all but `LICENSE`, and
remounts `docs/`, `testing/` and the two files read-only. Each is there for a reader:

- `script/`, `src/` and `fs/`: the phase scripts and environments, KDOS's own ports, and the
  overlay that a medium carrying the sources copies.
- `docs/`: the two ports that render the books, `kdos-doc` for the KDOS book and `kdos-kfs` for
  this one.
- `testing/`: the checks the image phase's `087_gates.sh` runs from `/kdos`. `ports/` is bound
  once more at `/kdos/ports` because those checks, and `kdos-kfs`, read the recipes there.
- The `Makefile` and the `Dockerfile`: `kdos-kfs` again, for the listings of
  [Part I](../01-preparing/host-container.md), and `110_iso.sh`, the image step that copies the
  sources onto a developer medium.

`LICENSE` is read only outside the chroot, by
[000_file_system.sh](../03-bootstrap/000-file-system.md), which installs it into the tree as the MIT
text of KDOS's own packages. Nothing in the chroot reads it.

### The open-files limit

<!-- kfs:include script/chroot/exec.sh lines=166-177 pin=5442fd7ffe9b -->

The kernel limits how many files one process may have open at a time. The soft limit is the one in
force, and the hard limit is the ceiling the soft limit may be raised to.

The script raises both the hard and the soft limit on open files to at least 4096. It does so
because QtWebEngine's link runs `ulimit -n 4096` itself and fails when the hard limit is lower. A
limit already that high is left alone, and one that cannot be raised is noted in
`build/logs/chroot.log`.

### The package store

<!-- kfs:include script/chroot/exec.sh lines=179-183 pin=899f3439074f -->

The [package store]{.idx} is where the build keeps the packages it makes, so that it can install a
matching one instead of building it again (see
[package store](../17-appendices/glossary.md#package-store) in the glossary).
`make build KDOS_PKG_STORE=1` or `=check` turns it on. The script turns that setting into the two
variables kpkg itself reads:

- the store's directory as the chroot sees it, and
- whether to build every hit anyway and compare.

### The command, in an empty environment

<!-- kfs:include script/chroot/exec.sh lines=256-286 pin=40d28d025415 -->

This is the last line of the script, and the one that enters the chroot. It does three things in
order:

1. `chroot` makes `build/fs` the root and runs the tree's own `/usr/bin/env -i`. That command
   clears the environment completely and sets only the variables listed.
2. The tree's bash changes to `/kdos`, so that a relative path such as
   `script/phases/41_system/phase.env` means the same file inside as outside.
3. bash replaces itself with the command. In `bash -c '...' -- "$@"`, the `--` becomes the shell's
   `$0` and the command and its arguments become `"$@"`.

The variables that cross into the chroot:

`HOME`, `TERM`
:   The build's home directory, above, and the caller's terminal type. The phase environment below
    replaces the terminal type with `dumb`.

`PATH`
:   The list of directories searched for a program: `/usr/bin` first, then `/usr/sbin`, `/bin`,
    `/sbin`, and `/usr/local/bin` last.

    `/usr/bin` comes before `/bin`, which is a link to it. CMake turns each entry into a search
    prefix, and a package's CMake configuration found through `/bin` computes its prefix as `/`.

    `/usr/local/bin` is where KDOS's own tools such as `kdos-appbox` install. It is on the list so
    that the image steps that call them by name find them. It is last so that none of them can
    shadow a system tool during a port's configure.

`KDOS_REPLAY`
:   `1` for a step a build plan named, so that its "already done" marker stands down.

`KDOS_JOBS`
:   The job count from `make build`. When it is empty, the phase environment computes it inside
    the chroot.

`KDOS_ISO_SOURCES`, `KDOS_ISO_OFFLINE`, `KDOS_PACK_KDOS`, `KDOS_MAKE_BINHOST`, `KDOS_SDK_IMAGE`, `KDOS_ISO_COMP`, `KDOS_ISO_BLOCK`, `KPKG_KEEP_CACHE`
:   The opt-in switches of the image phase, and the codec and block size of the image's
    `system.sfs`. `KPKG_KEEP_CACHE` is `KDOS_MAKE_BINHOST` again under the name kpkg reads, so
    that every package is kept for the [binhost](../17-appendices/glossary.md#binhost).

`KDOS_IMAGE`
:   `base` or `full`. The stage block above has already read it and defaulted it to `base`.
    `017_stage.sh` reads it again and does nothing under `full`, and `110_iso.sh` gates only a
    `base` ISO.

`KDOS_ISO_MAX`, `KDOS_ISO_GATE`, `KDOS_ISO_SOURCES_MAX`
:   The release size gate of `110_iso.sh`. `KDOS_ISO_MAX` is the largest base ISO in bytes, and
    empty means 2,040 MiB. `KDOS_ISO_GATE` is `1`, the default, to enforce the gate, or `0` for a
    developer image. `KDOS_ISO_SOURCES_MAX` is the largest `KDOS_ISO_SOURCES=1` image, and `0`
    (the default) means no limit.

`KDOS_CCACHE`
:   Whether CMake ports compile through the cache in `build/ccache`.

`KDOS_PKG_STORE`, `KDOS_PKG_STORE_MAX`, `KPKG_STORE`, `KPKG_STORE_CHECK`, `KPKG_STORE_SALT`
:   The package store, as above, and its size cap. `KPKG_STORE_SALT` is the hash of the bootstrap
    phases. kdosbuild computes it on the host, and every store key includes it.

`KDOS_GIT_COMMIT`, `KDOS_GIT_DIRTY`, `KDOS_GIT_DATE`, `KDOS_GIT_TIME`
:   The first three are the commit the tree is being built from, whether the checkout had
    uncommitted changes, and the commit's date.
    [045_identity.sh](../15-image/045-identity.md) writes them into `/etc/os-release` as `BUILD_ID`
    and `KDOS_BUILD_DATE`. `KDOS_GIT_TIME` is the commit's time in Unix seconds, which goes into
    `/etc/kdos-release` and, through `105_ports.sh`, into `/ports/TREE`.

`KDOS_GIT_TAG`, `KDOS_GIT_RELEASE`
:   `KDOS_GIT_TAG` is the release tag (`v<digit>…`) on that commit, passed by `make build`. It is
    empty when the commit has no tag, or when `KDOS_GIT_TAG=none` asked for none.
    `KDOS_GIT_RELEASE` is set by this script: it is the same tag, but only when `KDOS_GIT_DIRTY` is
    `0`, because a dirty tree's packages are not the release's.

    [045_identity.sh](../15-image/045-identity.md) stops the build when `KDOS_GIT_RELEASE` without
    its `v` is not `/etc/os-release`'s `VERSION_ID`. `105_ports.sh` writes it into `/ports/TREE` as
    `version <tag>`, and `010_binhost.sh` makes it the binhost index's `version`; `kdos update`
    matches the two by that name. When it is empty, both `/ports/TREE` and the binhost index name
    the commit instead (see [The recipe tree](../15-image/105-ports.md#the-stamp-and-the-key)).

A variable that the `Makefile` passes into the container, but that this line does not name, reaches
the two container phases and none of the chroot ones. Adding a build setting is therefore two
edits: the `-e` in the `Makefile` and the name on this line. Every variable is described in
[`env -i` means every variable must be named](../../kdos/05-developer/build-system.md#env--i-means-every-variable-must-be-named).

## The phase environment

The environment `env -i` leaves is not the one a port is built with. A package step's command
starts with `source script/phases/<phase>/phase.env`. That file, through `script/env/chroot.env`
and `script/env/common.env`, sets everything the build needs:

- the compilers, named outright,
- the release flags,
- the job count,
- the reproducibility settings, and
- the repositories kpkg looks in.

Here is part of what it gives a `41_system` step. It was printed with `env` in a container whose
job count came to 16, and the flag values are cut short:

```text
CC=gcc
CXX=g++
CFLAGS=-O2 -pipe -std=gnu11 -fPIC -fno-semantic-interposition -fstack-clash-protection ...
KDOS_JOBS=16
MAKEFLAGS=-j16
KPKG_STRICT_RECIPE=1
LANG=C.UTF-8
PATH=/kdos/script/bin:/usr/bin:/usr/sbin:/bin:/sbin:/usr/local/bin
PORT_REPO=/ports/core /kdos/src/system /kdos/src/art
SOURCE_DATE_EPOCH=1735689600
TZ=UTC
```

Some of these lines need a word:

- `/kdos/script/bin` is put first once ninja is installed. It holds wrappers that add the job count
  to a `ninja` call and `--wrap-mode=nodownload` to a `meson setup`; it is not part of the image.
- `KPKG_STRICT_RECIPE=1` makes kpkg rebuild a port whose recipe changed since it was installed.
- `SOURCE_DATE_EPOCH` and `TZ` fix every timestamp a build writes.

The full list of what each file sets is in
[The phase environment](../../kdos/05-developer/build-system.md#the-phase-environment).

## A shell in the chroot

A shell in the chroot lets you work by hand with exactly what a build step has. To get one, run
`exec.sh` with a shell as its command.

The command below does that. Run it from the top of the repository on your machine. It starts the
build container with the same mounts `make build` gives it, and runs `exec.sh` inside it:

```bash
docker run --rm -it --pull=never --network none --privileged \
    -v "$PWD/build:/workspace/build" \
    -v "$PWD/src:/workspace/src:ro" -v "$PWD/fs:/workspace/fs:ro" \
    -v "$PWD/script:/workspace/script:ro" -v "$PWD/ports:/workspace/ports:ro" \
    -v "$PWD/docs:/workspace/docs:ro" -v "$PWD/testing:/workspace/testing:ro" \
    -v "$PWD/Makefile:/workspace/Makefile:ro" -v "$PWD/Dockerfile:/workspace/Dockerfile:ro" \
    -v "$PWD/LICENSE:/workspace/LICENSE:ro" \
    "$(script/lib/sdk.sh builder)" script/chroot/exec.sh bash
```

Under Podman, use `podman` in place of `docker`. `script/lib/sdk.sh builder` names the builder
image `make build` runs in.

You are root in `/kdos`, inside `build/fs`, with the empty environment above. Load the phase
environment of the port you are working on, and kpkg behaves exactly as it does in the build. The
second command here asks kpkg what it knows about the installed package `pv`:

```bash
source script/phases/41_system/phase.env
kpkg info pv
```

```text
Package: pv
Version: 1.12.7-2
License: GPL-3.0-or-later
Files: 20
```

`Version` is the recipe's version and release. `Files` counts every path the package's database
entry lists, directories included. Leave the shell with `exit`; its mounts go with it.

You can give a command in place of the shell, as kdosbuild does. The next example shows the
install order `kpkgdepends` resolves for `pv`. It hides the database with `PKGDB_DIR=/dev/null` so
that installed ports are not dropped from the order, which is how kdosbuild resolves a phase:

```bash
script/chroot/exec.sh bash -c 'source script/phases/41_system/phase.env && PKGDB_DIR=/dev/null kpkgdepends pv'
```

```text
ncurses pv
```

Without `PKGDB_DIR=/dev/null` the same command prints an empty line on a tree where both are
installed and current, because the solver leaves out every port with nothing to do.

## script/chroot/enter.sh

`enter.sh` is a lighter way into a tree, for looking around rather than building:

<!-- kfs:include script/chroot/enter.sh lines=13-61 pin=04cfa2a9892d -->

It takes a private mount namespace in the same way and mounts `/dev`, `/proc`, `/sys`, `/tmp` and
`/run`. It differs from `exec.sh` in three ways:

- **It does not mount the repository.** `/kdos` and `/ports` inside are empty directories, and
  kpkg cannot find a port.
- **It does not clear the environment.** The shell inherits whatever the caller had.
- **It copies the caller's `/etc/resolv.conf` into the tree**, over the copy `fs/` provides. That
  file lists the name servers to ask, so name resolution works from a chroot on a machine with a
  network. The next run of `000_file_system.sh` puts `fs/`'s copy back.

With no arguments it starts a login shell, `bash -l`, which reads the tree's own `/etc/profile`.
With arguments it runs them instead.

It needs only root, `unshare`, `mount` and `chroot`. In the build container it runs the same way as
`exec.sh` above, with `script/chroot/enter.sh` as the command. The build never uses it.

## See also

- [Anatomy of a kpkg install](kpkg-install.md): what the command inside the chroot then does
- [The chroot](../../kdos/05-developer/build-system.md#the-chroot): the same script in the KDOS book
- [Entering the chroot](../../kdos/05-developer/how-kdos-is-built.md#entering-the-chroot): where the chroot fits in the whole build
- [The builder image](../01-preparing/host-container.md): the container the chroot is entered from

<!-- book-nav -->
---

*Part IV. The chroot and kpkg, chapter 31.* Previous: [Part IV. The chroot and kpkg](intro.md) · [Contents](../README.md) · Next: [32. Anatomy of a kpkg install](kpkg-install.md)
