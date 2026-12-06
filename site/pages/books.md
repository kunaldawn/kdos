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

KDOS is written down in two books, kept in the same repository as its code and updated along with
it. Both are free to read here, in full. The copies on this site are the development edition,
updated as KDOS changes; every release carries the edition that matches it: the KDOS book on every
machine it installs, and *KDOS from Scratch* as PDF and HTML on its release page.

## Two books

::: books
### The KDOS book
cover: book
link: book:README.md
button: Read the KDOS book | book:README.md
What KDOS is and why, how to install and use it, how each part works, the programs KDOS adds,
how to build and change it, and reference tables. For anyone trying KDOS, running it or changing it.

### KDOS from Scratch
cover: kfs
link: kfs:
button: Read KDOS from Scratch | kfs:
button: KDOS from Scratch as PDF | kfs:kfs.pdf
The build in the order it happens, in the manner of *Linux From Scratch*: an entry for every
package with the commands that build it, then the kernel, the ISO, and the everyday tasks of
looking after a running machine. For anyone who wants to see how a whole Linux system is put
together.
:::

New to KDOS? Start with [Getting started](book:02-user-guide/getting-started.md),
[The desktop](book:02-user-guide/desktop.md), [Applications](book:02-user-guide/applications.md)
and [Administration](book:02-user-guide/administration.md). The KDOS book's title page gives
[reading paths](book:README.md#how-to-read-this-book) for using, running and building KDOS.

The KDOS book gives the reasons and *KDOS from Scratch* gives the commands. The KDOS book assumes a working
knowledge of Linux; *KDOS from Scratch* also assumes you can read a shell script, know what
`make` and a compiler do, and have used Docker. Neither assumes anything about KDOS. Where the two meet, *KDOS from Scratch* links to the
KDOS book rather than repeating it.

## On every machine

Every KDOS machine carries the KDOS book as HTML under `/usr/share/doc/kdos`, so it opens with no
network. The Start menu's Library category opens it in the browser, and the `kdos-doc` command
opens it at any page from a terminal, or in a text-mode browser on a text console:

```sh
kdos-doc
kdos-doc 02-user-guide/theming
```

KDOS's own commands, `kdos` itself, the `kdos-*` programs, `kpkg` (the package manager), `ksvc`
(the service supervisor) and `kinstall` (the installer), have manual pages made from the book's
text; `man 7 kdos` points into the book, and `kdos help` lists the `kdos` commands.
`sudo kdos update install kdos-kfs` puts *KDOS from Scratch* on the machine too.
[The kdos command](book:04-programs/kdos-command.md#manual-pages-and-the-book)
says where each copy lives.

## Where to start

::: include
file: docs/kdos/README.md
section: How to read this book
shift: 0
:::

To build KDOS yourself, start with [*KDOS from Scratch*](kfs:) and the KDOS book's
[How KDOS is built](book:05-developer/how-kdos-is-built.md), the whole build told once as a story.

## The KDOS book

The KDOS book in {{PARTS}} parts and {{CHAPTERS}} chapters, from its own contents:

::: contents
kdos
:::

## KDOS from Scratch

Every part and chapter of the [book](kfs:), from its own contents. From Part V on, the parts
that build packages hold one chapter for each *shelf*, the subject a package is filed under, such
as audio or networking; the packages in each are listed in the book itself. The bootstrap packages
of Part III, such as musl libc, GCC and kpkg, have a chapter each.

::: contents
kfs
:::

### As a PDF

The whole book is also [one PDF](kfs:kfs.pdf), made from the same sources as the pages online.
The copy here is the development edition; every release page attaches the PDF and HTML of the
edition that matches that release.

::: actions
button: Download the PDF | kfs:kfs.pdf
button: Read it online | kfs:
:::
