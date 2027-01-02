# The software catalogue

Discover lists the software on a machine from `kpkg`'s database and from a catalogue,
[`/usr/share/swcatalog/xml/kdos-ports.xml`]{.idx}. On a running system, each install from Discover
writes the catalogue again. The build installs with `kpkg` alone, so this step writes it. Without it, a
new machine's Discover would list no installed port.

It lists what the image carries. What a machine can add is in
[the binhost's catalogue](010-binhost.md#the-catalogue).

## Writing the catalogue

<!-- kfs:include script/phases/70_image/086_swcatalog.sh lines=41-48 pin=91e83ce0331a -->

[`kdos-discover-catalog`]{.idx}, from [kdos-discover](#port-kdos-discover), reads the list of files each
package installed. A package's metainfo file gives an entry. So does a desktop entry that no metainfo
covers, unless it is marked `NoDisplay` or `Hidden`. Without the program, the step prints a line and the
build goes on.

## Checking it

<!-- kfs:include script/phases/70_image/086_swcatalog.sh lines=50-55 pin=28ea25f35492 -->

An empty catalogue means that the package lists were not read, and stops the phase.

## Taking excluded Debian applications out of the pool

<!-- kfs:include script/phases/70_image/086_swcatalog.sh lines=57-58 pin=dacc25c95658 -->

Discover can install applications from Debian, except those that
`/usr/share/kdos/discover/debian-exclude` names. This second file,
[`/usr/share/swcatalog/xml/kdos-debian-exclude.xml`]{.idx}, hides them from every other program that
reads the catalogues, such as KRunner. An application that KDOS itself installed stays visible.

The phase stops when Debian's catalogue is not installed, or when the list names nothing in it.

## Why it runs here

It runs after [040_orphans.sh](040-orphans.md), so a removed package is not listed as installed, and
before [087_gates.sh](087-gates.md).

## What it leaves

The two files. No package owns them.

## See also

- [Host software](../../kdos/04-programs/discover.md#host-software): how Discover reads the catalogue
- [kdos-discover-catalog](../../kdos/04-programs/discover.md#kdos-discover-catalog): writing it again by hand

<!-- book-nav -->
---

*Part XV. The image, chapter 379.* Previous: [378. The font cache](085-fontcache.md) · [Contents](../README.md) · Next: [380. The image gates](087-gates.md)
