---
title: The books · KDOS
description: KDOS is written down in two books: the KDOS book, on how KDOS works and why, and KDOS from Scratch, which builds it phase by phase with an entry for every package. Both are free to read online, and the KDOS book is on every machine.
icon: books
---

<!--
  The books, /books/: the two books, what each holds and where to start.
  The format is described at the top of script/site/mksite.py.
-->

# The books

KDOS is written down in two books. They live in the same repository as the code, and they are
updated along with it. Both are free to read here, in full.

The copies on this site are the development edition, which changes as KDOS changes. Every release
also carries the edition that matches it:

- the KDOS book is on every machine that release installs;
- *KDOS from Scratch* is on the release page, as PDF and HTML.

## Two books

::: books
### The KDOS book
cover: book
link: book:README.md
button: Read the KDOS book | book:README.md
For anyone trying KDOS, running it or changing it. It says what KDOS is and why, and how to
install and use it. It then explains how each part works, describes the programs KDOS adds, shows
how to build and change it, and ends with reference tables.

### KDOS from Scratch
cover: kfs
link: kfs:
button: Read KDOS from Scratch | kfs:
button: KDOS from Scratch as PDF | kfs:kfs.pdf
For anyone who wants to see how a whole Linux system is put together. It follows the build in the
order it happens, in the manner of *Linux From Scratch*. There is an entry for every package, with
the commands that build it. After the packages come the kernel, the ISO (the disc image you boot
and install from), and the everyday tasks of looking after a running machine.
:::

New to KDOS? Start with these four chapters of the KDOS book:

- [Getting started](book:02-user-guide/getting-started.md)
- [The desktop](book:02-user-guide/desktop.md)
- [Applications](book:02-user-guide/applications.md)
- [Administration](book:02-user-guide/administration.md)

The KDOS book's title page gives [reading paths](book:README.md#how-to-read-this-book) for using,
running and building KDOS.

The KDOS book gives the reasons and *KDOS from Scratch* gives the commands. Where the two meet,
*KDOS from Scratch* links to the KDOS book rather than repeating it.

Neither book assumes anything about KDOS. Each does expect some background:

- The KDOS book assumes a working knowledge of Linux.
- *KDOS from Scratch* also assumes you can read a shell script, know what `make` and a compiler
  do, and have used Docker.

## On every machine

Every KDOS machine carries the KDOS book as HTML under `/usr/share/doc/kdos`, so you can open it
with no network. There are two ways to open it:

- The Start menu's Library category opens it in the browser.
- The `kdos-doc` command opens it at any page from a terminal. On a text console, it opens the
  page in a text-mode browser.

The first command below opens the book, and the second opens it at one page, the theming chapter
of the user guide:

```sh
kdos-doc
kdos-doc 02-user-guide/theming
```

KDOS's own commands have manual pages, the reference text that the `man` command shows. These
pages are made from the book's text. They cover `kdos` itself, the `kdos-*` programs, `kpkg` (the
package manager), `ksvc` (the service supervisor) and `kinstall` (the installer). `man 7 kdos`
points into the book, and `kdos help` lists the `kdos` commands.

`sudo kdos update install kdos-kfs` puts *KDOS from Scratch* on the machine too. The command
needs `sudo`, which runs it as the administrator, because it writes to the system's own files.
[The kdos command](book:04-programs/kdos-command.md#manual-pages-and-the-book)
says where each copy lives.

## Where to start

::: include
file: docs/kdos/README.md
section: How to read this book
shift: 0
:::

To build KDOS yourself, start with [*KDOS from Scratch*](kfs:) and the KDOS book's
[How KDOS is built](book:05-developer/how-kdos-is-built.md), which tells the whole build once as a
story.

## The KDOS book

The KDOS book in {{PARTS}} parts and {{CHAPTERS}} chapters, from its own contents:

::: contents
kdos
:::

## KDOS from Scratch

Every part and chapter of the [book](kfs:), from its own contents.

From Part V on, the parts that build packages hold one chapter for each *shelf*. A shelf is the
subject a package is filed under, such as audio or networking. The packages in each shelf are
listed in the book itself. The bootstrap packages of Part III, such as musl libc, GCC and kpkg,
have a chapter each.

::: contents
kfs
:::

### As a PDF

The whole book is also [one PDF](kfs:kfs.pdf), made from the same sources as the pages online.
The copy here is the development edition. Every release page attaches the PDF and HTML of the
edition that matches that release.

::: actions
button: Download the PDF | kfs:kfs.pdf
button: Read it online | kfs:
:::
