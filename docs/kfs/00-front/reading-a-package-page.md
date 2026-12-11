# Reading a package page

Most of this book is package pages. There is one for every
[port](../17-appendices/glossary.md#port) in the tree. A port is one piece of software as KDOS
describes it, and its [recipe](../17-appendices/glossary.md#recipe) is the set of files that say
how to build it. Nobody writes a package page by hand: each one is generated from the port's recipe
every time the book is rendered.

This chapter walks through one page section by section and says where each part of it comes from,
so that you can find what you want on any of the others. It also explains the three tiers of page:

- the full page for a port the book is built around,
- the full page for a port with something unusual about it,
- the compact card.

## Where a page sits

The build runs in stages called [phases](../17-appendices/glossary.md#phase). Each package phase,
from `20_selfhost` to `60_kernel`, has a part of the book to itself, and the parts come in the
order the build runs the phases. A port's page is in the part of the phase that installs it. When
a port is named in the lists of two phases, it is the first that installs it; the later phase finds
it installed and current, and skips it.

Inside a part, the pages are grouped into chapters by
[shelf](../17-appendices/glossary.md#shelf). A shelf is the subject directory under `ports/core/`
the recipe is filed in (`archiver`, `cli`, `network`, and the rest of the closed list in
`ports/shelves`). The chapters are ordered like this:

- The shelves come first, in the order of `ports/shelves`.
- KDOS's own programs are filed under `src/` rather than on a shelf. They have chapters of their
  own at the end of the part, one per area of `src/`, named `src-<area>`, as `src-system`.

Within a chapter, the pages are in the order the build installs them. That is the order
`kpkgdepends` resolves for the phase, which puts every port after everything it depends on.
[`kpkgdepends`](../17-appendices/glossary.md#kpkgdepends) is the tool that turns a list of ports
into an install order.

A page is numbered by its chapter and its place in it, as in `36.1`. It also has a fixed anchor,
`port-<name>`, so a link to a package from anywhere in the book reaches its page whatever its
number.

A recipe no phase list names goes in a chapter of the appendices, "Ports no phase builds". Such a
recipe is one of two things: one kept on purpose in `ports/unbuilt`, or a program of KDOS's own
that only a step script compiles, without kpkg. The chapter appears only when the tree holds such a
recipe.

## The three tiers

Every port gets one of three kinds of page. Which one is decided by the recipe and by a short list
kept with the book.

**Tier A** is a full page, for the ports named in `docs/kfs/data/tier-a.txt`. These are:

- the sources the bootstrap scripts build,
- everything the first three package phases install,
- the core of the desktop session (the login screen, the input method and the session itself),
- every program of KDOS's own,
- the ports the rest of the system is built around: the kernel, boot, init, devices, storage,
  networking, audio, display and boxes.

A Tier A page draws its *About*, its flag explanations and its *Notes* from a hand-written note
beside the recipe.

**Tier B** is a full page too, for a port that has something unusual about it. A port is Tier B
when any of these is true:

- its recipe carries a patch, a file of changes applied to the upstream source,
- it vendors its dependencies, which means it builds from a
  [vendor bundle](../17-appendices/glossary.md#vendor-bundle) of them made in advance,
- its `build.sh` is longer than 30 lines,
- 20 or more ports depend on it.

Such a port carries the same note, with an *About* or a *Notes* section saying why it is unusual.
A Tier B port without one renders with a box naming its reasons and saying the note is missing, and
[`kfscheck.py`](../../kdos/05-developer/testing.md#kfscheckpy) refuses it when the port is new or
changed.

**Tier C** is a compact card, for every other port. A card holds the same facts as a full page in
less space. Instead of spelling out the five steps kpkg takes, it links to
[Anatomy of a kpkg install](../04-chroot/kpkg-install.md), where those steps are explained once.
In the PDF, several cards share a page.

The note is a file named `kfs.md` beside the recipe, in `ports/core/<shelf>/<name>/` or in the
port's directory under `src/`. This chapter also calls it the sidecar note. It has up to four
sections, each optional:

- `## About`, a paragraph or two on what the port is to KDOS;
- `## Flags`, one bullet per switch of its `build.sh` saying why it is set;
- `## Patches`, a line for any patch that carries no description of its own;
- `## Notes`, the traps and ordering constraints a reader should know.

Editing the note changes the book and nothing else. It is not part of the
[recipe's hash](../17-appendices/glossary.md#recipe-hash), the checksum the build compares to
decide whether a port needs building again, so it never makes the port rebuild.

## The header

[zlib](#port-zlib) has a full page. Its heading is the port's name and version, `zlib-1.4`, with
its number in front. Under the heading comes the one-line `description =` from the recipe.

The sizes, times and contents on a page come from a snapshot of a built tree, the files under
`docs/kfs/data/` (the [build-state snapshot](../17-appendices/glossary.md#build-state-snapshot)).
The snapshot may have been taken from a different version or release of the port from the one its
recipe now names. When that is so, a note follows here. The size, time and contents further down
then describe the earlier build, and the next `make book-data` after a build will bring them up to
date.

A table of facts follows:

| Row | What it says | Where it comes from |
|:--|:--|:--|
| Version | The version and the release, the recipe's own revision of that version | `version =`, `release =` |
| Shelf | The shelf and its one-line description; for a port of KDOS's own, *Source tree* and its directory under `src/` instead | the port's directory, `ports/shelves` |
| Phase | The phase that installs it, its title, and the port's place in that phase's build order | the phase lists, resolved as `kpkgdepends` resolves them |
| Licence | The SPDX licence expression, the licence written with standard short names | `license =` |
| Homepage | The project's home page | `homepage =` |
| Build time | In SBUs, as [Typographical conventions](conventions.md#build-times-and-the-sbu) defines them, and said to be measured on another machine than the SBU, or on one it does not name, when its figure was; the row is missing when the snapshot has no measurement | `docs/kfs/data/packages.tsv` |
| Installed size | The bytes of its regular files and how many files it installed | `docs/kfs/data/packages.tsv` |
| Recipe | A link to its `kpkgbuild` | the port's directory |

Some software is built from the same source before kpkg exists, in a script of `00_cross` or
`10_bootstrap`, and again as a port. Such a port has a box further down headed
*Differs from the bootstrap build*. It links to the chapter on that script and lists two sets of
switches:

- those only the bootstrap build hands to its configure, cmake or meson or sets in a `*FLAGS`
  variable,
- those only the port's `build.sh` does.

gcc, binutils, musl, linux, and the userland the bootstrap compiles (ncurses, xz, readline, bash,
make and the GNU tools) have such a box. The reason is that the bootstrap builds them first with
the cross compiler and the package phases build them again as ports. The cross compiler is part of
the [cross toolchain](../17-appendices/glossary.md#cross-toolchain): it runs on one system and
produces programs for another. A port built by more than one script has one box per script: gcc
has three, for the cross compiler, libstdc++ and the native compiler, and binutils two, for the
cross binutils and the native one.

## About, and why it is in KDOS

These two sections say what the port is and what KDOS wants it for.

*About* is the sidecar note's own section.

*Why it is in KDOS* is the comment written above the port's name in the list of the phase that
installs it. The page quotes it as it stands, with a link to the list file. A few cases differ:

- A comment above a run of several names is shown on each of their pages, and names the run it
  covers.
- When a hand-written chapter already quotes that comment, the section links to the chapter
  instead of repeating it.
- A port with no comment above it in its phase list has no such section.
- Neither does one whose comment is a single phrase of five words or fewer, which says less than
  the description under the heading.

## Sources

This section lists the files the port is built from. There is one entry per file the recipe's
`sha256 =` lines name. Each entry gives:

- the file name,
- its size,
- its SHA-256, a checksum that identifies the file's exact contents,
- the upstream URL from `source =` when one names that file,
- the address of the copy in the KDOS source archive when `ports/sources.idx` has one.

A vendor bundle is marked as one. It is the tarball of a Rust, Go, Python, Haskell or Node port's
dependencies made in advance so that the build needs no network. A port with no sources, such as
most of KDOS's own programs, says that it builds from its own directory.
[Sources and the archive](../01-preparing/sources.md) explains each of these.

## Dependencies

A dependency is a port that must be installed before this one builds.

*Depends on* lists the ports the recipe's `depends =` names, each linked to its page. *Required by*
lists every port whose recipe names this one, and how many there are. The package phases follow
these lines to put every port after what it needs.

*Optional, off in KDOS* follows on some pages. It lists the switches in `build.sh` that name a
feature whose library is itself a port in this tree, such as a `--without-` or `-DENABLE_...=OFF`
for something KDOS builds, as found by `testing/optdeps.py`. The page cannot say whether each one
is deliberate, or a feature switched off when the port was written because its dependency did not
exist yet. It shows them so that someone can find out. A switch that the note's *Flags* section
already explains is marked *explained with the switches below*, and its reason is in that section.

## Patches

A patch is a file of changes that the build applies to the upstream source. When the port carries
patches, each is listed with a link to the file and the one-line description from its `Subject:`
header, followed by the rest of the patch's own explanation. A patch with no `Subject:` is
described by the sidecar note's *Patches* section when it has a line for it, and shown as
*undescribed* otherwise.

kpkg applies no patch by itself. A patch is applied by a `patch` command in `build.sh`, so the
commands further down show where.

## Installation, and what kpkg does

*Installation* gives the single command that installs the port. It is the one kdosbuild, the
program that runs the build, runs for the port in an ordinary build. You type it from the top of
the repository inside the build container:

```bash
script/chroot/exec.sh bash -c 'source script/phases/20_selfhost/phase.env && kpkg install zlib'
```

The command does three things. It enters the [chroot](../17-appendices/glossary.md#chroot), which
is the root being built, seen as `/` by the programs that run in it. It loads the environment of
the phase that installs the port. Then it asks [kpkg](../17-appendices/glossary.md#kpkg), the
package manager, to install the port. [Entering the chroot](../04-chroot/entering.md) explains the
first half and the next section of a full page explains the second.

*What kpkg does* expands that one command into the five steps kpkg takes, as commands you could run
yourself in the chroot, with the port's own file names and paths filled in:

1. **Verify** every file a `sha256 =` line names against its hash, before anything is unpacked.
2. **Unpack** the first source into `$SRC`, the source directory, with its top directory stripped,
   and any further tarball beside it in `$SRC_ROOT`, the port's work directory, after emptying
   that work directory; a source that is not a tarball is copied into `$SRC`. Old copies of
   `config.guess` and `config.sub`, the scripts a source tree uses to name the kind of machine it
   is built on, are then replaced with automake's.
3. **Build**: the port's `build.sh`, shown verbatim, run under `set -e` from `$SRC`, so that it
   stops at the first command that fails. On a Tier A or Tier B page whose note has a *Flags*
   section, the explanation of each switch follows the listing. The common switches of each build
   system are explained in the [Flag glossary](../17-appendices/flag-glossary.md), which the step
   links. A `postinstall.sh`, when the port has one, is shown here too, with a line saying it runs
   on the installed system after the package is adopted.
4. **Package**: what kpkg removes from and adds to the staged tree in `$PKG`, the empty directory
   `build.sh` installs into instead of `/`, and the `tar` command that rolls it into
   `<name>-<version>-<release>.tar.xz`. The command shown carries the compressor settings of a
   package that is kept, `xz -9`; a package deleted again as soon as it is installed, which is
   every package of an ordinary `make build`, is compressed with `xz -0`, which gives the same
   contents in a larger file.
5. **Adopt**: kpkgadd, the part of kpkg that installs a built package, places the files over the
   root, refusing a path another package owns, records the package in the database under
   `/var/lib/kpkg/db`, and runs the triggers its paths call for, such as rebuilding the font cache
   or the MIME database.

Every one of these steps, and what each refuses, is explained once with a real port in
[Anatomy of a kpkg install](../04-chroot/kpkg-install.md).

When the port directory holds other files `build.sh` reads, such as a configuration file or a
desktop entry, a line after the steps names them.

## Contents

This section shows what the package installed, as recorded by the build-state snapshot. It names
three kinds of thing:

- its programs, the files under a `bin` or `sbin` directory;
- its libraries, the shared and static ones directly in `/usr/lib` or `/lib`;
- its directories, the topmost directories no other package shares.

*Short descriptions* gives the one-line `NAME` description of each program that has a manual page
in section 1, 6 or 8, and the `Description:` line of each `.pc` file the package installs. A `.pc`
file is a pkg-config file, which tells other builds how to compile and link against a library.

The HTML edition then lists every file the package installed. It reads the list from the package
database of the built tree the book was rendered with. The PDF leaves the list out, and so does an
HTML edition rendered without a built tree, as the one on the project's pages is.

A port that no phase installs, or that the snapshot's tree had not reached, says so in place of its
contents.

## Notes

The last section of a full page is the sidecar note's *Notes*. It says:

- what breaks if a line of the recipe changes,
- an ordering constraint with another port,
- a part of the build that fails in a way that does not point at its cause.

## A card

[pv](#port-pv), a Tier C port, has a card. Its parts come in this order:

1. Under its heading and description, one line carries the version and release, the licence, the
   build time when there is one, the installed size and file count, the phase and the port's place
   in its order, and a link to the port directory.
2. Then come the homepage, *why it is in KDOS* when its phase list has a comment for it, the
   dependencies, the source files with their sizes, the *Differs from the bootstrap build* box and
   the *Optional, off in KDOS* list when they apply, and the one install command.
3. Its `build.sh` follows verbatim, then the programs, libraries and directories it installed, and
   in the HTML edition its full file list.

A Tier C port may still carry a `kfs.md`. Its *About* then follows *why it is in KDOS*, its *Flags*
follow the `build.sh`, and its *Notes* close the card.

Everything that a full page spells out step by step, the verification, the unpacking, the
packaging and the adoption, applies to a card's port in exactly the same way. The card links to
[Anatomy of a kpkg install](../04-chroot/kpkg-install.md) for those steps rather than repeating
them for each of the ports on cards.

## The index

The index is where to look when you know a name and want its page. Every package is in the book's
index under its bare name. So are the programs, configuration files and ideas explained from the
preparation through the chroot, in the kernel and image parts and in System administration:

- a program is under its name;
- a file is under its full path (the paths sort together under `#`, ahead of the letters);
- an idea is under its usual name, such as *A/B slots* or *recipe hash*.

Spellings of a name that differ only in case are one entry, so `pipewire` and PipeWire lead to the
same pages. The HTML edition has the index as a page of its own; the PDF has it at the end of the
book.

## See also

- [Anatomy of a kpkg install](../04-chroot/kpkg-install.md): every step a page's commands stand for
- [Typographical conventions](conventions.md): paths, placeholders and the SBU
- [Writing ports](../../kdos/05-developer/writing-ports.md): the recipe format the pages are generated from
- [Packaging](../../kdos/03-architecture/packaging.md#the-ports-tree): the ports tree, shelves and repositories

<!-- book-nav -->
---

*Front matter.* Previous: [Typographical conventions](conventions.md) · [Contents](../README.md) · Next: [Part I. Preparing](../01-preparing/intro.md)
