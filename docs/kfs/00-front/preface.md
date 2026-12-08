# Preface

This chapter introduces *KDOS from Scratch*. It says what the book is, who it is written for, and
what you need to have and to know before you start. It also explains how this book shares the work
with the other KDOS book, and how to tell which state of the source tree your copy describes.

## What this book is

KDOS is a Linux distribution that builds itself from source. This book is a guide to that build.

A build does its work in this order:

1. It starts from a container with a stock compiler in it. A container is an isolated environment,
   run by Docker or Podman, that brings its own set of programs.
2. It makes a cross compiler: a compiler that runs on one system and produces programs for another.
   The glossary has more under [cross toolchain](../17-appendices/glossary.md#cross-toolchain).
3. It uses the cross compiler to make a minimal root filesystem, the directory tree a system runs
   from.
4. It compiles about two and a half thousand packages inside that root, KDE Plasma and KDE Gear
   among them. Each package is built after everything it depends on. They are built one at a time
   unless you ask the build to run several side by side.
5. It ends in a bootable image.

The book follows the build in the order it happens:

- It starts with the container every [phase](../17-appendices/glossary.md#phase) runs in and the
  sources the build needs. A phase is one stage of the build.
- It shows the two cross-toolchain scripts and the twenty-two bootstrap scripts command by command.
- It explains how the new root is entered as a [chroot](../17-appendices/glossary.md#chroot), which
  means its commands run with the new root as `/`. It then explains what one `kpkg install` does
  there. [`kpkg`](../17-appendices/glossary.md#kpkg) is the KDOS package manager.
- It gives every package of every later phase a page of its own, or a compact card for the plainer
  ones, in the order the build installs them.

The model is the *Linux From Scratch* book. A package page:

- says what the package is and where its sources come from;
- shows the exact commands that build it;
- explains the switches that are not obvious;
- lists what the package installs.

The difference is that KDOS automates every one of these steps already. You do not have to type
the commands in this book to get a working system: `make build` runs all of them, in this order.
The book is there so that you can see what that one command does, check a step against the tree,
and run a step again by hand when it fails.

After the package phases, the kernel and the image each have a part. The kernel part covers how
the kernel is configured, built and installed. The image part covers what every step of the last
phase does to turn the built root into an ISO, a disc image file that a computer can start from.

*System administration* then turns from building the system to running it. It has one task page
per subject, in the manner of a wiki. The pages are grouped as the system and its services, boot,
storage, security, networking, hardware, packages and applications, the desktop, and
troubleshooting.

The appendices collect the switches that recur across the recipes, the build shapes they share,
the build times, the licences and a glossary. A [recipe](../17-appendices/glossary.md#recipe) is
the set of build files for one piece of software.

## Who it is for

The book is written for anyone who wants to understand how a whole Linux system is put together
and is willing to read build scripts to find out. For example:

- a developer about to change a recipe;
- someone looking at a phase that failed;
- a reader who wants to know what is on the image and how it got there.

It assumes that you:

- are at home on a Linux command line;
- can read a shell script;
- know roughly what `./configure`, `make` and a compiler do;
- have used Docker or Podman.

It assumes no knowledge of KDOS itself. A KDOS term is explained where it first appears, or linked
to the [glossary](../17-appendices/glossary.md).

To follow along you need two things: a clone of the repository, and a machine that runs Docker or
Podman. The machine needs about 43 GB of free disk for the upstream sources and about 70 GB more
for a complete build. The full list is in
[What a development machine needs](../../kdos/05-developer/developing.md#what-a-development-machine-needs).

There is no supported way to build KDOS with your own machine's compilers and tools. The chapter on
[the builder image](../01-preparing/host-container.md) says what the container gives the build
that your machine cannot.

## The two books

KDOS has two books, and they divide the work between them.

[The KDOS book](../../kdos/README.md) is the authority on how the system works and why it was
designed the way it is: the boot path, the package format, the security model, the desktop. It
explains each mechanism once.

This book gives the commands. It shows what each phase and each package does to the tree, in the
order it does it. Wherever the reason behind a step matters, it links to the KDOS book and does
not repeat that reason. When the two books describe the same thing differently, the KDOS book is
right and this one is wrong.

You can use this book in either of two ways:

- Read it on its own, and follow the links when a step needs explaining.
- Read [How KDOS is built](../../kdos/05-developer/how-kdos-is-built.md) first, which tells the
  whole build once in prose, and use this book as the reference it points into.

## How the book is made

This section says which parts of the book are written by hand, which are generated from the source
tree, and how to render a copy yourself.

Only the narrative chapters are written by hand, under `docs/kfs/` in the repository. Every package
page is generated from the [port](../17-appendices/glossary.md#port)'s recipe each time the book is
rendered. A port is one piece of software as the tree describes it. Every command listing in a
narrative chapter is read, at the same moment, from the file it names. A page therefore cannot show
a recipe or a script other than the one in the tree it was rendered from.

Three kinds of figure come from a built tree and not from the recipes:

- a package's installed size and contents;
- the one-line descriptions of its programs and libraries;
- its build time.

They are kept in a snapshot under `docs/kfs/data/`, which `make book-data` refreshes after a build.
The glossary calls it the
[build-state snapshot](../17-appendices/glossary.md#build-state-snapshot). When a recipe has a
different version from the one the snapshot recorded, its page says so above the figures.

`make book` renders the book into `build/kfs/`. It writes three things there:

- the HTML edition in `html/`, with one page for each part, chapter and package;
- the whole book as one PDF, `kfs.pdf`;
- the HTML edition packed as `kfs-html.tar.zst`.

Two programs do the rendering: pandoc, a document converter, and typst, a typesetting program.
pandoc writes the HTML, and pandoc and typst together write the PDF. By default both are the copies
KDOS builds for itself, run out of the built tree that `BUILDFS` names (`build/fs` unless you say
otherwise).

When that tree has a package database, the HTML edition also lists every file each package
installed. The PDF leaves the lists out. The edition published on the project's website, kdos.dev,
is rendered without a built tree, so its package pages carry the snapshot's summary of programs,
libraries and directories and no full file lists.

## Editions

This section tells you how to find out which state of the source tree your copy matches.

A copy of this book describes one commit of the source tree: the one it was rendered from. A commit
is one recorded state of the tree. Every HTML page carries an edition line in its header. The line
gives three things:

- the KDOS version (the `VERSION` of `fs/etc/os-release`);
- the commit;
- that commit's date.

The PDF's title page carries the same three, and adds two more:

- whether the copy is a **release edition**, rendered from a commit that carries a `v` release tag
  and named by that tag, or a **development edition**, rendered from any other commit;
- the snapshot in `docs/kfs/data/`: the commit the checkout stood at when it was taken, and the
  date of the newest package in that built tree. Both can be older than the commit the book
  describes.

Check the edition line against the tree you are building. A recipe, a script or a flag shown here
belongs to that commit. If your checkout is at another one, render the book again from it with
`make book`; nothing else needs to change.

## See also

- [Typographical conventions](conventions.md): how commands, paths, placeholders and build times are set
- [Reading a package page](reading-a-package-page.md): the layout of the generated pages
- [The KDOS book](../../kdos/README.md): the authority on how KDOS works and why
- [How KDOS is built](../../kdos/05-developer/how-kdos-is-built.md): the whole build told once, in prose

<!-- book-nav -->
---

*Front matter.* Previous: [Front matter](intro.md) · [Contents](../README.md) · Next: [Typographical conventions](conventions.md)
