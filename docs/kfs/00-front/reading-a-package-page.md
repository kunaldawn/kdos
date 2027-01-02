# Reading a package page

Every [port](../17-appendices/glossary.md#port) in the tree has a page in this book, generated from
its [recipe](../17-appendices/glossary.md#recipe). This chapter goes through one from top to bottom.

## Where a page sits

Each package phase, from `20_selfhost` to `60_kernel`, has a part of the book, and a port's page is in
the part of the [phase](../17-appendices/glossary.md#phase) that installs it. If two phases list the
port, that is the first of them.

Inside a part there is a chapter for each [shelf](../17-appendices/glossary.md#shelf), in the order of
`ports/shelves`. Chapters for KDOS's own programs come last, named after the directory under `src/`,
as `src-system`. Within a chapter the pages are in the order the build installs them.

A recipe that no phase lists is in the last chapter of the appendices, "Ports no phase builds".

## The three tiers

- **Tier A** is a full page, for the ports the system is built around: the toolchain and the base, the
  kernel, boot, devices, storage, networking, audio, display, the login and KDOS's own programs.
  `docs/kfs/data/tier-a.txt` names them.
- **Tier B** is a full page too, for a port with something unusual about it. It carries a patch, or a
  [vendor bundle](../17-appendices/glossary.md#vendor-bundle), or a `build.sh` of more than 30 lines,
  or 20 or more ports depend on it.
- **Tier C** is a compact card, for every other port.

What a person has written about a port is in `kfs.md` beside its recipe. It fills the *About* and
*Notes* sections, explains the switches, and describes a patch that does not describe itself. A Tier B
port without an *About* or a *Notes* has a box on its page that says so.

To change a note, edit that file. It is not part of the
[recipe hash](../17-appendices/glossary.md#recipe-hash), so the port is not rebuilt. See
[The port's note](../../kdos/05-developer/writing-ports.md#the-ports-note-kfsmd).

## The header

[zlib](#port-zlib) has a full page. Its heading is the name and the version, and under it is the
recipe's one-line description. A table follows:

| Row | What it says |
|:--|:--|
| Version | The version, and the release: the recipe's own revision of that version |
| Shelf | The shelf and its description. For a port of KDOS's own, *Source tree* and its directory |
| Phase | The phase that installs it, and its place in that phase's build order |
| Licence | The [SPDX expression](../17-appendices/licences.md) |
| Homepage | The project's home page |
| Build time | In [SBUs](conventions.md#build-times-and-the-sbu). Missing when nothing measured it |
| Installed size | The size and number of its files |
| Recipe | A link to its `kpkgbuild` |

The sizes, times and contents come from the
[build-state snapshot](../17-appendices/glossary.md#build-state-snapshot). When that was taken from
another version or release than the recipe's, a box above the table says so, and those figures describe the
earlier build. `make book-data` after a build brings them up to date.

## About, and why it is in KDOS

*About* says what the port is to KDOS. *Why it is in KDOS* quotes the comment above the port's name in
its phase's package list. A comment above several names is shown on each of their pages. A port with
no comment, or one of five words or fewer, has no such section.

## Sources

Each file the recipe names is listed with its size, its SHA-256, its upstream address, and the address
of the copy in the KDOS archive. A vendor bundle is marked as one. See
[Sources and the archive](../01-preparing/sources.md).

## Dependencies

*Depends on* is the recipe's `depends =` line. *Required by* lists every port that names this one.

*Optional, off in KDOS* lists switches that turn off a feature whose library is itself a port. The
page cannot tell whether that is on purpose, or was done before the library was a port. Where the note
gives the reason, the entry says *explained with the switches below*.

## Patches

Each patch is listed with its `Subject:` line and its own explanation. kpkg applies no patch by
itself: a `patch` command in `build.sh` does.

A box headed *Differs from the bootstrap build* follows for the few ports, such as gcc and bash, that
a script of `00_cross` or `10_bootstrap` also builds. It lists the switches only one of the two builds
uses.

## Installation, and the build script

*Installation* gives the one command that installs the port. Type it at the top of the repository,
inside the build container:

```bash
script/chroot/exec.sh bash -c 'source script/phases/20_selfhost/phase.env && kpkg install zlib'
```

It enters the [chroot](../17-appendices/glossary.md#chroot), loads the phase's environment and asks
[kpkg](../17-appendices/glossary.md#kpkg) for the port.

*Build script* shows `build.sh` as it stands, then the reason for each unusual switch. The
[Flag glossary](../17-appendices/flag-glossary.md) explains the common ones. `postinstall.sh` follows
when there is one; it runs on the installed system after the package is installed.

kpkg checks, unpacks, packages and installs every port in the same way.
[Anatomy of a kpkg install](../04-chroot/kpkg-install.md) explains those steps once.

## Contents

*Contents* names the programs, the libraries and the directories the package installed, with a
one-line description of each program and pkg-config file that has one. An HTML copy rendered with a
built tree also lists every file. The PDF and the copy on kdos.dev do not.

## Notes

*Notes* gives the traps: what breaks if a line of the recipe changes, and a failure that does not
point at its cause.

## A card

[pv](#port-pv) has a card. It holds the same facts in less space: one line with the version, licence,
build time, size, phase and a link to the recipe, then the dependencies, the sources, the install
command, `build.sh` and the contents. A card whose port has a `kfs.md` shows that too.

## The index

Look a name up in the index when you do not know its phase. It holds every package, and the programs,
files and ideas the chapters explain. A file is under its full path; paths sort together under `#`.

## See also

- [Anatomy of a kpkg install](../04-chroot/kpkg-install.md): every step around a page's `build.sh`
- [Writing ports](../../kdos/05-developer/writing-ports.md): the recipe format
- [Packaging](../../kdos/03-architecture/packaging.md#the-ports-tree): the ports tree and the shelves

<!-- book-nav -->
---

*Front matter.* Previous: [Typographical conventions](conventions.md) · [Contents](../README.md) · Next: [Part I. Preparing](../01-preparing/intro.md)
