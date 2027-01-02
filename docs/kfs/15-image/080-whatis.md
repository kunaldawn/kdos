# The manual index

[`apropos`]{.idx} and [`whatis`]{.idx} search an index of the manual pages. Without one they print
nothing and exit 0, as if nothing matched. This step writes the index. `man` does not need it.

The build turns off `kpkg`'s own indexing (`KPKG_SKIP_INDEX=man` in `script/env/chroot.env`), so the
index is written once, over the finished tree. An installed system does not set the variable, and
`kpkg` keeps the index current there.

## The manual roots

<!-- kfs:include script/phases/70_image/080_whatis.sh lines=43-63 pin=4a127c60058d -->

Each manual root has its own index, `mandoc.db`. These two are the ones [mandoc](#port-mandoc) searches.
The old index is deleted first, so that `apropos` names no program the image lacks. The phase stops when
neither root exists. Without [`makewhatis`]{.idx}, the step prints a line and the build goes on.

## Writing and checking the index

<!-- kfs:include script/phases/70_image/080_whatis.sh lines=71-86 pin=24d1a20c4dce -->

`makewhatis` reports an error for one unreadable page and still indexes the rest, so its status is only
a warning. A root with no pages gets no index. The phase stops when no index was written at all.

## A page's one-line description

`apropos` and `whatis` show the description from a page's NAME section, cut at 150 bytes. If you write
a manual page, keep the description shorter than that. The bytes are counted in the page's source,
where `\(dq`, for a quotation mark, is four. [kdos-doc](#port-kdos-doc) makes the KDOS pages fit.

## Why it runs here

It runs after [040_orphans.sh](040-orphans.md), so a removed package's pages are not indexed, and before
the ISO is made.

## What it leaves

`/usr/share/man/mandoc.db`, and the same file in `/usr/local/share/man` when there are pages there. Try
it on a running system:

```bash
apropos editor
whatis ls
```

## See also

- [Databases stamped into the image](../../kdos/05-developer/build-system.md#databases-stamped-into-the-image): the three indexes of this phase
- [Manual pages](../../kdos/05-developer/writing-ports.md#manual-pages): what a port installs
- [Shared indexes](../../kdos/05-developer/writing-ports.md#shared-indexes): what `kpkg` rebuilds

<!-- book-nav -->
---

*Part XV. The image, chapter 377.* Previous: [376. Creating the homes](070-user.md) · [Contents](../README.md) · Next: [378. The font cache](085-fontcache.md)
