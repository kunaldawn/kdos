# The image stage

This page is for anyone building KDOS who wants to know what the installation medium carries, or
who needs to add a program to it. The installation medium is the ISO, the single file you write to
a USB stick to boot and install KDOS.

The build installs every package into one directory tree, `build/fs`. It holds about 2,450
packages. The next build is made from that tree, and so is the
[binhost](../17-appendices/glossary.md#binhost), the store of ready-built packages a machine
installs from.

The ISO carries only part of that tree, called the [base]{.idx term="base image"}. A
[port](../17-appendices/glossary.md#port) is one piece of software as the tree describes it. The
base is the ports `ports/base` names and their dependency closure: each named port, the ports it
depends on, the ports those depend on, and so on. That comes to about 1,000 packages. A machine
installs every other package from the binhost of its release.

So the image is not made from `build/fs` itself. It is made from a
[stage]{.idx term="image stage"}, which is an overlay over `build/fs`. An overlay is a filesystem
that stacks one directory tree on another: you see the two as one tree, and every change you make
is stored in the upper one, so the lower tree stays as it was. The step
`script/phases/70_image/017_stage.sh` trims the stage to the base. It then trims each package that
is left to its run-time files. Those are the files a program needs to run, as opposed to the ones
needed to compile against it or to read about it.

This page shows where the stage comes from, how the step decides what to remove, and how to build
an ISO that carries every package instead.

**Runs in:** the stage, `build/image-root`, an overlay over `build/fs`; not at all under
`KDOS_IMAGE=full`\
**Reads:** `ports/base`, `ports/buildonly`, the recipes and the phase lists, from `/kdos`; the
stage's package database\
**Writes:** whiteouts in `build/image-upper` for every package it removes and every development
and documentation file it strips; the stage's `/var/lib/kpkg/db/.facets/` and `/etc/kpkg.conf`;
the mark `build/image-stage.ok`

A whiteout is the marker an overlay puts in its upper layer to hide a file of the lower layer.
This is how the step can remove a file from the stage while `build/fs` keeps it.

## The overlay

The overlay lets the step cut the image down while `build/fs` stays complete. It is the reason the
ISO and the build tree can differ.

This step does not make the stage. `script/chroot/exec.sh` does. That script enters the
[chroot](../17-appendices/glossary.md#chroot), which is a way to run a program so that it sees one
directory as `/`. [The image stage](../04-chroot/entering.md#the-image-stage) in the chroot
chapter shows the lines. `KDOS_IMAGE=base` is the default. Under it, every `70_image` step from
`017_stage.sh` on is chrooted into `build/image-root`, an overlay with two layers:

- the lower layer, `build/fs`, which is read and never written;
- the upper layer, `build/image-upper`, which receives every change: a removal, a rebuilt cache, a
  home directory written.

Two steps run before the stage, on `build/fs`: `010_binhost.sh` and `015_pkgstore.sh`. That is why
the binhost and the package store are made from every package and not only from the base.

This step starts the upper layer empty, so each image run trims a fresh copy of the tree as it is
at that moment. A mark file, an empty file whose presence is the message, guards the order of the
steps:

1. `exec.sh` removes `build/image-stage.ok` when it starts this step.
2. The step writes it again when it has finished.
3. Every later step is refused while the mark is missing. A later step run with no finished
   `017_stage.sh` behind it therefore stops instead of imaging an untrimmed tree.

## KDOS_IMAGE=full

Set `KDOS_IMAGE=full` when you want an ISO that carries every installed package. Use it for a
machine that must install with no network, and for the test rig.

<!-- kfs:include script/phases/70_image/017_stage.sh lines=89-93 pin=6bf98dc88195 -->

With `make build KDOS_IMAGE=full`, `exec.sh` mounts no overlay and every step runs on `build/fs`,
as the other phases do. This step records the build's environment ([below](#the-facets)), prints
the line above and exits.

The `Makefile` and `exec.sh` both refuse any value but `base` and `full`.

On your machine, this command runs the image phase alone and builds the full ISO:

```bash
make build KDOS_IMAGE=full BUILD_ARGS="--phases 70_image"
```

## The refusal

Before it removes anything, the step checks that it is standing in the stage and not in the build
tree.

<!-- kfs:include script/phases/70_image/017_stage.sh lines=95-99 pin=c952a50d4071 -->

The check matters because the step removes packages with
[kpkg](../17-appendices/glossary.md#kpkg), the package manager. The same `kpkg remove` run over
`build/fs` would delete most of the build. `/proc/mounts` is the kernel's list of mounted
filesystems. The step reads from it the type of the filesystem mounted at `/`, and stops unless
that type is `overlay`. It is `overlay` only when `exec.sh` made the stage.

## The removal

This is the part that decides which packages the ISO carries. Read it when a program you expected
is missing from the medium, or when you want to know why a package is on it.

<!-- kfs:include script/phases/70_image/017_stage.sh lines=101-120 pin=126982674695 -->

[`script/lib/imageset.py`]{.idx} computes the set of packages to keep. The step calls it twice:

- `--check` reads `ports/base`, `ports/buildonly` and `ports/groups` against the tree. It stops
  the step on a name that is not a port, a phase or `src` area that does not exist, or a group id
  that is also a port's name. Preflight (`testing/preflight.sh`, the tree's check of its own
  wiring) runs the same check.
- `--drop` prints every package in the stage's database that is outside the set.

### The seeds

The set starts from seeds, the names `ports/base` lists. A
[recipe](../17-appendices/glossary.md#recipe) is the set of files that tell kpkg how to build a
port, and its `depends =` line names the ports that port needs. The set is the closure of the
seeds over each recipe's first `depends =` line: the seeds, the ports those lines name, the ports
their recipes name in turn, until nothing new is added.

`ports/base` names its seeds in three forms:

| Form | Means | Used for |
|---|---|---|
| Port names, any number to a line | Those ports | Almost every line |
| `phase <dir>` | Every port that phase's list names | No line of `ports/base` |
| `src <area>` | Every recipe under `src/<area>` | `art`, `desktop` and `daemons`. The ports of `src/system` are named one by one, so that `kdos-kfs`, the build book, stays off the medium. |

The seeds cover:

- the run time the scripts need: `musl`, `gcc` (for `libstdc++` and `libgcc_s`), `python3` and
  `perl`;
- the Plasma session: `kde-plasma`'s list without the KDE wallpaper and Oxygen collections, the
  Chinese, Japanese and Korean input engines and `fcitx5-gtk`. All of those are in install groups
  in `ports/groups` and come from the binhost;
- the applications every desk pins, with their KIO workers and thumbnailers, and `firefox-esr`;
- the screen reader and braille support;
- the kernel and firmware, the base userland, the login, networking, disks and filesystems;
- the box stack, the hardware plumbing, PipeWire, printing and scanning, and the archivers;
- the tools this phase runs on the stage (`squashfs-tools`, `erofs-utils`, `libisoburn`);
- the fonts.

### The build-only list

A recipe's `depends =` line names what a port needs to build and what it needs to run, with no
mark to tell them apart. Followed blindly, the closure would go from every recipe into the
compilers it was built with. The file [`ports/buildonly`]{.idx} stops that. The closure does not
follow a dependency into a port that file lists, unless `ports/base` names that port itself.

The list holds:

- the compilers and their bootstraps (`clang`, `libclc`, `spirv-llvm-translator` and `binutils`
  among them);
- the build systems and generators;
- the headers and shader compilers a build reads;
- the Python build backends;
- the font builders;
- the documentation generators.

Three cases show where the line falls:

- `llvm` is not on the list, because Mesa loads `libLLVM` at run time.
- `gcc` is not, because its package carries `libstdc++` and `libgcc_s`.
- `clang` is, because [mesa](#port-mesa) compiles its Intel and NVIDIA kernels with it at build
  time and loads none of it; OpenCL is [mesa-opencl](#port-mesa-opencl)'s.

### Removing the packages

Every dropped name goes to one `kpkg remove`. `kpkg remove` does not check reverse dependencies,
the packages that depend on the one being removed, so no removal is refused on account of a
package that depends on it. kpkg's index triggers are the cache rebuilds it runs at the end of a
run. Because the removal is one run, they rebuild the font, icon, MIME, desktop-entry and linker
caches once, for the trimmed tree.

The removal prints a line per package, and that output goes to
`build/logs/70_image/stage-remove.log`. The step stops the phase in two cases:

- the removal fails, in which case the step first prints the lines that are not progress;
- any dropped package is still installed afterwards.

`--sizes` then logs the number of packages kept and the bytes their files take. On a full build
tree of 2,446 packages, the base is 906 packages and 5.54 GB.

## The facets

A facet is a part of a package: the files a program needs to run, the files a compiler needs, the
documentation. This section matters when you want to compile something on an installed machine
and find a header missing, or want to know why the installed system builds packages the same way
the release did.

<!-- kfs:include script/phases/70_image/017_stage.sh lines=122-129 pin=7880d690e92d -->

<!-- kfs:include script/phases/70_image/017_stage.sh lines=66-87 pin=296ce3b64089 -->

### The build's environment

First the step writes [`/etc/kdos/chroot.env`]{.idx}, the record of how this build compiles. It
holds:

- the compilers, every flag set and `KDOS_TARGET`, as this phase has them;
- `KPKG_CC_ID`, the compiler's name and version, asked at this point because the strip below
  removes gcc's driver, the `gcc` command itself;
- everything else a recipe's result depends on: the Rust `-sys` switches, `CMAKE_BUILD_TYPE`, the
  Cargo and Go settings and `SOURCE_DATE_EPOCH`;
- `CONFIG_SITE` and `KDOS_BUILD_PATH`, naming the autoconf site file and the `ninja` and `meson`
  wrappers, which the step copies to `/usr/share/kdos/build`.

`kdos update`, the command a machine installs packages with, loads the file before each `kpkg` it
runs, and `kpkg` reads `KPKG_CC_ID` in place of asking a compiler. This has two results. A machine
installed from the image computes the binhost's
[build-config hash](../../kdos/03-architecture/packaging.md#b--the-build-config-hash) and takes
its packages. A port built on that machine is also built as the binhost's was.

Two examples show what the record prevents. The `-sys` switches are variables that tell a Rust
build to link a C library the system already has. Without them, `bat` would link the copy of
oniguruma its crate carries. Without the site file, an autoconf port would put its configuration
under `/usr/etc`.

### Stripping the packages

What is left at this point is the base, every package of it whole.
[`kpkg facets --strip`]{.idx term="facets"} then removes from each package the files only a
compiler or a reader of manuals uses:

- everything under `usr/include/`;
- the `.a` archives under `usr/lib/`;
- CMake's package files, pkg-config and aclocal files;
- the GObject introspection XML and Vala's API files;
- the `-l` links (`libz.so -> libz.so.1.3.1`), the unversioned names a linker's `-l` option looks
  up, and every link of the same package that points to one;
- man sections 0, 2 and 3;
- `usr/share/doc/` (except KDE's handbooks and the two books), `info` and `gtk-doc`;
- whatever a recipe's `facet_dev =` line adds, such as gcc's compiler.

The rules, and the exceptions that keep a running program whole, are in
[Facets](../../kdos/03-architecture/packaging.md#facets).

kpkg keeps its records in step with the strip. Each package's manifest and file record are
rewritten without those files, and each removed file is listed in
`/var/lib/kpkg/db/.facets/<name>`, so `kpkg check` passes the stripped tree. Every package prints
a line, and the last line says how much went: on a full build tree, about 0.95 GB of the base's
5.5 GB, 270 MB of it gcc's compiler.

### Later installs

The stage's `/etc/kpkg.conf` then says `FACETS="${KPKG_FACETS:-run}"`. Every later install on the
medium, and on a machine installed from it, therefore leaves the same files out. `build/fs` keeps
`FACETS=all` and every file, which is what the next build compiles against.

On a machine, the first command below lists the files a package was installed without, and the
second installs the package again with all of them:

```bash
kpkg facets --list zlib                  # what zlib was installed without
sudo kdos update install --dev zlib      # zlib again, whole, from the binhost
```

## What proves the base whole

Trimming is only safe if nothing that was kept needs something that went. Nothing in this step
checks that the base runs. Every later step reads the trimmed stage, and
[087_gates.sh](087-gates.md) is the proof:

- `linkcheck.py` and `entrycheck.py` fail the image when a library a program links, an interpreter
  a script names or a program a desktop entry runs belongs to a package that went, or is a `-l`
  link the facets took.
- `imageset.py --verify`, the gate's fourth check, covers what those two cannot see: a QML module,
  a Python package or a port loaded by name. It reads the run-time needs each package's install
  recorded. It fails a kept package whose QML import, Python import or `runtime =` port only a
  removed package provides
  ([Run-time needs](../../kdos/03-architecture/packaging.md#run-time-needs)).

A port that a base program needs at run time and that the closure missed stops the build there.
The usual causes are a dependency a recipe does not declare, or a port wrongly listed in
`ports/buildonly`.

To put a port on the medium, add it to `ports/base` and run the image phase again:

```bash
make build BUILD_ARGS="--phases 70_image"
```

## What it leaves

When the step has finished, you will find these on your machine:

- `build/image-upper` and `build/image-work`, the overlay's layers;
- `build/image-root`, its mount point, which is empty outside a step.

They belong to root, like `build/fs`, and kdosbuild does not give them back to you when the build
ends. `build/fs` is unchanged. The ISO, written by [110_iso.sh](110-iso.md), is the stage.

## See also

- [The base image](../../kdos/03-architecture/packaging.md#the-base-image): what the base set is, the three files that define it, and why a base ISO and its binhost are one unit
- [Installing software](../16-wiki/updating.md#installing-software): how a machine adds what the base leaves out
- [Facets](../../kdos/03-architecture/packaging.md#facets): the rules `kpkg facets --strip` applies, and how to restore the files
- [The image gates](087-gates.md): the proof that the base closure is whole
- [Entering the chroot](../04-chroot/entering.md#the-image-stage): the overlay's lines in `exec.sh`

<!-- book-nav -->
---

*Part XV. The image, chapter 365.* Previous: [364. The package store](015-pkgstore.md) · [Contents](../README.md) · Next: [366. Cleaning up the root](020-cleanup.md)
