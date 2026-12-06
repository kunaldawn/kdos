# The image stage

This page is for anyone building KDOS who wants to know what the installation medium carries, or
who needs to add a program to it.

`build/fs` holds every package the build installed, about 2,450 of them, and both the next build
and the binhost are made from it. The ISO carries only a subset, the
[base]{.idx term="base image"}: the ports `ports/base` names and their dependency closure, about
1,000 packages. A machine installs every other package from the binhost of its release.

So the image is not made from `build/fs` itself but from a [stage]{.idx term="image stage"}, an
overlay over it. `script/phases/70_image/017_stage.sh` trims that stage to the base, and then trims
each package left to its run-time files. This page shows where the stage comes from, how the step
decides what to remove, and how to build an ISO that carries every package instead.

**Runs in:** the stage, `build/image-root`, an overlay over `build/fs`; not at all under
`KDOS_IMAGE=full`\
**Reads:** `ports/base`, `ports/buildonly`, the recipes and the phase lists, from `/kdos`; the
stage's package database\
**Writes:** whiteouts in `build/image-upper` for every package it removes and every development
and documentation file it strips; the stage's `/var/lib/kpkg/db/.facets/` and `/etc/kpkg.conf`;
the mark `build/image-stage.ok`

## The overlay

The stage is made by `script/chroot/exec.sh`, not by this step; [The image
stage](../04-chroot/entering.md#the-image-stage) in the chroot chapter shows the lines. Under
`KDOS_IMAGE=base`, the default, every `70_image` step from `017_stage.sh` on is chrooted into
`build/image-root`, an overlay with two layers:

- the lower layer, `build/fs`, which is read and never written;
- the upper layer, `build/image-upper`, which receives every change: a removal, a rebuilt cache, a
  home directory written.

`010_binhost.sh` and `015_pkgstore.sh` run before the stage, on `build/fs`, so the binhost and the
package store are made from every package.

This step starts the upper layer empty, so each image run trims a fresh copy of the tree as it is
now. A mark file guards the order of the steps:

1. `exec.sh` removes `build/image-stage.ok` when it starts this step.
2. The step writes it again when it has finished.
3. Every later step is refused while the mark is missing, so a later step run with no finished
   `017_stage.sh` behind it stops instead of imaging an untrimmed tree.

## KDOS_IMAGE=full

<!-- kfs:include script/phases/70_image/017_stage.sh lines=89-93 pin=6bf98dc88195 -->

With `make build KDOS_IMAGE=full`, `exec.sh` mounts no overlay and every step runs on `build/fs`,
as the other phases do. This step records the build's environment ([below](#the-facets)), prints
the line above and exits. The ISO then carries every installed package. Use it for a machine that
must install with no network, and for the test rig. The `Makefile` and `exec.sh` both refuse any
value but `base` and `full`. On your machine:

```bash
make build KDOS_IMAGE=full BUILD_ARGS="--phases 70_image"
```

## The refusal

<!-- kfs:include script/phases/70_image/017_stage.sh lines=95-99 pin=c952a50d4071 -->

The step removes packages, and the same `kpkg remove` run over `build/fs` would delete most of the
build. It reads the type of the filesystem mounted at `/` from `/proc/mounts` and stops unless it
is `overlay`, which it is only when `exec.sh` made the stage.

## The removal

<!-- kfs:include script/phases/70_image/017_stage.sh lines=101-120 pin=126982674695 -->

[`script/lib/imageset.py`]{.idx} computes the set in two calls:

- `--check` reads `ports/base`, `ports/buildonly` and `ports/groups` against the tree. It stops
  the step on a name that is not a port, a phase or `src` area that does not exist, or a group id
  that is also a port's name. Preflight runs the same check.
- `--drop` prints every package in the stage's database that is outside the set.

The set is the closure of the seeds over each recipe's first `depends =` line. `ports/base` names
its seeds in three forms:

| Form | Means | Used for |
|---|---|---|
| Port names, any number to a line | Those ports | Almost every line |
| `phase <dir>` | Every port that phase's list names | No line of `ports/base` |
| `src <area>` | Every recipe under `src/<area>` | `art`, `desktop` and `daemons`. The ports of `src/system` are named one by one, so that `kdos-kfs`, the build book, stays off the medium. |

The seeds cover:

- the run time the scripts need: `musl`, `gcc` (for `libstdc++` and `libgcc_s`), `python3` and
  `perl`;
- the Plasma session: `kde-plasma`'s list without the KDE wallpaper and Oxygen collections, the
  Chinese, Japanese and Korean input engines and `fcitx5-gtk`, which are install groups in `ports/groups` and come from the
  binhost;
- the applications every desk pins, with their KIO workers and thumbnailers, and `firefox-esr`;
- the screen reader and braille support;
- the kernel and firmware, the base userland, the login, networking, disks and filesystems;
- the box stack, the hardware plumbing, PipeWire, printing and scanning, and the archivers;
- the tools this phase runs on the stage (`squashfs-tools`, `erofs-utils`, `libisoburn`);
- the fonts.

The closure does not follow a dependency into a port that [`ports/buildonly`]{.idx} lists, unless
`ports/base` names that port itself. That list holds the compilers and their bootstraps (`clang`,
`libclc`, `spirv-llvm-translator` and `binutils` among them), the build systems and generators, the
headers and shader compilers a build reads, the Python build backends, the font builders and the
documentation generators.

The list is needed because `depends =` names build and run-time needs alike: without it, the
closure would follow every recipe into the compilers it was built with. Three cases show where the
line falls:

- `llvm` is not on the list, because Mesa loads `libLLVM` at run time.
- `gcc` is not, because its package carries `libstdc++` and `libgcc_s`.
- `clang` is, because [mesa](#port-mesa) compiles its Intel and NVIDIA kernels with it at build
  time and loads none of it; OpenCL is [mesa-opencl](#port-mesa-opencl)'s.

Every dropped name goes to one `kpkg remove`, so no removal is refused for a reverse dependency
that is going too. kpkg's index triggers then rebuild the font, icon, MIME, desktop-entry and
linker caches once, for the trimmed tree.

The removal's output, a line per package, goes to `build/logs/70_image/stage-remove.log`. If the
removal fails, the step prints the lines that are not progress and stops the phase; it also stops
if any dropped package is still installed afterwards. `--sizes` then logs the number of packages
kept and the bytes their files take. On a full build tree of 2,446 packages, the base is 906
packages and 5.54 GB.

## The facets

<!-- kfs:include script/phases/70_image/017_stage.sh lines=122-129 pin=7880d690e92d -->

<!-- kfs:include script/phases/70_image/017_stage.sh lines=66-87 pin=296ce3b64089 -->

First the step writes [`/etc/kdos/chroot.env`]{.idx}, the record of how this build compiles:

- the compilers, every flag set and `KDOS_TARGET`, as this phase has them;
- `KPKG_CC_ID`, the compiler's name and version, asked now because the strip below removes gcc's
  driver;
- everything else a recipe's result depends on: the Rust `-sys` switches, `CMAKE_BUILD_TYPE`, the
  Cargo and Go settings and `SOURCE_DATE_EPOCH`;
- `CONFIG_SITE` and `KDOS_BUILD_PATH`, naming the autoconf site file and the `ninja` and `meson`
  wrappers, which the step copies to `/usr/share/kdos/build`.

`kdos update` loads the file before each `kpkg` it runs, and `kpkg` reads `KPKG_CC_ID` in place of
asking a compiler. As a result, a machine installed from the image computes the binhost's
[build-config hash](../../kdos/03-architecture/packaging.md#b--the-build-config-hash) and takes
its packages, and a port built on that machine is built as the binhost's was. Without the `-sys`
switches, `bat` would link the copy of oniguruma its crate carries; without the site file, an
autoconf port would put its configuration under `/usr/etc`.

What is left is the base, every package of it whole.
[`kpkg facets --strip`]{.idx term="facets"} then removes from each package the files only a
compiler or a reader of manuals uses:

- everything under `usr/include/`;
- the `.a` archives under `usr/lib/`;
- CMake's package files, pkg-config and aclocal files;
- the GObject introspection XML and Vala's API files;
- the `-l` links (`libz.so -> libz.so.1.3.1`) and every link of the same package that points to
  one;
- man sections 0, 2 and 3;
- `usr/share/doc/` (except KDE's handbooks and the two books), `info` and `gtk-doc`;
- whatever a recipe's `facet_dev =` line adds, such as gcc's compiler.

The rules, and the exceptions that keep a running program whole, are in
[Facets](../../kdos/03-architecture/packaging.md#facets). Each package's manifest and file record
are rewritten without those files, and each removed file is listed in
`/var/lib/kpkg/db/.facets/<name>`, so `kpkg check` passes the stripped tree. Every package prints a
line, and the last line says how much went: on a full build tree, about 0.95 GB of the base's
5.5 GB, 270 MB of it gcc's compiler.

The stage's `/etc/kpkg.conf` then says `FACETS="${KPKG_FACETS:-run}"`, so every later install on
the medium, and on a machine installed from it, leaves the same files out. `build/fs` keeps
`FACETS=all` and every file, which is what the next build compiles against. On a machine:

```bash
kpkg facets --list zlib                  # what zlib was installed without
sudo kdos update install --dev zlib      # zlib again, whole, from the binhost
```

## What proves the base whole

Nothing in this step checks that the base runs. Every later step reads the trimmed stage, and
[087_gates.sh](087-gates.md) is the proof:

- `linkcheck.py` and `entrycheck.py` fail the image when a library a program links, an interpreter
  a script names or a program a desktop entry runs belongs to a package that went, or is a `-l`
  link the facets took.
- `imageset.py --verify`, the gate's fourth check, covers what those two cannot see: a QML module,
  a Python package or a port loaded by name. It reads the run-time needs each package's install
  recorded, and fails a kept package whose QML import, Python import or `runtime =` port only a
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

On your machine:

- `build/image-upper` and `build/image-work`, the overlay's layers;
- `build/image-root`, its mount point, which is empty outside a step.

They belong to root, like `build/fs`, and kdosbuild does not give them back to you when the build
ends. `build/fs` is unchanged. The ISO, written by [110_iso.sh](110-iso.md), is the stage.

## See also

- [The base image](../../kdos/03-architecture/packaging.md#the-base-image): the set, the three files and why a base ISO and its binhost are one unit
- [Installing software](../16-wiki/updating.md#installing-software): how a machine adds what the base leaves out
- [Facets](../../kdos/03-architecture/packaging.md#facets): the rules `kpkg facets --strip` applies, and the restore
- [The image gates](087-gates.md): the proof that the base closure is whole
- [Entering the chroot](../04-chroot/entering.md#the-image-stage): the overlay's lines in `exec.sh`

<!-- book-nav -->
---

*Part XV. The image, chapter 366.* Previous: [365. The package store](015-pkgstore.md) · [Contents](../README.md) · Next: [367. Cleaning up the root](020-cleanup.md)
