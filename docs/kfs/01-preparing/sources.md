# Sources and the archive

A clone of the repository holds the [recipes](../17-appendices/glossary.md#recipe), the patches and
KDOS's own code, but no upstream source. Fetch the sources before the first build, and again after
every pull or branch switch:

```bash
make fetch
```

It downloads only what is missing. `make build` itself uses the network only to get its
[builder image](host-container.md#the-engine-and-the-builder).

## How a recipe names a source

Each [port](../17-appendices/glossary.md#port) has a `kpkgbuild` file. This is the one of
[pv](#port-pv):

<!-- kfs:include ports/core/cli/pv/kpkgbuild -->

`source =` says where the file is. `sha256 =` says what it is: a copy with that hash is the right file
wherever it came from, and any other copy is refused.

The first source of a recipe, when it is a `.tar.gz`, `.tar.bz2`, `.tar.xz`, `.tar.zst` or `.zip`
archive, is saved as `<name>-<version>.<extension>`, whatever upstream calls it. `.tgz`, `.tbz2` and
`.txz` are written out in that name. Any other source keeps the last part of its URL, and `<file>::<url>` gives a name of your choice. See
[Sources, and what each one becomes](../../kdos/05-developer/writing-ports.md#sources-and-what-each-one-becomes).

## Fetching every source

For each file, `make fetch` tries these places in order and takes the first copy whose hash matches:

1. The port's directory.
2. The cache, `ports/.srccache/`.
3. The KDOS [source archive]{.idx}.
4. Upstream, the address on the `source =` line.
5. For a [vendor bundle]{.idx} only, generation in a container.

A copy that fails its hash is deleted and the next place is tried. An interrupted download continues
on the next run.

`make fetch` works on eight ports at once; `FETCH_JOBS=N` changes that. It compiles its recipe reader
on your machine, so it wants a C compiler there (`$CC`, or `cc`). Without one the whole fetch runs in
a container.

To fetch for one port, name it:

```bash
ports/fetch pv
```

## The cache

`ports/.srccache/` keeps every file that was verified, stored by its hash. The file in a port's
directory is a hard link to it, so the cache takes no extra space on the same filesystem. It survives
`make cleanbuild` and `make clean`, and deleting it costs a full download and nothing else.

Two checkouts can share one cache: set `KDOS_SRCCACHE` to the same directory in both.

When a port moves to a new version, the next `make fetch` removes the old file from its directory. It
leaves alone a file that is not a link into the cache, and `testing/preflight.sh` lists such a file.
Delete it: a file that no `sha256 =` line names changes the port's
[recipe hash](../17-appendices/glossary.md#recipe-hash) and rebuilds the port.

## The archive

The archive is KDOS's own copy of every file a recipe names, so that a build does not depend on each
upstream site staying up. It is a set of numbered releases, `sources-1`, `sources-2` and so on, of the
project's GitHub repository. Files that old releases name are kept, so an old checkout can still be
fetched.

`ports/sources.idx` says where each file is. To find the line of `pv`, search for its hash:

```bash
grep ^5326ed7e ports/sources.idx
```

```text
5326ed7ee95ef18039390c0b17891ac28985ac7c7a4235070fab767c1fe37bd8 sources-2 cli--pv-1.12.7.tar.gz pv/pv-1.12.7.tar.gz
```

So the copy is the asset `cli--pv-1.12.7.tar.gz` of the release `sources-2`, at
`https://github.com/kunaldawn/kdos/releases/download/sources-2/cli--pv-1.12.7.tar.gz`. The name begins
with the [shelf]{.idx} of the first port that names the file. A file over 1900 MiB is stored as
`<asset>.part01`, `<asset>.part02` and so on, to be joined in order; its line ends in `parts=`.

[Where sources come from](../../kdos/05-developer/developing.md#where-sources-come-from) lists the
variables that point the fetch at another archive.

## Vendor bundles

Software in Rust, Go, Python, Haskell or Node usually downloads its dependencies while it builds,
which cannot work with no network. Such a port has a **vendor bundle**,
`<name>-vendor-<version>.tar.xz`: the dependencies collected beforehand in one file, with its own
`sha256 =` line. The recipe asks for it with `vendoring =`.

A bundle is normally in the archive and is fetched like any other file. Only when it is nowhere does
`make fetch` generate it, in a container with the toolchain versions this tree's recipes name:

- the [KDOS SDK](host-container.md#the-kdos-sdk), when its versions are those;
- a Debian image made from `ports/Containerfile.fetch`, when no SDK is pinned, when the pinned one is
  known to be older than the tree, as `sdk-v0.2` is, or under `KDOS_FETCH_BUILDER=debian`.

With any other SDK whose versions differ, the fetch stops and names each difference.

See [Vendoring](../../kdos/05-developer/writing-ports.md#vendoring).

## Checking a tree offline

To check that every source is there and intact, without the network (the C compiler is still needed):

```bash
make fetch-check
```

It prints a line for each file that is missing or wrong, and exits 1 if there is any:

```text
✗  pv/pv-1.12.7.tar.gz: missing
==> 1 problem(s) in <N> archived sources — run make fetch
```

A tree that passes builds with no network. `ports/fetch --check pv` checks one port. A warning about a
file that no recipe names is not a problem; the next `make fetch` removes it.

## Publishing a new source

If you change a recipe to name a new file, only your machine has it. Upload it, and commit the line
this adds to `ports/sources.idx` together with the recipe:

```bash
ports/publish <port>
```

The `pre-push` hook refuses a push whose recipes name a hash the archive lacks. Turn the hooks on once
per clone:

```bash
git config core.hooksPath script/hooks
```

See [Publishing sources](../../kdos/05-developer/writing-ports.md#publishing-sources).

## See also

- [Where sources come from](../../kdos/05-developer/developing.md#where-sources-come-from): every variable `ports/fetch` reads, and the pre-push check
- [Upstream archives are hash-checked release assets](../../kdos/01-philosophy/decisions.md#upstream-archives-are-hash-checked-release-assets): why the archive exists
- [Reading a package page](../00-front/reading-a-package-page.md#sources): how a page shows its sources

<!-- book-nav -->
---

*Part I. Preparing, chapter 2.* Previous: [1. The build host and the builder image](host-container.md) · [Contents](../README.md) · Next: [3. The fs/ overlay](fs-overlay.md)
