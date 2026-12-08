# The software catalogue

This page explains how Discover, the Plasma software centre, knows what the image has installed.
Read it if Discover lists no installed software on a fresh machine, or offers an application it
then refuses to build.

Discover lists the [ports](../17-appendices/glossary.md#port) a machine has installed from two
sources. One is the database of [kpkg](../17-appendices/glossary.md#kpkg), the KDOS package
manager. The other is a catalogue file,
[`/usr/share/swcatalog/xml/kdos-ports.xml`]{.idx}. The catalogue is in AppStream format, the
freedesktop.org standard that software centres read to learn each application's name,
description and icon.

One step of the image build writes that catalogue: `script/phases/70_image/086_swcatalog.sh`. It
runs over the finished tree and uses a program called [`kdos-discover-catalog`]{.idx}, which
comes from the [kdos-discover](#port-kdos-discover) port.

The step exists because of a difference between a running system and the build:

- On a running system the same program rewrites the file after every install Discover makes.
- The build installs with `kpkg` directly and never runs it. So without this step the image
  would carry no catalogue and Discover would list no installed port.

Under `KDOS_IMAGE=base` the finished tree is the [image stage](017-stage.md), so the catalogue
names what the base installed. The ports a machine can add are listed somewhere else: in the
catalogue that belongs to the [binhost](../17-appendices/glossary.md#binhost), which
[010_binhost.sh](010-binhost.md#the-catalogue) writes.

## Writing the catalogue

The step first checks that the catalogue writer is installed, then runs it:

<!-- kfs:include script/phases/70_image/086_swcatalog.sh lines=41-48 pin=91e83ce0331a -->

Without `kdos-discover-catalog` the step says so and exits 0, the exit code that means success.
A tree built without the desktop phase has no Discover to read the file.

`--root /` tells the program to read kpkg's manifests under `/var/lib/kpkg/db`, which name every
file each package installed. The program looks through those file lists for two kinds of file. A
metainfo file is an application's own AppStream description of itself. A desktop entry is the
file that tells the desktop how to show an application in its menus and how to start it. From
them the program builds the catalogue's entries, which AppStream calls components:

- a package that ships a metainfo file under `/usr/share/metainfo` gives that component;
- a desktop entry that no metainfo of the same package launches becomes a component of its own;
- a desktop entry that is `NoDisplay` or `Hidden` is skipped.

Every component carries the package that owns it, and that package's version and release.

The whole file is written each run. The program writes it to a temporary name first and then
renames that into place.

## Checking it

After the writer has run, the step counts the components in the file:

<!-- kfs:include script/phases/70_image/086_swcatalog.sh lines=50-55 pin=28ea25f35492 -->

A catalogue with no component means the manifests or the metainfo were not read, and stops the
phase. Otherwise the step prints the number of components to the log.

## Taking excluded Debian applications out of the pool

Discover's Debian lane builds some applications from Debian's packages. It refuses the ones that
the file `/usr/share/kdos/discover/debian-exclude` names. Discover is not the only place that
offers software, though, so the step's last command keeps those applications out of every other
place too. It does this by writing a second catalogue file,
[`/usr/share/swcatalog/xml/kdos-debian-exclude.xml`]{.idx}.

This file adds no applications. It holds merges, which are AppStream instructions that change
components other catalogues have already supplied:

- It holds one `remove-component` merge for each desktop application of debian-dep11's catalogue
  whose package the exclude list names.
- It leaves out an application whose id `kdos-ports.xml` also has. A merge removes every
  component of its id, so it would remove the host's own application with it.
- libappstream, the library that reads AppStream catalogues, applies the merges once every
  catalogue has loaded, so no AppStream pool on the machine holds those applications. A pool is
  the set of components a program has loaded from the catalogues.

KRunner is Plasma's search-and-launch box. Its software results read the pool and nothing else.
They therefore do not offer an application that Discover's Debian lane would refuse to build.

The writer fails, and the phase with it, in two cases: when no DEP-11 catalogue is installed, or
when the list names nothing the catalogue has. DEP-11 is the format Debian publishes its
AppStream catalogue in.

## Why it runs here

The steps of a phase run in the order of their numbers, so this step's number decides what it
runs after and what it runs before:

- It runs after [040_orphans.sh](040-orphans.md), so a removed package is not offered as
  installed.
- It runs before [087_gates.sh](087-gates.md), `090_initramfs.sh` and `110_iso.sh`.

## What it leaves

The step leaves two files on the image: `/usr/share/swcatalog/xml/kdos-ports.xml` and
`kdos-debian-exclude.xml`. No package owns them. The unowned report subtracts them as generated.

## See also

- [Host software](../../kdos/04-programs/discover.md#host-software): how Discover reads the catalogue

<!-- book-nav -->
---

*Part XV. The image, chapter 375.* Previous: [374. The font cache](085-fontcache.md) · [Contents](../README.md) · Next: [376. The image gates](087-gates.md)
