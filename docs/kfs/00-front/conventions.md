# Typographical conventions

This chapter explains how to read the rest of the book. Come back to it when you are unsure where
to type a command, what a path refers to, or what a figure on a page means. It covers:

- how the book shows commands and their output;
- where each command is meant to run;
- how paths and placeholders are written;
- how listings taken from the tree, the files of the KDOS repository, are marked;
- what a build time given in SBU means.

## Commands and output

A command you can type is shown in a box of its own. It has no prompt in front of it, so you can
copy it as it stands.

The example below uses `kpkg`, the KDOS [package manager](../17-appendices/glossary.md#kpkg), to
print what it knows about the package `pv`. Like every `kpkg` command outside System
administration, it runs in the chroot described below:

```bash
kpkg info pv
```

When the book shows what a command prints, the output is in a separate box directly after the
command. That way you never mistake output for something to type:

```text
Package: pv
Version: 1.12.7-2
License: GPL-3.0-or-later
Files: 20
```

In running text, file names, commands, variables and switches (the options you pass to a command)
are set in a fixed-width face, as in `build.sh`, `kpkg install` or `--disable-static`. A term is
set in **bold** where it is defined.

## Where a command runs

Before you type a command, check where it belongs. Every command in this book runs in one of four
places, and the sentence before the box always says which.

- On **your machine**, also called the host. You type these commands from the top of your clone
  of the repository. `make fetch`, `make build` and `make book` are typed here. Nothing in this
  book asks you to run a command there as root, the administrator account.

- In **the container**. A container is an isolated environment that runs its own set of programs
  on your machine's kernel. This one is the builder image that `make build` starts: the KDOS SDK
  or `os-dev`, described in [the builder image](../01-preparing/host-container.md). The
  repository is at `/workspace` inside it, and the container runs as its own root. The first two
  phases, `00_cross` and `10_bootstrap`, run here. A
  [phase](../17-appendices/glossary.md#phase) is one stage of the build.

- In **the chroot**. A chroot is a directory that a program is made to treat as `/`, the top of
  the filesystem. Here it is the root filesystem the build is assembling, `build/fs`, entered as
  `/` with `script/chroot/exec.sh` from inside the container. Every phase from `20_selfhost` on
  runs here. Every `kpkg` command outside System administration means a `kpkg` running inside the
  chroot, as root, from the directory `/kdos`.
  [Entering the chroot](../04-chroot/entering.md) shows how to get there by hand.

- On **a KDOS machine**, a system installed or booted from the finished image. Every command in
  [System administration](../16-wiki/intro.md) is typed there. The page says which of them need
  root, usually by setting `sudo` in front; `sudo` runs the command after it as root.

The same file has a different path in each of the first three. The book writes a path the way the
place running the command sees it. This table translates between them:

| On your machine | In the container | In the chroot |
|:--|:--|:--|
| the top of the clone | `/workspace` | `/kdos` |
| `ports/` | `/workspace/ports` | `/ports`, and again at `/kdos/ports` |
| `build/` | `/workspace/build` | `/kdos/build` |
| `build/fs` | `/workspace/build/fs` | `/` |
| `build/fs/var/lib/kpkg/db` | `/workspace/build/fs/var/lib/kpkg/db` | `/var/lib/kpkg/db` |

For any other path, look at how it starts:

- A path that starts with a slash is an absolute path. One such as `/var/lib/kpkg/db` or
  `/usr/share/licenses` always means a path inside the root being built, which is `build/fs/...`
  on your machine.
- A path with no leading slash, such as `script/phases/41_system/phase.env`, is relative to the
  top of the repository. It means the same file in all three places because each runs its
  commands from there.

## Placeholders

A word in angle brackets is a placeholder: it stands for something you choose. You type your
choice and leave the brackets out. For example:

- `<port>` is the bare name of a [port](../17-appendices/glossary.md#port), one piece of software
  as the tree describes it, such as `pv`.
- `<phase>` is a phase directory, such as `41_system`.
- `<shelf>` is the [shelf](../17-appendices/glossary.md#shelf) a port is filed on, the subject
  directory that holds it, such as `cli`.

In the command

```bash
make build BUILD_ARGS="--phases <phase>,70_image --rebuild <port>"
```

you would type `--phases 41_system,70_image --rebuild pv`.

## Listings read from the tree

Most of the commands in this book are not copied into it. Each time the book is rendered, they
are read from the script or [recipe](../17-appendices/glossary.md#recipe) that runs them, and set
as a listing. A recipe is the set of build files of one port.

Such a listing has a caption under it. The caption names the file, and the line range when the
listing is part of a file, and it links to the file.

A listing of a whole file leaves out two things and nothing else:

- its `#!` line, the first line of a script, which names the program that runs it;
- its banner, the comment block that draws the KDOS logo in box characters at the top of the
  tree's scripts and recipes.

A listing is always the text the build runs. The prose around it is what explains it.

## Names and links

A port is always named by its bare name, the name in its recipe's `name =` line. The book never
puts the shelf in front: it writes `pv`, and does not write `cli/pv`. KDOS finds a port by that
name wherever it is filed. A port named in running text links to its package page, as in
[pv](#port-pv) or [zlib](#port-zlib).

This book has a companion, [the KDOS book](../../kdos/README.md). A link into it leads to the
chapter that explains a mechanism. This book follows such a link with no more than a sentence of
its own about the same subject. Where such a link lands depends on the copy you are reading:

| Copy | A link into the KDOS book opens | A link to any other file of the tree opens |
|:--|:--|:--|
| Rendered with a plain `make book` | the page on GitHub | the file on GitHub |
| Published on kdos.dev | the KDOS book's page on kdos.dev | the file on GitHub |
| Installed on a KDOS machine, under `/usr/share/doc/kfs` | the installed page under `/usr/share/doc/kdos`, so it works offline | the file on GitHub, because the image carries no copy of the recipes, the phase lists or the sources |

In each case a link to a heading of the KDOS book lands at that heading.

## Notes

Three kinds of note are set in a box on a package page:

- One says that the [build-state snapshot](../17-appendices/glossary.md#build-state-snapshot), the
  data about a built tree that the package pages take their figures from, was taken from a
  different version of the port from the recipe shown. The size, the time and the contents on
  that page then describe the earlier build.
- Another appears on the page of a package that is also built before kpkg exists, by a script of
  `00_cross` or `10_bootstrap`. It compares the switches the two builds use; see
  [Reading a package page](reading-a-package-page.md#the-header).
- The third appears on a full page whose port has no hand-written note to explain what makes it
  unusual; see [The three tiers](reading-a-package-page.md#the-three-tiers).

## Sizes

A size is in binary units: 1 KiB is 1,024 bytes and 1 MiB is 1,024 KiB. What is measured depends
on the kind of size:

- A package's installed size is the total of the regular files its database entry lists, as they
  are on disk in the built tree.
- A source's download size is the size of the file in the
  [source cache](../17-appendices/glossary.md#source-cache), where `make fetch` keeps every source
  file it has verified.

## Build times and the SBU

The book gives build times in **SBUs**, standard build units, the way the *Linux From Scratch*
book gives them. It does so because a time in seconds is only true of the machine that measured
it.

One SBU is the time the first [step](../17-appendices/glossary.md#step) of the whole build took:
the cross binutils, `00_cross/binutils`. A step is one unit of work the build runs and logs, and
binutils is the GNU set of tools that includes the assembler and the linker. Every other figure
is a step's own time divided by that one. A port shown as `2.5 SBU` took two and a half times as
long as the cross binutils did on the same machine.

The figures come from `build/snapshots/timings.json`. There kdosbuild, the build orchestrator,
records the seconds each step took when it did work. It keys them by phase and step:
`00_cross/binutils`, `10_bootstrap/gcc`, `41_system/pv`; see
[Step timings](../../kdos/05-developer/build-system.md#step-timings). `make book-data` divides
each by the SBU and writes the result into the snapshot.

The snapshot's stamp, `docs/kfs/data/stamp`, records how the figures were taken, one key per line:

| Key | What it records |
|:--|:--|
| `commit`, `date` | The commit the checkout stood at when the snapshot was taken, and the date of the newest package in the built tree |
| `packages` | How many packages that tree had installed |
| `sbu-seconds` | How long one SBU was, in seconds |
| `sbu-machine` | The machine that measured the SBU, as kdosbuild recorded it beside the figure; `-` when that figure names no machine |
| `machine-<n>` | One machine a figure names: its processor, the CPUs the build could run on, its memory and the `KDOS_JOBS` it was given |
| `machine-<n>-ports` | How many port figures that machine measured |
| `unrecorded-ports` | How many figures name no machine at all |
| `measured-phases`, `unmeasured-phases` | The package phases with at least one measured port, and those with none |

The stamp of the snapshot this copy was rendered with, which
[Build times](../17-appendices/sbu.md) also shows:

<!-- kfs:include docs/kfs/data/stamp -->

Read an SBU figure as a proportion. It does not promise a time on your machine. Four things move
it:

- **The job count.** Every phase runs make with `-j$KDOS_JOBS`, which sets how many jobs make runs
  at once, and the cross binutils is built in parallel too. The figures therefore hold roughly
  across job counts. The exception is a port whose build is mostly one long serial step: it costs
  more SBUs on a machine with many threads than on one with few.
- **The compiler cache.** `ccache` keeps the output of a compilation and reuses it when the same
  input is compiled again. Once it is installed, a CMake port whose objects are already in
  `build/ccache` builds in a fraction of the time it took the first time; see
  [The compiler cache](../../kdos/05-developer/how-kdos-is-built.md#the-compiler-cache).
- **What a step did.** A step records a time only when it did its own work. Three kinds of step
  record nothing, and the figure from the last run that did the work stays:
    - a port skipped because it was installed and current;
    - a port installed from the [package store](../17-appendices/glossary.md#package-store), a
      place where the build keeps packages it has made so that it can reuse them;
    - a script whose "already done" marker made it exit at once.
- **Which run measured it.** The figures of one snapshot come from as many runs as built its
  ports, each on the machine that run had. Every one is divided by the one SBU there is. A figure
  measured on a different machine from the SBU, or on one it does not name, is a ratio across two
  machines or may be. Its page and the appendix say so.

A figure below 0.1 SBU is shown as 0.1. A package page with no build time on it has no measurement
in the snapshot. [Build times](../17-appendices/sbu.md), in the appendices, lists every figure the
snapshot holds, phase by phase.

## See also

- [Preface](preface.md): what the book covers and what it assumes
- [Reading a package page](reading-a-package-page.md): how the generated pages are laid out
- [The builder image](../01-preparing/host-container.md): the second place a command runs
- [Entering the chroot](../04-chroot/entering.md): the chroot, the third place

<!-- book-nav -->
---

*Front matter.* Previous: [Preface](preface.md) · [Contents](../README.md) · Next: [Reading a package page](reading-a-package-page.md)
