# Typographical conventions

## Commands and output

A command is shown in a box with no prompt, so you can copy it as it stands. What it prints is in a
second box below it:

```bash
kpkg info pv
```

```text
Package: pv
Version: 1.12.7-2
License: GPL-3.0-or-later
Files: 20
```

## Where a command runs

Every command runs in one of four places, and the sentence before the box says which.

- **Your machine**, at the top of your clone of the repository. `make fetch`, `make build` and
  `make book` are typed here. Nothing in this book asks you to be root here.
- **The container**, which is [the builder image](../01-preparing/host-container.md) that
  `make build` starts. The [phases](../17-appendices/glossary.md#phase) `00_cross` and `10_bootstrap`
  run here, as the container's root.
- **The [chroot](../17-appendices/glossary.md#chroot)**, which is the root being built, `build/fs`,
  entered from the container with `script/chroot/exec.sh`. Every phase from `20_selfhost` on runs
  here, as root. So does every `kpkg` command outside System administration.
  [Entering the chroot](../04-chroot/entering.md) shows how to get there by hand.
- **A KDOS machine**, installed or live. Every command in
  [System administration](../16-wiki/intro.md) is typed there, with `sudo` in front where it needs
  root.

The same file has a different path in each of the first three, and the book writes the path as the
place running the command sees it:

| On your machine | In the container | In the chroot |
|:--|:--|:--|
| the top of the clone | `/workspace` | `/kdos` |
| `ports/` | `/workspace/ports` | `/ports`, and again at `/kdos/ports` |
| `build/` | `/workspace/build` | `/kdos/build` |
| `build/fs` | `/workspace/build/fs` | `/` |
| `build/fs/var/lib/kpkg/db` | `/workspace/build/fs/var/lib/kpkg/db` | `/var/lib/kpkg/db` |

In the text, an absolute path such as `/var/lib/kpkg/db` is a path inside the root being built. A
path with no leading slash, such as `script/phases/41_system/phase.env`, starts at the top of the
repository and means the same file in all three places.

## Placeholders

A word in angle brackets stands for something you choose; leave the brackets out. In

```bash
make build BUILD_ARGS="--phases <phase>,70_image --rebuild <port>"
```

you would type `--phases 41_system,70_image --rebuild pv`.

## Listings read from the tree

Most listings are not copied into the book. They are read from the script or
[recipe](../17-appendices/glossary.md#recipe) that runs them each time the book is rendered. The
caption names the file, and the lines when the listing is part of one. A listing of a whole file
leaves out only its `#!` line and its banner.

## Names and links

A [port](../17-appendices/glossary.md#port) is named by its bare name, `pv` and not `cli/pv`, and the
name links to its package page: [pv](#port-pv).

A link into the [KDOS book](../../kdos/README.md) opens the page on GitHub in a copy you rendered, on
kdos.dev in the published copy, and the installed page in the copy under `/usr/share/doc/kfs`, which
works offline. A link to any other file of the tree opens GitHub.

## Sizes

Sizes are in binary units: 1 KiB is 1,024 bytes. A package's installed size is the total of its
regular files.

## Build times and the SBU

Build times are given in **SBUs**, standard build units, as in *Linux From Scratch*. One SBU is the
time the cross binutils, `00_cross/binutils`, took to build. A port shown as `2.5 SBU` took two and a
half times as long on the same machine. To estimate a port on your machine, time that first step and
multiply.

A figure is a proportion, not a promise. Four things move it:

- **The job count.** A port whose build is one long serial step costs more SBUs on a machine with many
  threads.
- **The compiler cache.** A CMake port already in `build/ccache` builds in a fraction of the time.
- **What the step did.** A step that had nothing to do, or that installed a stored package, records no
  time. The last real figure stays.
- **The machine.** Ports built in different runs may have been timed on different machines, and all
  are divided by the one SBU. A figure from another machine than the SBU's says so.

A figure below 0.1 SBU is shown as 0.1. A page with no build time has no measurement.

The snapshot's stamp names the commit and the date of the built tree, how many seconds one SBU was,
and the machines the figures came from. This is the stamp of the copy you are reading:

<!-- kfs:include docs/kfs/data/stamp -->

[Build times](../17-appendices/sbu.md) lists every figure, phase by phase.

## See also

- [Reading a package page](reading-a-package-page.md): how the generated pages are laid out
- [Entering the chroot](../04-chroot/entering.md): a shell in the root being built
- [Step timings](../../kdos/05-developer/build-system.md#step-timings): how the build records them

<!-- book-nav -->
---

*Front matter.* Previous: [Preface](preface.md) · [Contents](../README.md) · Next: [Reading a package page](reading-a-package-page.md)
