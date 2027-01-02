# Preface

KDOS is a Linux distribution that builds itself from source. This book follows that build from the
first command to a bootable image, and then turns to running the machine.

## What this book is

The book goes through the build in the order it happens:

1. The container every [phase](../17-appendices/glossary.md#phase) runs in, and the sources.
2. The two scripts that build the
   [cross toolchain](../17-appendices/glossary.md#cross-toolchain).
3. The twenty-two bootstrap scripts that use it to make a minimal root filesystem.
4. The [chroot](../17-appendices/glossary.md#chroot), and what one `kpkg install` does in it.
5. About two and a half thousand packages, KDE Plasma and KDE Gear among them, each built after
   everything it depends on. Each has a page of its own, or a compact card.
6. The kernel: its configuration, build and installation.
7. The image: every step that turns the built root into an ISO.

[System administration](../16-wiki/intro.md) follows, with one page for each task. The
[appendices](../17-appendices/intro.md) hold the build shapes, the common switches, the build times,
the licences and a glossary.

The model is the *Linux From Scratch* book. A package page says what the package is and where its
source comes from, shows the commands that build it, explains the switches that are not obvious, and
lists what is installed.

One thing is different: you do not have to type these commands. `make build` runs all of them, in
this order. Use the book to see what that command does, to check a step, and to run a step by hand
when it fails.

## Who it is for

The book is for anyone who wants to know how a whole Linux system is put together: a developer about
to change a recipe, someone looking at a phase that failed, or a curious reader.

It assumes that you:

- know basic command-line Linux, so words such as file, directory, process, daemon, root, `PATH`,
  exit status and standard error are not explained;
- can read a shell script;
- know roughly what `./configure`, `make` and a compiler do;
- have used Docker or Podman.

It assumes no knowledge of KDOS. A KDOS word is explained in the
[glossary](../17-appendices/glossary.md), which its first use on a page links.

To follow along you need a clone of the repository and a machine that runs Docker or Podman, with
about 43 GB of free disk for the sources and about 70 GB more for a complete build. The full list is
in [What a development machine needs](../../kdos/05-developer/developing.md#what-a-development-machine-needs).
Building with your machine's own compilers is not supported; see
[the builder image](../01-preparing/host-container.md).

## The two books

[The KDOS book](../../kdos/README.md) is the authority on how the system works and why. This book
shows what each step does to the tree, and links there for the reasons. Where the two disagree, the
KDOS book is right.

For the whole build in one sitting, read
[How KDOS is built](../../kdos/05-developer/how-kdos-is-built.md) first.

## How the book is made

The chapters are written by hand, under `docs/kfs/`. The package pages are generated from the
[recipes](../17-appendices/glossary.md#recipe), and the command listings are read from the scripts,
each time the book is rendered. So a page always shows the recipe of the tree it was rendered from.

Installed sizes, contents, program descriptions and build times come from a built tree instead. They
are kept under `docs/kfs/data/` as the
[build-state snapshot](../17-appendices/glossary.md#build-state-snapshot), which `make book-data`
refreshes after a build.

To render your own copy, run this at the top of the repository:

```bash
make book
```

It writes three things into `build/kfs/`:

- `html/`, the HTML edition, with a page for each part, chapter and package;
- `kfs.pdf`, the whole book;
- `kfs-html.tar.zst`, the HTML edition packed.

It uses the pandoc and typst that KDOS built, from the tree `BUILDFS` names, `build/fs` by default.
[Make targets](../../kdos/05-developer/developing.md#make-targets) says how to use others.

## Editions

A copy of this book describes one commit. The header of every HTML page, and the title page of the
PDF, give the KDOS version, the commit and its date.

The PDF's title page also says which edition it is. A **release edition** is rendered from a commit
with a `v` release tag and carries the tag's name; any other commit gives a **development edition**.
`KDOS_EDITION` names the edition outright. The page gives the commit and date of the build-state
snapshot too, which may be older than the book's own.

If your checkout is at another commit, render the book again from it.

## See also

- [Typographical conventions](conventions.md): how commands, paths and build times are written
- [Reading a package page](reading-a-package-page.md): the layout of the generated pages
- [The KDOS book](../../kdos/README.md): the authority on how KDOS works and why

<!-- book-nav -->
---

*Front matter.* Previous: [Front matter](intro.md) · [Contents](../README.md) · Next: [Typographical conventions](conventions.md)
