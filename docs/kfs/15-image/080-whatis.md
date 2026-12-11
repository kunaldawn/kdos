# The manual index

This page explains how `apropos` and `whatis` get the index they search. Read it if either command
prints nothing on a machine that has manual pages.

A manual page is the built-in help for a command, and `man ls` shows the one for `ls`. Two other
commands search the manual instead of showing one page:

- [`apropos`]{.idx} finds the pages whose name or description matches a word.
- [`whatis`]{.idx} prints the one-line description of a page you name.

`man` finds a page by walking the manual tree, the directories that hold the pages. `apropos` and
`whatis` do not walk the tree. They search an index, a database written from the pages ahead of
time. Without one they print nothing and exit 0, the status that means success, which looks exactly
like "nothing matches".

The build writes no index while it installs packages. [kpkg](../17-appendices/glossary.md#kpkg),
the KDOS package manager, has a manual trigger: a job it runs to bring the index up to date when a
package is installed or removed. The build turns it off: `script/env/chroot.env` sets
`KPKG_SKIP_INDEX=man`, so kpkg's manual trigger is skipped on every install. One step of the image
[phase](../17-appendices/glossary.md#phase), `script/phases/70_image/080_whatis.sh`, does the work
instead. It writes the index once, over the finished tree, with mandoc's [`makewhatis`]{.idx}, and
checks that it was written. mandoc is the package that provides `man`, `apropos` and `whatis` on
KDOS.

## The manual roots

A manual root is a directory that holds manual pages. The step starts by naming the roots it will
index and checking that the indexer is installed.

<!-- kfs:include script/phases/70_image/080_whatis.sh lines=41-48 pin=76c97b921572 -->

mandoc keeps one database, `mandoc.db`, in each manual root, and `apropos` opens the one in each
directory of its manual path. The two roots here are the two the [mandoc](#port-mandoc) port
compiles into `MANPATH_DEFAULT`: `/usr/share/man` and `/usr/local/share/man`.

`makewhatis` is the name the port installs in `/usr/sbin` for mandoc's indexer. Without it the step
says so and exits 0.

The step then goes through the roots and collects the ones that exist.

<!-- kfs:include script/phases/70_image/080_whatis.sh lines=50-63 pin=02c388c146b4 -->

The loop does two things:

- It removes the old database first. The tree is incremental, which means a build adds to the tree
  an earlier build left. A root left with an old database would answer `apropos` with programs the
  image does not carry.
- It passes on only the roots that exist, because `makewhatis` treats a missing directory as an
  error.

If none of the roots exists at all, no package installed a manual page, and the step stops the
phase.

## Writing and checking the index

With the list of roots ready, the step runs the indexer.

<!-- kfs:include script/phases/70_image/080_whatis.sh lines=65-71 pin=ae3097c84281 -->

`makewhatis` given directories creates a database in each, from the pages under it. The step does
not trust its exit status. The status is non-zero for a single unreadable page or dangling link in
the tree, and the database it writes is still complete for everything else. A dangling link is a
link whose target does not exist. The step prints a non-zero status as a warning, and the phase
goes on.

The step then looks for the databases themselves.

<!-- kfs:include script/phases/70_image/080_whatis.sh lines=73-86 pin=04784a93946a -->

The database is the check. A root with no pages in it gets no database, which is not an error, so
the phase stops only when no root has one.

## A page's one-line description

This section matters when you write a manual page, because a description that is too long is
printed cut short.

`apropos` and `whatis` print, after each page's name, the one-line description `makewhatis` stored
from the page's NAME section. `makewhatis` stores no more than its first 150 bytes.

The bytes are counted in the page's roff source, after the name and its dash. roff is the markup
language manual pages are written in. Counting in the source means an escape counts at its written
length:

- `\(dq` for a straight double quote is four bytes for one printed character.
- `\e` for a backslash is two.

A longer description is printed cut at the 150th byte, mid-word as often as not, while `man` shows
the whole NAME line.

The KDOS pages are written within the limit. [kdos-doc](#port-kdos-doc) takes each command's
description from its row of the command index. It ends a description that would not fit before the
last clause that does, or at the last word. The rows are short enough that none needs it. A port
that ships its own page keeps its NAME line under 150 bytes the same way.

## Why it runs here

The steps of a phase run in the order of their numbers, and this step's number places it between
others:

- It runs after [040_orphans.sh](040-orphans.md), so the pages of a removed package are not
  indexed.
- It runs before `090_initramfs.sh` and `110_iso.sh`, the steps that carry the tree into the image.

On an installed system `KPKG_SKIP_INDEX` is not set, and kpkg keeps the index current on every
install and removal.

## What it leaves

On the image, the step leaves `/usr/share/man/mandoc.db`, and `/usr/local/share/man/mandoc.db` when
that root holds pages.

On a running system, these two commands use the index. The first lists the pages that match the
word "editor", and the second prints the one-line description of `ls`:

```bash
apropos editor
whatis ls
```

## See also

- [Databases stamped into the image](../../kdos/05-developer/build-system.md#databases-stamped-into-the-image): the three indexes of this phase
- [Manual pages](../../kdos/05-developer/writing-ports.md#manual-pages): what a port installs
- [Shared indexes](../../kdos/05-developer/writing-ports.md#shared-indexes): kpkg's manual trigger and `KPKG_SKIP_INDEX`

<!-- book-nav -->
---

*Part XV. The image, chapter 373.* Previous: [372. Creating the homes](070-user.md) · [Contents](../README.md) · Next: [374. The font cache](085-fontcache.md)
