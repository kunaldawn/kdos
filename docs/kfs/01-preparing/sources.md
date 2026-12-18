# Sources and the archive

KDOS is built from source code that other projects publish. Those projects are called *upstream*.
A clone of the repository carries the [recipes](../17-appendices/glossary.md#recipe) (the build
files of each piece of software), the patches and KDOS's own code, but none of the upstream source
archives the recipes build from. They have to be downloaded to your machine before you can build.

This chapter shows:

- how a recipe names its sources;
- how `make fetch` puts every one of them in place and verifies it;
- where the copies are kept;
- how to check a tree offline before a build.

Read it before your first build, and again whenever a fetch fails or a build stops on a missing
source.

`make fetch` is the only step that downloads sources. `make build` uses the network only to get
its builder image, the container image the build runs in. That is one of two things:

- the KDOS SDK, once per pin; or
- under `KDOS_BUILDER=alpine`, the Alpine packages of `os-dev`, the first time and whenever the
  `Dockerfile` has changed.

Both are described in [the engine and the builder](host-container.md#the-engine-and-the-builder).
The build itself runs with no network at all.

## How a recipe names a source

Each piece of software KDOS builds is a [port](../17-appendices/glossary.md#port), and each port
has a metadata file called `kpkgbuild`. That file says which upstream files the port needs and how
to recognise them:

- a `source =` line names an upstream file;
- a `sha256 =` line gives the SHA-256 of each file. A SHA-256 hash is a long number computed from
  a file's contents. In practice two files have the same hash only when their contents are the
  same.

Here is the recipe of [pv](#port-pv), a small command-line tool, less its banner:

<!-- kfs:include ports/core/cli/pv/kpkgbuild -->

The `source =` line is a URL with the recipe's own `$name` and `$version` in it. kpkg, the KDOS
package manager, expands them when it reads the file. A recipe is parsed, never run as a script.

The `sha256 =` line pairs a hash with a file name, and the hash is what matters. Any copy of
`pv-1.12.7.tar.gz` that hashes to `5326ed7e…` is the file the recipe means, wherever it came from.
A copy that does not is refused, whatever its name says.

The name a downloaded file is saved under follows these rules:

- **The first source of a recipe**, when it is a URL ending in a recognised archive extension, is
  saved under the name `<name>-<version>.<extension>`, whatever the rest of the URL says. A
  project that publishes `v1.12.7.tar.gz` still arrives as `pv-1.12.7.tar.gz`. The recognised
  extensions are `.tar.gz`, `.tgz`, `.tar.bz2`, `.tbz2`, `.tar.xz`, `.txz`, `.tar.zst` and `.zip`.
- **The short forms are spelled out in that name**: `.tgz` is saved as `.tar.gz`, `.tbz2` as
  `.tar.bz2` and `.txz` as `.tar.xz`. The `sha256 =` line names it that way.
- **Any other source** keeps the last part of its URL as its name.
- **A line that spells a name out** as `<file>::<url>` is saved under that name, first or not.

The full rules for both keys are in
[Sources, and what each one becomes](../../kdos/05-developer/writing-ports.md#sources-and-what-each-one-becomes)
and [Checksums](../../kdos/05-developer/writing-ports.md#checksums).

## Fetching every source

One command downloads and checks every source. Run it from the top of the repository on your
machine:

```bash
make fetch
```

This runs `ports/fetch` over every port. It looks at each file a `sha256 =` line names that git
does not already carry. For each one it tries the places below in order, and stops at the first
that holds a copy whose hash matches:

1. **The port directory**, when the file is already there from an earlier fetch.
2. **The local cache**, `ports/.srccache/sha256-XX/<hash>`, where `XX` is the first two hex digits
   of the hash.
3. **The KDOS [source archive]{.idx}**, the copy KDOS keeps of every file a recipe names, located
   through `ports/sources.idx`; described below.
4. **Upstream**, the URL on the recipe's `source =` line for that file.
5. **Generation**, for a port's own [vendor bundle]{.idx} only; described below.

The archive is asked before upstream because it does not disappear when an upstream host does.

Bad and unfinished copies are handled like this:

- A copy that fails its hash or is empty is deleted and the next place is tried.
- A download is written to `<file>.part` and renamed into place only when it verifies.
- An interrupted download is resumed on the next run.

`ports/fetch` reads each recipe with kpkg's own parser, which it compiles on your machine from the
tree. It therefore wants a C compiler there (`$CC`, default `cc`). Without one, `make fetch` runs
the whole fetch in the container described under [Vendor bundles](#vendor-bundles).

`make fetch` works on eight ports at once. You can change that:

- `FETCH_JOBS=N` sets another number.
- `FETCH_JOBS=1` works on one port at a time with every line printed as it happens.

Run `make fetch` again after every pull or branch switch. It downloads only files no earlier fetch
has placed, so on a tree whose recipes have not changed it does nothing but check.

## The cache

The cache is where `make fetch` keeps every file it has verified, so that you download each file
once. Every copy that verifies is entered into `ports/.srccache/`, one file per hash, and the port
directory holds the same file.

When the cache and the checkout are on one filesystem, the two are hard links to one copy and the
cache costs no extra space. A hard link is a second name for the same file on disk. You can see
this for `pv` with `stat`, which here prints each name's inode number, link count and size. An
inode number is the number a filesystem gives each file it stores:

```bash
stat -c '%i %h %s %n' ports/core/cli/pv/pv-1.12.7.tar.gz \
    ports/.srccache/sha256-53/5326ed7ee95ef18039390c0b17891ac28985ac7c7a4235070fab767c1fe37bd8
```

```text
8428864 2 493089 ports/core/cli/pv/pv-1.12.7.tar.gz
8428864 2 493089 ports/.srccache/sha256-53/5326ed7ee95ef18039390c0b17891ac28985ac7c7a4235070fab767c1fe37bd8
```

The two names have one inode number, the first column, and a link count of 2: they are one file.
The inode number is your filesystem's own and differs on every machine.

A few things follow from keeping files by their hash:

- Because the cache keys every file by its hash, a branch switch that names files fetched before
  downloads nothing again.
- The cache is ignored by git and survives both `make cleanbuild` and `make clean`. Deleting it
  costs a full download and nothing else.
- A second checkout can share it by setting `KDOS_SRCCACHE` to the same directory in both.

A fetched source is never committed. When a port moves to a new version, the next `make fetch`
removes the old tarball (a `tar` archive) from its port directory. The rule it follows is this: a
file there that no line of the recipe names, and that is the same inode as its cache entry, is
deleted, and the copy in the cache stays.

The clean-up matters because of the [recipe hash](../17-appendices/glossary.md#recipe-hash), the
hash the build uses to tell whether a port has changed and must be rebuilt. A file beside a recipe
changes the port's recipe hash unless a `sha256 =` line names it, so one left behind would rebuild
the port for bytes no build reads.

A file that is not a link into the cache (one copied across filesystems, or placed by hand) is
left where it is; `testing/preflight.sh` lists it.

## The archive

The archive is KDOS's own copy of every file a recipe names, kept so that a fetch does not depend
on each upstream host staying online. It is a set of releases on the project's GitHub repository.
A GitHub release is a tagged set of downloadable files, and each file in it is called an asset.
The archive's releases are numbered volumes tagged `sources-1`, `sources-2` and so on. They are
marked as pre-releases so that the repository's latest release is always a system release.

Files are placed in the archive like this:

- The files of each [shelf]{.idx} are kept in the volume that the second field of the shelf's line
  in `ports/shelves` names, or in the lowest-numbered volume with room when that one is full. A
  [shelf](../17-appendices/glossary.md#shelf) is the subject directory a port is filed under, as
  `cli` in `ports/core/cli/pv/`.
- Each file is stored under the asset name `<shelf>--<file>`, made longer when that name is
  already taken.
- A file that several ports name is stored once, under the shelf of the first port that names it.
  A package page can therefore show an archive copy whose name carries another port's shelf and
  file name: the hash is what identifies it.

Files are only ever added to the archive, with two deliberate exceptions:

- `ports/publish --rehome` moves a file into its shelf's volume.
- `ports/publish --orphans --prune=yes-delete` deletes the files that no current recipe names and
  that neither the recipes of a released version (any `v*` tag) nor a release's frozen source list
  (`build/freeze/*.sha256`) name.

A checkout of any released version can therefore still fetch the exact bytes its recipes were
written against after upstream has moved on.

`ports/sources.idx`, committed beside the recipes, says where each file is. Its header describes
the format:

<!-- kfs:include ports/sources.idx lines=1-17 pin=7c09ddeb67a1 -->

`pv`'s line, found by its hash:

```bash
grep ^5326ed7e ports/sources.idx
```

```text
5326ed7ee95ef18039390c0b17891ac28985ac7c7a4235070fab767c1fe37bd8 sources-2 cli--pv-1.12.7.tar.gz pv/pv-1.12.7.tar.gz
```

so its archive copy is the asset `cli--pv-1.12.7.tar.gz` of the release `sources-2`, at
`https://github.com/kunaldawn/kdos/releases/download/sources-2/cli--pv-1.12.7.tar.gz`. A port's
package page lists this address beside the upstream one. For a file stored in parts, whose line
ends in `parts=<N>:…`, there is no asset under the bare name, and the page lists the addresses of
`<asset>.part01` to `<asset>.partNN`, to be joined in that order.

The hash GitHub computes for an asset is the recipe's hash, so the copy is verified the same way
as one from upstream. The exact addressing rules, including names GitHub rewrote and files too
large for one asset, are in
[Where sources come from](../../kdos/05-developer/developing.md#where-sources-come-from).

## Vendor bundles

Some ports need their dependencies, the other software they are built from, collected before the
build, and a vendor bundle is how that is done. Software written in Rust, Go, Python, Haskell and
Node usually downloads its own dependencies while it builds, which a build with no network cannot
allow. For such a port the dependencies are collected in advance into a **vendor bundle**,
`<name>-vendor-<version>.tar.xz`. It is a tarball made by the language's own package manager, and
it is named on its own `sha256 =` line like any other source. A recipe asks for one with a
`vendoring =` key.

A bundle is normally in the archive and fetched like any other file. Only when none of the first
four places has it does `make fetch` generate it. It does so in a second pass and in a separate
container whose toolchains (the compilers and package managers of each language) are the versions
this tree's own recipes name, so that the bundle it writes reproduces the recipe's hash.

Which container that is depends on the SDK:

- It is the [KDOS SDK](host-container.md#the-kdos-sdk) when its `io.kdos.toolchain.*` labels equal
  those versions.
- It is `kdos-fetch`, built on Debian from `ports/Containerfile.fetch` with those versions, in
  three cases: when no SDK is pinned; when the labels differ under a pin that `ports/fetch` lists
  as older than the tree that pins it (`sdk-v0.2`, which the `v0.3` tree pins); and whenever
  `KDOS_FETCH_BUILDER=debian` asks for it.
- Under any other pin, a label that differs stops the fetch, which names each difference.

A clone whose archive is complete starts no container. See
[Vendoring](../../kdos/05-developer/writing-ports.md#vendoring).

## Checking a tree offline

You can confirm that every source is in place without touching the network. Before a build, and
after anything that could have touched the port directories, check that every archived source is
present and intact:

```bash
make fetch-check
```

This runs `ports/fetch --check` and uses no network, though it still compiles the recipe reader
and so needs the C compiler. It hashes every file a `sha256 =` line names that git does not carry,
prints one line for each that is absent or wrong,

```text
✗  pv/pv-1.12.7.tar.gz: missing
✗  pv/pv-1.12.7.tar.gz: does not match its sha256
```

and ends with a count. When there is any problem it exits 1 and says what to run:

```text
==> 2 problem(s) in <N> archived sources — run make fetch
```

and when there is none it exits 0:

```text
==> All <N> archived sources present and verified
```

It also warns about a fetched file beside a recipe that no line of the recipe names, which the next
`make fetch` removes (see [The cache](#the-cache)). A warning does not count as a problem.

`ports/fetch --check pv` checks one port. A tree that passes builds with no network for as long as
its recipes stay the same.

## Publishing a new source

Publishing is the other half of fetching, and it belongs to whoever changes a recipe. A recipe
whose `sha256 =` names a file the archive does not hold builds on the machine that wrote it and
nowhere else. The remedy has two parts:

- The new file is uploaded with `ports/publish <port>`, which also writes its line into
  `ports/sources.idx`.
- That line is committed with the recipe.

A `pre-push` hook in `script/hooks/` checks this for you. A hook is a script git runs at a set
moment, here before a push. This one refuses a push whose recipes name a hash the archive lacks,
among its other checks of the ports layout, patch headers and books. It is enabled once per clone,
with a command that tells git where the hooks are:

```bash
git config core.hooksPath script/hooks
```

See [Publishing sources](../../kdos/05-developer/writing-ports.md#publishing-sources).

## See also

- [Fetching: the only step that uses the network](../../kdos/05-developer/how-kdos-is-built.md#fetching-the-only-step-that-uses-the-network): the same journey in the KDOS book
- [Where sources come from](../../kdos/05-developer/developing.md#where-sources-come-from): the archive's addressing, every variable `ports/fetch` reads, and the pre-push hook
- [Upstream archives are hash-checked release assets](../../kdos/01-philosophy/decisions.md#upstream-archives-are-hash-checked-release-assets): why the archive exists
- [Reading a package page](../00-front/reading-a-package-page.md#sources): how a page shows its sources

<!-- book-nav -->
---

*Part I. Preparing, chapter 2.* Previous: [1. The build host and the builder image](host-container.md) · [Contents](../README.md) · Next: [3. The fs/ overlay](fs-overlay.md)
