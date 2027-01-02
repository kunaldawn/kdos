# Entering the chroot

Every [phase](../17-appendices/glossary.md#phase) from `20_selfhost` on runs in a [chroot]{.idx}:
`build/fs` is `/` for its commands. A package is then built only by what the tree itself holds, and
the container's compiler and libraries are out of reach.

## script/chroot/exec.sh

The build runs each command of a chroot phase through one script. A package step is

```bash
script/chroot/exec.sh bash -c 'source script/phases/41_system/phase.env && kpkg install pv'
```

and a script step is `script/chroot/exec.sh bash script/phases/70_image/<script>`. The sections below
follow `exec.sh` from top to bottom.

### A private mount namespace

<!-- kfs:include script/chroot/exec.sh lines=13-29 pin=5922b403a114 -->

The script needs root, and starts itself again in a mount [namespace]{.idx} of its own. Its mounts are
seen only by the command it runs, and disappear when that command ends or is killed. Nothing needs to
be unmounted, and two commands can run side by side.

### Finding the tree

<!-- kfs:include script/chroot/exec.sh lines=31-49 pin=dfb38997d9bc -->

Warnings go to `build/logs/chroot.log` and not to the screen. The build reads the output of
`kpkgdepends` through this script, and would take a stray line for the name of a package.

### The image stage

<!-- kfs:include script/chroot/exec.sh lines=51-89 pin=14d57a3b40cb -->

This part matters only to the steps of `70_image` from `017_stage.sh` on. They run in an
[overlay]{.idx}, which leaves `build/fs` unchanged: every change goes to `build/image-upper`, and
`build/image-root` shows the two together. With `KDOS_IMAGE=full` there is no overlay.
[The image stage](../15-image/017-stage.md) explains both.

### The home directory

<!-- kfs:include script/chroot/exec.sh lines=91-99 pin=dd60329fe977 -->

`HOME` is `/var/tmp/kdos-home`, so that no tool's settings or caches reach the image. It is on disk,
because a Go or Rust build caches gigabytes there.

### Virtual filesystems

<!-- kfs:include script/chroot/exec.sh lines=101-119 pin=0abb9df868ed -->

`/tmp` and `/run` are new and empty for every command, so nothing a step leaves there reaches the next.
The cgroup tree lets Cargo and Go see the container's `--cpus` limit. Without it they would start a job
for every thread of the machine.

### The repository

<!-- kfs:include script/chroot/exec.sh lines=121-164 pin=658824265f7f -->

The repository is at `/kdos`, and `ports/` is at `/ports` as well. In the container, each directory of
the repository is a mount of its own, and binding `/kdos` does not bring those along. The script
therefore binds them one by one, with `docs/`, `testing/`, the `Makefile` and the `Dockerfile`
read-only. A path that is not in this list is an empty mount point inside the chroot.

### The open-files limit

<!-- kfs:include script/chroot/exec.sh lines=166-177 pin=5442fd7ffe9b -->

Linking QtWebEngine fails when a process may not open at least 4096 files.

### The package store

<!-- kfs:include script/chroot/exec.sh lines=179-183 pin=899f3439074f -->

This turns `make build KDOS_PKG_STORE=1` or `=check` into the variables kpkg reads for the
[package store](../17-appendices/glossary.md#package-store).

### The command, in an empty environment

<!-- kfs:include script/chroot/exec.sh lines=256-286 pin=40d28d025415 -->

`env -i` clears the environment and sets only the variables named here. The command then runs in
`/kdos`.

**To add a build setting, make two edits:** pass it with `-e` in the `Makefile`, and name it on this
line. Without the second, it reaches the two container phases and no chroot step, and nothing says so.
[The build system](../../kdos/05-developer/build-system.md#env--i-means-every-variable-must-be-named)
lists the settings you can give `make build`. The rest are set for you:

`PATH`
: `/usr/bin` is ahead of `/bin`. With `/bin` first, CMake would take `/` as the prefix of a package it
  finds. `/usr/local/bin` is last, so that KDOS's own tools never hide a system one.

`KDOS_REPLAY`
: `1` for a step that a build plan names, so that it runs in spite of its mark.

`KPKG_KEEP_CACHE`
: The same as `KDOS_MAKE_BINHOST`: keep each package for the binhost.

`KPKG_STORE_SALT`
: A hash of the bootstrap phases, which every key of the package store includes.

`KDOS_GIT_*`
: The commit the tree is built from. `KDOS_GIT_RELEASE` is the release tag on it, and is empty when the
  checkout has uncommitted changes. The image's [identity](../15-image/045-identity.md) and the
  [ports tree](../15-image/105-ports.md#the-stamp-and-the-key) use them.

## The phase environment

A package step starts by loading the `phase.env` of its phase. Together with `script/env/chroot.env`
and `script/env/common.env`, that file names the compilers and sets the release flags, the job count,
the fixed timestamps and the directories kpkg searches. Part of what it gives a `41_system` step:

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

`KPKG_STRICT_RECIPE=1` makes kpkg rebuild a port whose recipe has changed. `script/bin` holds wrappers
for `ninja` and `meson` (see [When the environment changes](../06-foundation/intro.md#when-the-environment-changes)).
[The phase environment](../../kdos/05-developer/build-system.md#the-phase-environment) says which file
sets what.

## A shell in the chroot

To work by hand with exactly what a build step has, run `exec.sh` with a shell as its command. From the
top of the repository on your machine:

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

With Podman, use `podman` in place of `docker`. You are root in `/kdos`, inside `build/fs`. Load the
environment of the phase your port is in, and kpkg works as it does in the build:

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

Leave with `exit`. Anything you install or change under `/` stays in `build/fs`.

To see the order a port and its dependencies install in, hide the package database, or the ports that
are already installed are left out:

```bash
PKGDB_DIR=/dev/null kpkgdepends pv
```

```text
ncurses pv
```

## script/chroot/enter.sh

`enter.sh` is a lighter way in, for looking around:

<!-- kfs:include script/chroot/enter.sh lines=13-61 pin=04cfa2a9892d -->

It starts a login shell, or runs the command you give it. It differs from `exec.sh` in three ways:

- It does not mount the repository, so kpkg finds no port.
- It does not clear the environment.
- It copies your `/etc/resolv.conf` into the tree, so that names resolve. The next run of
  `000_file_system.sh` puts KDOS's own back.

The build never uses it.

## See also

- [Anatomy of a kpkg install](kpkg-install.md): what the command inside the chroot then does
- [The builder image](../01-preparing/host-container.md): the container the chroot is entered from

<!-- book-nav -->
---

*Part IV. The chroot and kpkg, chapter 31.* Previous: [Part IV. The chroot and kpkg](intro.md) · [Contents](../README.md) · Next: [32. Anatomy of a kpkg install](kpkg-install.md)
